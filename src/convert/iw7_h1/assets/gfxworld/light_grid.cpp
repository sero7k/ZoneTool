#include <std_include.hpp>

#include "../../include.hpp"
#include "../comworld.hpp"
#include "../map_data/depth_raster.hpp"
#include "../xmodel.hpp"
#include "light_grid.hpp"

#include <parallel.hpp>

namespace zonetool::iw7::converter::h1::gfxworld
{
	namespace
	{
		using map_data::box;
		using map_data::vector3;
		using triangle = std::array<vector3, 3>;

		constexpr light_grid::palette_config palette_config{0, 0, 23};

		light_grid::palette_sh to_palette_sh(const probe_values& values)
		{
			constexpr auto inv_pi = 1.0f / 3.14159265358979323846f;
			light_grid::palette_sh sh{};
			light_grid::probe_sh_to_palette(values.data(), sh);
			for (auto channel = 0; channel < 3; channel++)
			{
				sh.coeffs[0][channel] *= inv_pi;
				for (auto k = 1; k <= 3; k++)
				{
					sh.coeffs[k][channel] *= (2.0f / 3.0f) * inv_pi;
				}

				for (auto k = 4; k <= 8; k++)
				{
					sh.coeffs[k][channel] *= 0.25f * inv_pi;
				}
			}

			return sh;
		}

		bool is_similar(const probe_values& a, const probe_values& b)
		{
			const auto limit = 0.04f * std::max({a[0], a[9], a[18]});
			for (auto i = 0u; i < light_grid::probe_sh_count; i++)
			{
				const auto k = i % 9;
				const auto cosine_scale = k == 0 ? 1.0f : k < 4 ? 2.0f / 3.0f : 0.25f;
				if (std::abs(a[i] - b[i]) * cosine_scale > limit)
				{
					return false;
				}
			}

			return true;
		}

		int get_block(const float value)
		{
			return static_cast<int>(std::floor(std::clamp(value, -131072.0f, 131071.0f) / 128.0f));
		}

		const XModel* find_model(const GfxStaticModelDrawInst& inst)
		{
			return inst.model ? static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, inst.model->name)) : nullptr;
		}

		bool is_loaded(const XModelLodInfo& lod)
		{
			return lod.modelSurfs && lod.modelSurfs->surfs && lod.numsurfs <= lod.modelSurfs->numsurfs;
		}

		const XModelLodInfo* find_last_lod(const XModel* model)
		{
			for (auto i = static_cast<int>(model->numLods) - 1; i >= 0; i--)
			{
				if (is_loaded(model->lodInfo[i]))
				{
					return &model->lodInfo[i];
				}
			}

			return nullptr;
		}

		template <typename GetPosition, typename Visit>
		void visit_triangles(const unsigned short* indices, const unsigned int count, GetPosition&& get_position, Visit&& visit)
		{
			for (auto i = 0u; i < count * 3; i += 3)
			{
				visit(triangle{get_position(indices[i]), get_position(indices[i + 1]), get_position(indices[i + 2])});
			}
		}

		template <typename Filter, typename Visit>
		void visit_surface(const GfxWorld* asset, const unsigned int index, Filter&& filter, Visit&& visit)
		{
			const auto& surface = asset->dpvs.surfaces[index];
			const auto* zone = asset->draw.transientZones[surface.transientZone];
			const auto* material = xmodel::find_material(surface.material);
			if (!zone || !zone->vd.vertices || !material || !filter(material))
			{
				return;
			}

			const auto* vertices = zone->vd.vertices + surface.tris.firstVertex;
			visit_triangles(asset->draw.indices + surface.tris.baseIndex, surface.tris.triCount, [&](const unsigned short vertex)
			{
				return map_data::to_vector(vertices[vertex].xyz);
			}, visit);
		}

		template <typename Filter, typename Visit>
		void visit_model(const GfxPackedPlacement& placement, const XModel* model, const XModelLodInfo& lod, Filter&& filter, Visit&& visit)
		{
			const auto origin = map_data::to_vector(placement.origin);
			const std::array axes{map_data::to_vector(placement.axis[0]) * placement.scale, map_data::to_vector(placement.axis[1]) * placement.scale,
				map_data::to_vector(placement.axis[2]) * placement.scale};
			for (auto i = 0u; i < lod.numsurfs; i++)
			{
				const auto& surface = lod.modelSurfs->surfs[i];
				const auto* material = xmodel::find_material(model->materialHandles[lod.surfIndex + i]);
				if (!surface.verts0.packedVerts0 || !surface.triIndices || !material || !filter(material))
				{
					continue;
				}

				visit_triangles(reinterpret_cast<const unsigned short*>(surface.triIndices), surface.triCount, [&](const unsigned short vertex)
				{
					const auto& xyz = surface.verts0.packedVerts0[vertex].xyz;
					return origin + axes[0] * xyz[0] + axes[1] * xyz[1] + axes[2] * xyz[2];
				}, visit);
			}
		}

		solid_cells find_solid_cells(const GfxWorld* asset, const voxel_grid& grid)
		{
			solid_cells cells(grid);
			const auto is_solid = [](const Material* material)
			{
				return material->cameraRegion == CAMERA_REGION_LIT_OPAQUE;
			};

			const auto add_cells = [&](const triangle& corners)
			{
				cells.add(corners);
			};

			for (auto i = 0u; i < asset->dpvs.staticSurfaceCount; i++)
			{
				visit_surface(asset, i, is_solid, add_cells);
			}

			for (const auto& inst : std::span(asset->dpvs.smodelDrawInsts, asset->dpvs.smodelCount))
			{
				const auto* model = find_model(inst);
				const auto* lod = model ? find_last_lod(model) : nullptr;
				if (lod)
				{
					visit_model(inst.placement, model, *lod, is_solid, add_cells);
				}
			}

			return cells;
		}

		bool blocks_light(const Material* material)
		{
			const auto entry = material->stateBitsEntry[TECHNIQUE_BUILD_SHADOWMAP_DEPTH];
			return material->info.gameFlags & MTL_GAMEFLAG_CASTS_SHADOW_MASK && material->stateBitsTable && entry < material->stateBitsCount
				&& material->stateBitsTable[entry].loadBits[0] & GFXS0_ATEST_DISABLE;
		}

		bool casts_shadow(const GfxStaticModelDrawInst& inst, const XModel* model) // sub_140DCCE40
		{
			return !(inst.flags & STATIC_MODEL_FLAG_NO_CAST_SHADOW) && !(model->flags & XMODEL_FLAG_NO_CAST_SHADOW) && model->shadowCutoffLod && is_loaded(model->lodInfo[0]);
		}

		void add_casters(const GfxWorld* asset, local_light& light)
		{
			map_data::depth_raster raster(256, 8.0, light.far_plane);
			const auto project = [&](const vector3& position)
			{
				const auto offset = position - light.source.record.position;
				const auto depth = map_data::dot(offset, light.forward);
				const auto x = map_data::dot(offset, light.right) / light.tangent;
				const auto y = map_data::dot(offset, light.up) / light.tangent;
				return map_data::raster_vertex{0.5 * (depth + x), 0.5 * (depth + y), depth};
			};

			const auto draw = [&](const triangle& corners)
			{
				raster.draw({project(corners[0]), project(corners[1]), project(corners[2])}, 0, nullptr);
			};

			const auto& geometry = asset->shadowGeomOptimized[light.source.primary_light];
			for (const auto surface : std::span(geometry.sortedSurfIndex, geometry.surfaceCount))
			{
				visit_surface(asset, surface, blocks_light, draw);
			}

			for (const auto static_model : std::span(geometry.smodelIndex, geometry.smodelCount))
			{
				const auto& inst = asset->dpvs.smodelDrawInsts[static_model];
				const auto* model = find_model(inst);
				if (model && casts_shadow(inst, model))
				{
					visit_model(inst.placement, model, model->lodInfo[0], blocks_light, draw);
				}
			}

			light.casters = raster.resolve();
		}

		std::vector<local_light> find_local_lights(const GfxWorld* asset)
		{
			const auto* com_world = comworld::source_world();
			if (!com_world)
			{
				return {};
			}

			std::vector<local_light> lights;
			for (const auto& light : map_data::collect_lights(asset, com_world))
			{
				const auto& color = com_world->primaryLights[light.primary_light].color;
				const auto forward = light.record.direction * -1.0f;
				const auto side = std::abs(forward.z) > 0.7f ? vector3{1.0f, 0.0f, 0.0f} : vector3{0.0f, 0.0f, 1.0f};
				const auto right = map_data::normalize(map_data::cross(side, forward));
				const auto cosine = std::clamp(light.cos_outer, 0.17f, 0.999f);
				lights.push_back({light, 0.299f * color[0] + 0.587f * color[1] + 0.114f * color[2], std::max(light.radius, 16.0f), std::sqrt(1.0f - cosine * cosine) / cosine,
					forward, right, map_data::cross(forward, right)});
			}

			parallel::for_each(asset->shadowGeomOptimized ? lights.size() : 0, 1, [&](const std::size_t begin, const std::size_t end)
			{
				for (auto i = begin; i < end; i++)
				{
					if (lights[i].source.is_spot && com_world->primaryLights[lights[i].source.primary_light].canUseShadowMap)
					{
						add_casters(asset, lights[i]);
					}
				}
			});

			return lights;
		}

		bool is_lit(const local_light& light, const vector3& position)
		{
			const auto offset = position - light.source.record.position;
			const auto distance = map_data::length(offset);
			const auto depth = map_data::dot(offset, light.forward);
			if (distance >= light.source.radius || (light.source.is_spot && depth < distance * light.source.cos_outer))
			{
				return false;
			}

			if (light.casters.empty() || depth <= 8.0f)
			{
				return true;
			}

			const auto x = static_cast<int>(64.0f + 64.0f * map_data::dot(offset, light.right) / (depth * light.tangent));
			const auto y = static_cast<int>(64.0f + 64.0f * map_data::dot(offset, light.up) / (depth * light.tangent));
			if (x < 0 || y < 0 || x > 127 || y > 127)
			{
				return true;
			}

			const auto caster_depth = light.far_plane - light.casters[y * 128 + x] * (light.far_plane - 8.0f);
			return depth <= caster_depth + 4.0f;
		}

		std::vector<std::uint16_t> find_voxel_lights(const std::vector<const local_light*>& lights, const vector3& position, const bool has_sun)
		{
			std::vector<std::pair<float, std::uint16_t>> order;
			for (const auto* light : lights)
			{
				if (is_lit(*light, position))
				{
					const auto offset = position - light->source.record.position;
					order.emplace_back(light->brightness / (1.0f + map_data::dot(offset, offset)), static_cast<std::uint16_t>(light->source.primary_light));
				}
			}

			std::ranges::sort(order, std::greater{});
			std::vector<std::uint16_t> result;
			if (has_sun)
			{
				result.emplace_back(static_cast<std::uint16_t>(1));
			}

			for (auto i = 0u; i < order.size() && result.size() < 4; i++)
			{
				result.emplace_back(order[i].second);
			}

			std::ranges::sort(result);
			return result;
		}

		std::vector<std::optional<voxel_lighting>> sample_layer(const voxel_grid& grid, const int z, const map_data::light_probes& probes, const std::vector<local_light>& lights,
			const bool has_sun)
		{
			const auto height = grid.get_position({0, 0, z}).z;
			std::vector<const local_light*> layer_lights;
			for (const auto& light : lights)
			{
				if (std::abs(light.source.record.position.z - height) < light.source.radius)
				{
					layer_lights.emplace_back(&light);
				}
			}

			const auto width = grid.count()[0];
			std::vector<std::optional<voxel_lighting>> voxels(static_cast<std::size_t>(width) * grid.count()[1]);
			parallel::for_each(voxels.size(), 64, [&](const std::size_t begin, const std::size_t end)
			{
				for (auto i = static_cast<int>(begin); i < static_cast<int>(end); i++)
				{
					const std::array voxel{i % width, i / width, z};
					const auto position = grid.get_position(voxel);
					const auto probe = grid.has_near_probe(voxel) ? probes.interpolate(position) : std::nullopt;
					if (probe)
					{
						voxels[i] = voxel_lighting{*probe, find_voxel_lights(layer_lights, position, has_sun && probe->back() > 0.0f)};
					}
				}
			});

			return voxels;
		}

		std::vector<light_grid::grid_sample> sample_voxels(const GfxWorld* asset, const map_data::light_probes& probes, probe_palette& palette)
		{
			const voxel_grid grid(asset->lightGrid.probeData);
			const auto cells = find_solid_cells(asset, grid);
			const auto lights = find_local_lights(asset);
			const auto has_sun = asset->lastSunPrimaryLightIndex >= 1 && asset->primaryLightCount > 1;
			const auto width = grid.count()[0];
			const auto layer_size = static_cast<std::size_t>(width) * grid.count()[1];

			std::vector<light_grid::grid_sample> samples;
			std::vector<unsigned int> colors(layer_size);
			auto traced = 0u;
			auto lit = 0u;
			for (auto z = 0; z < grid.count()[2]; z++)
			{
				const auto lower_colors = std::exchange(colors, std::vector<unsigned int>(layer_size));
				const auto voxels = sample_layer(grid, z, probes, lights, has_sun);
				for (auto i = 0; i < static_cast<int>(layer_size); i++)
				{
					if (!voxels[i])
					{
						continue;
					}

					const std::array voxel{i % width, i / width, z};
					const std::array neighbors{voxel[0] ? colors[i - 1] : 0, voxel[1] ? colors[i - width] : 0, lower_colors[i]};
					colors[i] = palette.add(voxels[i]->probe, neighbors);

					light_grid::grid_sample sample{};
					std::ranges::transform(grid.get_coordinates(voxel), sample.grid_pos, [](const int value) { return static_cast<unsigned short>(value); });
					sample.value.color_index = colors[i];
					sample.value.light_index = comworld::get_light_env(voxels[i]->lights);
					sample.value.trace_low = cells.has_solid(voxel, -1, 1);
					sample.value.trace_high = cells.has_solid(voxel, -3, 0);
					samples.emplace_back(sample);
					traced += sample.value.trace_low || sample.value.trace_high;
					lit += std::ranges::any_of(voxels[i]->lights, [&](const auto light) { return light > asset->lastSunPrimaryLightIndex; });
				}
			}

			ZONETOOL_INFO("GfxWorld light grid: %zu voxels from %u probes, %u palette entries, %u light environments, %u voxels with local lights, %u voxels near geometry",
				samples.size(), asset->lightGrid.probeData.probeCount, palette.size(), comworld::get_light_env_count(), lit, traced);
			return samples;
		}

		std::optional<probe_values> find_instance_probe(const GfxLightGridProbeData& data, const GfxStaticModelDrawInst& inst)
		{
			if (!inst.probeCount || !data.gpuVisibleProbesData || inst.firstProbe + inst.probeCount > data.gpuVisibleProbesCount)
			{
				return {};
			}

			probe_values average{};
			for (auto p = inst.firstProbe; p < inst.firstProbe + inst.probeCount; p++)
			{
				const auto values = map_data::unpack_probe(data.gpuVisibleProbesData[p]);
				for (auto i = 0u; i < average.size(); i++)
				{
					average[i] += values[i] / static_cast<float>(inst.probeCount);
				}
			}

			return average;
		}

		unsigned int convert_static_model_lighting(const GfxWorld* asset, zonetool::h1::GfxWorld* world, const map_data::light_probes& probes, probe_palette& palette)
		{
			auto baked = 0u;
			auto& dpvs = world->dpvs;
			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				if (!(dpvs.smodelDrawInsts[i].flags & zonetool::h1::STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING))
				{
					continue;
				}

				const auto instance_probe = find_instance_probe(asset->lightGrid.probeData, asset->dpvs.smodelDrawInsts[i]);
				const auto probe = instance_probe ? *instance_probe : probes.evaluate(map_data::to_vector(asset->dpvs.smodelInsts[i].lightingOrigin));

				auto& lighting = dpvs.smodelLightingInsts[i].ambientLightingInfo;
				lighting.colorIndex = palette.add(probe);
				lighting.primaryLightWeight = std::clamp(probe.back(), 0.0f, 1.0f);
				dpvs.smodelDrawInsts[i].flags |= zonetool::h1::STATIC_MODEL_FLAG_ANIMATED_VERTS;
				baked++;
			}

			return baked;
		}

		void write_tree(const light_grid::tree_data& tree, zonetool::h1::GfxLightGridTree& new_tree, utils::memory::allocator& allocator)
		{
			new_tree.maxDepth = tree.max_depth;
			new_tree.nodeCount = static_cast<int>(tree.node_table.size());
			new_tree.leafCount = tree.leaf_count;
			std::memcpy(new_tree.coordMinGridSpace, tree.coord_min_grid_space, sizeof(new_tree.coordMinGridSpace));
			std::memcpy(new_tree.coordMaxGridSpace, tree.coord_max_grid_space, sizeof(new_tree.coordMaxGridSpace));
			std::memcpy(new_tree.coordHalfSizeGridSpace, tree.coord_half_size_grid_space, sizeof(new_tree.coordHalfSizeGridSpace));
			new_tree.defaultColorIndexBitCount = tree.default_color_index_bit_count;
			new_tree.defaultLightIndexBitCount = tree.default_light_index_bit_count;
			new_tree.p_nodeTable = allocator.allocate_array<unsigned int>(tree.node_table.size());
			std::memcpy(new_tree.p_nodeTable, tree.node_table.data(), tree.node_table.size() * sizeof(unsigned int));
			new_tree.leafTableSize = static_cast<int>(tree.leaf_table.size());
			if (!tree.leaf_table.empty())
			{
				new_tree.p_leafTable = allocator.allocate_array<unsigned char>(tree.leaf_table.size());
				std::memcpy(new_tree.p_leafTable, tree.leaf_table.data(), tree.leaf_table.size());
			}
		}

		light_grid::tree_data build_tree(const GfxWorld* asset, const std::vector<light_grid::grid_sample>& samples)
		{
			try
			{
				return light_grid::build_tree(samples, 7);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("GfxWorld \"%s\": %s, the light grid has no voxels", asset->name, e.what());
				return light_grid::build_tree({}, 7);
			}
		}

		void set_default_colors(const probe_values& fallback, zonetool::h1::GfxLightGrid& grid)
		{
			float radiance[light_grid::basis_dir_count][3];
			light_grid::evaluate(to_palette_sh(fallback), radiance);
			for (auto dir = 0u; dir < light_grid::basis_dir_count; dir++)
			{
				for (auto channel = 0; channel < 3; channel++)
				{
					grid.skyLightGridColors.rgb[dir][channel] = half_float::float_to_half(radiance[dir][channel]);
					grid.defaultLightGridColors.rgb[dir][channel] = half_float::float_to_half(radiance[dir][channel]);
				}
			}
		}
	}

	unsigned int probe_palette::add(const probe_values& probe, const std::span<const unsigned int> neighbors)
	{
		for (const auto neighbor : neighbors)
		{
			if (neighbor && is_similar(probe, this->probes_[neighbor - 1]))
			{
				return neighbor;
			}
		}

		this->probes_.emplace_back(probe);
		return this->size();
	}

	unsigned int probe_palette::size() const
	{
		return static_cast<unsigned int>(this->probes_.size());
	}

	void probe_palette::write(const probe_values& fallback, zonetool::h1::GfxLightGrid& grid, utils::memory::allocator& allocator) const
	{
		std::vector<int> addresses;
		std::vector<unsigned char> stream;
		const auto default_entry = to_palette_sh(fallback);
		addresses.emplace_back(light_grid::encode_palette_entry(palette_config, default_entry, stream));
		for (const auto& probe : this->probes_)
		{
			addresses.emplace_back(light_grid::encode_palette_entry(palette_config, to_palette_sh(probe), stream));
		}

		addresses.emplace_back(light_grid::encode_palette_entry(palette_config, default_entry, stream));

		grid.tableVersion = 1;
		grid.paletteVersion = 1;
		grid.rangeExponent8BitsEncoding = palette_config.range_exp_8bits;
		grid.rangeExponent12BitsEncoding = palette_config.range_exp_12bits;
		grid.rangeExponent16BitsEncoding = palette_config.range_exp_16bits;
		grid.missingGridColorIndex = this->size() + 1;
		grid.paletteEntryCount = static_cast<unsigned int>(addresses.size());
		grid.paletteEntryAddress = allocator.allocate_array<int>(addresses.size());
		std::memcpy(grid.paletteEntryAddress, addresses.data(), addresses.size() * sizeof(int));
		grid.paletteBitstreamSize = static_cast<unsigned int>(stream.size());
		grid.paletteBitstream = allocator.allocate_array<unsigned char>(stream.size());
		std::memcpy(grid.paletteBitstream, stream.data(), stream.size());
	}

	voxel_grid::voxel_grid(const GfxLightGridProbeData& data)
	{
		const std::span positions(data.probePositions, data.probeCount);
		box bounds;
		for (const auto& position : positions)
		{
			bounds.add(map_data::to_vector(position.origin));
		}

		for (auto axis = 0u; axis < 3; axis++)
		{
			this->first_block_[axis] = get_block(map_data::get_axis(bounds.mins, axis));
			this->block_count_[axis] = get_block(map_data::get_axis(bounds.maxs, axis)) - this->first_block_[axis] + 1;
		}

		this->count_ = {this->block_count_[0] * 4, this->block_count_[1] * 4, this->block_count_[2] * 2};
		this->near_probes_.resize(static_cast<std::size_t>(this->block_count_[0]) * this->block_count_[1] * this->block_count_[2]);
		for (const auto& position : positions)
		{
			for (auto i = 0; i < 27; i++)
			{
				const auto& origin = position.origin;
				if (const auto block = this->find_block({get_block(origin[0]) + i % 3 - 1, get_block(origin[1]) + i / 3 % 3 - 1, get_block(origin[2]) + i / 9 - 1}))
				{
					this->near_probes_[*block] = true;
				}
			}
		}
	}

	std::optional<std::size_t> voxel_grid::find_block(const std::array<int, 3>& block) const
	{
		std::array<int, 3> offset;
		for (auto axis = 0u; axis < 3; axis++)
		{
			offset[axis] = block[axis] - this->first_block_[axis];
			if (offset[axis] < 0 || offset[axis] >= this->block_count_[axis])
			{
				return {};
			}
		}

		return (static_cast<std::size_t>(offset[2]) * this->block_count_[1] + offset[1]) * this->block_count_[0] + offset[0];
	}

	const std::array<int, 3>& voxel_grid::count() const
	{
		return this->count_;
	}

	bool voxel_grid::has_near_probe(const std::array<int, 3>& voxel) const
	{
		const auto block = this->find_block({this->first_block_[0] + voxel[0] / 4, this->first_block_[1] + voxel[1] / 4, this->first_block_[2] + voxel[2] / 2});
		return block && this->near_probes_[*block];
	}

	std::array<int, 3> voxel_grid::get_coordinates(const std::array<int, 3>& voxel) const
	{
		return {this->first_block_[0] * 4 + voxel[0] + 4096, this->first_block_[1] * 4 + voxel[1] + 4096, this->first_block_[2] * 2 + voxel[2] + 2048};
	}

	vector3 voxel_grid::get_position(const std::array<int, 3>& voxel) const
	{
		return
		{
			static_cast<float>(this->first_block_[0] * 4 + voxel[0]) * 32.0f,
			static_cast<float>(this->first_block_[1] * 4 + voxel[1]) * 32.0f,
			static_cast<float>(this->first_block_[2] * 2 + voxel[2]) * 64.0f,
		};
	}

	solid_cells::solid_cells(const voxel_grid& grid)
		: origin_(grid.get_position({}))
		, count_{grid.count()[0], grid.count()[1], grid.count()[2] * 4}
		, cells_(static_cast<std::size_t>(this->count_[0]) * this->count_[1] * this->count_[2])
	{
	}

	std::array<int, 3> solid_cells::get_cell(const vector3& position) const
	{
		const auto offset = position - this->origin_;
		return {static_cast<int>(std::floor(offset.x / 32.0f)), static_cast<int>(std::floor(offset.y / 32.0f)), static_cast<int>(std::floor(offset.z / 16.0f))};
	}

	std::size_t solid_cells::get_index(const int x, const int y, const int z) const
	{
		return (static_cast<std::size_t>(z) * this->count_[1] + y) * this->count_[0] + x;
	}

	void solid_cells::add(const triangle& corners)
	{
		box bounds;
		for (const auto& corner : corners)
		{
			bounds.add(corner);
		}

		auto first = this->get_cell(bounds.mins);
		auto last = this->get_cell(bounds.maxs);
		for (auto axis = 0u; axis < 3; axis++)
		{
			if (last[axis] < 0 || first[axis] >= this->count_[axis])
			{
				return;
			}
		}

		if (first != last && map_data::length(bounds.maxs - bounds.mins) > 8.0f)
		{
			auto longest = 0u;
			for (auto i = 1u; i < 3; i++)
			{
				if (map_data::length(corners[(i + 1) % 3] - corners[i]) > map_data::length(corners[longest] - corners[(longest + 1) % 3]))
				{
					longest = i;
				}
			}

			const auto& a = corners[longest];
			const auto& b = corners[(longest + 1) % 3];
			const auto& c = corners[(longest + 2) % 3];
			const auto middle = (a + b) * 0.5f;
			this->add({a, middle, c});
			this->add({middle, b, c});
			return;
		}

		for (auto axis = 0u; axis < 3; axis++)
		{
			first[axis] = std::max(first[axis], 0);
			last[axis] = std::min(last[axis], this->count_[axis] - 1);
		}

		for (auto z = first[2]; z <= last[2]; z++)
		{
			for (auto y = first[1]; y <= last[1]; y++)
			{
				for (auto x = first[0]; x <= last[0]; x++)
				{
					this->cells_[this->get_index(x, y, z)] = true;
				}
			}
		}
	}

	bool solid_cells::has_solid(const std::array<int, 3>& voxel, const int first_layer, const int last_layer) const
	{
		const auto first = std::max(voxel[2] * 4 + first_layer, 0);
		const auto last = std::min(voxel[2] * 4 + last_layer, this->count_[2] - 1);
		for (auto z = first; z <= last; z++)
		{
			if (this->cells_[this->get_index(voxel[0], voxel[1], z)])
			{
				return true;
			}
		}

		return false;
	}

	void convert_light_grid(GfxWorld* asset, zonetool::h1::GfxWorld* world, utils::memory::allocator& allocator)
	{
		const auto& data = asset->lightGrid.probeData;
		if (!data.probeCount || !data.probes || !data.probePositions)
		{
			ZONETOOL_WARNING("GfxWorld \"%s\" has no light probes, the light grid is empty", asset->name);
			return;
		}

		probe_palette palette;
		const map_data::light_probes probes(asset);
		const auto samples = sample_voxels(asset, probes, palette);
		const auto baked_models = convert_static_model_lighting(asset, world, probes, palette);

		auto& new_grid = world->lightGrid;
		for (auto i = 0u; i < std::size(new_grid.tree); i++)
		{
			new_grid.tree[i] = {};
			new_grid.tree[i].index = static_cast<unsigned char>(i);
		}

		write_tree(build_tree(asset, samples), new_grid.tree[0], allocator);
		palette.write(probes.get_fallback(), new_grid, allocator);
		set_default_colors(probes.get_fallback(), new_grid);
		ZONETOOL_INFO("GfxWorld light grid: %d leaves, %d leaf bytes, %u palette bytes, %u of %u static models with a baked probe", new_grid.tree[0].leafCount,
			new_grid.tree[0].leafTableSize, new_grid.paletteBitstreamSize, baked_models, world->dpvs.smodelCount);
	}
}
