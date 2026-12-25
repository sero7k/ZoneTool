#include <std_include.hpp>
#include "umbra_tome.hpp"

#include <t7_iw7/map_entities.hpp>
#include <t7_iw7/assets/world_material.hpp>
#include <utils/umbra/tome.hpp>

namespace zonetool::t7::converter::h1::gfxworld
{
	namespace
	{
		namespace umbra = utils::umbra;
		namespace map_entities = zonetool::t7::converter::iw7::map_entities;
		namespace world_material = zonetool::t7::converter::iw7::world_material;

		constexpr auto max_object_ids = 4096u; // stack array (0x14009BEB8)
		constexpr auto world_half_size = 262144.0f;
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

			std::vector<std::array<float, 2>> corners;
			for (const auto& entity : map_entities::parse(source.map_ents->entityString))
			{
				const auto* origin = entity.is("targetname", "minimap_corner") ? entity.get("origin") : nullptr;
				std::array<float, 2> corner{};
				if (origin && std::sscanf(origin->data(), "%f %f", &corner[0], &corner[1]) == 2)
				{
					corners.emplace_back(corner);
				}
			}

			if (corners.size() == 2)
			{
				for (auto axis = 0; axis < 2; axis++)
				{
					std::tie(result.mins[axis], result.maxs[axis]) = std::minmax(corners[0][axis], corners[1][axis]);
				}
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

		void set_tome(world_build& build, const std::vector<unsigned char>& tome)
		{
			build.world->umbraTomeSize = static_cast<unsigned int>(tome.size());
			build.world->umbraTomeData = build.allocator.allocate_array<char>(tome.size());
			std::memcpy(build.world->umbraTomeData, tome.data(), tome.size());
		}

		bool convert_source_tome(world_build& build)
		{
			const auto* source = build.source.gfx_world;
			if (source->umbraNumTomes != 1 || !source->umbraTomes->tome)
			{
				return false;
			}

			const auto* data = reinterpret_cast<const unsigned char*>(source->umbraTomes->tome);
			std::vector<unsigned char> tome(data, data + source->umbraTomes->tomeSize);
			const auto source_ids = umbra::read_user_ids(tome.data(), tome.size());
			const std::unordered_set<std::uint32_t> present(source_ids.begin(), source_ids.end());
			std::unordered_map<unsigned int, std::uint32_t> surface_ids;
			for (auto i = 0u; i < source->dpvs.staticSurfaceCount; i++)
			{
				surface_ids.emplace(source->dpvs.sortedSurfIndex[i], UMBRA_USER_ID_SURFACE + i);
			}

			std::unordered_map<std::uint32_t, std::vector<std::uint32_t>> user_ids;
			std::vector<std::uint32_t> always_visible{umbra::USER_ID_SMODEL}; // lodData[0] (0x14009BF08)
			const auto add = [&](const std::uint32_t user_id, const std::vector<std::uint32_t>& objects)
			{
				if (objects.empty() || !std::ranges::all_of(objects, [&](const std::uint32_t object) { return present.contains(object); }))
				{
					always_visible.emplace_back(user_id);
					return;
				}

				for (const auto object : objects)
				{
					user_ids[object].emplace_back(user_id);
				}
			};

			const auto& dpvs = build.world->dpvs;
			for (auto sorted = 0u; sorted < dpvs.staticSurfaceCount; sorted++)
			{
				const auto& surface = build.surfaces[dpvs.sortedSurfIndex[sorted]];
				std::vector<std::uint32_t> objects;
				if (surface.source_surface && surface_ids.contains(*surface.source_surface))
				{
					objects.emplace_back(surface_ids.at(*surface.source_surface));
				}

				if (surface.source_model)
				{
					objects.emplace_back(UMBRA_USER_ID_SMODEL + *surface.source_model);
				}

				for (const auto decal : surface.source_decals)
				{
					objects.emplace_back(UMBRA_USER_ID_VOLUME_DECAL + decal);
				}

				add(umbra::USER_ID_SURFACE | sorted, objects);
			}

			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				add(umbra::USER_ID_SMODEL | (i + 1), {UMBRA_USER_ID_SMODEL + build.models[i].source_instance});
			}

			if (always_visible.size() > max_object_ids || !umbra::replace_user_ids(tome, user_ids, always_visible))
			{
				ZONETOOL_WARNING("umbra: the tome of BO3 is not usable, %zu targets have no object", always_visible.size());
				return false;
			}

			set_tome(build, tome);
			ZONETOOL_INFO("umbra: tome of BO3, %zu bytes, %u surfaces, %u static models, %zu always visible", tome.size(), dpvs.staticSurfaceCount,
				dpvs.smodelCount, always_visible.size());
			return true;
		}
	}

	void build_umbra_tome(world_build& build)
	{
		if (convert_source_tome(build))
		{
			return;
		}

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
		input.view_volumes.emplace_back(get_view_volume(build.source));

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

			auto flags = static_cast<std::uint32_t>(umbra::SCENE_OBJECT_TARGET);
			if (surface.source_material && world_material::receives_decals(surface.source_material))
			{
				flags |= umbra::SCENE_OBJECT_OCCLUDER;
				occluders++;
			}

			input.models.emplace_back(make_model(surface));
			input.objects.push_back({static_cast<std::uint32_t>(input.models.size() - 1), user_id, flags});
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
			if (!present.contains(object.user_id))
			{
				dropped.emplace_back(object.user_id);
			}
		}

		if (!dropped.empty() && (dropped.size() >= max_object_ids || !umbra::add_user_ids(result.data, dropped, always_visible)))
		{
			ZONETOOL_WARNING("umbra: %zu targets are missing, GfxWorld \"%s\" has no tome", dropped.size(), world->name);
			return;
		}

		set_tome(build, result.data);
		ZONETOOL_INFO("umbra: %zu bytes, %u surfaces (%u occluders), %u static models, %zu dropped targets, hole %g, %.1f s", result.data.size(),
			dpvs.staticSurfaceCount, occluders, dpvs.smodelCount, dropped.size(), input.params.smallest_hole, result.generation_seconds);
	}
}
