#include <std_include.hpp>
#include "comworld/light_shape.hpp"
#include "fog.hpp"
#include "grading.hpp"
#include "image.hpp"
#include "light_volume.hpp"
#include "material.hpp"
#include "reflection_probes.hpp"
#include "sky.hpp"
#include "sun.hpp"
#include "view_light.hpp"
#include "xmodel.hpp"

#include <t7/sun_shadow_tree.hpp>
#include <t7/sun_volume.hpp>

namespace zonetool::h1::converter::t7::sun
{
	namespace
	{
		namespace target = zonetool::t7;
		namespace shadow_tree = target::sun_shadow_tree;
		namespace sun_volume = target::sun_volume;

		using geometry::vec3;

		const sun_volume::asset_writer writer{write_asset, image::hash_name};

		const ComPrimaryLight* find_sun(const map_source& map)
		{
			for (auto i = 0u; map.com_world && i < map.com_world->primaryLightCount; i++)
			{
				if (map.com_world->primaryLights[i].type == GFX_LIGHT_TYPE_DIR)
				{
					return &map.com_world->primaryLights[i];
				}
			}

			return nullptr;
		}

		void set_sun(target::GfxConfig_Sun& sun, const ComPrimaryLight* source, const vec3& center)
		{
			sun.shadowSplitDistance = 2048.0f; // TODO: MWR's own cascade distance
			sun.shadowBiasScale = 1.0f;
			sun.lightStateMask = 1;
			std::ranges::copy(center, sun.globalProbeCenter);
			sun.maxGridDimension = 8;
			std::fill_n(sun.gridDimensions, 3, 8u);
			for (auto& settings : sun.settings)
			{
				sun_volume::set_unused_sun(settings);
			}

			if (!source)
			{
				return;
			}

			constexpr auto to_degrees = 180.0f / std::numbers::pi_v<float>;
			auto& settings = sun.settings[0];
			settings.pitch = std::asin(std::clamp(source->dir[2], -1.0f, 1.0f)) * to_degrees;
			settings.yaw = std::atan2(-source->dir[1], -source->dir[0]) * to_degrees;
			const auto brightest = std::max({source->color[0], source->color[1], source->color[2]});
			settings.intensity = brightest / comworld::light_shape::bo3_light_scale;
			for (auto channel = 0; channel < 3; channel++)
			{
				settings.color[channel] = brightest > 0.0f ? source->color[channel] / brightest : 0.0f;
			}

			settings.specScale = 1.0f;
			settings.penumbra_inches = 1.25f; // stock Biodome
			settings.unknown61 = 1;
		}

		void set_exposure(target::GfxSunVolume& volume, const std::string& map_name, const view_light::view_grid& views, utils::memory::allocator& allocator) // exposure_compute takes half of the picture and half of the probe, and stays one stop around the probe
		{
			const auto law = grading::read_meter_law(map_name);
			auto& grid = volume.exposureGrid[0];
			if (!law || !grid.nProbe)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": no exposure table, the exposure of BO3 stays", map_name.data());
				return;
			}

			const auto usual_light = law->get_usual_light();
			const auto middle = law->get_exposure(usual_light);
			auto& settings = volume.sun.settings[0];
			settings.evcmp = middle - usual_light;
			auto& probe = grid.pEprobe[0];
			probe.value = grid.baseValue = 0.18f * std::exp2(usual_light);
			probe.dX = views.dims[0];
			probe.dY = views.dims[1];
			probe.dZ = views.dims[2];
			probe.pData = allocator.allocate_array<std::uint16_t>(views.stops.size());
			auto lowest = FLT_MAX, highest = -FLT_MAX;
			for (std::size_t i = 0; i < views.stops.size(); i++)
			{
				const auto light = views.stops[i];
				const auto wanted = law->get_exposure(light);
				const auto place = std::clamp(2.0f * wanted - light - settings.evcmp, wanted - 1.0f, wanted + 1.0f); // the mean with the picture is the wanted one
				lowest = std::min(lowest, place);
				highest = std::max(highest, place);
				probe.pData[i] = half_float::float_to_half(std::exp2(place - middle));
			}

			for (auto axis = 0; axis < 3; axis++)
			{
				const auto half = (views.bounds.max[axis] - views.bounds.min[axis]) * 0.5f;
				probe.pos[axis] = probe.blends[0].pos[axis] = views.bounds.min[axis] + half;
				probe.size[axis] = probe.blends[0].size[axis] = half;
			}

			ZONETOOL_INFO("gfxworld \"%s\": exposure %g at light %g, bias %g, places %g to %g", map_name.data(), middle, usual_light, settings.evcmp, lowest, highest);
		}

		struct shadow_surface
		{
			bool is_caster;
			std::optional<shadow_tree::cutout_mask> mask; // leaves and grates
		};

		std::array<float, 2> get_uv(const xmodel::vertex& vertex)
		{
			return {half_float::half_to_float(static_cast<std::uint16_t>(vertex.tex_coord)), half_float::half_to_float(static_cast<std::uint16_t>(vertex.tex_coord >> 16))};
		}

		struct model_triangle
		{
			geometry::triangle points;
			shadow_tree::triangle_uvs uvs;
			const shadow_tree::cutout_mask* mask;
			float albedo;
		};

		enum class model_detail
		{
			finest,
			coarsest,
		};

		class shadow_surfaces
		{
		public:
			const shadow_surface& get(const Material* material)
			{
				const auto [entry, added] = this->surfaces_.try_emplace(material);
				if (added)
				{
					entry->second = read(material);
				}

				return entry->second;
			}

		private:
			std::unordered_map<const Material*, shadow_surface> surfaces_;

			static std::optional<shadow_tree::cutout_mask> read_mask(const Material* material)
			{
				const std::span textures(material->textureTable, material->textureCount);
				const auto color = std::ranges::find_if(textures, [](const MaterialTextureDef& texture) { return texture.semantic == TS_COLOR_MAP && texture.nameEnd == 'p'; }); // colorMap, the other layers end with a number
				const auto* listed = color != textures.end() ? color->u.image : nullptr;
				const auto* picture = listed && listed->name ? static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, listed->name + (listed->name[0] == ',' ? 1 : 0))) : nullptr;
				const auto texels = image::load(picture ? picture : listed, DXGI_FORMAT_R8G8B8A8_UNORM);
				if (!texels)
				{
					return {};
				}

				constexpr auto threshold = std::uint8_t{128}; // GFXS0_ATEST_GE_128
				const auto& top = *texels->GetImage(0, 0, 0);
				shadow_tree::cutout_mask mask{top.width, top.height, std::vector<bool>(top.width * top.height)};
				for (std::size_t y = 0; y < top.height; y++)
				{
					for (std::size_t x = 0; x < top.width; x++)
					{
						mask.texels[y * top.width + x] = top.pixels[y * top.rowPitch + x * 4 + 3] >= threshold;
					}
				}

				return mask;
			}

			static shadow_surface read(const Material* material)
			{
				const auto* loaded = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, material->name + (material->name[0] == ',' ? 1 : 0)));
				const auto* asset = loaded ? loaded : material;
				if (!asset->techniqueSet || material::get_world_list(material) != material::world_list::opaque)
				{
					return {};
				}

				if (!std::string_view(asset->techniqueSet->name).contains("_t0"))
				{
					return {.is_caster = true};
				}

				auto mask = read_mask(asset);
				return {.is_caster = mask.has_value(), .mask = std::move(mask)};
			}
		};

		void add_world_triangles(const target_world::world_geometry& geometry, const target::GfxWorldDraw& draw, const shadow_tree::triangle_callback& callback)
		{
			for (auto i = 0u; i < geometry.surfaces.size(); i++)
			{
				if (!geometry.are_occluders[i])
				{
					continue;
				}

				const auto& tris = geometry.surfaces[i].tris;
				const auto* positions = reinterpret_cast<const vec3*>(draw.vd0.data + tris.vertexDataOffset0);
				const auto* indices = draw.indices + tris.baseIndex;
				for (auto k = 0u; k < tris.triCount * 3u; k += 3)
				{
					callback(positions[indices[k]].data(), positions[indices[k + 1]].data(), positions[indices[k + 2]].data(), {}, nullptr);
				}
			}
		}

		std::vector<geometry::triangle> read_world_triangles(const target_world::world_geometry& geometry, const target::GfxWorldDraw& draw)
		{
			std::vector<geometry::triangle> triangles;
			add_world_triangles(geometry, draw, [&](const float* a, const float* b, const float* c, auto&&...)
			{
				triangles.push_back({geometry::to_vec3(a), geometry::to_vec3(b), geometry::to_vec3(c)});
			});
			return triangles;
		}

		void add_cutout_triangles(const GfxWorld* source, shadow_surfaces& materials, const shadow_tree::triangle_callback& callback) // of the world
		{
			for (auto i = 0u; i < source->dpvs.staticSurfaceCount; i++)
			{
				const auto& surface = source->dpvs.surfaces[i];
				const auto* caster = surface.material && surface.laf.fields.flags & GFX_SURFACE_CASTS_SUN_SHADOW ? &materials.get(surface.material) : nullptr;
				if (!caster || !caster->mask)
				{
					continue;
				}

				const auto* mask = &*caster->mask;
				const auto* vertices = source->draw.vd.vertices + surface.tris.firstVertex;
				const auto* indices = source->draw.indices + surface.tris.baseIndex;
				for (auto k = 0u; k < surface.tris.triCount * 3u; k += 3)
				{
					const auto& a = vertices[indices[k]];
					const auto& b = vertices[indices[k + 1]];
					const auto& c = vertices[indices[k + 2]];
					callback(a.xyz, b.xyz, c.xyz, {{{a.texCoord[0], a.texCoord[1]}, {b.texCoord[0], b.texCoord[1]}, {c.texCoord[0], c.texCoord[1]}}}, mask);
				}
			}
		}

		std::vector<model_triangle> read_model_triangles(const XModel* asset, const model_detail detail, shadow_surfaces& materials)
		{
			std::vector<model_triangle> triangles;
			const auto* model = xmodel::find_loaded(asset);
			if (!model || !model->numLods)
			{
				return triangles;
			}

			const auto& lod = model->lodInfo[detail == model_detail::finest ? 0 : model->numLods - 1];
			for (auto i = 0u; lod.modelSurfs && i < lod.numsurfs; i++)
			{
				const auto* material = model->materialHandles[lod.surfIndex + i];
				const auto* caster = material ? &materials.get(material) : nullptr;
				if (!caster || !caster->is_caster)
				{
					continue;
				}

				const auto* mask = caster->mask ? &*caster->mask : nullptr;
				const auto albedo = material::get_mean_albedo(material);
				const auto& surface = lod.modelSurfs->surfs[i];
				const auto vertices = xmodel::read_vertices(surface);
				for (const auto& face : std::span(surface.triIndices, surface.triCount))
				{
					const auto& a = vertices[face.v1];
					const auto& b = vertices[face.v2];
					const auto& c = vertices[face.v3];
					triangles.push_back({{a.position, b.position, c.position}, {get_uv(a), get_uv(b), get_uv(c)}, mask, albedo});
				}
			}

			return triangles;
		}

		void add_model_triangles(const GfxWorld* source, const model_detail detail, shadow_surfaces& materials, const std::function<void(const model_triangle&)>& callback)
		{
			std::unordered_map<const XModel*, std::vector<model_triangle>> models;
			for (auto i = 0u; i < source->dpvs.smodelCount; i++)
			{
				const auto& instance = source->dpvs.smodelDrawInsts[i];
				if (instance.flags & STATIC_MODEL_FLAG_NO_CAST_SHADOW)
				{
					continue;
				}

				const auto [entry, added] = models.try_emplace(instance.model);
				if (added)
				{
					entry->second = read_model_triangles(instance.model, detail, materials);
				}

				const auto& placement = instance.placement;
				for (auto triangle : entry->second)
				{
					for (auto& point : triangle.points)
					{
						const auto local = geometry::scale(point, placement.scale);
						for (auto axis = 0; axis < 3; axis++)
						{
							point[axis] = placement.origin[axis] + local[0] * placement.axis[0][axis] + local[1] * placement.axis[1][axis] + local[2] * placement.axis[2][axis];
						}
					}

					callback(triangle);
				}
			}
		}

		std::vector<view_light::surface_triangle> get_seen_triangles(const GfxWorld* source, const std::vector<geometry::triangle>& triangles, const target_world::world_geometry& geometry, shadow_surfaces& materials) // triangles of read_world_triangles
		{
			std::vector<view_light::surface_triangle> result;
			result.reserve(triangles.size());
			for (auto i = 0u; i < geometry.surfaces.size(); i++)
			{
				for (auto k = 0u; geometry.are_occluders[i] && k < geometry.surfaces[i].tris.triCount; k++)
				{
					result.push_back({triangles[result.size()], geometry.albedos[i]});
				}
			}

			add_model_triangles(source, model_detail::coarsest, materials, [&](const model_triangle& triangle)
			{
				if (!triangle.mask)
				{
					result.push_back({triangle.points, triangle.albedo});
				}
			});
			return result;
		}

		std::optional<shadow_tree::area> find_play_area(const map_source& map) // of the spawn points
		{
			if (!map.map_ents || !map.map_ents->spawnList.spawnsCount)
			{
				return {};
			}

			constexpr auto margin = 512.0f;
			geometry::box bounds;
			for (const auto& spawn : std::span(map.map_ents->spawnList.spawns, map.map_ents->spawnList.spawnsCount))
			{
				bounds.include(geometry::to_vec3(spawn.origin));
			}

			return shadow_tree::area{{bounds.min[0] - margin, bounds.min[1] - margin}, {bounds.max[0] + margin, bounds.max[1] + margin}};
		}

		bool build_shadow(const map_source& map, const target_world::world_geometry& geometry, const target::GfxWorld& world, target::GfxSunVolume& volume, shadow_surfaces& materials, utils::memory::allocator& allocator)
		{
			shadow_tree::scene scene{};
			scene.mins = world.mins;
			scene.maxs = world.maxs;
			scene.play_area = find_play_area(map);
			scene.cutout_offset = 2.0f; // leaf_shadow_offset of t9_t7
			scene.cache_path = filesystem::get_dump_path() + "sun_shadow_tree.bin";
			scene.for_each_triangle = [&](const shadow_tree::triangle_callback& callback)
			{
				add_world_triangles(geometry, world.draw, callback);
				add_cutout_triangles(map.gfx_world, materials, callback);
				add_model_triangles(map.gfx_world, model_detail::finest, materials, [&](const model_triangle& triangle)
				{
					callback(triangle.points[0].data(), triangle.points[1].data(), triangle.points[2].data(), triangle.uvs, triangle.mask);
				});
			};

			const auto set_buffer = [&](target::StreamWrappedBuffer& buffer, const std::string& name, const target::StreamWrappedType type, const std::string& data)
			{
				sun_volume::set_buffer(buffer, name, type, data, allocator);
			};

			return shadow_tree::build(volume.multiResSST[0], scene, volume.sun.settings[0], map.name, set_buffer, allocator);
		}
	}

	void build(const map_source& map, const target_world::world_geometry& geometry, const std::uint32_t light_count, target::GfxWorld& world, utils::memory::allocator& allocator)
	{
		const auto* source = find_sun(map);
		if (!source)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": the map has no sun", map.name.data());
		}

		world.sunVolumeCount = 2;
		world.sunVolumes = allocator.allocate_array<target::GfxSunVolume>(2);
		world.sunVolumePlanesCount = 6;
		world.sunVolumePlanes = allocator.allocate_array<target::vec4_t>(6);
		sun_volume::set_box_planes(world.sunVolumePlanes, world.mins, world.maxs);

		auto& main = world.sunVolumes[0];
		main.planeCount = 6;
		main.lightExportFlags = 9;
		main.lightCount = light_count;
		main.lights = allocator.allocate_array<target::ushort>(light_count);
		std::iota(main.lights, main.lights + light_count, target::ushort{});
		const auto center = geometry::scale({world.mins[0] + world.maxs[0], world.mins[1] + world.maxs[1], world.mins[2] + world.maxs[2]}, 0.5f);
		set_sun(main.sun, source, center);

		const auto fog = fog::read(map.name);
		if (fog)
		{
			fog::build(*fog, world, allocator);
		}

		shadow_surfaces materials;
		const auto sky_picture = sky::read(map, fog);
		const auto triangles = read_world_triangles(geometry, world.draw);
		const auto light = light_volume::read(map.gfx_world, triangles);
		const auto regions = light ? reflection_probes::split_by_light(map.gfx_world, reflection_probes::find_regions(map.gfx_world, light->bounds), *light) : std::vector<reflection_probes::region>{};
		const auto probe_count = 1 + std::max(static_cast<std::uint32_t>(regions.size()), 1u);
		const auto dummies = sun_volume::make_state_dummies(writer, allocator);
		const auto white = sun_volume::make_bc6h_block({1.0f, 1.0f, 1.0f});
		const std::array<sun_volume::rgb, 3> probe_light{{{0.6484375f, 0.6484375f, 0.640625f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}}}; // stock global probe volume
		for (auto v = 0u; v < world.sunVolumeCount; v++)
		{
			auto& volume = world.sunVolumes[v];
			volume.lightingStateMask = 1;
			for (auto state = 0u; state < 4; state++)
			{
				const auto prefix = std::format("volume{}_state{}", v, state);
				sun_volume::set_state_dummies(volume, state, dummies);
				sun_volume::build_constant_reflection_probes(volume.reflectionProbes[state], std::format("{}_reflection_probes_{}", prefix, map.name), white, v == 0 && state == 0, writer, allocator, v == 0 && state == 0 ? probe_count : 2);
				sun_volume::build_constant_probe_volume(volume.probeVolumes[state], prefix, map.name, probe_light, writer, allocator);
				if (v || state || !sky_picture || !sky::build(map, *sky_picture, volume.skyboxes[state], main.sun.settings[0], allocator))
				{
					sun_volume::build_black_sky(volume.skyboxes[state], std::format("skybox_{}_black_{}", map.name, prefix), writer, allocator);
				}

				volume.exposureGrid[state].baseValue = 0.18f;
			}
		}

		if (source)
		{
			main.sun.settings[0].shadow = build_shadow(map, geometry, world, main, materials, allocator);
			const auto exposure = main.sun.settings[0].intensity / 2.8f; // stock sun intensity / global probe exposure is 2.73 (Biodome) and 2.95 (Freerun)
			for (auto i = 0u; i <= main.reflectionProbes[0].localReflectionProbeCount; i++)
			{
				main.reflectionProbes[0].configs[i].exposure = exposure;
			}
		}

		if (light)
		{
			sun_volume::set_world_probe(main, light->bounds.min.data(), light->bounds.max.data(), allocator);
			light_volume::build(*light, map.name, main, allocator);
			reflection_probes::build(map.gfx_world, regions, *light, map.name, main.reflectionProbes[0], allocator);
			const auto to_sun = source ? geometry::to_vec3(source->dir) : vec3{0.0f, 0.0f, 1.0f};
			const auto get_sky_light = [&](const vec3& direction)
			{
				return sky_picture ? geometry::dot(sky_picture->sample(direction), {0.2126f, 0.7152f, 0.0722f}) / comworld::light_shape::bo3_light_scale : 0.0f;
			};
			set_exposure(main, map.name, view_light::measure(get_seen_triangles(map.gfx_world, triangles, geometry, materials), *light, to_sun, main.sun.settings[0].intensity, get_sky_light), allocator);
		}
		else
		{
			ZONETOOL_WARNING("gfxworld \"%s\": the light grid is empty", map.name.data());
			sun_volume::set_world_probe(main, world.mins, world.maxs, allocator);
		}

		world.outdoorVolumeCount = 1;
		world.outdoorVolumes = allocator.allocate<target::GfxOutdoorVolume>();
		for (auto& state : world.outdoorVolumes[0].state)
		{
			state.outdoorTree = dummies.shadow_tree;
		}

		const auto& settings = main.sun.settings[0];
		ZONETOOL_INFO("gfxworld \"%s\": sun pitch %g yaw %g color %g %g %g intensity %g, shadow %d", map.name.data(), settings.pitch, settings.yaw, settings.color[0], settings.color[1],
			settings.color[2], settings.intensity, settings.shadow);
	}
}
