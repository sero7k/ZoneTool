#include <std_include.hpp>

#include "../../include.hpp"
#include "spot_shadows.hpp"
#include "texture.hpp"

#include <parallel.hpp>

namespace zonetool::iw7::converter::h1::map_data
{
	namespace
	{
		vector3 get_perpendicular(const vector3& direction) // sub_140CE1730
		{
			auto smallest = 0u;
			for (auto axis = 1u; axis < 3; axis++)
			{
				if (std::abs(get_axis(direction, axis)) < std::abs(get_axis(direction, smallest)))
				{
					smallest = axis;
				}
			}

			auto result = direction * -get_axis(direction, smallest);
			get_axis(result, smallest) += 1.0f;
			return normalize(result);
		}

		spot_projection make_projection(const map_light& light, const vector3& light_up)
		{
			const auto& record = light.record;
			const auto forward = record.direction * -1.0f;
			const auto is_parallel = std::abs(dot(record.direction, light_up)) > 0.99f;
			const auto perpendicular = get_perpendicular(forward);
			const auto left = is_parallel ? cross(perpendicular, forward) : normalize(cross(light_up, forward));
			const auto up = is_parallel ? perpendicular : cross(forward, left);

			const auto back = std::sqrt(dot(record.half_axis, record.half_axis) / (1.0f - light.cos_outer * light.cos_outer)) * light.cos_outer;
			spot_projection projection{.origin = record.position + record.direction * back, .near_plane = std::max(back + 8.0f, 1.0f)};
			projection.far_plane = std::max(back + light.radius, static_cast<float>(projection.near_plane) + 1.0f);

			const auto cos_outer = std::clamp(light.cos_outer, 0.001f, 0.999f);
			const auto inverse_tan = cos_outer / std::sqrt(1.0f - cos_outer * cos_outer);
			const auto depth_scale = projection.near_plane / (projection.far_plane - projection.near_plane);
			for (auto axis = 0u; axis < 3; axis++)
			{
				const auto w = static_cast<double>(get_axis(forward, axis));
				projection.rows[0][axis] = 0.5 * w - 0.5 * inverse_tan * get_axis(left, axis);
				projection.rows[1][axis] = 0.5 * w - 0.5 * inverse_tan * get_axis(up, axis);
				projection.rows[2][axis] = -depth_scale * w;
				projection.rows[3][axis] = w;
			}

			projection.rows[2][3] = depth_scale * projection.far_plane;
			for (auto& row : projection.rows)
			{
				row[3] -= row[0] * projection.origin.x + row[1] * projection.origin.y + row[2] * projection.origin.z;
			}

			return projection;
		}

		shadow_record make_record(const spot_projection& projection, const ComPrimaryLight& light)
		{
			shadow_record record{};
			record.inverse_radius = 0.001f / light.radius;
			record.exponent_scale = std::lerp(88.0f, 1.0f, light.shadowSoftness);
			record.multiply = 1.0f / (1.0f - light.shadowBias);
			record.add = -light.shadowBias * record.multiply;
			record.inverse_near = static_cast<float>(1.0 / projection.near_plane);
			for (auto row = 0u; row < projection.rows.size(); row++)
			{
				std::ranges::transform(projection.rows[row], record.rows[row].begin(), [](const double value) { return static_cast<float>(value); });
			}

			return record;
		}

		std::optional<shadow_material> load_shadow_material(const Material* material)
		{
			const auto entry = material->stateBitsEntry[TECHNIQUE_BUILD_SHADOWMAP_DEPTH];
			if (entry >= material->stateBitsCount || !material->stateBitsTable)
			{
				return std::nullopt;
			}

			const auto bits = material->stateBitsTable[entry].loadBits[0];
			return shadow_material{bits & GFXS0_CULL_MASK, bits & GFXS0_ATEST_DISABLE ? std::nullopt : load_shadow_mask(material)};
		}

		bool casts_shadow(const GfxStaticModelDrawInst& instance) // sub_140DCCE40
		{
			const auto* model = instance.model;
			return model && !(instance.flags & STATIC_MODEL_FLAG_NO_CAST_SHADOW) && !(model->flags & XMODEL_FLAG_NO_CAST_SHADOW) && model->shadowCutoffLod;
		}

		std::span<Material* const> get_lod_materials(const XModel* model)
		{
			return {model->materialHandles + model->lodInfo[0].surfIndex, model->lodInfo[0].numsurfs};
		}

		shadow_materials load_shadow_materials(const GfxWorld* world, const std::vector<map_light*>& lights)
		{
			std::unordered_set<const Material*> used;
			for (const auto* light : lights)
			{
				const auto& casters = world->shadowGeomOptimized[light->primary_light];
				for (auto i = 0u; i < casters.surfaceCount; i++)
				{
					used.insert(world->dpvs.surfaces[casters.sortedSurfIndex[i]].material);
				}

				for (auto i = 0u; i < casters.smodelCount; i++)
				{
					const auto& instance = world->dpvs.smodelDrawInsts[casters.smodelIndex[i]];
					if (casts_shadow(instance))
					{
						used.insert_range(get_lod_materials(instance.model));
					}
				}
			}

			used.erase(nullptr);
			const std::vector<const Material*> list(used.begin(), used.end());
			std::vector<std::optional<shadow_material>> loaded(list.size());
			parallel::for_each(list.size(), 1, [&](const std::size_t begin, const std::size_t end)
			{
				std::transform(list.begin() + begin, list.begin() + end, loaded.begin() + begin, load_shadow_material);
			});

			shadow_materials materials;
			for (auto i = 0u; i < list.size(); i++)
			{
				materials.emplace(list[i], std::move(loaded[i]));
			}

			return materials;
		}

		const shadow_material* find_shadow_material(const shadow_materials& materials, const Material* material)
		{
			const auto entry = materials.find(material);
			return entry != materials.end() && entry->second ? &*entry->second : nullptr;
		}

		template <typename Get>
		void draw_triangles(depth_raster& raster, const spot_projection& projection, const unsigned short* indices, const std::uint32_t triangles, const shadow_material& material,
			Get&& get_vertex)
		{
			const auto* mask = material.mask ? &*material.mask : nullptr;
			for (auto i = 0u; i < triangles * 3; i += 3)
			{
				raster.draw({projection.project(get_vertex(indices[i])), projection.project(get_vertex(indices[i + 1])), projection.project(get_vertex(indices[i + 2]))},
					material.cull, mask);
			}
		}

		void draw_world_surface(depth_raster& raster, const spot_projection& projection, const GfxWorld* world, const std::uint32_t index, const shadow_materials& materials,
			caster_counts& counts) // sub_140DC85D0
		{
			const auto& surface = world->dpvs.surfaces[index];
			const auto* zone = world->draw.transientZones[surface.transientZone];
			const auto* material = find_shadow_material(materials, surface.material);
			if (!material || !zone || !zone->vd.vertices)
			{
				return;
			}

			const auto* vertices = zone->vd.vertices + surface.tris.firstVertex;
			draw_triangles(raster, projection, world->draw.indices + surface.tris.baseIndex, surface.tris.triCount, *material, [&](const unsigned short index)
			{
				const auto& vertex = vertices[index];
				return caster_vertex{to_vector(vertex.xyz), vertex.texCoord[0], vertex.texCoord[1], vertex.color.array[3] / 255.0f};
			});

			counts.surfaces++;
		}

		void draw_static_model(depth_raster& raster, const spot_projection& projection, const GfxStaticModelDrawInst& instance, const shadow_materials& materials,
			caster_counts& counts)
		{
			if (!casts_shadow(instance))
			{
				return;
			}

			const auto* surfs = instance.model->lodInfo[0].modelSurfs;
			if (!surfs || !surfs->surfs)
			{
				counts.missing_models++;
				return;
			}

			const auto& placement = instance.placement;
			const auto origin = to_vector(placement.origin);
			const std::array<vector3, 3> axes{to_vector(placement.axis[0]) * placement.scale, to_vector(placement.axis[1]) * placement.scale, to_vector(placement.axis[2]) * placement.scale};
			const auto lod_materials = get_lod_materials(instance.model);
			for (auto i = 0u; i < std::min<std::size_t>(lod_materials.size(), surfs->numsurfs); i++)
			{
				const auto& surface = surfs->surfs[i];
				const auto* material = find_shadow_material(materials, lod_materials[i]);
				if (material && lod_materials[i]->info.gameFlags & MTL_GAMEFLAG_CASTS_SHADOW_MASK && surface.verts0.packedVerts0 && surface.triIndices)
				{
					draw_triangles(raster, projection, reinterpret_cast<const unsigned short*>(surface.triIndices), surface.triCount, *material, [&](const unsigned short index)
					{
						const auto& vertex = surface.verts0.packedVerts0[index];
						return caster_vertex
						{
							origin + axes[0] * vertex.xyz[0] + axes[1] * vertex.xyz[1] + axes[2] * vertex.xyz[2],
							half_float::half_to_float(static_cast<std::uint16_t>(vertex.texCoord.packed & 0xFFFF)),
							half_float::half_to_float(static_cast<std::uint16_t>(vertex.texCoord.packed >> 16)),
							vertex.color.array[3] / 255.0f,
						};
					});
				}
			}

			counts.models++;
		}

		std::vector<float> blur(const std::vector<float>& texels, const std::int32_t size) // cs 98eacfbb
		{
			const std::array<float, 5> weights{1.0f / 12.0f, 3.0f / 12.0f, 4.0f / 12.0f, 3.0f / 12.0f, 1.0f / 12.0f};
			const auto blur_axis = [&](const std::vector<float>& source, const std::int32_t step_x, const std::int32_t step_y)
			{
				std::vector<float> result(source.size());
				for (auto y = 0; y < size; y++)
				{
					for (auto x = 0; x < size; x++)
					{
						for (auto tap = 0; tap < 5; tap++)
						{
							const auto tap_x = std::clamp(x + (tap - 2) * step_x, 0, size - 1);
							const auto tap_y = std::clamp(y + (tap - 2) * step_y, 0, size - 1);
							result[y * size + x] += source[tap_y * size + tap_x] * weights[tap];
						}
					}
				}

				return result;
			};

			return blur_axis(blur_axis(texels, 1, 0), 0, 1);
		}

		void write_slice(const std::vector<float>& texels, const std::size_t source_size, const DirectX::Image& slice)
		{
			const auto step = source_size / slice.width;
			auto* target = reinterpret_cast<std::uint16_t*>(slice.pixels);
			for (auto i = 0u; i < slice.width * slice.height; i++)
			{
				auto sum = 0.0f;
				for (auto tap = 0u; tap < step * step; tap++)
				{
					sum += texels[(i / slice.width * step + tap / step) * source_size + i % slice.width * step + tap % step];
				}

				target[i] = static_cast<std::uint16_t>(sum / static_cast<float>(step * step) * 65535.0f + 0.5f);
			}
		}

		std::vector<map_light*> get_shadow_lights(const GfxWorld* world, const ComWorld* com_world, std::vector<map_light>& lights) // sub_140E1C3F0
		{
			std::vector<map_light*> shadow_lights;
			for (auto& light : lights)
			{
				if (light.primary_light > world->lastSunPrimaryLightIndex && world->shadowGeomOptimized && com_world->primaryLights[light.primary_light].canUseShadowMap)
				{
					shadow_lights.emplace_back(&light);
				}
			}

			if (shadow_lights.size() > 255)
			{
				ZONETOOL_WARNING("Only 255 of %zu lights with shadows get a shadow map", shadow_lights.size());
				std::ranges::stable_sort(shadow_lights, std::greater{}, [](const map_light* light) { return light->radius; });
				shadow_lights.resize(255);
			}

			return shadow_lights;
		}
	}

	raster_vertex spot_projection::project(const caster_vertex& vertex) const
	{
		const auto get = [&](const std::array<double, 4>& row)
		{
			return row[0] * vertex.position.x + row[1] * vertex.position.y + row[2] * vertex.position.z + row[3];
		};

		return {get(this->rows[0]), get(this->rows[1]), get(this->rows[3]), vertex.s, vertex.t, vertex.alpha};
	}

	void write_spot_shadows(const GfxWorld* world, const ComWorld* com_world, std::vector<map_light>& lights)
	{
		const auto shadow_lights = get_shadow_lights(world, com_world, lights);
		const auto size = shadow_lights.size() > 32 ? 512 : 1024;
		const auto maps = make_array(DXGI_FORMAT_R16_UNORM, size, size, std::max<std::size_t>(shadow_lights.size(), 1), 1);
		std::vector<shadow_record> records(std::max<std::size_t>(shadow_lights.size(), 1));
		const auto materials = load_shadow_materials(world, shadow_lights);
		caster_counts counts{};
		parallel::for_each(shadow_lights.size(), 1, [&](const std::size_t begin, const std::size_t end)
		{
			for (auto i = static_cast<std::uint32_t>(begin); i < end; i++)
			{
				auto& light = *shadow_lights[i];
				const auto& primary_light = com_world->primaryLights[light.primary_light];
				const auto projection = make_projection(light, to_vector(primary_light.up));
				records[i] = make_record(projection, primary_light);
				set_shadow_index(light, i);

				depth_raster raster(2048, projection.near_plane, projection.far_plane);
				const auto& casters = world->shadowGeomOptimized[light.primary_light];
				for (auto surface = 0u; surface < casters.surfaceCount; surface++)
				{
					draw_world_surface(raster, projection, world, casters.sortedSurfIndex[surface], materials, counts);
				}

				for (auto model = 0u; model < casters.smodelCount; model++)
				{
					draw_static_model(raster, projection, world->dpvs.smodelDrawInsts[casters.smodelIndex[model]], materials, counts);
				}

				write_slice(blur(raster.resolve(), 1024), 1024, *maps.GetImage(0, i, 0));
			}
		});

		add_map_texture("shadowRecords", make_record_texture<1>(records), zonetool::h1::MAPTYPE_2D, SAMPLER_POINT);
		add_map_texture("shadowMaps", maps, zonetool::h1::MAPTYPE_ARRAY, SAMPLER_LINEAR);
		const auto masks = std::ranges::count_if(materials, [](const auto& entry) { return entry.second && entry.second->mask; });
		ZONETOOL_INFO("Spot shadows: %zu lights, %u texels, %u surfaces and %u static models drawn, %zu alpha masks, %u static models without geometry", shadow_lights.size(),
			size, counts.surfaces.load(), counts.models.load(), static_cast<std::size_t>(masks), counts.missing_models.load());
	}
}
