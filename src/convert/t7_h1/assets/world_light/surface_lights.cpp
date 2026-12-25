#include <std_include.hpp>
#include "surface_lights.hpp"

#include "../comworld.hpp"
#include "../comworld/light_shape.hpp"
#include "../gfxworld/light_reach.hpp"
#include "../gfxworld/surfaces.hpp"

#include <t7_iw7/assets/xmodel.hpp>
#include <t7_iw7/assets/xmodel_mesh.hpp>
#include <t7_iw7/parallel.hpp>

namespace zonetool::t7::converter::h1::world_light::surface_lights
{
	namespace
	{
		constexpr std::uint16_t first_local_light = 2;
		constexpr auto baked_share = 0.02f;

		using corners = std::array<vector3, 3>;
		using light_amounts = std::map<std::uint16_t, float>;

		struct lit_triangle
		{
			unsigned int first_index;
			vector3 center;
			light_amounts lights;
		};

		struct light_set
		{
			std::vector<unsigned int> triangles;
			std::set<std::uint16_t> lights;
			std::set<std::uint16_t> baked;
		};

		std::array<double, 3> to_double(const vector3& value)
		{
			return {value.x, value.y, value.z};
		}

		target::Bounds get_bounds(const corners& triangle)
		{
			target::Bounds bounds{};
			for (auto axis = 0u; axis < 3; axis++)
			{
				const auto [low, high] = std::minmax({get_axis(triangle[0], axis), get_axis(triangle[1], axis), get_axis(triangle[2], axis)});
				bounds.midPoint[axis] = (low + high) * 0.5f;
				bounds.halfSize[axis] = (high - low) * 0.5f;
			}

			return bounds;
		}

		std::vector<std::uint16_t> find_reaching(const target::ComWorld* world, const target::Bounds& bounds)
		{
			std::vector<std::uint16_t> result;
			for (auto i = first_local_light; i < world->primaryLightCount; i++)
			{
				if (gfxworld::reaches(world->primaryLights[i], bounds))
				{
					result.push_back(i);
				}
			}

			return result;
		}

		float measure(const target::ComPrimaryLight& light, const light_scene& scene, const corners& triangle, const vector3& normal)
		{
			if (!gfxworld::reaches(light, get_bounds(triangle)))
			{
				return 0.0f;
			}

			const auto center = (triangle[0] + triangle[1] + triangle[2]) * (1.0f / 3.0f);
			const auto longest = std::max({length(triangle[1] - triangle[0]), length(triangle[2] - triangle[1]), length(triangle[0] - triangle[2])});
			if (longest <= std::max(8.0f, length(center - to_vector(light.origin)) * 0.25f))
			{
				const auto level = get_level(light, center, normal);
				const auto area = length(cross(triangle[1] - triangle[0], triangle[2] - triangle[0])) * 0.5f;
				return level > 0.0f && !is_shadowed(light, scene, center, normal) ? level * area : 0.0f;
			}

			const auto ab = (triangle[0] + triangle[1]) * 0.5f;
			const auto bc = (triangle[1] + triangle[2]) * 0.5f;
			const auto ca = (triangle[2] + triangle[0]) * 0.5f;
			return measure(light, scene, {triangle[0], ab, ca}, normal) + measure(light, scene, {ab, triangle[1], bc}, normal)
				+ measure(light, scene, {ca, bc, triangle[2]}, normal) + measure(light, scene, {ab, bc, ca}, normal);
		}

		std::vector<lit_triangle> measure_triangles(const target::ComWorld* world, const light_scene& scene, const gfxworld::world_surface& surface)
		{
			const auto reaching = find_reaching(world, gfxworld::get_bounds(surface));
			std::vector<lit_triangle> result;
			for (auto first = 0u; first + 2 < surface.indices.size(); first += 3)
			{
				corners triangle{};
				vector3 normal{};
				for (auto corner = 0u; corner < 3; corner++)
				{
					const auto& vertex = surface.vertices[surface.indices[first + corner]];
					triangle[corner] = to_vector(vertex.xyz);
					normal = normal + unpack_direction(vertex.normal.packed);
				}

				auto& lit = result.emplace_back(lit_triangle{first, (triangle[0] + triangle[1] + triangle[2]) * (1.0f / 3.0f)});
				for (const auto light : reaching)
				{
					const auto brightness = get_luminance(to_vector(world->primaryLights[light].color)) * comworld::get_image_brightness(light);
					if (const auto amount = measure(world->primaryLights[light], scene, triangle, normalize(normal)) * brightness; amount > 0.0f)
					{
						lit.lights.emplace(light, amount);
					}
				}
			}

			return result;
		}

		std::vector<std::uint16_t> sort_lights(const light_amounts& lights)
		{
			std::vector<std::uint16_t> result;
			std::ranges::copy(lights | std::views::keys, std::back_inserter(result));
			std::ranges::stable_sort(result, std::greater{}, [&](const std::uint16_t light) { return lights.at(light); });
			return result;
		}

		void split(const std::vector<lit_triangle>& triangles, const std::span<unsigned int> part, std::vector<light_set>& sets)
		{
			light_amounts total;
			auto mins = triangles[part.front()].center;
			auto maxs = mins;
			for (const auto triangle : part)
			{
				for (const auto& [light, amount] : triangles[triangle].lights)
				{
					total[light] += amount;
				}

				for (auto axis = 0u; axis < 3; axis++)
				{
					get_axis(mins, axis) = std::min(get_axis(mins, axis), get_axis(triangles[triangle].center, axis));
					get_axis(maxs, axis) = std::max(get_axis(maxs, axis), get_axis(triangles[triangle].center, axis));
				}
			}

			const auto order = sort_lights(total);
			auto all = 0.0f;
			auto rest = 0.0f;
			for (std::size_t i = 0; i < order.size(); i++)
			{
				all += total.at(order[i]);
				rest += i < max_local_lights ? 0.0f : total.at(order[i]);
			}

			if (rest <= all * baked_share || part.size() == 1)
			{
				auto& set = sets.emplace_back();
				set.triangles.assign(part.begin(), part.end());
				set.lights.insert(order.begin(), order.begin() + std::min(order.size(), max_local_lights));
				set.baked.insert(order.begin() + std::min(order.size(), max_local_lights), order.end());
				return;
			}

			const auto size = maxs - mins;
			const auto axis = size.x >= size.y && size.x >= size.z ? 0u : size.y >= size.z ? 1u : 2u;
			const auto middle = part.size() / 2;
			std::ranges::nth_element(part, part.begin() + middle, std::less{}, [&](const unsigned int triangle)
			{
				return std::pair(get_axis(triangles[triangle].center, axis), triangle);
			});
			split(triangles, part.first(middle), sets);
			split(triangles, part.subspan(middle), sets);
		}

		std::vector<light_set> merge(std::vector<light_set> sets)
		{
			std::ranges::stable_sort(sets, std::greater{}, [](const light_set& set) { return set.lights.size(); });
			std::vector<light_set> result;
			for (auto& set : sets)
			{
				const auto count_new = [&](const light_set& other)
				{
					return static_cast<std::size_t>(std::ranges::count_if(set.lights, [&](const std::uint16_t light) { return !other.lights.contains(light); }));
				};
				const auto is_baked_in = [&](const light_set& other)
				{
					return std::ranges::any_of(set.lights, [&](const std::uint16_t light) { return other.baked.contains(light); })
						|| std::ranges::any_of(set.baked, [&](const std::uint16_t light) { return other.lights.contains(light); });
				};
				const auto found = std::ranges::find_if(result, [&](const light_set& other)
				{
					return other.lights.size() + count_new(other) <= max_local_lights && !is_baked_in(other);
				});
				if (found == result.end())
				{
					result.emplace_back(std::move(set));
					continue;
				}

				found->triangles.insert(found->triangles.end(), set.triangles.begin(), set.triangles.end());
				found->lights.merge(set.lights);
				found->baked.merge(set.baked);
			}

			return result;
		}

		std::vector<gfxworld::world_surface> split_surface(const gfxworld::world_surface& surface, const std::vector<lit_triangle>& triangles)
		{
			std::vector<unsigned int> order(triangles.size());
			std::iota(order.begin(), order.end(), 0u);
			std::vector<light_set> sets;
			split(triangles, order, sets);
			std::vector<gfxworld::world_surface> result;
			for (auto& set : merge(std::move(sets)))
			{
				auto part = surface;
				part.vertices.clear();
				part.indices.clear();
				part.lights.assign(set.lights.begin(), set.lights.end());
				part.baked_lights.assign(set.baked.begin(), set.baked.end());
				std::unordered_map<unsigned short, unsigned short> remap;
				std::ranges::sort(set.triangles);
				for (const auto triangle : set.triangles)
				{
					for (const auto index : std::span(surface.indices).subspan(triangles[triangle].first_index, 3))
					{
						const auto [entry, inserted] = remap.try_emplace(index, static_cast<unsigned short>(part.vertices.size()));
						if (inserted)
						{
							part.vertices.push_back(surface.vertices[index]);
						}

						part.indices.push_back(entry->second);
					}
				}

				result.emplace_back(std::move(part));
			}

			return result;
		}

		void light_model(const target::ComWorld* world, const light_scene& scene, gfxworld::placed_model& model)
		{
			constexpr auto sample_count = 128u;
			const auto reaching = find_reaching(world, model.bounds);
			const auto meshes = iw7::xmodel::lod_meshes(model.model);
			if (reaching.empty() || meshes.empty())
			{
				return;
			}

			const auto rotate = [&](const float* value)
			{
				return to_vector(model.axis[0]) * value[0] + to_vector(model.axis[1]) * value[1] + to_vector(model.axis[2]) * value[2];
			};

			std::vector<std::array<float, 6>> vertices;
			iw7::xmodel_mesh::model_space_vertices(meshes.front().first, vertices);
			light_amounts amounts;
			for (auto i = std::size_t{}; i < vertices.size(); i += vertices.size() / sample_count + 1)
			{
				const auto position = to_vector(model.origin) + rotate(vertices[i].data()) * model.scale;
				const auto normal = normalize(rotate(vertices[i].data() + 3));
				for (const auto index : reaching)
				{
					const auto& light = world->primaryLights[index];
					const auto level = get_level(light, position, normal);
					if (level > 0.0f && !is_shadowed(light, scene, position, normal))
					{
						amounts[index] += level * get_luminance(to_vector(light.color)) * comworld::get_image_brightness(index);
					}
				}
			}

			model.lights = sort_lights(amounts);
			model.lights.resize(std::min(model.lights.size(), max_local_lights));
		}
	}

	float get_level(const target::ComPrimaryLight& light, const vector3& position, const vector3& normal)
	{
		return static_cast<float>(comworld::light_shape::get_level(light, to_double(position), to_double(normal)));
	}

	bool is_shadowed(const target::ComPrimaryLight& light, const light_scene& scene, const vector3& position, const vector3& normal)
	{
		const auto origin = to_vector(light.origin);
		const auto start = position + normal * 0.5f;
		return light.canUseShadowMap && scene.is_blocked(start, origin + normalize(start - origin)); // near plane of the shadow map
	}

	void assign(gfxworld::world_build& build, const light_scene& scene)
	{
		const auto* world = comworld::get(build.source);
		if (!world)
		{
			return;
		}

		std::vector<std::vector<gfxworld::world_surface>> parts(build.surfaces.size());
		iw7::parallel_for(static_cast<std::uint32_t>(parts.size()), [&](const std::uint32_t i, std::uint32_t)
		{
			const auto& surface = build.surfaces[i];
			const auto triangles = surface.is_sky ? std::vector<lit_triangle>{} : measure_triangles(world, scene, surface);
			parts[i] = triangles.empty() ? std::vector{surface} : split_surface(surface, triangles);
		});
		iw7::parallel_for(static_cast<std::uint32_t>(build.models.size()), [&](const std::uint32_t i, std::uint32_t)
		{
			light_model(world, scene, build.models[i]);
		});

		const auto surface_count = build.surfaces.size();
		build.surfaces.clear();
		for (auto& surfaces : parts)
		{
			std::ranges::move(surfaces, std::back_inserter(build.surfaces));
		}

		const auto baked_count = std::ranges::count_if(build.surfaces, [](const gfxworld::world_surface& surface) { return !surface.baked_lights.empty(); });
		ZONETOOL_INFO("GfxWorld lights: %zu surfaces, %zu after the split, %zu with more lights in the lightmap", surface_count, build.surfaces.size(),
			static_cast<std::size_t>(baked_count));
	}
}
