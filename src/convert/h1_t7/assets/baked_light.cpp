#include <std_include.hpp>
#include "baked_light.hpp"
#include "image.hpp"
#include "xmodel.hpp"

namespace zonetool::h1::converter::t7::baked_light
{
	namespace
	{
		using geometry::vec3;

		struct lightmap // upper half: light from all sides and x of the direction, lower half: light from one side and y
		{
			std::size_t width;
			std::size_t height;
			std::vector<DirectX::XMFLOAT4> texels;
		};

		std::optional<lightmap> read_lightmap(const GfxImage* asset)
		{
			if (!asset)
			{
				return {};
			}

			const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, asset->name));
			const auto picture = image::load(loaded ? loaded : asset, DXGI_FORMAT_R32G32B32A32_FLOAT);
			if (!picture)
			{
				ZONETOOL_WARNING("lightmap \"%s\" is not readable", asset->name);
				return {};
			}

			const auto* level = picture->GetImage(0, 0, 0);
			lightmap result{level->width, level->height, std::vector<DirectX::XMFLOAT4>(level->width * level->height)};
			for (auto y = std::size_t{}; y < level->height; y++)
			{
				std::memcpy(&result.texels[y * level->width], level->pixels + y * level->rowPitch, level->width * sizeof(DirectX::XMFLOAT4));
			}

			return result;
		}

		DirectX::XMFLOAT4 read_texel(const lightmap& source, const float u, const float v, const std::size_t half)
		{
			const auto rows = source.height / 2;
			const auto x = std::clamp(u * static_cast<float>(source.width) - 0.5f, 0.0f, static_cast<float>(source.width - 1));
			const auto y = std::clamp(v * static_cast<float>(rows) - 0.5f, 0.0f, static_cast<float>(rows - 1));
			const auto column = static_cast<std::size_t>(x), row = static_cast<std::size_t>(y);
			const auto right = x - static_cast<float>(column), down = y - static_cast<float>(row);
			DirectX::XMFLOAT4 result{};
			for (const auto& [column_offset, row_offset, weight] : {std::tuple(0u, 0u, (1.0f - right) * (1.0f - down)), std::tuple(1u, 0u, right * (1.0f - down)), std::tuple(0u, 1u, (1.0f - right) * down), std::tuple(1u, 1u, right * down)})
			{
				const auto& texel = source.texels[(half * rows + std::min<std::size_t>(row + row_offset, rows - 1)) * source.width + std::min<std::size_t>(column + column_offset, source.width - 1)];
				result.x += texel.x * weight;
				result.y += texel.y * weight;
				result.z += texel.z * weight;
				result.w += texel.w * weight;
			}

			return result;
		}

		vec3 get_light(const lightmap& source, const float u, const float v) // lmo_sm_l0n_*
		{
			const auto around = read_texel(source, u, v, 0), directed = read_texel(source, u, v, 1);
			const auto facing = std::sqrt(std::max(1.0f - around.w * around.w - directed.w * directed.w, 0.0f));
			return {around.x + directed.x * facing, around.y + directed.y * facing, around.z + directed.z * facing};
		}

		template <typename Light>
		void add_triangle(const std::array<vec3, 3>& corners, const Light& light, const geometry::box& bounds, std::vector<light_sample>& samples)
		{
			constexpr auto step = 16.0f;
			const auto& [a, b, c] = corners;
			geometry::box box;
			box.include(a);
			box.include(b);
			box.include(c);
			const auto across = geometry::cross(geometry::subtract(c, a), geometry::subtract(b, a)); // front faces are clockwise
			const auto twice_area = geometry::length(across);
			for (auto axis = 0; axis < 3; axis++)
			{
				if (box.max[axis] < bounds.min[axis] || box.min[axis] > bounds.max[axis] || twice_area < 1e-3f)
				{
					return;
				}
			}

			const auto longest = std::max({geometry::length(geometry::subtract(b, a)), geometry::length(geometry::subtract(c, a)), geometry::length(geometry::subtract(c, b))});
			const auto parts = std::clamp(static_cast<int>(std::ceil(longest / step)), 1, 256);
			const auto normal = geometry::scale(across, 1.0f / twice_area);
			const auto area = twice_area * 0.5f / static_cast<float>(parts * parts);
			for (auto row = 0; row < parts; row++)
			{
				for (auto column = 0; column < (parts - row) * 2 - 1; column++) // centers of equal triangles
				{
					const auto is_turned = column % 2;
					const auto to_b = (static_cast<float>(column / 2) + (is_turned ? 2.0f : 1.0f) / 3.0f) / static_cast<float>(parts);
					const auto to_c = (static_cast<float>(row) + (is_turned ? 2.0f : 1.0f) / 3.0f) / static_cast<float>(parts);
					const auto to_a = 1.0f - to_b - to_c;
					light_sample sample{{}, normal, {}, area};
					auto is_inside = true;
					for (auto axis = 0; axis < 3; axis++)
					{
						sample.position[axis] = a[axis] * to_a + b[axis] * to_b + c[axis] * to_c;
						is_inside &= sample.position[axis] >= bounds.min[axis] && sample.position[axis] <= bounds.max[axis];
					}

					if (is_inside)
					{
						sample.light = light(to_a, to_b, to_c);
						samples.push_back(sample);
					}
				}
			}
		}

		bool is_lit_by(const ComWorld* lamps, const std::uint32_t env_index, const std::uint32_t lamp_index)
		{
			if (env_index >= lamps->primaryLightEnvCount)
			{
				return false;
			}

			const auto& env = lamps->primaryLightEnvs[env_index];
			return env.numIndices == 1 && env.primaryLightIndices[0] == lamp_index;
		}

		vec3 get_light(const GfxStaticModelVertexLighting& source) // lpo_sm_vl_*
		{
			std::array<float, 4> around{}, directed{};
			for (auto i = 0; i < 4; i++)
			{
				around[i] = half_float::half_to_float(source.ambientColorFloat16[i]);
				directed[i] = half_float::half_to_float(source.highlightColorFloat16[i]);
			}

			const auto facing = std::sqrt(std::max(1.0f - around[3] * around[3] - directed[3] * directed[3], 0.0f));
			return {around[0] + directed[0] * facing, around[1] + directed[1] * facing, around[2] + directed[2] * facing};
		}

		void add_static_model(const GfxStaticModelDrawInst& instance, const GfxStaticModelLighting& lighting, const std::vector<std::optional<lightmap>>& lightmaps, const geometry::box& bounds,
			std::vector<light_sample>& samples)
		{
			const auto has_lightmap = (instance.flags & STATIC_MODEL_FLAG_LIGHTMAP_LIGHTING) != 0;
			const auto has_vertex_light = !has_lightmap && instance.flags & STATIC_MODEL_FLAG_VERTEXLIT_LIGHTING && lighting.vertexLightingInfo.lightingValues;
			const auto* model = has_lightmap || has_vertex_light ? xmodel::find_loaded(instance.model) : nullptr;
			const auto* surfaces = model ? xmodel::find_surfaces(model->lodInfo[0]) : nullptr;
			const auto& place = lighting.modelLightmapInfo;
			if (!surfaces || (has_lightmap && (place.lightmapIndex >= lightmaps.size() || !lightmaps[place.lightmapIndex])))
			{
				return;
			}

			for (const auto& surface : std::span(surfaces, model->lodInfo[0].numsurfs))
			{
				if ((has_lightmap && !surface.lmapUnwrap) || (has_vertex_light && surface.vertexLightingIndex + surface.vertCount > static_cast<std::uint32_t>(lighting.vertexLightingInfo.numLightingValues)))
				{
					continue;
				}

				const auto vertices = xmodel::read_vertices(surface);
				std::vector<vec3> positions(vertices.size());
				std::ranges::transform(vertices, positions.begin(), [&](const xmodel::vertex& vertex)
				{
					vec3 result{};
					for (auto axis = 0; axis < 3; axis++)
					{
						const auto& axes = instance.placement.axis;
						result[axis] = instance.placement.origin[axis] + instance.placement.scale * (axes[0][axis] * vertex.position[0] + axes[1][axis] * vertex.position[1] + axes[2][axis] * vertex.position[2]);
					}

					return result;
				});

				for (const auto& face : std::span(surface.triIndices, surface.triCount))
				{
					const std::array<std::uint16_t, 3> corners{face.v1, face.v2, face.v3};
					add_triangle({positions[face.v1], positions[face.v2], positions[face.v3]}, [&](const float to_a, const float to_b, const float to_c)
					{
						const std::array<float, 3> shares{to_a, to_b, to_c};
						vec3 light{};
						std::array<float, 2> coordinate{place.offset[0], place.offset[1]};
						for (auto corner = 0; corner < 3; corner++)
						{
							if (has_lightmap)
							{
								const auto& unwrap = surface.lmapUnwrap[corners[corner]];
								coordinate[0] += half_float::half_to_float(unwrap[0]) * shares[corner] * place.scale[0];
								coordinate[1] += half_float::half_to_float(unwrap[1]) * shares[corner] * place.scale[1];
							}
							else
							{
								const auto value = get_light(lighting.vertexLightingInfo.lightingValues[surface.vertexLightingIndex + corners[corner]]);
								light = geometry::subtract(light, geometry::scale(value, -shares[corner]));
							}
						}

						return has_lightmap ? get_light(*lightmaps[place.lightmapIndex], coordinate[0], coordinate[1]) : light;
					}, bounds, samples);
				}
			}
		}
	}

	float get_dark_share(const GfxWorld* world, const ComWorld* lamps, const std::uint32_t lamp_index)
	{
		const auto& lamp = lamps->primaryLights[lamp_index];
		static std::map<std::string, std::optional<lightmap>> shadows;
		const auto origin = geometry::to_vec3(lamp.origin);
		geometry::box bounds;
		bounds.include(geometry::subtract(origin, {lamp.radius, lamp.radius, lamp.radius}));
		bounds.include(geometry::subtract(origin, {-lamp.radius, -lamp.radius, -lamp.radius}));
		std::vector<light_sample> samples;
		for (const auto& surface : std::span(world->dpvs.surfaces, world->surfaceCount))
		{
			const auto index = static_cast<std::uint32_t>(surface.laf.fields.lightmapIndex);
			const auto* picture = is_lit_by(lamps, surface.laf.fields.primaryLightEnvIndex, lamp_index) && index < static_cast<std::uint32_t>(world->draw.lightmapCount) ? world->draw.lightmaps[index].primary : nullptr;
			if (!picture)
			{
				continue;
			}

			const auto [entry, added] = shadows.try_emplace(picture->name);
			if (added)
			{
				entry->second = read_lightmap(picture);
			}

			if (!entry->second)
			{
				continue;
			}

			const auto& shadow = *entry->second;
			const auto* indices = world->draw.indices + surface.tris.baseIndex;
			const auto* vertices = world->draw.vd.vertices + surface.tris.firstVertex;
			for (auto k = 0; k < surface.tris.triCount * 3; k += 3)
			{
				const auto& a = vertices[indices[k]];
				const auto& b = vertices[indices[k + 1]];
				const auto& c = vertices[indices[k + 2]];
				add_triangle({geometry::to_vec3(a.xyz), geometry::to_vec3(b.xyz), geometry::to_vec3(c.xyz)}, [&](const float to_a, const float to_b, const float to_c)
				{
					const auto u = a.lmapCoord[0] * to_a + b.lmapCoord[0] * to_b + c.lmapCoord[0] * to_c, v = a.lmapCoord[1] * to_a + b.lmapCoord[1] * to_b + c.lmapCoord[1] * to_c;
					const auto column = static_cast<std::size_t>(std::clamp(u, 0.0f, 1.0f) * static_cast<float>(shadow.width - 1));
					const auto row = static_cast<std::size_t>(std::clamp(v, 0.0f, 1.0f) * static_cast<float>(shadow.height - 1));
					const auto lit = shadow.texels[row * shadow.width + column].x;
					return vec3{lit, lit, lit};
				}, bounds, samples);
			}
		}

		auto whole = 0.0f, lit = 0.0f;
		for (const auto& sample : samples)
		{
			const auto to_lamp = geometry::subtract(origin, sample.position);
			const auto distance = std::max(geometry::length(to_lamp), 1.0f);
			const auto facing = geometry::dot(to_lamp, sample.normal) / distance;
			const auto is_in_cone = lamp.type != GFX_LIGHT_TYPE_SPOT || geometry::dot(to_lamp, geometry::to_vec3(lamp.dir)) > lamp.cosHalfFovOuter * distance;
			const auto light = facing > 0.0f && distance < lamp.radius && is_in_cone ? sample.area * facing / (distance * distance) : 0.0f;
			whole += light;
			lit += light * sample.light[0];
		}

		return whole > 0.0f ? 1.0f - lit / whole : 0.0f;
	}

	std::vector<light_sample> read(const GfxWorld* world, const geometry::box& bounds)
	{
		std::vector<std::optional<lightmap>> lightmaps;
		for (const auto& entry : std::span(world->draw.lightmaps, world->draw.lightmapCount))
		{
			lightmaps.push_back(read_lightmap(entry.secondary));
		}

		std::vector<light_sample> samples;
		for (auto i = 0u; i < world->surfaceCount; i++)
		{
			const auto& surface = world->dpvs.surfaces[i];
			const auto index = static_cast<std::size_t>(surface.laf.fields.lightmapIndex);
			if (index >= lightmaps.size() || !lightmaps[index])
			{
				continue;
			}

			const auto* indices = world->draw.indices + surface.tris.baseIndex;
			const auto* vertices = world->draw.vd.vertices + surface.tris.firstVertex;
			for (auto k = 0; k < surface.tris.triCount * 3; k += 3)
			{
				const auto& a = vertices[indices[k]];
				const auto& b = vertices[indices[k + 1]];
				const auto& c = vertices[indices[k + 2]];
				add_triangle({geometry::to_vec3(a.xyz), geometry::to_vec3(b.xyz), geometry::to_vec3(c.xyz)}, [&](const float to_a, const float to_b, const float to_c)
				{
					return get_light(*lightmaps[index], a.lmapCoord[0] * to_a + b.lmapCoord[0] * to_b + c.lmapCoord[0] * to_c, a.lmapCoord[1] * to_a + b.lmapCoord[1] * to_b + c.lmapCoord[1] * to_c);
				}, bounds, samples);
			}
		}

		const auto of_world = samples.size();
		for (auto i = 0u; i < world->dpvs.smodelCount; i++)
		{
			add_static_model(world->dpvs.smodelDrawInsts[i], world->dpvs.smodelLightingInsts[i], lightmaps, bounds, samples);
		}

		ZONETOOL_INFO("baked light: %zu samples of the world, %zu of static models", of_world, samples.size() - of_world);

		return samples;
	}
}
