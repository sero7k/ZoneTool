#include <std_include.hpp>
#include "lightmaps.hpp"
#include "surface_lights.hpp"
#include "../comworld.hpp"

#include <iw7_h1/assets/gfximage.hpp>
#include <t7_iw7/assets/world_material_bake.hpp>
#include <t7_iw7/parallel.hpp>

namespace zonetool::t7::converter::h1::world_light::lightmaps
{
	namespace
	{
		namespace gfximage = zonetool::iw7::converter::h1::gfximage;

		constexpr auto sun_resolution = 4u;
		constexpr auto fit_count = 17u;

		vector3 get_side(const vector3& normal)
		{
			return normalize(cross(std::abs(normal.z) < 0.9f ? vector3{0.0f, 0.0f, 1.0f} : vector3{1.0f, 0.0f, 0.0f}, normal));
		}

		std::array<vector3, fit_count> get_fit_normals(const vector3& normal)
		{
			const auto u = get_side(normal);
			const auto v = cross(normal, u);
			std::array<vector3, fit_count> result{normal};
			for (auto i = 0u; i < fit_count - 1; i++)
			{
				const auto outer = i >= 8;
				const auto slope = outer ? std::numbers::pi_v<float> / 3.0f : std::numbers::pi_v<float> / 6.0f;
				const auto turn = (static_cast<float>(i % 8) + (outer ? 0.5f : 0.0f)) * std::numbers::pi_v<float> / 4.0f;
				result[i + 1] = normal * std::cos(slope) + (u * std::cos(turn) + v * std::sin(turn)) * std::sin(slope);
			}

			return result;
		}

		vector3 find_direction(const vector3& normal, const std::array<vector3, fit_count>& normals, const std::array<vector3, fit_count>& light)
		{
			const auto u = get_side(normal);
			const auto v = cross(normal, u);
			auto mean_depth = 0.0f;
			auto mean_light = 0.0f;
			for (auto i = 0u; i < fit_count; i++)
			{
				mean_depth += dot(normals[i], normal) / fit_count;
				mean_light += get_luminance(light[i]) / fit_count;
			}

			vector3 slope{};
			vector3 scale{};
			for (auto i = 0u; i < fit_count; i++) // the rings make the three axes independent
			{
				const vector3 offset{dot(normals[i], u), dot(normals[i], v), dot(normals[i], normal) - mean_depth};
				slope = slope + offset * (get_luminance(light[i]) - mean_light);
				scale = scale + offset * offset;
			}

			slope = {slope.x / scale.x, slope.y / scale.y, std::max(slope.z / scale.z, 0.0f)};
			return length(slope) > 1e-8f ? normalize(u * slope.x + v * slope.y + normal * slope.z) : normal;
		}

		void add_lights(const std::vector<std::uint16_t>& lights, const surface_point& point, const std::array<vector3, fit_count>& normals,
			const light_scene& scene, const target::ComWorld* world, std::array<vector3, fit_count>& result)
		{
			for (const auto index : lights)
			{
				const auto& light = world->primaryLights[index];
				if (surface_lights::get_level(light, point.position, point.normal) <= 0.0f || surface_lights::is_shadowed(light, scene, point.position, point.normal))
				{
					continue;
				}

				const auto color = to_vector(light.color) * comworld::get_image_brightness(index);
				for (auto i = 0u; i < fit_count; i++)
				{
					result[i] = result[i] + color * surface_lights::get_level(light, point.position, normals[i]);
				}
			}
		}

		baked_light fit_light(const surface_point& point, const std::vector<std::uint16_t>& lights, const light_scene& scene, const target::ComWorld* world)
		{
			const auto normals = get_fit_normals(point.normal);
			std::array<vector3, fit_count> light{};
			scene.diffuse(point.position, normals, light);
			add_lights(lights, point, normals, scene, world, light);

			baked_light result{};
			const auto direction = find_direction(point.normal, normals, light);
			result.direction = {dot(direction, point.tangent), dot(direction, point.binormal), dot(direction, point.normal)};

			auto term_sum = 0.0f;
			auto square_sum = 0.0f;
			vector3 light_sum{};
			vector3 product_sum{};
			for (auto i = 0u; i < fit_count; i++)
			{
				const auto term = std::clamp(dot(normals[i], direction), 0.0f, 1.0f);
				term_sum += term;
				square_sum += term * term;
				light_sum = light_sum + light[i];
				product_sum = product_sum + light[i] * term;
			}

			const auto determinant = fit_count * square_sum - term_sum * term_sum;
			for (auto axis = 0u; axis < 3; axis++)
			{
				const auto sum = get_axis(light_sum, axis);
				const auto product = get_axis(product_sum, axis);
				auto directional = determinant > 1e-6f ? (fit_count * product - term_sum * sum) / determinant : 0.0f;
				directional = std::clamp(directional, 0.0f, product / square_sum);
				get_axis(result.directional, axis) = directional;
				get_axis(result.ambient, axis) = std::max((sum - directional * term_sum) / fit_count, 0.0f);
			}

			return result;
		}

		surface_point get_point(const lightmap_atlas& atlas, const std::vector<gfxworld::world_surface>& surfaces, const chart_sample& sample)
		{
			const auto& triangle = atlas.get_triangle(sample.triangle);
			const auto& surface = surfaces[triangle.surface];
			surface_point result{};
			auto sign = 1.0f;
			for (auto corner = 0u; corner < 3; corner++)
			{
				const auto& vertex = surface.vertices[surface.indices[triangle.first_index + corner]];
				result.position = result.position + to_vector(vertex.xyz) * sample.weights[corner];
				result.normal = result.normal + unpack_direction(vertex.normal.packed) * sample.weights[corner];
				result.tangent = result.tangent + unpack_direction(vertex.tangent.packed) * sample.weights[corner];
				sign = vertex.binormalSign;
			}

			result.normal = length(result.normal) > 0.1f ? normalize(result.normal) : triangle.normal;
			result.tangent = normalize(result.tangent - result.normal * dot(result.tangent, result.normal));
			result.binormal = cross(result.normal, result.tangent) * sign;
			return result;
		}

		std::optional<DirectX::ScratchImage> make_image(const DXGI_FORMAT format, const unsigned int width, const unsigned int height)
		{
			DirectX::ScratchImage image;
			if (FAILED(image.Initialize2D(format, width, height, 1, 1)))
			{
				return {};
			}

			std::memset(image.GetPixels(), 0, image.GetPixelsSize());
			return image;
		}

		std::optional<std::string> dump_secondary(const lightmap_atlas& atlas, const std::vector<gfxworld::world_surface>& surfaces, const light_scene& scene, const target::ComWorld* world,
			const unsigned int page)
		{
			auto image = make_image(DXGI_FORMAT_R32G32B32A32_FLOAT, atlas.width, atlas.get_height() * 2);
			if (!image)
			{
				return {};
			}

			auto* pixels = reinterpret_cast<float*>(image->GetPixels());
			const auto write = [&](const unsigned int x, const unsigned int y, const vector3& color, const float direction)
			{
				auto* pixel = pixels + (static_cast<std::size_t>(y) * atlas.width + x) * 4;
				pixel[0] = color.x;
				pixel[1] = color.y;
				pixel[2] = color.z;
				pixel[3] = direction;
			};

			std::atomic<std::uint64_t> texel_count{};
			iw7::parallel_for(static_cast<std::uint32_t>(atlas.get_charts().size()), [&](const std::uint32_t index, std::uint32_t)
			{
				const auto& chart = atlas.get_charts()[index];
				if (chart.page != page)
				{
					return;
				}

				const auto samples = atlas.rasterize(chart, 1);
				for (const auto& sample : samples)
				{
					const auto light = fit_light(get_point(atlas, surfaces, sample), surfaces[atlas.get_triangle(sample.triangle).surface].baked_lights, scene, world);
					write(sample.x, sample.y, light.ambient, light.direction.x);
					write(sample.x, sample.y + atlas.get_height(), light.directional, light.direction.y);
				}

				texel_count += samples.size();
			});

			ZONETOOL_INFO("lightmap %u: %llu texels with light", page, texel_count.load());
			return gfximage::dump_chain(std::format("*lightmap{}_secondary", page), *image, DXGI_FORMAT_R16G16B16A16_FLOAT, target::TS_FUNCTION, target::IMG_CATEGORY_LIGHTMAP);
		}

		std::vector<bool> find_transmitting_surfaces(const std::vector<gfxworld::world_surface>& surfaces)
		{
			std::unordered_map<const Material*, bool> materials;
			std::vector<bool> result;
			for (const auto& surface : surfaces)
			{
				const auto [entry, is_new] = materials.try_emplace(surface.source_material, false);
				if (is_new && surface.source_material)
				{
					entry->second = iw7::world_material::bake::writes_backlit(surface.source_material);
				}
				result.push_back(entry->second);
			}

			return result;
		}

		std::optional<std::string> dump_primary(const lightmap_atlas& atlas, const std::vector<bool>& transmitting, const light_scene& scene, const unsigned int page)
		{
			const auto width = atlas.width * sun_resolution;
			auto image = make_image(DXGI_FORMAT_R8_UNORM, width, atlas.get_height() * sun_resolution);
			if (!image)
			{
				return {};
			}

			iw7::parallel_for(static_cast<std::uint32_t>(atlas.get_charts().size()), [&](const std::uint32_t index, std::uint32_t)
			{
				const auto& chart = atlas.get_charts()[index];
				if (chart.page != page)
				{
					return;
				}

				for (const auto& sample : atlas.rasterize(chart, sun_resolution))
				{
					const auto& triangle = atlas.get_triangle(sample.triangle);
					const auto position = triangle.corners[0] * sample.weights[0] + triangle.corners[1] * sample.weights[1]
						+ triangle.corners[2] * sample.weights[2];
					const auto faces_sun = dot(triangle.normal, scene.sun_direction()) > 0.0f;
					const auto is_lit = scene.has_sun() && (faces_sun || transmitting[triangle.surface])
						&& scene.sees_sun(position, faces_sun ? triangle.normal : triangle.normal * -1.0f);
					image->GetPixels()[static_cast<std::size_t>(sample.y) * width + sample.x] = is_lit ? 255 : 0;
				}
			});

			return gfximage::dump_chain(std::format("*lightmap{}_primary", page), *image, DXGI_FORMAT_BC4_UNORM, target::TS_FUNCTION, target::IMG_CATEGORY_LIGHTMAP);
		}
	}

	void bake(gfxworld::world_build& build, const light_scene& scene)
	{
		const lightmap_atlas atlas(build.surfaces, scene);
		if (atlas.get_charts().empty())
		{
			return;
		}

		const auto transmitting = find_transmitting_surfaces(build.surfaces);
		std::vector<gfxworld::lightmap> lightmaps;
		for (auto page = 0u; page < atlas.get_page_count(); page++)
		{
			const auto primary = dump_primary(atlas, transmitting, scene, page);
			const auto secondary = dump_secondary(atlas, build.surfaces, scene, comworld::get(build.source), page);
			if (!primary || !secondary)
			{
				ZONETOOL_WARNING("GfxWorld \"%s\" has no lightmap", build.source.map.data());
				return;
			}

			lightmaps.push_back({*primary, *secondary});
		}

		const auto surface_count = build.surfaces.size();
		atlas.write_coordinates(build.surfaces);
		build.lightmaps = std::move(lightmaps);
		ZONETOOL_INFO("lightmap: %zu surfaces, %zu after the split", surface_count, build.surfaces.size());
	}
}
