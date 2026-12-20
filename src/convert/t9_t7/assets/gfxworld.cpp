#include <std_include.hpp>

#include "../include.hpp"
#include "gfxworld.hpp"
#include "image.hpp"
#include "material.hpp"
#include "sun.hpp"

#include <utils/umbra/tome.hpp>

namespace zonetool::t9::converter::t7::gfxworld
{
	namespace
	{
		namespace target = zonetool::t7;

		const std::uint32_t umbra_surface = 0; // user id type (stock tomes)

		struct source_surface
		{
			unsigned int index;
			material::world_list list;
			unsigned int vertex_count;
		};

		struct world_geometry
		{
			std::vector<target::GfxSurface> surfaces;
			unsigned int list_end[4]{};
			float mins[3]{FLT_MAX, FLT_MAX, FLT_MAX};
			float maxs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
		};

		const GfxWorld* find_world(const Districts* asset)
		{
			if (!asset || !asset->world)
			{
				return nullptr;
			}

			const auto* loaded = static_cast<const GfxWorld*>(db_find_asset(ASSET_TYPE_GFX_MAP, xhash_name(asset->world->name)));
			return loaded ? loaded : asset->world;
		}

		template <typename T>
		T* copy_array(const T* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, sizeof(T) * count);
			return result;
		}

		unsigned int get_used_vertex_count(const GfxWorldVertexData& data, const GfxWorldSurface& surface)
		{
			const auto index_count = surface.triCount * 3u;
			if (!index_count || surface.baseIndex + index_count > data.indexCount)
			{
				return 0;
			}

			auto used = 0u;
			for (auto i = 0u; i < index_count; i++)
			{
				used = std::max(used, data.indices[surface.baseIndex + i] + 1u);
			}

			return surface.baseVertex + used <= data.vertexCount ? used : 0;
		}

		std::uint8_t get_surface_flags(const material::world_list list)
		{
			switch (list)
			{
			case material::world_list::decal:
				return 0x11;
			case material::world_list::forward:
				return 0x89;
			case material::world_list::trans:
				return 0x41;
			default:
				return 0x99;
			}
		}

		int get_list_order(const material::world_list list)
		{
			switch (list)
			{
			case material::world_list::decal:
				return 1;
			case material::world_list::forward:
				return 2;
			case material::world_list::trans:
				return 3;
			default:
				return 0;
			}
		}

		void expand_bounds(float* mins, float* maxs, const float* point)
		{
			for (auto i = 0; i < 3; i++)
			{
				mins[i] = std::min(mins[i], point[i]);
				maxs[i] = std::max(maxs[i], point[i]);
			}
		}

		world_geometry build_surfaces(const GfxWorld* asset, utils::memory::allocator& allocator)
		{
			world_geometry geometry{};
			const auto& data = asset->vertexData;
			if (!asset->draw.surfaces || !data.positions || !data.vertices || !data.indices)
			{
				ZONETOOL_WARNING("gfxworld \"%s\" has no world surfaces", xhash_name(asset->name).data());
				return geometry;
			}

			std::vector<source_surface> selected;
			auto hidden = 0u;
			auto invalid = 0u;
			for (auto i = 0u; i < static_cast<unsigned int>(asset->surfaceCount); i++)
			{
				const auto& surface = asset->draw.surfaces[i];
				if (!surface.material)
				{
					invalid++;
					continue;
				}

				const auto list = material::get_world_list(surface.material);
				if (list == material::world_list::hidden)
				{
					hidden++;
					continue;
				}

				const auto vertex_count = get_used_vertex_count(data, surface);
				if (!vertex_count || vertex_count > 0xFFFF)
				{
					invalid++;
					continue;
				}

				selected.emplace_back(i, list, vertex_count);
			}

			std::ranges::stable_sort(selected, {}, [](const source_surface& surface) { return get_list_order(surface.list); });

			std::unordered_map<const Material*, target::Material*> materials;
			for (const auto& entry : selected)
			{
				const auto& surface = asset->draw.surfaces[entry.index];
				auto& converted_material = materials[surface.material];
				if (!converted_material)
				{
					converted_material = allocator.allocate<target::Material>();
					converted_material->info.name = allocator.duplicate_string(material::dump_world(surface.material));
				}

				auto& converted = geometry.surfaces.emplace_back();
				auto& tris = converted.tris;
				tris.vertexDataOffset0 = static_cast<int>(surface.baseVertex * 12);
				tris.vertexDataOffset1 = static_cast<int>(surface.baseVertex * 20);
				tris.firstVertex = static_cast<int>(surface.baseVertex); // TODO: stock firstVertex is not the base vertex, meaning unproven
				tris.vertexCount = static_cast<std::uint16_t>(entry.vertex_count);
				tris.triCount = surface.triCount;
				tris.baseIndex = static_cast<int>(surface.baseIndex);
				std::ranges::fill(tris.mins, FLT_MAX);
				std::ranges::fill(tris.maxs, -FLT_MAX);
				for (auto i = 0u; i < surface.triCount * 3u; i++)
				{
					const auto vertex = surface.baseVertex + data.indices[surface.baseIndex + i];
					expand_bounds(tris.mins, tris.maxs, data.positions[vertex]);
				}

				std::ranges::copy(tris.mins, converted.bounds[0]);
				std::ranges::copy(tris.maxs, converted.bounds[1]);
				converted.material = converted_material;
				converted.flags = get_surface_flags(entry.list);
				expand_bounds(geometry.mins, geometry.maxs, tris.mins);
				expand_bounds(geometry.mins, geometry.maxs, tris.maxs);

				for (auto order = get_list_order(entry.list); order < 4; order++)
				{
					geometry.list_end[order] = static_cast<unsigned int>(geometry.surfaces.size());
				}
			}

			ZONETOOL_INFO("gfxworld \"%s\": %zu surfaces (opaque %u, decal %u, forward %u, trans %u), %zu materials, %u hidden, %u invalid",
				xhash_name(asset->name).data(), geometry.surfaces.size(), geometry.list_end[0], geometry.list_end[1] - geometry.list_end[0],
				geometry.list_end[2] - geometry.list_end[1], geometry.list_end[3] - geometry.list_end[2], materials.size(), hidden, invalid);
			return geometry;
		}

		void set_vis_array(target::GfxVisArray& array, const unsigned int count, utils::memory::allocator& allocator)
		{
			array.visDataCount = std::max((count + 127u) & ~127u, 128u);
			array.visData = allocator.allocate_array<target::visdata_t>(array.visDataCount);
		}

		void build_draw(const GfxWorld* asset, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			const auto& data = asset->vertexData;
			static_assert(sizeof(GfxWorldVertex) == 20);

			auto& draw = world.draw;
			draw.vertexCount = data.vertexCount;
			draw.vertexDataSize0 = data.vertexCount * 12;
			draw.vd0.data = reinterpret_cast<target::byte*>(copy_array(data.positions, data.vertexCount, allocator));
			draw.vertexDataSize1 = data.vertexCount * 20;
			draw.vd1.data = reinterpret_cast<target::byte*>(copy_array(data.vertices, data.vertexCount, allocator));
			draw.indexCount = static_cast<int>(data.indexCount);
			draw.indices = copy_array(data.indices, data.indexCount, allocator);
		}

		void build_dpvs(const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			const auto count = static_cast<unsigned int>(geometry.surfaces.size());
			world.surfaceCount = static_cast<int>(count);

			auto& dpvs = world.dpvs;
			dpvs.staticSurfaceCount = count;
			dpvs.gbufferSurfsBegin = 0;
			dpvs.gbufferSurfsEnd = geometry.list_end[0];
			dpvs.gbufferDecalSurfsBegin = geometry.list_end[0];
			dpvs.gbufferDecalSurfsEnd = geometry.list_end[1];
			dpvs.litForwardSurfsBegin = geometry.list_end[1];
			dpvs.litForwardSurfsEnd = geometry.list_end[2];
			dpvs.litTransSurfsBegin = geometry.list_end[2];
			dpvs.litTransSurfsEnd = geometry.list_end[3];

			dpvs.surfaces = copy_array(geometry.surfaces.data(), count, allocator);
			dpvs.sortedSurfIndex = allocator.allocate_array<target::ushort>(count);
			for (auto i = 0u; i < count; i++)
			{
				dpvs.sortedSurfIndex[i] = static_cast<target::ushort>(i);
			}

			dpvs.surfaceMaterials = allocator.allocate_array<target::GfxSortKey>(count);

			for (auto& array : dpvs.surfaceVisData)
			{
				set_vis_array(array, count, allocator);
			}

			for (auto& array : dpvs.smodelVisData)
			{
				set_vis_array(array, dpvs.smodelCount, allocator);
			}

			for (auto& array : dpvs.volDecalVisData)
			{
				set_vis_array(array, world.volumeDecalCount, allocator);
			}

			set_vis_array(dpvs.smodelVisDataCameraSaved, dpvs.smodelCount, allocator);
			set_vis_array(dpvs.surfaceVisDataCameraSaved, count, allocator);
			set_vis_array(dpvs.surfaceCastsSunShadow, count, allocator);
			set_vis_array(dpvs.surfaceCastsShadow, count, allocator);
			set_vis_array(dpvs.smodelCastsShadow, dpvs.smodelCount, allocator);
		}

		void build_stream_info(const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			const auto count = static_cast<unsigned int>(geometry.surfaces.size());
			auto& info = world.streamInfo;
			info.aabbTreeCount = 2;
			info.aabbTrees = allocator.allocate_array<target::GfxStreamingAabbTree>(2);
			for (auto i = 0; i < 2; i++)
			{
				auto& tree = info.aabbTrees[i];
				std::copy_n(geometry.mins, 3, tree.mins);
				std::copy_n(geometry.maxs, 3, tree.maxs);
				tree.maxStreamingDistance = 1.0e9f; // TODO: per-leaf distances, stock leaves 2.4e3..6.6e7
			}

			info.aabbTrees[0].firstChild = 1;
			info.aabbTrees[0].childCount = 1;
			info.aabbTrees[1].surfaceCount = static_cast<std::uint16_t>(count); // leaf items: smodel indices, then surface indices

			info.leafRefCount = static_cast<int>(count);
			info.leafRefs = allocator.allocate_array<int>(count);
			std::iota(info.leafRefs, info.leafRefs + count, 0);
		}

		void build_cells(const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			const auto count = static_cast<target::ushort>(geometry.surfaces.size());
			world.cellBitsCount = 16;

			auto& planes = world.dpvsPlanes;
			planes.cellCount = 1;
			world.nodeCount = 1;
			planes.nodes = allocator.allocate<target::uint>();
			planes.nodes[0] = 1; // leaf of cell 0 (sub_141C90850)
			planes.sceneEntCellBits = allocator.allocate_array<target::uint>(0xA00 / sizeof(target::uint));
			world.cellCasterBits = allocator.allocate_array<target::uint>(1);

			world.cells = allocator.allocate_array<target::GfxCell>(1);
			auto& cell = world.cells[0];
			std::ranges::copy(geometry.mins, cell.mins);
			std::ranges::copy(geometry.maxs, cell.maxs);
			cell.aabbTreeCount = 1;
			cell.aabbTree = allocator.allocate_array<target::GfxAabbTree>(1);
			auto& tree = cell.aabbTree[0];
			std::ranges::copy(geometry.mins, tree.mins);
			std::ranges::copy(geometry.maxs, tree.maxs);
			tree.surfaceCount = count;

			world.modelCount = 1;
			world.models = allocator.allocate_array<target::GfxBrushModel>(1);
			auto& model = world.models[0];
			std::ranges::copy(geometry.mins, model.bounds[0]);
			std::ranges::copy(geometry.maxs, model.bounds[1]);
			model.surfaceCount = count;
		}
	}

	namespace
	{
		std::uint32_t make_umbra_id(const std::uint32_t type, const std::uint32_t index)
		{
			return type << 16 | (index & 0xFFFF);
		}

		void build_umbra_tome(const world_geometry& geometry, target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			namespace umbra = utils::umbra;

			umbra::tome_input input{};
			input.name = world.baseName;

			umbra::scene_view_volume volume{};
			for (auto i = 0; i < 3; i++)
			{
				volume.mins[i] = geometry.mins[i] - 1024.0f;
				volume.maxs[i] = geometry.maxs[i] + 1024.0f;
			}
			input.view_volumes.push_back(volume);

			auto occluders = 0u;
			const auto* positions = reinterpret_cast<const float*>(world.draw.vd0.data);
			for (auto i = 0u; i < geometry.surfaces.size(); i++)
			{
				const auto& tris = geometry.surfaces[i].tris;
				const auto base = static_cast<unsigned int>(tris.vertexDataOffset0) / 12;

				umbra::tome_model model{};
				std::unordered_map<unsigned int, std::uint32_t> remap;
				for (auto k = 0u; k < tris.triCount * 3u; k++)
				{
					const auto index = world.draw.indices[tris.baseIndex + k];
					const auto [entry, added] = remap.try_emplace(index, static_cast<std::uint32_t>(model.vertices.size() / 3));
					if (added)
					{
						const auto* xyz = positions + (base + index) * 3;
						model.vertices.insert(model.vertices.end(), xyz, xyz + 3);
					}

					model.indices.push_back(entry->second);
				}

				input.models.emplace_back(std::move(model));

				auto flags = static_cast<std::uint32_t>(umbra::SCENE_OBJECT_TARGET);
				if (i < geometry.list_end[0])
				{
					flags |= umbra::SCENE_OBJECT_OCCLUDER;
					occluders++;
				}

				input.objects.push_back({static_cast<std::uint32_t>(input.models.size() - 1), make_umbra_id(umbra_surface, i), flags});
			}

			umbra::tome_result result{};
			const auto log = [](const std::string& line)
			{
				ZONETOOL_INFO("umbra: %s", line.data());
			};

			if (!umbra::generate_tome(input, result, log))
			{
				ZONETOOL_ERROR("umbra: %s", result.error.data());
				return;
			}

			const auto ids = umbra::read_user_ids(result.data.data(), result.data.size());
			ZONETOOL_INFO("umbra: tome version 0x%X, %zu bytes, %zu of %zu objects kept, %u occluders", result.stats.version, result.data.size(),
				ids.size(), input.objects.size(), occluders);

			world.umbraNumTomes = 1;
			world.umbraTomes = allocator.allocate_array<target::GfxUmbraTome>(1);
			world.umbraTomes[0].tomeSize = static_cast<target::uint>(result.data.size());
			world.umbraTomes[0].tome = reinterpret_cast<target::byte16*>(allocator.allocate_array<std::uint8_t>(result.data.size()));
			std::memcpy(world.umbraTomes[0].tome, result.data.data(), result.data.size());
		}

		void build_settings(target::GfxWorld& world, utils::memory::allocator& allocator)
		{
			world.lightingFlags = 4; // stock
			world.skyDynIntensity.factor0 = 1.0f;
			world.skyDynIntensity.factor1 = 1.0f;

			auto& fog = world.worldSpawnConfig.defaultFog; // TODO: T9 fog, stock maps use the default bank with the fog off
			fog._fogcolor[0] = fog._fogcolor[1] = fog._fogcolor[2] = 0.5f;
			fog.fogintensity = 1.0f;
			fog.halfdist = 1024.0f;
			fog.baseheight = 1.0f;
			fog.halfheight = 1.0f;
			fog.probebakeworldfogdensityscaler = 1.0f;
			fog._sunfogcolor[0] = fog._sunfogcolor[1] = fog._sunfogcolor[2] = 1.0f;
			fog.sunfogintensity = 1.0f;
			fog.sunfogouter = 45.0f;
			fog.worldfogskysize = 65000.0f;
			world.worldSpawnConfig.expEvAuto = 0x180040; // stock
			world.worldSpawnConfig.numSpotShadowSlices = 2;

			const float normals[6][3] = {{-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}};
			world.genericVolumeCount = 1;
			world.genericVolumes = allocator.allocate<target::GfxGenericVolume>();
			world.genericVolumes[0].planeCount = 6;
			world.genericVolumePlaneCount = 6;
			world.genericVolumePlanes = allocator.allocate_array<target::vec4_t>(6);
			for (auto i = 0; i < 6; i++)
			{
				const auto axis = i / 2;
				const auto distance = normals[i][axis] > 0.0f ? world.maxs[axis] : -world.mins[axis];
				std::copy_n(normals[i], 3, world.genericVolumePlanes[i]);
				world.genericVolumePlanes[i][3] = -distance;
			}

			if (const auto lut = material::dump_lut(world.baseName); !lut.empty())
			{
				auto* material = allocator.allocate<target::Material>();
				material->info.name = allocator.duplicate_string(lut);
				world.lutMaterial = material;
			}

			world.draw.cookieCount = 1; // TODO: T9 light cookies
			world.draw.cookieArray = image::dump_white_cookie_array(allocator);
			world.volumeDecalRevealTexture = image::dump_blank("vdReveal", DXGI_FORMAT_R8_UNORM, 128, 8, allocator); // read without a null check, stock name

			const auto* stock = material::find_stock_world();
			if (!stock || !stock->lensPackData)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": no stock BO3 map to read the camera lens table from", world.baseName);
				return;
			}

			std::memcpy(world.unknown600, stock->unknown600, 0x80); // default sky and sun color record (TODO: from the T9 sky)
			float record[16]{};
			std::memcpy(record, stock->unknown600, sizeof(record));
			ZONETOOL_INFO("gfxworld \"%s\": stock sky color record %g %g %g %g | %g %g %g %g | %g %g %g %g | %g %g %g %g", world.baseName, record[0], record[1], record[2],
				record[3], record[4], record[5], record[6], record[7], record[8], record[9], record[10], record[11], record[12], record[13], record[14], record[15]);

			world.lensPackCount = stock->lensPackCount; // engine lens table, the same in every stock map
			world.lensPackData = copy_array(stock->lensPackData, stock->lensPackCount, allocator);
		}
	}

	void dump(const Districts* asset, const std::string& map_name, const unsigned int light_count)
	{
		const auto world_name = std::format("maps/mp/{}.d3dbsp", map_name);
		const auto* source = find_world(asset);
		if (!source)
		{
			ZONETOOL_ERROR("gfxworld \"%s\": no T9 world", map_name.data());
			return;
		}

		utils::memory::allocator allocator;
		auto* world = allocator.allocate<target::GfxWorld>();
		world->name = allocator.duplicate_string(world_name);
		world->baseName = allocator.duplicate_string(map_name);

		const auto geometry = build_surfaces(source, allocator);
		build_draw(source, *world, allocator);
		build_dpvs(geometry, *world, allocator);
		build_cells(geometry, *world, allocator);
		build_stream_info(geometry, *world, allocator);
		build_umbra_tome(geometry, *world, allocator);
		std::ranges::copy(geometry.mins, world->mins);
		std::ranges::copy(geometry.maxs, world->maxs);
		sun::build(asset, map_name, light_count, *world, allocator);
		build_settings(*world, allocator);

		write_asset(target::ASSET_TYPE_GFXWORLD, world, world_name);

		target::GameWorld game_world{};
		game_world.name = world->name;
		write_asset(target::ASSET_TYPE_GAMEWORLD, &game_world, world_name);
	}
}
