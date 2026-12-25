#include <std_include.hpp>
#include "surface_lights.hpp"

#include "../comworld.hpp"
#include "../comworld/light_shape.hpp"
#include "../gfxworld/light_reach.hpp"
#include "../gfxworld/surfaces.hpp"

#include <t7_iw7/assets/world_material_bake.hpp>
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

		struct light_amount
		{
			float total;
			float in_sun;
		};

		struct lit_triangle
		{
			unsigned int first_index;
			vector3 center;
			light_amounts lights;
			light_amounts baked;
			bool sees_sun;
		};

		struct light_set
		{
			std::vector<unsigned int> triangles;
			std::set<std::uint16_t> lights;
			std::set<std::uint16_t> baked;
			bool sees_sun;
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

		float get_longest_side(const corners& triangle)
		{
			return std::max({length(triangle[1] - triangle[0]), length(triangle[2] - triangle[1]), length(triangle[0] - triangle[2])});
		}

		std::array<corners, 4> subdivide(const corners& triangle)
		{
			const auto ab = (triangle[0] + triangle[1]) * 0.5f;
			const auto bc = (triangle[1] + triangle[2]) * 0.5f;
			const auto ca = (triangle[2] + triangle[0]) * 0.5f;
			return {corners{triangle[0], ab, ca}, corners{ab, triangle[1], bc}, corners{ca, bc, triangle[2]}, corners{ab, bc, ca}};
		}

		bool sees_sun(const light_scene& scene, const corners& triangle, const vector3& normal)
		{
			const auto center = (triangle[0] + triangle[1] + triangle[2]) * (1.0f / 3.0f);
			if (dot(normal, scene.sun_direction()) <= 0.0f || scene.sees_sun(center, normal))
			{
				return dot(normal, scene.sun_direction()) > 0.0f;
			}

			return get_longest_side(triangle) > 16.0f
				&& std::ranges::any_of(subdivide(triangle), [&](const corners& part) { return sees_sun(scene, part, normal); });
		}

		light_amount measure(const target::ComWorld* world, const std::uint16_t index, const light_scene& scene, const corners& triangle,
			const vector3& normal, const bool is_transmitting)
		{
			const auto& light = world->primaryLights[index];
			if (!gfxworld::reaches(light, get_bounds(triangle)))
			{
				return {};
			}

			const auto center = (triangle[0] + triangle[1] + triangle[2]) * (1.0f / 3.0f);
			if (get_longest_side(triangle) <= std::max(8.0f, length(center - to_vector(light.origin)) * 0.25f))
			{
				const auto amount = get_visible_level(world, index, scene, center, normal, is_transmitting) * length(cross(triangle[1] - triangle[0], triangle[2] - triangle[0])) * 0.5f;
				const auto in_sun = dot(normal, scene.sun_direction()) > 0.0f && scene.sees_sun(center, normal);
				return {amount, in_sun ? amount : 0.0f};
			}

			light_amount result{};
			for (const auto& part : subdivide(triangle))
			{
				const auto amount = measure(world, index, scene, part, normal, is_transmitting);
				result.total += amount.total;
				result.in_sun += amount.in_sun;
			}

			return result;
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

				normal = normalize(normal);
				auto& lit = result.emplace_back();
				lit.first_index = first;
				lit.center = (triangle[0] + triangle[1] + triangle[2]) * (1.0f / 3.0f);
				lit.sees_sun = scene.has_sun() && (sees_sun(scene, triangle, normal) || (surface.transmits_light && sees_sun(scene, triangle, normal * -1.0f)));
				for (const auto light : reaching)
				{
					const auto amount = measure(world, light, scene, triangle, normal, surface.transmits_light);
					if (amount.total > 0.0f)
					{
						const auto is_drawn = !lit.sees_sun || amount.in_sun >= amount.total * 0.9f; // lights without a shadow map use the sun visibility
						(is_drawn ? lit.lights : lit.baked).emplace(light, amount.total);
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
			const auto is_sunlit = triangles[part.front()].sees_sun;
			const auto max_lights = is_sunlit ? max_lights_in_sun : max_lights_in_sun + 1;
			light_amounts total;
			std::set<std::uint16_t> baked;
			auto mins = triangles[part.front()].center;
			auto maxs = mins;
			for (const auto triangle : part)
			{
				for (const auto& [light, amount] : triangles[triangle].lights)
				{
					total[light] += amount;
				}

				std::ranges::copy(triangles[triangle].baked | std::views::keys, std::inserter(baked, baked.end()));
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
				rest += i < max_lights ? 0.0f : total.at(order[i]);
			}

			const auto is_clean = std::ranges::none_of(order, [&](const std::uint16_t light) { return baked.contains(light); });
			if ((is_clean && rest <= all * baked_share) || part.size() == 1)
			{
				auto& set = sets.emplace_back();
				set.triangles.assign(part.begin(), part.end());
				const auto count = std::min(order.size(), max_lights);
				set.lights.insert(order.begin(), order.begin() + count);
				set.baked = std::move(baked);
				set.baked.insert(order.begin() + count, order.end());
				set.sees_sun = is_sunlit;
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
					const auto max_lights = other.sees_sun ? max_lights_in_sun : max_lights_in_sun + 1;
					return other.sees_sun == set.sees_sun && other.lights.size() + count_new(other) <= max_lights && !is_baked_in(other);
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
			const auto dark = std::ranges::stable_partition(order, [&](const unsigned int triangle) { return triangles[triangle].sees_sun; });
			for (const auto part : {std::span(order.begin(), dark.begin()), std::span(dark.begin(), dark.end())})
			{
				if (!part.empty())
				{
					split(triangles, part, sets);
				}
			}

			std::vector<gfxworld::world_surface> result;
			for (auto& set : merge(std::move(sets)))
			{
				auto part = surface;
				part.vertices.clear();
				part.indices.clear();
				part.sees_sun = set.sees_sun;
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

		std::unordered_map<const XModel*, bool> find_transmitting(gfxworld::world_build& build) // also marks the surfaces
		{
			std::unordered_map<const Material*, bool> materials;
			const auto is_transmitting = [&](const Material* material)
			{
				const auto [entry, is_new] = materials.try_emplace(material, false);
				if (is_new && material)
				{
					entry->second = iw7::world_material::bake::writes_backlit(material);
				}

				return entry->second;
			};
			for (auto& surface : build.surfaces)
			{
				surface.transmits_light = is_transmitting(surface.source_material);
			}

			std::unordered_map<const XModel*, bool> models;
			for (const auto& model : build.models)
			{
				if (const auto [entry, is_new] = models.try_emplace(model.model, false); is_new)
				{
					const auto meshes = iw7::xmodel::lod_meshes(model.model);
					entry->second = !meshes.empty() && std::ranges::any_of(meshes.front().second, is_transmitting);
				}
			}

			return models;
		}

		light_amounts measure_long_triangles(const target::ComWorld* world, const light_scene& scene, const gfxworld::placed_model& model, XModelMesh* mesh,
			const std::vector<std::uint16_t>& reaching, const bool is_transmitting)
		{
			constexpr auto long_side = 8.0f; // of a patch of measure
			light_amounts amounts;
			auto total_area = 0.0f;
			for (auto i = 0; i < mesh->numSurfs; i++)
			{
				const auto vertices = iw7::xmodel_mesh::placed_triangles(mesh, i, model.origin, model.axis, model.scale);
				for (std::size_t first = 0; first + 9 <= vertices.size(); first += 9)
				{
					const corners triangle{to_vector(&vertices[first]), to_vector(&vertices[first + 3]), to_vector(&vertices[first + 6])};
					const auto front = cross(triangle[2] - triangle[0], triangle[1] - triangle[0]);
					const auto area = length(front) * 0.5f;
					total_area += area;
					if (get_longest_side(triangle) <= long_side || area <= 0.0f)
					{
						continue;
					}

					for (const auto light : reaching)
					{
						if (const auto amount = measure(world, light, scene, triangle, normalize(front), is_transmitting).total; amount > 0.0f)
						{
							amounts[light] += amount;
						}
					}
				}
			}

			for (auto& amount : amounts | std::views::values)
			{
				amount /= total_area;
			}

			return amounts;
		}

		void light_model(const target::ComWorld* world, const light_scene& scene, const bool is_transmitting, gfxworld::placed_model& model)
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
			light_amounts unblocked;
			auto sun_amount = 0.0f;
			auto samples = 0;
			for (auto i = std::size_t{}; i < vertices.size(); i += vertices.size() / sample_count + 1, samples++)
			{
				const auto position = to_vector(model.origin) + rotate(vertices[i].data()) * model.scale;
				const auto normal = normalize(rotate(vertices[i].data() + 3));
				if (const auto level = dot(normal, scene.sun_direction()); level > 0.0f && scene.sees_sun(position, normal))
				{
					sun_amount += level * get_luminance(to_vector(world->primaryLights[1].color));
				}

				for (const auto index : reaching)
				{
					const auto amount = get_visible_level(world, index, scene, position, normal, is_transmitting);
					if (amount > 0.0f)
					{
						amounts[index] += amount;
					}

					const auto& light = world->primaryLights[index];
					const auto level = get_level(light, position, normal) + (is_transmitting ? get_level(light, position, normal * -1.0f) : 0.0f);
					if (level > 0.0f)
					{
						unblocked[index] += level * get_luminance(to_vector(light.color));
					}
				}
			}

			for (const auto& [light, mean] : measure_long_triangles(world, scene, model, meshes.front().first, reaching, is_transmitting))
			{
				amounts[light] = std::max(amounts[light], mean * static_cast<float>(samples)); // a lamp can shine between the vertices
				unblocked[light] = std::max(unblocked[light], amounts[light]);
			}

			model.lights = sort_lights(amounts);
			const auto local_amount = std::accumulate(amounts.begin(), amounts.end(), 0.0f, [](const float sum, const auto& amount) { return sum + amount.second; });
			model.sees_sun = sun_amount >= local_amount; // one visibility for all lights without a shadow map
			const auto count = std::min(model.lights.size(), model.sees_sun ? max_lights_in_sun : max_lights_in_sun + 1);
			model.baked_lights.assign(model.lights.begin() + count, model.lights.end());
			model.lights.resize(count);
			if (!model.sees_sun && sun_amount > 0.0f)
			{
				model.baked_lights.push_back(1);
			}

			auto visible = 0.0f;
			auto all = 0.0f;
			for (const auto index : model.lights)
			{
				visible += amounts.at(index);
				all += unblocked.at(index);
			}

			model.light_visibility = all > 0.0f ? std::min(visible / all, 1.0f) : 1.0f;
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

	float get_visible_level(const target::ComWorld* world, const std::uint16_t index, const light_scene& scene, const vector3& position,
		const vector3& normal, const bool is_transmitting)
	{
		const auto& light = world->primaryLights[index];
		const auto front = get_level(light, position, normal);
		const auto back = is_transmitting && front <= 0.0f ? get_level(light, position, normal * -1.0f) : 0.0f;
		if (front + back <= 0.0f || is_shadowed(light, scene, position, front > 0.0f ? normal : normal * -1.0f))
		{
			return 0.0f;
		}

		return (front + back) * get_luminance(to_vector(light.color)) * comworld::get_image_level(index, to_double(position));
	}

	void add_light(const target::ComWorld* world, const std::uint16_t index, const light_scene& scene, const vector3& position, const vector3& normal,
		const std::span<const vector3> normals, const std::span<vector3> result)
	{
		const auto& light = world->primaryLights[index];
		if (light.type == target::GFX_LIGHT_TYPE_DIR)
		{
			for (std::size_t i = 0; i < normals.size() && scene.sees_sun(position, normal); i++)
			{
				result[i] = result[i] + to_vector(light.color) * std::max(dot(normals[i], scene.sun_direction()), 0.0f);
			}

			return;
		}

		if (get_level(light, position, normal) <= 0.0f || is_shadowed(light, scene, position, normal))
		{
			return;
		}

		const auto color = to_vector(light.color) * comworld::get_image_level(index, to_double(position));
		for (std::size_t i = 0; i < normals.size(); i++)
		{
			result[i] = result[i] + color * get_level(light, position, normals[i]);
		}
	}

	float get_visibility(const std::vector<std::uint16_t>& lights, const light_scene& scene, const target::ComWorld* world, const vector3& position,
		const vector3& normal, const bool is_transmitting)
	{
		auto visible = 0.0f;
		auto all = 0.0f;
		for (const auto index : lights)
		{
			const auto& light = world->primaryLights[index];
			const auto back = is_transmitting ? get_level(light, position, normal * -1.0f) : 0.0f;
			all += (get_level(light, position, normal) + back) * get_luminance(to_vector(light.color));
			visible += get_visible_level(world, index, scene, position, normal, is_transmitting);
		}

		return all > 0.0f ? std::min(visible / all, 1.0f) : 1.0f;
	}

	void assign(gfxworld::world_build& build, const light_scene& scene)
	{
		const auto* world = comworld::get(build.source);
		if (!world)
		{
			return;
		}

		const auto transmitting = find_transmitting(build);
		std::vector<std::vector<gfxworld::world_surface>> parts(build.surfaces.size());
		iw7::parallel_for(static_cast<std::uint32_t>(parts.size()), [&](const std::uint32_t i, std::uint32_t)
		{
			const auto& surface = build.surfaces[i];
			const auto triangles = surface.is_sky ? std::vector<lit_triangle>{} : measure_triangles(world, scene, surface);
			parts[i] = triangles.empty() ? std::vector{surface} : split_surface(surface, triangles);
		});
		iw7::parallel_for(static_cast<std::uint32_t>(build.models.size()), [&](const std::uint32_t i, std::uint32_t)
		{
			light_model(world, scene, transmitting.at(build.models[i].model), build.models[i]);
		});

		const auto surface_count = build.surfaces.size();
		build.surfaces.clear();
		for (auto& surfaces : parts)
		{
			std::ranges::move(surfaces, std::back_inserter(build.surfaces));
		}

		const auto cut_models = std::ranges::count_if(build.models, [](const gfxworld::placed_model& model) { return !model.baked_lights.empty(); });
		const auto baked_count = std::ranges::count_if(build.surfaces, [](const gfxworld::world_surface& surface) { return !surface.baked_lights.empty(); });
		const auto dark_count = std::ranges::count(build.surfaces, false, &gfxworld::world_surface::sees_sun);
		ZONETOOL_INFO("GfxWorld lights: %zu surfaces, %zu after the split, %zu never see the sun", surface_count, build.surfaces.size(),
			static_cast<std::size_t>(dark_count));
		if (baked_count || cut_models)
		{
			ZONETOOL_WARNING("GfxWorld lights: %zu surfaces and %zu static models have more lights than H1 draws, the weakest are baked without highlights",
				static_cast<std::size_t>(baked_count), static_cast<std::size_t>(cut_models));
		}
	}
}
