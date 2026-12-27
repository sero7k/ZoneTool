#include <std_include.hpp>

#include "../../include.hpp"
#include "lights.hpp"
#include "texture.hpp"
#include "world_bounds.hpp"

#include <parallel.hpp>

namespace zonetool::iw7::converter::h1::map_data
{
	namespace
	{
		bool has_light_volume(const ComPrimaryLight& light) // sub_1400C2730
		{
			const auto is_spot = light.type == GFX_LIGHT_TYPE_SPOT && light.cosHalfFovOuter != 1.0f;
			return (is_spot || light.type == GFX_LIGHT_TYPE_OMNI) && *std::max_element(light.color, light.color + 3) > 0.0f && light.radius >= 1.01f;
		}

		light_record make_record(const ComPrimaryLight& light) // sub_140DD1BA0, sub_140E5FC90
		{
			light_record record{};
			record.bulb_radius = std::max(light.bulbRadius, 1.0f);
			record.color = to_vector(light.color) * (1.0f / (record.bulb_radius * record.bulb_radius));
			record.uv_intensity = std::abs(light.uvIntensity);
			record.direction = to_vector(light.dir);
			record.flags = 0x3F800000 | (light.type << 8) | 0xFF; // float with integer mantissa
			record.half_axis = to_vector(light.bulbLength);
			if (dot(record.half_axis, record.half_axis) == 0.0f)
			{
				record.half_axis = {1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f};
			}

			record.position = to_vector(light.origin);
			record.inverse_radius = 1.0f / light.radius;
			record.falloff_scale = 1.0f / std::clamp(light.distanceFalloff, 0.1f, 1.0f);
			if (light.type == GFX_LIGHT_TYPE_SPOT || light.canUseShadowMap)
			{
				record.cone_scale = 1.0f / std::max(light.cosHalfFovInner - light.cosHalfFovOuter, 0.0001f);
				record.cone_offset = -light.cosHalfFovOuter * record.cone_scale;
				record.cone_bulb_offset = record.bulb_radius / std::sqrt(1.0f - light.cosHalfFovOuter * light.cosHalfFovOuter) * light.cosHalfFovOuter;
			}

			const auto* def = light.defName ? static_cast<const GfxLightDef*>(db_find_asset(ASSET_TYPE_LIGHT_DEF, light.defName)) : nullptr;
			if (def && def->iesProfile)
			{
				record.ies_offset = def->coordOffset;
				record.ies_scale = light.type == GFX_LIGHT_TYPE_SPOT ? def->coordScale : def->unk2;
			}

			return record;
		}

		float get_sector_extent(const map_light& light, const float cos_direction)
		{
			if (!light.is_spot || cos_direction >= light.cos_outer)
			{
				return light.radius;
			}

			const auto angle = std::acos(std::clamp(cos_direction, -1.0f, 1.0f)) - std::acos(light.cos_outer);
			return std::max(light.radius * std::cos(angle), 0.0f);
		}

		box get_light_bounds(const map_light& light)
		{
			const auto& record = light.record;
			const vector3 maxs{get_sector_extent(light, -record.direction.x), get_sector_extent(light, -record.direction.y), get_sector_extent(light, -record.direction.z)};
			const vector3 mins{get_sector_extent(light, record.direction.x), get_sector_extent(light, record.direction.y), get_sector_extent(light, record.direction.z)};
			const auto half_axis = abs(record.half_axis);
			return {record.position - half_axis - mins, record.position + half_axis + maxs};
		}

		float get_capsule_distance(const map_light& light, const box& cell)
		{
			const auto get_distance = [&](const float t)
			{
				return get_distance_to(cell, light.record.position + light.record.half_axis * t);
			};

			auto low = -1.0f;
			auto high = 1.0f;
			for (auto i = 0; i < 24; i++)
			{
				const auto third = (high - low) / 3.0f;
				if (get_distance(low + third) < get_distance(high - third))
				{
					high -= third;
				}
				else
				{
					low += third;
				}
			}

			return get_distance((low + high) * 0.5f);
		}

		bool touches_cone(const map_light& light, const vector3& center, const float radius)
		{
			const auto offset = center - light.record.position;
			const auto reach = radius + length(light.record.half_axis);
			const auto along = -dot(offset, light.record.direction);
			const auto across = std::sqrt(std::max(dot(offset, offset) - along * along, 0.0f));
			const auto sin_outer = std::sqrt(1.0f - light.cos_outer * light.cos_outer);
			return light.cos_outer * across - sin_outer * along <= reach && dot(offset, offset) <= (light.radius + reach) * (light.radius + reach);
		}

		bool touches_cell(const map_light& light, const box& cell)
		{
			if (get_capsule_distance(light, cell) > light.radius)
			{
				return false;
			}

			if (!light.is_spot || light.cos_outer <= 0.0f)
			{
				return true;
			}

			const auto parts = 4;
			const auto part_size = (cell.maxs - cell.mins) * (1.0f / parts);
			for (auto part = 0; part < parts * parts * parts; part++)
			{
				const vector3 index{part % parts + 0.5f, part / parts % parts + 0.5f, part / (parts * parts) + 0.5f};
				if (touches_cone(light, cell.mins + index * part_size, length(part_size) * 0.5f))
				{
					return true;
				}
			}

			return false;
		}

		std::uint64_t get_morton_code(const vector3& position)
		{
			const std::array<std::uint32_t, 3> cell
			{
				static_cast<std::uint32_t>(position.x / 16.0f + 32768.0f),
				static_cast<std::uint32_t>(position.y / 16.0f + 32768.0f),
				static_cast<std::uint32_t>(position.z / 16.0f + 32768.0f),
			};

			auto code = 0ull;
			for (auto bit = 0; bit < 16; bit++)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					code |= static_cast<std::uint64_t>(cell[axis] >> bit & 1) << (bit * 3 + axis);
				}
			}

			return code;
		}

		light_grid make_grid(const box& bounds, const std::uint32_t mask_words)
		{
			const auto size = bounds.maxs - bounds.mins;
			light_grid grid{.origin = bounds.mins, .cell_size = 64.0f, .mask_words = mask_words};
			const auto fits = [&]
			{
				grid.cells =
				{
					std::max(static_cast<std::uint32_t>(std::ceil(size.x / grid.cell_size)), 1u),
					std::max(static_cast<std::uint32_t>(std::ceil(size.y / grid.cell_size)), 1u),
					std::max(static_cast<std::uint32_t>(std::ceil(size.z / grid.cell_size)), 1u),
				};

				const auto width = grid.cells[0] * (mask_words + 1);
				return width <= 2048 && grid.cells[1] <= 2048 && grid.cells[2] <= 2048
					&& sizeof(std::uint32_t) * width * grid.cells[1] * grid.cells[2] < 32 * 1024 * 1024;
			};

			while (!fits())
			{
				grid.cell_size *= 1.125f;
			}

			return grid;
		}

		box get_cell_bounds(const light_grid& grid, const std::array<std::uint32_t, 3>& cell)
		{
			const auto mins = grid.origin + vector3{static_cast<float>(cell[0]), static_cast<float>(cell[1]), static_cast<float>(cell[2])} * grid.cell_size;
			return {mins, mins + vector3{grid.cell_size, grid.cell_size, grid.cell_size}};
		}

		void write_cell(const std::vector<map_light>& lights, const box& bounds, std::uint32_t* texels, const std::uint32_t mask_words)
		{
			auto* words = texels + 1;
			for (auto i = 0u; i < lights.size(); i++)
			{
				if (overlaps(lights[i].bounds, bounds) && touches_cell(lights[i], bounds))
				{
					words[i / 32] |= 1u << (i % 32);
				}
			}

			const auto* first = std::find_if(words, words + mask_words, [](const auto word) { return word != 0; });
			auto last = mask_words;
			while (last && !words[last - 1])
			{
				last--;
			}

			texels[0] = last ? static_cast<std::uint32_t>(first - words) | (last - 1) << 8 : 1;
		}
	}

	std::vector<map_light> collect_lights(const GfxWorld* world, const ComWorld* com_world)
	{
		std::vector<map_light> lights;
		const auto static_count = com_world->primaryLightCount - std::min(world->movingScriptablePrimaryLightCount, com_world->primaryLightCount);
		for (auto i = 0u; i < static_count; i++)
		{
			const auto& light = com_world->primaryLights[i];
			if (has_light_volume(light))
			{
				map_light new_light{i, light.type == GFX_LIGHT_TYPE_SPOT, light.radius, light.cosHalfFovOuter, {}, make_record(light)};
				new_light.bounds = get_light_bounds(new_light);
				lights.emplace_back(new_light);
			}
		}

		std::ranges::stable_sort(lights, {}, [](const map_light& light)
		{
			return get_morton_code(light.record.position);
		});

		ZONETOOL_INFO("map data: %zu lights from %u primary lights, %u moving lights skipped", lights.size(), com_world->primaryLightCount, com_world->primaryLightCount - static_count);
		return lights;
	}

	void add_sun_constants(const GfxWorld* world, const ComWorld* com_world) // sub_140E3D900
	{
		const auto* sun = world->lastSunPrimaryLightIndex && com_world->primaryLightCount > 1 ? &com_world->primaryLights[1] : nullptr;
		if (!sun || sun->type != GFX_LIGHT_TYPE_DIR || *std::max_element(sun->color, sun->color + 3) <= 0.0f)
		{
			add_constant("sunLightDir", {0.0f, 0.0f, 1.0f, 0.0f});
			add_constant("sunLightColor", {});
			return;
		}

		add_constant("sunLightDir", {sun->dir[0], sun->dir[1], sun->dir[2], 1.0f});
		add_constant("sunLightColor", {sun->color[0], sun->color[1], sun->color[2], 0.0f});
	}

	void set_shadow_index(map_light& light, const std::uint32_t shadow)
	{
		light.record.flags = (light.record.flags & ~0xFFu) | shadow;
	}

	void write_lights(const GfxWorld* world, const std::vector<map_light>& lights)
	{
		box light_bounds;
		std::vector<light_record> records;
		for (const auto& light : lights)
		{
			light_bounds.add(light.bounds);
			records.emplace_back(light.record);
		}

		const auto lit_bounds = intersect(light_bounds, get_geometry_bounds(world));
		const auto bounds = lit_bounds.is_empty() ? box{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}} : lit_bounds;
		const auto grid = make_grid(bounds, std::max((static_cast<std::uint32_t>(lights.size()) + 31) / 32, 1u));
		records.resize(std::max<std::size_t>(records.size(), 1));

		const auto stride = grid.mask_words + 1;
		const auto width = grid.cells[0] * stride;
		const auto image = make_volume(DXGI_FORMAT_R8G8B8A8_UNORM, width, grid.cells[1], grid.cells[2]);
		auto* texels = get_texels<std::uint32_t>(image);
		parallel::for_each(grid.cells[1] * grid.cells[2], 4, [&](const std::size_t begin, const std::size_t end)
		{
			for (auto row = static_cast<std::uint32_t>(begin); row < end; row++)
			{
				for (auto x = 0u; x < grid.cells[0]; x++)
				{
					write_cell(lights, get_cell_bounds(grid, {x, row % grid.cells[1], row / grid.cells[1]}), texels + row * width + x * stride, grid.mask_words);
				}
			}
		});

		add_map_texture("lightGrid", image, zonetool::h1::MAPTYPE_3D, SAMPLER_POINT);
		add_map_texture("lightRecords", make_record_texture<1>(records), zonetool::h1::MAPTYPE_2D, SAMPLER_POINT);
		add_constant("lightGridOrigin", {grid.origin.x, grid.origin.y, grid.origin.z, 1.0f / grid.cell_size});
		add_constant("lightGridSize", {static_cast<float>(grid.cells[0]), static_cast<float>(grid.cells[1]), static_cast<float>(grid.cells[2]), static_cast<float>(grid.mask_words)});
		ZONETOOL_INFO("map data: light grid %ux%ux%u cells of %.0f units, %u mask words", grid.cells[0], grid.cells[1], grid.cells[2], grid.cell_size, grid.mask_words);
	}
}
