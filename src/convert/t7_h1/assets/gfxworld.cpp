#include <std_include.hpp>
#include "gfxworld.hpp"

#include "atmosphere.hpp"
#include "comworld.hpp"
#include "world_light.hpp"
#include "xmodel.hpp"
#include "gfxworld/model_surfaces.hpp"
#include "gfxworld/runtime_data.hpp"
#include "gfxworld/surfaces.hpp"
#include "gfxworld/umbra_tome.hpp"
#include "gfxworld/world_tree.hpp"

#include <h1/assets/gfxworld.hpp>

namespace zonetool::t7::converter::h1::gfxworld
{
	namespace
	{
		constexpr auto max_index = std::numeric_limits<unsigned short>::max();

		using material_map = std::unordered_map<std::string, target::Material*>;

		template <typename T>
		T* copy_array(const std::vector<T>& values, utils::memory::allocator& allocator)
		{
			auto* result = values.empty() ? nullptr : allocator.allocate_array<T>(values.size());
			std::ranges::copy(values, result);
			return result;
		}

		target::Bounds make_bounds(const float* mins, const float* maxs)
		{
			target::Bounds result{};
			for (auto axis = 0; axis < 3; axis++)
			{
				result.midPoint[axis] = (mins[axis] + maxs[axis]) * 0.5f;
				result.halfSize[axis] = (maxs[axis] - mins[axis]) * 0.5f;
			}

			return result;
		}

		target::GfxImage* make_image(const std::string& name, utils::memory::allocator& allocator)
		{
			auto* image = allocator.allocate<target::GfxImage>();
			image->name = allocator.duplicate_string(name);
			return image;
		}

		target::Material* get_material(world_build& build, const std::string& name, material_map& materials)
		{
			auto& material = materials[name];
			if (!material)
			{
				material = build.allocator.allocate<target::Material>();
				material->name = build.allocator.duplicate_string(name);
			}

			return material;
		}

		void order_static_models(std::vector<placed_model>& models) // H1 draws and lights them in this order, over its limits the last ones stay dark (0x14062C720)
		{
			std::unordered_map<const XModel*, float> sizes;
			for (const auto& model : models)
			{
				auto& size = sizes[model.model];
				size = std::max(size, model.model->radius * model.scale);
			}

			std::ranges::stable_sort(models, [&](const placed_model& a, const placed_model& b)
			{
				const auto size_a = sizes.at(a.model), size_b = sizes.at(b.model);
				if (size_a != size_b)
				{
					return size_a > size_b;
				}

				const std::string_view name_a = a.model->name, name_b = b.model->name;
				return std::tie(name_a, a.light_env, a.reflection_probe) < std::tie(name_b, b.light_env, b.reflection_probe); // one batch (0x64DED0)
			});
		}

		void add_static_models(world_build& build)
		{
			const auto& dpvs = build.source.gfx_world->dpvs;
			auto hidden = 0u, brush_models = 0u, posed = 0u, joined = 0u, failed = 0u;
			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				const auto& inst = dpvs.smodelDrawInsts[i];
				if (!inst.model || !inst.model->name || inst.hidden || inst.model->name[0] == '*')
				{
					(inst.hidden ? hidden : brush_models)++;
					continue;
				}

				if (add_model_surfaces(build, inst))
				{
					joined++;
					continue;
				}

				if (xmodel::use(inst.model).empty())
				{
					failed++;
					continue;
				}

				posed += inst.numPosedBones ? 1u : 0u;
				placed_model model{};
				model.model = inst.model;
				model.source_instance = i;
				std::memcpy(model.origin, inst.placement.origin, sizeof(model.origin));
				std::memcpy(model.axis, inst.placement.axis, sizeof(model.axis));
				model.scale = inst.placement.scale;
				model.bounds = make_bounds(inst.mins, inst.maxs);
				std::memcpy(model.lighting_origin, inst.center, sizeof(model.lighting_origin));
				model.casts_shadow = !(inst.flags & STATIC_MODEL_CASTS_NO_SHADOW);
				model.lighting_flags = target::STATIC_MODEL_FLAG_LIGHTGRID_LIGHTING;
				build.models.emplace_back(model);
			}

			order_static_models(build.models);
			ZONETOOL_INFO("GfxWorld static models: %u large ones are world surfaces", joined);
			if (hidden || brush_models || posed)
			{
				ZONETOOL_WARNING("GfxWorld static models: %u hidden and %u brush models left out, %u posed ones drawn in their bind pose", hidden, brush_models, posed);
			}

			if (failed)
			{
				ZONETOOL_WARNING("GfxWorld static models: %u left out, their model is not converted", failed);
			}

			if (build.models.size() > max_index)
			{
				ZONETOOL_FATAL("GfxWorld \"%s\" has %zu static models", build.world->name, build.models.size());
			}
		}

		void set_world_info(world_build& build)
		{
			auto* world = build.world;
			const auto* source = build.source.gfx_world;
			world->name = build.allocator.duplicate_string(bsp_name(build.source));
			world->baseName = build.allocator.duplicate_string(build.source.map);
			world->sortKeyLitDecal = 7;
			world->sortKeyEffectDecal = 43;
			world->sortKeyTopDecal = 17;
			world->sortKeyEffectAuto = 53;
			world->sortKeyDistortion = 48;
			world->sortKeyHair = 18;
			world->sortKeyEffectBlend = 33;
			world->bounds = make_bounds(source->mins, source->maxs);
			world->checksum = source->checksum;
			world->fogTypesAllowed = target::FOG_NORMAL | target::FOG_DFOG;
			world->lastSunPrimaryLightIndex = 1;
			world->primaryLightCount = comworld::get(build.source)->primaryLightCount;

			world->nodeCount = 1; // one cell, no planes (0x1405B6F90)
			world->dpvsPlanes.cellCount = 1;
			world->dpvsPlanes.nodes = build.allocator.allocate<unsigned short>();
			*world->dpvsPlanes.nodes = 1;
		}

		void set_neutral_light(world_build& build)
		{
			if (build.lightmaps.empty())
			{
				ZONETOOL_WARNING("GfxWorld \"%s\" has no baked lightmap, its surfaces get a white one", build.world->name);
				build.lightmaps.push_back({"$white", "$white"});
				for (auto& surface : build.surfaces)
				{
					surface.lightmap = surface.is_sky ? no_lightmap : 0;
				}
			}

			auto& draw = build.world->draw;
			if (!draw.reflectionProbeCount)
			{
				ZONETOOL_WARNING("GfxWorld \"%s\" has no reflection probes", build.world->name);
				draw.reflectionProbeCount = 1;
				draw.reflectionProbes = build.allocator.allocate<target::GfxImage*>();
				*draw.reflectionProbes = make_image("$black", build.allocator);
				draw.reflectionProbeOrigins = build.allocator.allocate<target::GfxReflectionProbe>();
				std::memcpy(draw.reflectionProbeOrigins->origin, build.world->bounds.midPoint, sizeof(vec3_t));
			}

			auto& grid = build.world->lightGrid;
			if (!grid.stageCount)
			{
				ZONETOOL_WARNING("GfxWorld \"%s\" has no light grid", build.world->name);
				constexpr unsigned short neutral_color[3]{0x4173, 0x41FE, 0x426E};
				for (auto i = 0u; i < std::size(grid.defaultLightGridColors.rgb); i++)
				{
					std::memcpy(grid.skyLightGridColors.rgb[i], neutral_color, sizeof(neutral_color));
					std::memcpy(grid.defaultLightGridColors.rgb[i], neutral_color, sizeof(neutral_color));
				}

				grid.stageCount = 1;
				grid.stageLightingContrastGain = build.allocator.allocate<float>();
				*grid.stageLightingContrastGain = 0.3f;
			}

			grid.lastSunPrimaryLightIndex = build.world->lastSunPrimaryLightIndex;
			for (auto& tree : grid.tree)
			{
				if (!tree.nodeCount) // no point is inside
				{
					std::ranges::fill(tree.coordMinGridSpace, 0x10000);
					std::ranges::fill(tree.coordMaxGridSpace, 0);
				}
			}
		}

		std::pair<world_surface, world_surface> split_surface(const world_surface& surface)
		{
			using triangle = std::array<unsigned short, 3>;
			std::vector<triangle> triangles;
			for (auto i = 0u; i + 2 < surface.indices.size(); i += 3)
			{
				triangles.push_back({surface.indices[i], surface.indices[i + 1], surface.indices[i + 2]});
			}

			const auto bounds = get_bounds(surface);
			const auto axis = std::ranges::max_element(bounds.halfSize) - std::begin(bounds.halfSize);
			const auto half = triangles.begin() + triangles.size() / 2;
			std::ranges::nth_element(triangles, half, {}, [&](const triangle& item)
			{
				return surface.vertices[item[0]].xyz[axis] + surface.vertices[item[1]].xyz[axis] + surface.vertices[item[2]].xyz[axis];
			});

			const auto make_part = [&](const std::span<const triangle> items)
			{
				auto part = surface;
				part.vertices.clear();
				part.indices.clear();
				std::unordered_map<unsigned short, unsigned short> moved;
				for (const auto index : items | std::views::join)
				{
					const auto [vertex, is_new] = moved.try_emplace(index, static_cast<unsigned short>(part.vertices.size()));
					if (is_new)
					{
						part.vertices.push_back(surface.vertices[index]);
					}

					part.indices.push_back(vertex->second);
				}

				return part;
			};

			return {make_part({triangles.begin(), half}), make_part({half, triangles.end()})};
		}

		void split_large_surfaces(world_build& build)
		{
			for (std::size_t i = 0; i < build.surfaces.size(); i++)
			{
				while (build.surfaces[i].indices.size() / 3 > max_index)
				{
					auto [first, second] = split_surface(build.surfaces[i]);
					ZONETOOL_INFO("GfxWorld: a surface of \"%s\" with %zu triangles is split", first.material.data(), build.surfaces[i].indices.size() / 3);
					build.surfaces[i] = std::move(first);
					build.surfaces.push_back(std::move(second));
				}
			}
		}

		void sort_surfaces(world_build& build)
		{
			std::ranges::stable_sort(build.surfaces, [](const world_surface& a, const world_surface& b)
			{
				if (a.brush_model != b.brush_model)
				{
					return a.brush_model < b.brush_model;
				}

				return !a.brush_model && std::tie(a.material, a.lightmap, a.reflection_probe, a.light_env)
					< std::tie(b.material, b.lightmap, b.reflection_probe, b.light_env); // joins draws (0x14059DAA0)
			});

			const auto static_count = std::ranges::count(build.surfaces, 0u, &world_surface::brush_model);
			if (build.surfaces.size() > max_index) // brush models name them with 16 bits too
			{
				ZONETOOL_FATAL("GfxWorld \"%s\" has %zu surfaces, H1 allows %u", build.world->name, build.surfaces.size(), max_index);
			}

			for (const auto& surface : build.surfaces)
			{
				if (surface.indices.size() / 3 > max_index)
				{
					ZONETOOL_FATAL("GfxWorld \"%s\": a surface of \"%s\" has %zu triangles, H1 allows %u", build.world->name, surface.material.data(),
						surface.indices.size() / 3, max_index);
				}
			}

			auto& dpvs = build.world->dpvs;
			dpvs.staticSurfaceCount = static_cast<unsigned int>(static_count);
			dpvs.litOpaqueSurfsEnd = dpvs.staticSurfaceCount; // buildzone sorts the draw ranges by sort key
			for (auto* range : {&dpvs.unkSurfsBegin, &dpvs.litDecalSurfsBegin, &dpvs.litTransSurfsBegin, &dpvs.shadowCasterSurfsBegin, &dpvs.emissiveSurfsBegin})
			{
				range[0] = dpvs.staticSurfaceCount;
				range[1] = dpvs.staticSurfaceCount;
			}
		}

		std::vector<std::size_t> find_vertex_ranges(const world_build& build) // first surface of each range
		{
			std::vector<std::size_t> ranges;
			std::size_t vertex_count = 0;
			for (std::size_t i = 0; i < build.surfaces.size(); i++)
			{
				const auto& surface = build.surfaces[i];
				vertex_count += surface.vertices.size();
				const auto joins = i && !surface.brush_model && build.surfaces[i - 1].material == surface.material && vertex_count <= max_index; // joins draws (0x14059DAA0)
				if (!joins)
				{
					ranges.emplace_back(i);
					vertex_count = surface.vertices.size();
				}
			}

			ranges.emplace_back(build.surfaces.size());
			return ranges;
		}

		void write_geometry(world_build& build)
		{
			std::vector<target::GfxWorldVertex> vertices;
			std::vector<unsigned short> indices;
			const auto ranges = find_vertex_ranges(build);
			for (std::size_t range = 0; range + 1 < ranges.size(); range++)
			{
				const auto first_vertex = vertices.size();
				for (auto i = ranges[range]; i < ranges[range + 1]; i++)
				{
					const auto& surface = build.surfaces[i];
					auto& tris = build.world->dpvs.surfaces[i].tris;
					tris.firstVertex = static_cast<unsigned int>(first_vertex);
					tris.baseIndex = static_cast<unsigned int>(indices.size());
					tris.triCount = static_cast<unsigned short>(surface.indices.size() / 3);
					tris.maxEdgeLength = get_max_edge_length(surface);
					tris.unk = -1;
					const auto offset = vertices.size() - first_vertex;
					vertices.insert(vertices.end(), surface.vertices.begin(), surface.vertices.end());
					std::ranges::transform(surface.indices, std::back_inserter(indices), [&](const unsigned short index)
					{
						return static_cast<unsigned short>(index + offset);
					});
				}

				for (auto i = ranges[range]; i < ranges[range + 1]; i++)
				{
					build.world->dpvs.surfaces[i].tris.vertexCount = static_cast<unsigned short>(vertices.size() - first_vertex);
				}
			}

			auto& draw = build.world->draw;
			draw.vertexCount = static_cast<unsigned int>(vertices.size());
			draw.vd.vertices = copy_array(vertices, build.allocator);
			draw.indexCount = static_cast<unsigned int>(indices.size());
			draw.indices = copy_array(indices, build.allocator);
			ZONETOOL_INFO("GfxWorld geometry: %zu surfaces, %u vertices, %u indices, %zu vertex ranges", build.surfaces.size(), draw.vertexCount, draw.indexCount,
				ranges.size() - 1);
		}

		std::uint16_t find_light_env(const map_source& source, std::vector<std::uint16_t> lights)
		{
			lights.push_back(1); // sun
			return comworld::get_light_env(source, std::move(lights));
		}

		void write_surfaces(world_build& build)
		{
			auto* world = build.world;
			auto& dpvs = world->dpvs;
			split_large_surfaces(build);
			for (auto& surface : build.surfaces)
			{
				surface.light_env = surface.is_sky ? static_cast<std::uint16_t>(0) : find_light_env(build.source, surface.lights);
			}

			sort_surfaces(build);
			world->surfaceCount = static_cast<unsigned int>(build.surfaces.size());
			dpvs.surfaces = build.allocator.allocate_array<target::GfxSurface>(world->surfaceCount);
			dpvs.surfacesBounds = build.allocator.allocate_array<target::GfxSurfaceBounds>(world->surfaceCount);
			material_map materials;
			for (auto i = 0u; i < world->surfaceCount; i++)
			{
				const auto& source = build.surfaces[i];
				dpvs.surfacesBounds[i] = get_surface_bounds(source);

				auto& surface = dpvs.surfaces[i];
				surface.material = get_material(build, source.material, materials);
				surface.laf.fields.lightmapIndex = source.lightmap;
				surface.laf.fields.reflectionProbeIndex = source.reflection_probe;
				surface.laf.fields.primaryLightEnvIndex = source.light_env;
				if (source.casts_sun_shadow)
				{
					const auto sunlit_flag = source.is_sunlit ? target::GFX_SURFACE_SUN_SHADOW_OPT_PARTITION_0 : 0;
					surface.laf.fields.flags = static_cast<unsigned char>(target::GFX_SURFACE_CASTS_SUN_SHADOW | sunlit_flag);
				}
			}

			const auto* source_world = build.source.gfx_world;
			world->materialMemoryCount = source_world->materialMemoryCount;
			world->materialMemory = build.allocator.allocate_array<target::MaterialMemory>(world->materialMemoryCount);
			for (auto i = 0; i < world->materialMemoryCount; i++)
			{
				const auto& memory = source_world->materialMemory[i];
				world->materialMemory[i].memory = memory.memory;
				world->materialMemory[i].material = memory.material ? get_material(build, memory.material->name, materials) : nullptr;
			}

			write_geometry(build);
		}

		void write_static_models(world_build& build)
		{
			for (auto& model : build.models)
			{
				model.light_env = find_light_env(build.source, model.lights);
			}

			order_static_models(build.models); // lights and probes are known now
			auto& dpvs = build.world->dpvs;
			dpvs.smodelCount = static_cast<unsigned int>(build.models.size());
			dpvs.smodelInsts = build.allocator.allocate_array<target::GfxStaticModelInst>(dpvs.smodelCount);
			dpvs.smodelDrawInsts = build.allocator.allocate_array<target::GfxStaticModelDrawInst>(dpvs.smodelCount);
			dpvs.smodelLightingInsts = build.allocator.allocate_array<target::GfxStaticModelLighting>(dpvs.smodelCount);
			std::unordered_map<const XModel*, target::XModel*> models;
			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				const auto& source = build.models[i];
				auto& model = models[source.model];
				if (!model)
				{
					model = build.allocator.allocate<target::XModel>();
					model->name = build.allocator.duplicate_string(xmodel::use(source.model));
				}

				dpvs.smodelInsts[i].bounds = source.bounds;
				std::memcpy(dpvs.smodelInsts[i].lightingOrigin, source.lighting_origin, sizeof(vec3_t));
				dpvs.smodelLightingInsts[i] = source.lighting;

				auto& inst = dpvs.smodelDrawInsts[i];
				inst.model = model;
				std::memcpy(inst.placement.origin, source.origin, sizeof(source.origin));
				std::memcpy(inst.placement.axis, source.axis, sizeof(source.axis));
				inst.placement.scale = source.scale;
				const auto shadow_flag = source.casts_shadow ? 0 : target::STATIC_MODEL_FLAG_NO_CAST_SHADOW;
				inst.flags = static_cast<unsigned short>(target::STATIC_MODEL_FLAG_SCALE_6 | source.lighting_flags | shadow_flag); // lod scale 1
				inst.staticModelId = static_cast<unsigned short>(i);
				inst.primaryLightEnvIndex = source.light_env;
				inst.reflectionProbeIndex = source.reflection_probe;
				inst.sunShadowFlags = source.casts_shadow && source.is_sunlit ? 1 : 0; // 0x1405A7490
			}

			ZONETOOL_INFO("GfxWorld static models: %u of %zu models", dpvs.smodelCount, models.size());
		}

		void write_brush_models(world_build& build)
		{
			auto* world = build.world;
			const auto* source = build.source.gfx_world;
			world->modelCount = std::max(source->modelCount, build.source.clip_map ? static_cast<int>(build.source.clip_map->numSubModels) : 0);
			world->models = build.allocator.allocate_array<target::GfxBrushModel>(world->modelCount);
			for (auto i = 0; i < world->modelCount; i++)
			{
				auto& model = world->models[i];
				model.writable.quat[3] = 1.0f;
				model.mdaoVolumeIndex = -1;
				if (i < source->modelCount)
				{
					model.bounds = make_bounds(source->models[i].bounds[0], source->models[i].bounds[1]);
					model.writable.bounds = model.bounds;
					model.radius = std::hypot(model.bounds.halfSize[0], model.bounds.halfSize[1], model.bounds.halfSize[2]);
				}
			}

			for (auto i = 0u; i < build.surfaces.size(); i++)
			{
				auto& model = world->models[build.surfaces[i].brush_model];
				model.startSurfIndex = model.surfaceCount ? model.startSurfIndex : i;
				model.surfaceCount++;
			}
		}

		void write_sky(world_build& build, const std::vector<tree_item>& surfaces)
		{
			auto* world = build.world;
			world->skyCount = 1;
			world->skies = build.allocator.allocate<target::GfxSky>();
			auto& sky = *world->skies;
			sky.skySurfCount = static_cast<int>(surfaces.size());
			sky.skyStartSurfs = build.allocator.allocate_array<int>(surfaces.size());
			std::iota(sky.skyStartSurfs, sky.skyStartSurfs + sky.skySurfCount, static_cast<int>(world->dpvs.staticSurfaceCount) - sky.skySurfCount);
			sky.bounds = surfaces.front().bounds;
			if (build.sky_image)
			{
				sky.skySamplerState = build.sky_image->sampler_state;
				sky.skyImage = make_image(build.sky_image->image, build.allocator);
			}
		}

		void write_cells(world_build& build)
		{
			auto* world = build.world;
			auto& dpvs = world->dpvs;
			std::vector<tree_item> items, skies;
			for (auto i = 0u; i < dpvs.staticSurfaceCount; i++)
			{
				(build.surfaces[i].is_sky ? skies : items).push_back({dpvs.surfacesBounds[i].bounds, i, false});
			}

			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				items.push_back({dpvs.smodelInsts[i].bounds, i, true});
			}

			const auto tree = build_tree(std::move(items), skies, build.allocator);
			dpvs.sortedSurfIndex = copy_array(tree.surfaces, build.allocator);
			world->aabbTreeCounts = build.allocator.allocate<target::GfxCellTreeCount>();
			world->aabbTreeCounts->aabbTreeCount = static_cast<int>(tree.nodes.size());
			world->aabbTrees = build.allocator.allocate<target::GfxCellTree>();
			world->aabbTrees->aabbTree = copy_array(tree.nodes, build.allocator);

			std::vector<unsigned char> probes(std::min(world->draw.reflectionProbeCount - 1, 255u));
			std::iota(probes.begin(), probes.end(), static_cast<unsigned char>(1));
			world->cells = build.allocator.allocate<target::GfxCell>();
			world->cells->bounds = tree.nodes.front().bounds;
			world->cells->reflectionProbeCount = static_cast<unsigned char>(probes.size());
			world->cells->reflectionProbes = copy_array(probes, build.allocator);
			if (!skies.empty())
			{
				write_sky(build, skies);
			}

			ZONETOOL_INFO("GfxWorld tree: %zu nodes, %u static surfaces, %u static models", tree.nodes.size(), dpvs.staticSurfaceCount, dpvs.smodelCount);
		}

		void write_lightmaps(world_build& build)
		{
			auto& draw = build.world->draw;
			const auto count = build.lightmaps.size();
			draw.lightmapCount = static_cast<int>(count);
			draw.lightmaps = build.allocator.allocate_array<target::GfxLightmapArray>(count);
			draw.lightmapPrimaryTextures = build.allocator.allocate_array<target::GfxRawTexture>(count);
			draw.lightmapSecondaryTextures = build.allocator.allocate_array<target::GfxRawTexture>(count);
			draw.reflectionProbeTextures = build.allocator.allocate_array<target::GfxRawTexture>(draw.reflectionProbeCount);
			for (std::size_t i = 0; i < count; i++)
			{
				draw.lightmaps[i].primary = make_image(build.lightmaps[i].primary, build.allocator);
				draw.lightmaps[i].secondary = make_image(build.lightmaps[i].secondary, build.allocator);
			}
		}
	}

	std::uint32_t pack_unit_vector(const float* direction, const std::uint32_t alpha)
	{
		auto result = (alpha & 3) << 30;
		for (auto axis = 0; axis < 3; axis++)
		{
			result |= static_cast<std::uint32_t>(std::lround((std::clamp(direction[axis], -1.0f, 1.0f) * 0.5f + 0.5f) * 1023.0f)) << (axis * 10);
		}

		return result;
	}

	target::GfxWorldVertex make_vertex(const float* position, const float* uv, const float* normal, const float* tangent, const float binormal_sign)
	{
		target::GfxWorldVertex vertex{};
		std::memcpy(vertex.xyz, position, sizeof(vertex.xyz));
		std::memcpy(vertex.texCoord, uv, sizeof(vertex.texCoord));
		std::memset(vertex.color.array, 0xFF, sizeof(vertex.color.array));
		vertex.binormalSign = binormal_sign;
		vertex.normal.packed = pack_unit_vector(normal, 3);
		vertex.tangent.packed = pack_unit_vector(tangent, binormal_sign > 0.0f ? 0 : 3);
		return vertex;
	}

	std::vector<world_surface> make_surfaces(const map_source& source)
	{
		utils::memory::allocator allocator;
		world_build build{.source = source, .world = nullptr, .allocator = allocator};
		add_surfaces(build);
		add_volume_decals(build);
		return std::move(build.surfaces);
	}

	void dump(const map_source& source, std::vector<world_surface> surfaces)
	{
		if (!source.gfx_world)
		{
			return;
		}

		utils::memory::allocator allocator;
		world_build build{.source = source, .world = allocator.allocate<target::GfxWorld>(), .allocator = allocator};
		set_world_info(build);
		build.surfaces = std::move(surfaces);
		add_static_models(build);
		atmosphere::build_sky(build);
		world_light::bake_lightmaps(build);
		world_light::build_reflection_probes(build);
		world_light::build_light_grid(build);
		world_light::find_sun_casters(build);
		set_neutral_light(build);

		write_surfaces(build);
		write_static_models(build);
		write_brush_models(build);
		write_cells(build);
		write_lightmaps(build);
		build.world->primaryLightEnvCount = comworld::get(source)->primaryLightEnvCount + 1; // comworld::dump adds the last one
		write_runtime_data(build);
		build_umbra_tome(build);

		target::gfx_world::dump(build.world);
		add_csv_row("gfx_map", build.world->name);
	}
}
