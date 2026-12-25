#include <std_include.hpp>
#include "h1.hpp"
#include "report.hpp"

#include <utils/flags.hpp>
#include <utils/io.hpp>
#include <utils/umbra/tome.hpp>

namespace zonetool::h1
{
	namespace
	{
		constexpr auto megabyte = 1024.0 * 1024.0;
		constexpr auto max_batch_size = 128u; // 0x1405A697D
		constexpr auto view_count = 64u;

		template <typename... Args>
		void check(const double value, const double limit, const std::string_view reason, const std::format_string<Args...> text, Args&&... args)
		{
			const auto line = std::format(text, std::forward<Args>(args)...);
			if (value > limit)
			{
				ZONETOOL_WARNING("report: %s, over %s", line.data(), std::string(reason).data());
			}
			else
			{
				ZONETOOL_INFO("report: %s", line.data());
			}
		}

		std::vector<std::array<float, 3>> pick_eyes(const PathData* paths)
		{
			std::vector<std::array<float, 3>> eyes;
			std::vector<float> distances(paths ? paths->nodeCount : 0, std::numeric_limits<float>::max());
			while (eyes.size() < std::min<std::size_t>(view_count, distances.size()))
			{
				const auto farthest = std::ranges::max_element(distances);
				const auto& origin = paths->nodes[farthest - distances.begin()].constant.vLocalOrigin;
				eyes.push_back({origin[0], origin[1], origin[2] + 60.0f});
				for (auto i = 0u; i < distances.size(); i++)
				{
					const auto& other = paths->nodes[i].constant.vLocalOrigin;
					distances[i] = std::min(distances[i], std::hypot(other[0] - origin[0], other[1] - origin[1], other[2] - origin[2]));
				}
			}

			return eyes;
		}
	}

	zone_report::zone_report(zone_base& zone)
		: zone_(zone)
	{
	}

	void zone_report::add_asset(asset_interface& asset, const std::size_t size)
	{
		this->sizes_[type_to_string(static_cast<XAssetType>(asset.type()))] += size;
		if (asset.referenced() || !asset.pointer())
		{
			return;
		}

		switch (asset.type())
		{
		case ASSET_TYPE_GFXWORLD:
			this->world_ = static_cast<const GfxWorld*>(asset.pointer());
			break;
		case ASSET_TYPE_PATHDATA:
			this->paths_ = static_cast<const PathData*>(asset.pointer());
			break;
		case ASSET_TYPE_XMODEL:
			this->models_.emplace(asset.name(), static_cast<const XModel*>(asset.pointer()));
			break;
		case ASSET_TYPE_IMAGE:
			if (const auto* image = static_cast<const GfxImage*>(asset.pointer()); !image->streamed)
			{
				this->resident_images_ += image->dataLen1;
				this->largest_image_ = std::max(this->largest_image_, {image->dataLen1, asset.name()});
			}
			break;
		}
	}

	const XModel* zone_report::find_model(const GfxStaticModelDrawInst& inst) const
	{
		const auto entry = inst.model ? this->models_.find(inst.model->name) : this->models_.end();
		return entry != this->models_.end() ? entry->second : nullptr;
	}

	bool zone_report::is_drawn(const GfxSurface& surface) const
	{
		auto* asset = surface.material ? this->zone_.find_asset(ASSET_TYPE_MATERIAL, surface.material->name) : nullptr;
		const auto* material = asset ? static_cast<const Material*>(asset->pointer()) : nullptr;
		return !material || material->cameraRegion < CAMERA_REGION_NONE;
	}

	int zone_report::find_lod(const GfxStaticModelDrawInst& inst, const std::array<float, 3>& eye) const
	{
		const auto* model = this->find_model(inst);
		const auto& origin = inst.placement.origin;
		const auto distance = std::hypot(origin[0] - eye[0], origin[1] - eye[1], origin[2] - eye[2]);
		if (!model || (inst.cullDist && distance >= inst.cullDist))
		{
			return -1;
		}

		for (auto i = 0; i < model->numLods; i++)
		{
			if (distance / inst.placement.scale < model->lodInfo[i].dist)
			{
				return i;
			}
		}

		return -1;
	}

	std::size_t zone_report::count_triangles(const XModel* model, const int lod) const
	{
		const auto* reference = model->lodInfo[lod].modelSurfs;
		auto* asset = reference ? this->zone_.find_asset(ASSET_TYPE_XMODEL_SURFS, reference->name) : nullptr;
		const auto* surfs = asset ? static_cast<const XModelSurfs*>(asset->pointer()) : nullptr;
		std::size_t count = 0;
		for (auto i = 0; surfs && i < surfs->numsurfs; i++)
		{
			count += surfs->surfs[i].triCount;
		}

		return count;
	}

	void zone_report::print_geometry() const
	{
		const auto& draw = this->world_->draw;
		const auto vertex_size = draw.vertexCount * sizeof(GfxWorldVertex) / megabyte;
		const auto index_size = draw.indexCount * sizeof(unsigned short) / megabyte;
		check(std::max(vertex_size, index_size), 2048.0, "2048 MB, the largest buffer that Direct3D 11 guarantees", "world buffers {:.1f} MB vertices, {:.1f} MB indices",
			vertex_size, index_size);

		const auto triangles = draw.indexCount / 3;
		check(triangles, 1.2e6, "the largest stock MWR map (1.2 M)", "world {} triangles in {} surfaces, {} lightmap pages, {} reflection probes", triangles,
			this->world_->surfaceCount, static_cast<int>(draw.lightmapCount), static_cast<unsigned int>(draw.reflectionProbeCount));
	}

	void zone_report::print_models() const
	{
		std::unordered_map<const XModel*, std::size_t> instances;
		const auto& dpvs = this->world_->dpvs;
		for (const auto& inst : std::span(dpvs.smodelDrawInsts, dpvs.smodelCount))
		{
			if (const auto* model = this->find_model(inst))
			{
				instances[model]++;
			}
		}

		std::vector<report_model> models;
		std::size_t total = 0;
		for (const auto& [model, count] : instances)
		{
			const auto triangles = this->count_triangles(model, 0);
			models.emplace_back(model->name, count, triangles, static_cast<int>(model->numLods), model->radius);
			total += triangles * count;
		}

		std::ranges::sort(models, std::greater{}, [](const report_model& model) { return std::pair(model.instances * model.triangles, model.name); });
		check(dpvs.smodelCount, 22174, "the largest stock MWR map (22174)", "{} static models of {} kinds, {} triangles at their first LOD", dpvs.smodelCount, models.size(), total);
		for (const auto& model : std::span(models).first(std::min<std::size_t>(models.size(), 10)))
		{
			ZONETOOL_INFO("report:   %s: %zu x %zu triangles, %d LODs, radius %.0f", model.name.data(), model.instances, model.triangles, model.lod_count, model.radius);
		}
	}

	void zone_report::print_materials() const
	{
		std::unordered_map<std::string, std::pair<std::size_t, std::size_t>> used;
		for (const auto& surface : std::span(this->world_->dpvs.surfaces, this->world_->surfaceCount))
		{
			auto& [triangles, count] = used[surface.material ? surface.material->name : ""];
			triangles += surface.tris.triCount;
			count++;
		}

		std::vector<std::pair<std::pair<std::size_t, std::size_t>, std::string>> materials;
		for (const auto& [name, use] : used)
		{
			materials.emplace_back(use, name);
		}

		std::ranges::sort(materials, std::greater{});
		ZONETOOL_INFO("report: world materials with the most triangles");
		for (const auto& [use, name] : std::span(materials).first(std::min<std::size_t>(materials.size(), 10)))
		{
			ZONETOOL_INFO("report:   %s: %zu triangles in %zu surfaces", name.data(), use.first, use.second);
		}
	}

	std::size_t zone_report::get_shadow_list_size(const std::array<float, 3>& eye) const
	{
		const auto& dpvs = this->world_->dpvs;
		std::size_t size = 0;
		const XModel* last = nullptr;
		std::array<std::size_t, 6> counts{};
		const auto flush = [&]
		{
			for (auto& count : counts)
			{
				size += count / max_batch_size * (10 + 2 * max_batch_size + 2);
				size += count % max_batch_size ? (13 + 2 * (count % max_batch_size)) / 4 * 4 : 0; // 0x1405A9D41
				count = 0;
			}
		};

		for (const auto& inst : std::span(dpvs.smodelDrawInsts, dpvs.smodelCount))
		{
			const auto lod = !(inst.flags & STATIC_MODEL_FLAG_NO_CAST_SHADOW) && (inst.sunShadowFlags & 1) ? this->find_lod(inst, eye) : -1;
			if (lod < 0)
			{
				continue;
			}

			if (const auto* model = this->find_model(inst); model != last)
			{
				flush();
				last = model;
			}

			counts[lod]++;
		}

		flush();
		return size;
	}

	report_view zone_report::measure_view(const std::vector<std::uint32_t>& ids, const std::array<float, 3>& eye, const float yaw) const
	{
		const auto& dpvs = this->world_->dpvs;
		report_view view{.eye = eye, .yaw = yaw, .draws = 0, .triangles = 0, .lit_models = 0};
		std::vector<unsigned int> surfaces;
		std::vector<unsigned int> models;
		for (const auto id : ids)
		{
			const auto index = id & utils::umbra::USER_ID_INDEX_MASK;
			const auto type = id & 0x70000000;
			if (type == utils::umbra::USER_ID_SURFACE && index < dpvs.staticSurfaceCount)
			{
				surfaces.push_back(dpvs.sortedSurfIndex[index]);
			}
			else if (type == utils::umbra::USER_ID_SMODEL && index && index <= dpvs.smodelCount)
			{
				models.push_back(index - 1);
			}
		}

		std::ranges::sort(surfaces);
		std::ranges::sort(models);
		const GfxSurface* last = nullptr;
		for (const auto index : surfaces)
		{
			const auto& surface = dpvs.surfaces[index];
			if (!this->is_drawn(surface))
			{
				continue;
			}

			const auto joins = last && std::string_view(last->material->name) == surface.material->name && last->tris.firstVertex == surface.tris.firstVertex
				&& last->tris.baseIndex + last->tris.triCount * 3u == surface.tris.baseIndex && static_cast<unsigned int>(last->laf.packed) == static_cast<unsigned int>(surface.laf.packed);
			view.draws += joins ? 0 : 1; // 0x14059DAA0
			view.triangles += surface.tris.triCount;
			last = &surface;
		}

		std::map<std::tuple<const XModel*, unsigned short, unsigned char, int>, std::size_t> batches; // models are sorted by these
		for (const auto index : models)
		{
			const auto& inst = dpvs.smodelDrawInsts[index];
			const auto lod = this->find_lod(inst, eye);
			if (lod >= 0)
			{
				batches[{this->find_model(inst), inst.primaryLightEnvIndex, inst.reflectionProbeIndex, lod}]++;
				view.lit_models += inst.flags & (STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING | STATIC_MODEL_FLAG_ALLOW_FXMARK) ? 1 : 0; // 0x1405A67DA
			}
		}

		for (const auto& [key, count] : batches)
		{
			const auto& [model, light, probe, lod] = key;
			view.draws += model->lodInfo[lod].numsurfs * ((count + max_batch_size - 1) / max_batch_size);
			view.triangles += this->count_triangles(model, lod) * count;
		}

		return view;
	}

	void zone_report::print_views() const
	{
		const auto eyes = pick_eyes(this->paths_);
		if (utils::flags::has_flag("no_view_report") || eyes.empty() || !this->world_->umbraTomeData)
		{
			ZONETOOL_INFO("report: views not measured");
			return;
		}

		utils::umbra::tome_query query(this->world_->umbraTomeData, this->world_->umbraTomeSize);
		std::vector<report_view> views;
		std::size_t shadow_size = 0;
		for (const auto& eye : eyes)
		{
			shadow_size = std::max(shadow_size, this->get_shadow_list_size(eye));
			for (auto side = 0; side < 4; side++)
			{
				const auto yaw = static_cast<float>(side) * 90.0f;
				if (const auto ids = query.find_visible(eye, yaw); !ids.empty())
				{
					views.push_back(this->measure_view(ids, eye, yaw));
				}
			}
		}

		if (views.empty())
		{
			ZONETOOL_WARNING("report: views not measured, umbra-tomegen gave no answer");
			return;
		}

		const auto& lit = std::ranges::max(views, {}, &report_view::lit_models);
		check(static_cast<double>(lit.lit_models), 4096, "4096 light slots of a stock client", "most lit models in a view: {}", lit.lit_models);
		check(static_cast<double>(shadow_size), 16384, "16384 of a stock client, the last models lose their sun shadow", "sun shadow list at most {} bytes, models outside of the shadow map included",
			shadow_size);

		std::ranges::sort(views, std::greater{}, &report_view::draws);
		ZONETOOL_INFO("report: views with the most draws, of %zu", views.size());
		for (const auto& view : std::span(views).first(std::min<std::size_t>(views.size(), 5)))
		{
			ZONETOOL_INFO("report:   setviewpos %.0f %.0f %.0f %.0f 0: %zu draws, %zu triangles, %zu lit models", view.eye[0], view.eye[1], view.eye[2] - 60.0f, view.yaw,
				view.draws, view.triangles, view.lit_models);
		}
	}

	void zone_report::print(const std::string& zone_name, const std::size_t zone_size, const std::span<const std::uint64_t> streams)
	{
		if (!this->world_)
		{
			return;
		}

		std::vector<std::pair<std::size_t, std::string>> sizes;
		for (const auto& [type, size] : this->sizes_)
		{
			sizes.emplace_back(size, type);
		}

		std::ranges::sort(sizes, std::greater{});
		std::string text;
		for (const auto& [size, type] : std::span(sizes).first(std::min<std::size_t>(sizes.size(), 8)))
		{
			text += std::format(" {} {:.1f}", type, size / megabyte);
		}

		check(zone_size / megabyte, 768.0, "the largest stock MWR map (768 MB)", "\"{}\" {:.1f} MB, in memory {:.1f} MB, only while it loads {:.1f} MB", zone_name, zone_size / megabyte,
			streams[XFILE_BLOCK_VIRTUAL] / megabyte, streams[XFILE_BLOCK_TEMP] / megabyte);
		ZONETOOL_INFO("report: MB by type:%s", text.data());
		ZONETOOL_INFO("report: images that are always in memory %.1f MB, largest %.1f MB %s", this->resident_images_ / megabyte, this->largest_image_.first / megabyte,
			this->largest_image_.second.data());
		this->print_geometry();
		this->print_models();
		this->print_materials();
		this->print_views();
	}
}
