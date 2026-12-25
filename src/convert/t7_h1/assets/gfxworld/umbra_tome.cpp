#include <std_include.hpp>
#include "umbra_tome.hpp"

#include <iw7_h1/assets/map_data/vector3.hpp>
#include <t7_iw7/map_entities.hpp>
#include <t7_iw7/assets/world_material.hpp>
#include <utils/umbra/tome.hpp>

namespace zonetool::t7::converter::h1::gfxworld
{
	namespace
	{
		namespace umbra = utils::umbra;
		namespace map_data = zonetool::iw7::converter::h1::map_data;
		namespace map_entities = zonetool::t7::converter::iw7::map_entities;
		namespace world_material = zonetool::t7::converter::iw7::world_material;

		constexpr auto world_half_size = 262144.0f;
		constexpr auto occluder_id = 0x70000000u; // type without a use, a scene takes an id once
		constexpr auto box_target = umbra::SCENE_OBJECT_TARGET | umbra::SCENE_OBJECT_VOLUME;

		std::optional<float> get_smallest_hole(const MapEnts* ents)
		{
			if (!ents || !ents->entityString)
			{
				return {};
			}

			const auto entities = map_entities::parse(ents->entityString);
			const auto* value = entities.empty() ? nullptr : entities.front().get("umbraSmallestHole");
			const auto hole = value ? std::strtof(value->data(), nullptr) : 0.0f;
			return hole > 0.0f ? std::optional(hole) : std::nullopt;
		}

		umbra::scene_view_volume get_cell_bounds(const GfxWorld* world)
		{
			umbra::scene_view_volume result{};
			for (auto axis = 0; axis < 3; axis++)
			{
				result.mins[axis] = std::numeric_limits<float>::max();
				result.maxs[axis] = std::numeric_limits<float>::lowest();
				for (const auto& cell : std::span(world->cells, static_cast<std::size_t>(world->dpvsPlanes.cellCount)))
				{
					result.mins[axis] = std::min(result.mins[axis], cell.mins[axis]);
					result.maxs[axis] = std::max(result.maxs[axis], cell.maxs[axis]);
				}
			}

			return result;
		}

		umbra::scene_view_volume get_view_volume(const map_source& source) // the tiles get larger with the distance to it
		{
			auto result = get_cell_bounds(source.gfx_world);
			if (!source.map_ents || !source.map_ents->entityString)
			{
				return result;
			}

			if (const auto area = map_entities::find_minimap_area(map_entities::parse(source.map_ents->entityString)))
			{
				std::ranges::copy(area->mins, result.mins);
				std::ranges::copy(area->maxs, result.maxs);
			}

			return result;
		}

		std::uint32_t add_box_model(umbra::tome_input& input, const target::Bounds& bounds)
		{
			float mins[3], maxs[3];
			for (auto axis = 0; axis < 3; axis++)
			{
				mins[axis] = bounds.midPoint[axis] - bounds.halfSize[axis];
				maxs[axis] = bounds.midPoint[axis] + bounds.halfSize[axis];
			}

			return input.add_box_model(mins, maxs);
		}

		float get_size(const umbra::scene_view_volume& volume)
		{
			return std::hypot(volume.maxs[0] - volume.mins[0], volume.maxs[1] - volume.mins[1], volume.maxs[2] - volume.mins[2]);
		}

		umbra::tome_model make_target(umbra::tome_model model, const float distance) // a strip flat on a wall also counts in front of it
		{
			const auto index_count = model.indices.size();
			for (std::size_t i = 0; i + 2 < index_count; i += 3)
			{
				const auto corner = [&](const std::size_t index) { return map_data::to_vector(&model.vertices[model.indices[i + index] * 3u]); };
				const std::array corners{corner(0), corner(1), corner(2)};
				const auto offset = map_data::normalize(map_data::cross(corners[2] - corners[0], corners[1] - corners[0])) * distance;
				for (const auto& position : corners)
				{
					const auto moved = position + offset;
					model.indices.push_back(static_cast<std::uint32_t>(model.vertices.size() / 3));
					model.vertices.insert(model.vertices.end(), {moved.x, moved.y, moved.z});
				}
			}

			return model;
		}

		umbra::tome_model make_model(const world_surface& surface)
		{
			umbra::tome_model result;
			for (const auto& vertex : surface.vertices)
			{
				result.vertices.insert(result.vertices.end(), vertex.xyz, vertex.xyz + 3);
			}

			result.indices.assign(surface.indices.begin(), surface.indices.end());
			return result;
		}
	}

	void build_umbra_tome(world_build& build)
	{
		auto* world = build.world;
		const auto& dpvs = world->dpvs;
		if (umbra::find_generator().empty())
		{
			ZONETOOL_WARNING("umbra: umbra-tomegen.exe not found, GfxWorld \"%s\" has no tome", world->name);
			return;
		}

		umbra::tome_input input;
		input.name = world->baseName;
		input.params.smallest_hole = get_smallest_hole(build.source.map_ents).value_or(input.params.smallest_hole);
		const auto view_volume = get_view_volume(build.source);
		input.view_volumes.emplace_back(view_volume);
		input.params.minimum_accurate_distance = get_size(view_volume); // the game asks for 256 units only

		const auto world_box = add_box_model(input, {{0.0f, 0.0f, 0.0f}, {world_half_size, world_half_size, world_half_size}});
		auto occluders = 0u;
		for (auto sorted = 0u; sorted < dpvs.staticSurfaceCount; sorted++)
		{
			const auto user_id = umbra::USER_ID_SURFACE | sorted;
			const auto& surface = build.surfaces[dpvs.sortedSurfIndex[sorted]];
			if (surface.is_sky)
			{
				input.objects.push_back({world_box, user_id, box_target});
				continue;
			}

			auto model = make_model(surface);
			input.models.emplace_back(make_target(model, input.params.smallest_hole + 1.0f));
			input.objects.push_back({static_cast<std::uint32_t>(input.models.size() - 1), user_id, umbra::SCENE_OBJECT_TARGET});
			if (surface.source_material && world_material::receives_decals(surface.source_material))
			{
				input.models.emplace_back(std::move(model));
				input.objects.push_back({static_cast<std::uint32_t>(input.models.size() - 1), occluder_id | sorted, umbra::SCENE_OBJECT_OCCLUDER});
				occluders++;
			}
		}

		for (auto i = 0u; i < dpvs.smodelCount; i++)
		{
			input.objects.push_back({add_box_model(input, dpvs.smodelInsts[i].bounds), umbra::USER_ID_SMODEL | (i + 1), box_target});
		}

		const auto always_visible = static_cast<std::uint32_t>(umbra::USER_ID_SMODEL); // lodData[0] (0x14009BF08)
		input.objects.push_back({world_box, always_visible, box_target});

		umbra::tome_result result;
		const auto log = [](const std::string& line) { ZONETOOL_INFO("umbra: %s", line.data()); };
		if (!umbra::generate_tome(input, result, log))
		{
			ZONETOOL_WARNING("umbra: %s, GfxWorld \"%s\" has no tome", result.error.data(), world->name);
			return;
		}

		const auto ids = umbra::read_user_ids(result.data.data(), result.data.size());
		const std::unordered_set<std::uint32_t> present(ids.begin(), ids.end());
		std::vector<std::uint32_t> dropped;
		for (const auto& object : input.objects)
		{
			if (object.flags & umbra::SCENE_OBJECT_TARGET && !present.contains(object.user_id))
			{
				dropped.emplace_back(object.user_id);
			}
		}

		constexpr auto max_object_ids = 4096u; // stack array (0x14009BEB8)
		if (!dropped.empty() && (dropped.size() >= max_object_ids || !umbra::add_user_ids(result.data, dropped, always_visible)))
		{
			ZONETOOL_WARNING("umbra: %zu targets are missing, GfxWorld \"%s\" has no tome", dropped.size(), world->name);
			return;
		}

		world->umbraTomeSize = static_cast<unsigned int>(result.data.size());
		world->umbraTomeData = build.allocator.allocate_array<char>(result.data.size());
		std::memcpy(world->umbraTomeData, result.data.data(), result.data.size());
		ZONETOOL_INFO("umbra: %zu bytes, %u surfaces (%u occluders), %u static models, %zu dropped targets, hole %g, %.1f s", result.data.size(),
			dpvs.staticSurfaceCount, occluders, dpvs.smodelCount, dropped.size(), input.params.smallest_hole, result.generation_seconds);
	}
}
