#include <std_include.hpp>
#include "target_world.hpp"

#include <io/output_cache.hpp>
#include <utils/umbra/tome.hpp>

namespace zonetool::h1::converter::t7::target_world
{
	namespace
	{
		namespace target = zonetool::t7;
		namespace umbra = utils::umbra;

		enum umbra_type : std::uint32_t // stock tomes
		{
			umbra_surface,
			umbra_static_model,
		};

		void set_visibility(target::GfxVisArray& array, const std::size_t count, utils::memory::allocator& allocator)
		{
			array.visDataCount = static_cast<std::uint32_t>(std::max<std::size_t>((count + 127) & ~std::size_t{127}, 128));
			array.visData = allocator.allocate_array<target::visdata_t>(array.visDataCount);
		}

		template <typename T>
		T* make_sequence(const std::size_t count, utils::memory::allocator& allocator)
		{
			auto* values = allocator.allocate_array<T>(count);
			std::iota(values, values + count, T{});
			return values;
		}

		void build_surfaces(const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			const auto count = geometry.surfaces.size();
			const auto total = count + geometry.brush_surfaces.size();
			const auto model_count = geometry.static_models.size();
			if (total > 0xFFFF || model_count > 0xFFFF)
			{
				throw std::runtime_error(std::format("gfxworld \"{}\": {} surfaces and {} static models, BO3 has 16 bits for both", world.baseName, total, model_count));
			}

			world.surfaceCount = static_cast<int>(total);
			auto& dpvs = world.dpvs;
			dpvs.smodelCount = static_cast<std::uint32_t>(model_count);
			dpvs.smodelDrawInsts = geometry::copy_array(geometry.static_models, allocator);
			dpvs.fullyStaticModelCount = dpvs.smodelCount;
			dpvs.fullyStaticModelList = make_sequence<std::uint16_t>(model_count, allocator);

			dpvs.staticSurfaceCount = static_cast<std::uint32_t>(count);
			dpvs.gbufferSurfsEnd = dpvs.gbufferDecalSurfsBegin = geometry.list_end[0];
			dpvs.gbufferDecalSurfsEnd = dpvs.litForwardSurfsBegin = geometry.list_end[1];
			dpvs.litForwardSurfsEnd = dpvs.litTransSurfsBegin = geometry.list_end[2];
			dpvs.litTransSurfsEnd = geometry.list_end[3];
			dpvs.surfaces = allocator.allocate_array<target::GfxSurface>(total);
			std::ranges::copy(geometry.surfaces, dpvs.surfaces);
			std::ranges::copy(geometry.brush_surfaces, dpvs.surfaces + count);
			dpvs.sortedSurfIndex = make_sequence<std::uint16_t>(count, allocator);
			dpvs.surfaceMaterials = allocator.allocate_array<target::GfxSortKey>(count);

			for (auto i = 0; i < 4; i++)
			{
				set_visibility(dpvs.surfaceVisData[i], total, allocator);
				set_visibility(dpvs.smodelVisData[i], model_count, allocator);
				set_visibility(dpvs.volDecalVisData[i], world.volumeDecalCount, allocator);
			}

			for (auto* array : {&dpvs.surfaceVisDataCameraSaved, &dpvs.surfaceCastsSunShadow, &dpvs.surfaceCastsShadow})
			{
				set_visibility(*array, total, allocator);
			}

			for (auto* array : {&dpvs.smodelVisDataCameraSaved, &dpvs.smodelCastsShadow})
			{
				set_visibility(*array, model_count, allocator);
			}
		}

		void build_stream_info(const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			const auto surface_count = geometry.surfaces.size();
			const auto model_count = geometry.static_models.size();
			auto& info = world.streamInfo;
			info.aabbTreeCount = 2;
			info.aabbTrees = allocator.allocate_array<target::GfxStreamingAabbTree>(2);
			for (auto& tree : std::span(info.aabbTrees, 2))
			{
				std::ranges::copy(geometry.bounds.min, tree.mins);
				std::ranges::copy(geometry.bounds.max, tree.maxs);
				tree.maxStreamingDistance = 1.0e9f; // TODO: distances of each leaf, stock 2.4e3 to 6.6e7
			}

			info.aabbTrees[0].firstChild = 1;
			info.aabbTrees[0].childCount = 1;
			info.aabbTrees[1].smodelCount = static_cast<std::uint16_t>(model_count);
			info.aabbTrees[1].surfaceCount = static_cast<std::uint16_t>(surface_count);
			info.leafRefCount = static_cast<int>(model_count + surface_count);
			info.leafRefs = allocator.allocate_array<int>(model_count + surface_count); // the models, then the surfaces
			std::iota(info.leafRefs, info.leafRefs + model_count, 0);
			std::iota(info.leafRefs + model_count, info.leafRefs + model_count + surface_count, 0);
		}

		void build_cell(const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			world.cellBitsCount = 16;
			world.nodeCount = 1;
			world.dpvsPlanes.cellCount = 1;
			world.dpvsPlanes.nodes = allocator.allocate<std::uint32_t>();
			world.dpvsPlanes.nodes[0] = 1; // leaf of cell 0 (sub_141C90850)
			world.dpvsPlanes.sceneEntCellBits = allocator.allocate_array<std::uint32_t>(0xA00 / sizeof(std::uint32_t));
			world.cellCasterBits = allocator.allocate<std::uint32_t>();

			world.cells = allocator.allocate<target::GfxCell>();
			auto& cell = world.cells[0];
			cell.aabbTreeCount = 1;
			cell.aabbTree = allocator.allocate<target::GfxAabbTree>();
			auto& tree = cell.aabbTree[0];
			for (auto axis = 0; axis < 3; axis++)
			{
				cell.mins[axis] = tree.mins[axis] = geometry.bounds.min[axis];
				cell.maxs[axis] = tree.maxs[axis] = geometry.bounds.max[axis];
			}

			tree.surfaceCount = static_cast<std::uint16_t>(geometry.surfaces.size());
			tree.smodelIndexCount = static_cast<std::uint16_t>(geometry.static_models.size());
			tree.smodelIndexes = make_sequence<target::StaticModelIndex>(geometry.static_models.size(), allocator);
		}

		void build_brush_models(const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			const auto surface_count = static_cast<std::uint32_t>(geometry.surfaces.size());
			world.modelCount = static_cast<int>(geometry.brush_models.size() + 1);
			world.models = allocator.allocate_array<target::GfxBrushModel>(geometry.brush_models.size() + 1);
			std::ranges::copy(geometry.bounds.min, world.models[0].bounds[0]);
			std::ranges::copy(geometry.bounds.max, world.models[0].bounds[1]);
			world.models[0].surfaceCount = surface_count;
			for (auto i = 0u; i < geometry.brush_models.size(); i++)
			{
				auto& model = world.models[i + 1];
				model = geometry.brush_models[i];
				model.startSurfIndex = model.surfaceCount ? model.startSurfIndex + surface_count : 0xFFFFFFFF;
			}
		}

		void build_dynents(const std::uint32_t count, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			world.dpvsDyn.dynEntClientCount[0] = count;
			world.sceneDynModel = allocator.allocate_array<target::GfxSceneDynModel>(count);
			for (auto& visibility : world.dpvsDyn.dynEntVisData)
			{
				set_visibility(visibility.visArray[0], count, allocator);
			}

			set_visibility(world.dpvsDyn.umbraDynEntVisData.visArray[0], count, allocator);
		}

		umbra::tome_model make_model(const target::GfxWorldDraw& draw, const target::srfTriangles_t& tris)
		{
			const auto* positions = reinterpret_cast<const geometry::vec3*>(draw.vd0.data + tris.vertexDataOffset0);
			umbra::tome_model model;
			std::unordered_map<std::uint16_t, std::uint32_t> used;
			for (const auto index : std::span(draw.indices + tris.baseIndex, tris.triCount * 3u))
			{
				const auto [entry, added] = used.try_emplace(index, static_cast<std::uint32_t>(used.size()));
				if (added)
				{
					model.vertices.insert(model.vertices.end(), positions[index].begin(), positions[index].end());
				}

				model.indices.push_back(entry->second);
			}

			return model;
		}

		std::uint64_t get_key(const umbra::tome_input& input)
		{
			fingerprint key;
			key.add_value(1u); // revision
			const auto add = [&](const auto& values) { key.add({reinterpret_cast<const char*>(values.data()), values.size() * sizeof(values[0])}); };
			for (const auto& model : input.models)
			{
				add(model.vertices);
				add(model.indices);
			}

			add(input.objects);
			add(input.view_volumes);
			return key.value();
		}

		std::vector<unsigned char> generate_tome(const umbra::tome_input& input)
		{
			umbra::tome_result result{};
			const auto path = std::filesystem::path(filesystem::get_dump_path()) / "cache" / (input.name + ".tome");
			const auto key = get_key(input);
			if (is_dump_current(path, key))
			{
				std::ifstream file(path, std::ios::binary);
				result.data.assign(std::istreambuf_iterator<char>(file), {});
				return result.data;
			}

			if (!umbra::generate_tome(input, result, [](const std::string& line) { ZONETOOL_INFO("umbra: %s", line.data()); }))
			{
				throw std::runtime_error(std::format("umbra: {}", result.error));
			}

			std::filesystem::create_directories(path.parent_path());
			std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(result.data.data()), static_cast<std::streamsize>(result.data.size()));
			update_dump_cache(path, key);
			return result.data;
		}
	}

	void build(const world_geometry& geometry, const std::uint32_t dynent_count, target::GfxWorld& world, utils::memory::allocator& allocator)
	{
		std::ranges::copy(geometry.bounds.min, world.mins);
		std::ranges::copy(geometry.bounds.max, world.maxs);
		build_surfaces(geometry, world, allocator);
		build_stream_info(geometry, world, allocator);
		build_cell(geometry, world, allocator);
		build_brush_models(geometry, world, allocator);
		build_dynents(dynent_count, world, allocator);
	}

	void build_umbra_tome(const world_geometry& geometry, const geometry::box& view_volume, target::GfxWorld& world, utils::memory::allocator& allocator)
	{
		umbra::tome_input input{};
		input.name = world.baseName;
		auto& volume = input.view_volumes.emplace_back();
		std::ranges::copy(view_volume.min, volume.mins);
		std::ranges::copy(view_volume.max, volume.maxs);

		for (auto i = 0u; i < geometry.surfaces.size(); i++)
		{
			const auto flags = umbra::SCENE_OBJECT_TARGET | (geometry.are_occluders[i] ? umbra::SCENE_OBJECT_OCCLUDER : 0);
			input.models.push_back(make_model(world.draw, geometry.surfaces[i].tris));
			input.objects.push_back({static_cast<std::uint32_t>(input.models.size() - 1), umbra_surface << 16 | i, static_cast<std::uint32_t>(flags)});
		}

		for (auto i = 0u; i < geometry.static_models.size(); i++)
		{
			const auto& model = geometry.static_models[i];
			input.objects.push_back({input.add_box_model(model.mins, model.maxs), umbra_static_model << 16 | i, static_cast<std::uint32_t>(umbra::SCENE_OBJECT_TARGET)});
		}

		const auto data = generate_tome(input);
		const auto ids = umbra::read_user_ids(data.data(), data.size());
		ZONETOOL_INFO("umbra: tome of %zu bytes, %zu of %zu objects kept, %td occluders", data.size(), ids.size(), input.objects.size(), std::ranges::count(geometry.are_occluders, true));

		world.umbraNumTomes = 1;
		world.umbraTomes = allocator.allocate<target::GfxUmbraTome>();
		world.umbraTomes[0].tomeSize = static_cast<std::uint32_t>(data.size());
		world.umbraTomes[0].tome = reinterpret_cast<target::byte16*>(geometry::copy_array(data, allocator));
	}
}
