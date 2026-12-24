#include <std_include.hpp>

#include "../../include.hpp"
#include "../map_data/world_bounds.hpp"
#include "../techset/slots.hpp"
#include "decal_order.hpp"
#include "state_bits.hpp"

namespace zonetool::iw7::converter::h1::material::decal_order
{
	namespace
	{
		namespace target = zonetool::h1;

		using map_data::box;
		using map_data::vector3;

		std::unordered_map<std::string, std::uint8_t> sort_keys;
		std::unordered_set<std::string> free_materials;

		int get_prepass_order(const MaterialTechniqueSet* techset)
		{
			const auto* technique = techset::native::find_technique(techset, TECHNIQUE_DEPTH_PREPASS);
			return technique ? ~(technique->hdr.flags >> 4) & 1 : 2;
		}

		unsigned int get_shader_crc(const MaterialTechnique* technique)
		{
			const auto* shader = technique ? technique->passArray[0].pixelShader : nullptr;
			const auto* loaded = shader ? static_cast<const MaterialPixelShader*>(db_find_asset(ASSET_TYPE_PIXELSHADER, shader->name)) : nullptr;
			return loaded ? loaded->prog.loadDef.microCodeCrc : 0;
		}

		draw_order get_draw_order(const Material* material) // sub_140E12D30
		{
			const auto* techset = material->techniqueSet;
			const auto* lit = techset::native::find_technique(techset, TECHNIQUE_LIT);
			const auto* emissive = techset::native::find_technique(techset, TECHNIQUE_EMISSIVE);
			return
			{
				material->info.sortKey,
				!lit,
				lit ? !(material->info.gameFlags & MTL_GAMEFLAG_WORLD) : !emissive,
				get_prepass_order(techset),
				!(material->stateFlags & STATE_FLAG_WRITES_DEPTH),
				get_shader_crc(lit ? lit : emissive),
			};
		}

		triangle make_triangle(const std::array<vector3, 3>& points)
		{
			triangle result{points, normalize(cross(points[1] - points[0], points[2] - points[0])), {}};
			for (const auto& point : points)
			{
				result.bounds.add(point);
			}

			return result;
		}

		box expand(box bounds, const float size)
		{
			const vector3 margin{size, size, size};
			return {bounds.mins - margin, bounds.maxs + margin};
		}

		std::pair<float, float> project(const triangle& value, const vector3& axis)
		{
			const auto [low, high] = std::minmax({dot(value.points[0], axis), dot(value.points[1], axis), dot(value.points[2], axis)});
			return {low, high};
		}

		bool overlap_on_plane(const triangle& a, const triangle& b)
		{
			for (const auto* edges : {&a, &b})
			{
				for (auto i = 0u; i < 3; i++)
				{
					const auto axis = normalize(cross(a.normal, edges->points[(i + 1) % 3] - edges->points[i]));
					const auto [a_low, a_high] = project(a, axis);
					const auto [b_low, b_high] = project(b, axis);
					if (std::min(a_high, b_high) - std::max(a_low, b_low) < 0.25f)
					{
						return false;
					}
				}
			}

			return true;
		}

		bool cover_each_other(const triangle& a, const triangle& b)
		{
			if (!overlaps(expand(a.bounds, 1.0f), b.bounds) || dot(a.normal, b.normal) < 0.9f)
			{
				return false;
			}

			const auto height = dot(a.points[0], a.normal);
			const auto [low, high] = project(b, a.normal);
			return low <= height + 1.0f && high >= height - 1.0f && overlap_on_plane(a, b);
		}

		bool cover_each_other(const decal_surface& a, const decal_surface& b)
		{
			return std::ranges::any_of(a.triangles, [&](const triangle& first)
			{
				return overlaps(expand(first.bounds, 1.0f), b.bounds)
					&& std::ranges::any_of(b.triangles, [&](const triangle& second) { return cover_each_other(first, second); });
			});
		}

		std::vector<triangle> read_triangles(const GfxWorld* world, const GfxSurface& surface)
		{
			std::vector<triangle> triangles;
			const auto* zone = world->draw.transientZones[surface.transientZone];
			if (!zone || !zone->vd.vertices)
			{
				return triangles;
			}

			const auto* indices = world->draw.indices + surface.tris.baseIndex;
			for (auto i = 0; i < surface.tris.triCount; i++)
			{
				std::array<vector3, 3> points;
				for (auto corner = 0; corner < 3; corner++)
				{
					points[corner] = map_data::to_vector(zone->vd.vertices[surface.tris.firstVertex + indices[i * 3 + corner]].xyz);
				}

				triangles.push_back(make_triangle(points));
			}

			return triangles;
		}

		const Material* find_decal_material(const GfxSurface& surface)
		{
			const auto* material = surface.material ? static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, surface.material->name)) : nullptr;
			return material && material->techniqueSet && material->cameraRegion == CAMERA_REGION_LIT_DECAL ? material : nullptr;
		}

		std::uint8_t fit_decal_key(const int sort_key)
		{
			return static_cast<std::uint8_t>(std::clamp<int>(sort_key, target::MTL_SORTKEY_DECAL_BOTTOM_1, target::MTL_SORTKEY_DECAL_TOP_3));
		}

		std::vector<decal_material> find_materials(const GfxWorld* world)
		{
			std::set<const Material*> assets;
			for (const auto& surface : std::span(world->dpvs.surfaces, world->surfaceCount))
			{
				if (const auto* material = find_decal_material(surface))
				{
					assets.insert(material);
				}
			}

			std::vector<decal_material> materials;
			for (const auto* asset : assets)
			{
				materials.push_back({asset, get_draw_order(asset), {}, fit_decal_key(asset->info.sortKey), target::MTL_SORTKEY_DECAL_TOP_3, is_free_decal(asset)});
			}

			std::ranges::sort(materials, [](const decal_material& a, const decal_material& b)
			{
				return a.order != b.order ? a.order < b.order : std::strcmp(a.asset->name, b.asset->name) < 0;
			});
			return materials;
		}

		std::vector<decal_surface> find_surfaces(const GfxWorld* world, const std::vector<decal_material>& materials)
		{
			std::vector<decal_surface> surfaces;
			for (auto i = 0u; i < world->surfaceCount; i++)
			{
				const auto& surface = world->dpvs.surfaces[i];
				const auto material = std::ranges::find(materials, find_decal_material(surface), &decal_material::asset);
				if (material != materials.end())
				{
					surfaces.push_back({static_cast<std::size_t>(material - materials.begin()), map_data::to_box(world->dpvs.surfacesBounds[i].bounds), read_triangles(world, surface)});
				}
			}

			std::ranges::sort(surfaces, {}, [](const decal_surface& surface) { return surface.bounds.mins.x; });
			return surfaces;
		}

		void find_layers(const std::vector<decal_surface>& surfaces, std::vector<decal_material>& materials)
		{
			for (auto a = surfaces.begin(); a != surfaces.end(); ++a)
			{
				const auto bounds = expand(a->bounds, 1.0f);
				for (auto b = a + 1; b != surfaces.end() && b->bounds.mins.x <= bounds.maxs.x; ++b)
				{
					const auto [lower, upper] = std::minmax(a->material, b->material);
					if (materials[lower].order != materials[upper].order && !materials[upper].below.contains(lower)
						&& overlaps(bounds, b->bounds) && cover_each_other(*a, *b))
					{
						materials[upper].below.insert(lower);
					}
				}
			}
		}

		std::size_t assign_keys(std::vector<decal_material>& materials)
		{
			for (auto& material : materials)
			{
				for (const auto lower : material.below)
				{
					material.sort_key = std::max(material.sort_key, materials[lower].sort_key + 1);
					material.is_free |= materials[lower].is_free;
				}
			}

			for (auto material = materials.rbegin(); material != materials.rend(); ++material)
			{
				material->sort_key = std::min(material->sort_key, material->highest_key);
				for (const auto lower : material->below)
				{
					materials[lower].highest_key = std::min(materials[lower].highest_key, material->sort_key - 1);
				}
			}

			return std::ranges::count_if(materials, [](const decal_material& material) { return material.sort_key < target::MTL_SORTKEY_DECAL_BOTTOM_1; });
		}
	}

	void build(const GfxWorld* world)
	{
		auto materials = find_materials(world);
		find_layers(find_surfaces(world, materials), materials);
		const auto lost = assign_keys(materials);

		std::size_t moved{};
		std::size_t pairs{};
		for (const auto& material : materials)
		{
			const auto sort_key = fit_decal_key(material.sort_key);
			moved += sort_key != fit_decal_key(material.asset->info.sortKey);
			pairs += material.below.size();
			sort_keys.insert_or_assign(material.asset->name, sort_key);
			if (material.is_free)
			{
				free_materials.emplace(material.asset->name);
			}
		}

		ZONETOOL_INFO("World decals: %zu materials, %zu overlaps, %zu materials with a new sort key, %zu transparent", materials.size(), pairs, moved, free_materials.size());
		if (lost)
		{
			ZONETOOL_WARNING("World decals: %zu materials do not fit in the decal sort keys", lost);
		}
	}

	void clear()
	{
		sort_keys.clear();
		free_materials.clear();
	}

	std::optional<std::uint8_t> find_sort_key(const std::string& material)
	{
		const auto sort_key = sort_keys.find(material);
		return sort_key == sort_keys.end() ? std::nullopt : std::optional(sort_key->second);
	}

	bool is_free(const Material* material)
	{
		return free_materials.contains(material->name) || is_free_decal(material);
	}
}
