#include <std_include.hpp>
#include "umbra_tome.hpp"
#include "../material.hpp"

#include <t7_iw7/assets/xmodel.hpp>
#include <t7_iw7/assets/xmodel_mesh.hpp>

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

		constexpr auto max_object_ids = 4096u; // stack array (0x14009BEB8)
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

		std::uint32_t add_box_model(umbra::tome_input& input, const target::Bounds& bounds, const float margin = 0.0f)
		{
			float mins[3], maxs[3];
			for (auto axis = 0; axis < 3; axis++)
			{
				mins[axis] = bounds.midPoint[axis] - bounds.halfSize[axis] - margin;
				maxs[axis] = bounds.midPoint[axis] + bounds.halfSize[axis] + margin;
			}

			return input.add_box_model(mins, maxs);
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

			std::ofstream("bo3_study.tome", std::ios::binary).write(reinterpret_cast<const char*>(tome.data()), static_cast<std::streamsize>(tome.size())); // study only
			ZONETOOL_INFO("umbra: tome of BO3, %zu bytes, %u surfaces, %u static models, %zu always visible", tome.size(), dpvs.staticSurfaceCount,
				dpvs.smodelCount, always_visible.size());
			return true;
		}
	}

	namespace
	{
		bool is_closed(const umbra::tome_model& model) // each edge is used once in each direction, by place
		{
			std::map<std::array<int, 6>, int> edges;
			const auto place = [&](const std::uint32_t index, const int axis) { return static_cast<int>(std::lround(model.vertices[index * 3 + axis] * 16.0f)); };
			for (std::size_t i = 0; i + 2 < model.indices.size(); i += 3)
			{
				for (auto k = 0; k < 3; k++)
				{
					const auto a = model.indices[i + k];
					const auto b = model.indices[i + (k + 1) % 3];
					const std::array<int, 3> from{place(a, 0), place(a, 1), place(a, 2)};
					const std::array<int, 3> to{place(b, 0), place(b, 1), place(b, 2)};
					if (from == to)
					{
						continue;
					}

					const auto forward = from < to;
					const auto& low = forward ? from : to;
					const auto& high = forward ? to : from;
					edges[{low[0], low[1], low[2], high[0], high[1], high[2]}] += forward ? 1 : -1;
				}
			}

			return !edges.empty() && std::ranges::all_of(edges, [](const auto& edge) { return edge.second == 0; });
		}

		void study_model_occluders(const world_build& build, umbra::tome_input input) // study only
		{
			namespace stage = zonetool::t7::converter::iw7;
			std::map<std::string, std::pair<unsigned int, unsigned int>> reasons; // instances, triangles
			auto id = 0x07000000u;
			const auto log = [](const std::string& line) { ZONETOOL_INFO("umbra study: %s", line.data()); };
			for (const auto closed_only : {true, false})
			{
				auto scene = input;
				scene.name = input.name + (closed_only ? "_models_safe" : "_models_ceiling");
				reasons.clear();
				for (const auto& placed : build.models)
				{
					const auto& inst = build.source.gfx_world->dpvs.smodelDrawInsts[placed.source_instance];
					const auto lods = stage::xmodel::lod_meshes(inst.model);
					const auto& half = placed.bounds.halfSize;
					const auto reject = [&]() -> const char*
					{
						if (inst.targetname || inst.sanim || inst.numPosedBones) return "moves or is addressed";
						if (lods.empty()) return "no mesh";
						if (std::max({half[0], half[1], half[2]}) < 32.0f) return "small";
						if (std::min({half[0], half[1], half[2]}) < 4.0f) return "thin";
						if (closed_only && lods.size() > 1) return "several LODs";
						if (!std::ranges::all_of(lods.front().second, [](const Material* material) { return material && world_material::receives_decals(material) && !material::is_alpha_tested(material); })) return "not opaque";
						return nullptr;
					};

					auto triangles = 0u;
					for (auto i = 0; !lods.empty() && i < lods.front().first->numSurfs; i++)
					{
						triangles += lods.front().first->surfs[i].triCount;
					}

					const auto count = [&](const std::string& reason)
					{
						reasons[reason].first++;
						reasons[reason].second += triangles;
					};

					if (const auto* reason = reject())
					{
						count(reason);
						continue;
					}

					umbra::tome_model model;
					const auto* mesh_source = lods.front().first;
					for (auto i = 0u; i < static_cast<unsigned int>(mesh_source->numSurfs); i++)
					{
						std::vector<zonetool::iw7::GfxWorldVertex> vertices;
						std::vector<unsigned short> indices;
						if (!stage::xmodel_mesh::append_placed_world(lods.front().first, i, 0, mesh_source->surfs[i].triCount, inst.placement.origin,
							inst.placement.axis, inst.placement.scale, vertices, indices, std::numeric_limits<unsigned short>::max()))
						{
							continue;
						}

						const auto first = static_cast<std::uint32_t>(model.vertices.size() / 3);
						for (const auto& vertex : vertices)
						{
							model.vertices.insert(model.vertices.end(), vertex.xyz, vertex.xyz + 3);
						}

						for (const auto index : indices)
						{
							model.indices.emplace_back(first + index);
						}
					}

					if (!is_closed(model))
					{
						count("not a closed body");
						if (closed_only)
						{
							continue;
						}
					}

					count("TAKEN as occluder");
					scene.models.emplace_back(std::move(model));
					scene.objects.push_back({static_cast<std::uint32_t>(scene.models.size() - 1), 0x70000000u | id++, umbra::SCENE_OBJECT_OCCLUDER});
				}

				for (const auto& [reason, amount] : reasons)
				{
					ZONETOOL_INFO("umbra study %s: %s: %u models, %u triangles", scene.name.data(), reason.data(), amount.first, amount.second);
				}

				umbra::tome_result result;
				if (umbra::generate_tome(scene, result, log))
				{
					std::ofstream(scene.name + ".tome", std::ios::binary).write(reinterpret_cast<const char*>(result.data.data()), static_cast<std::streamsize>(result.data.size()));
				}
			}
		}
	}

	void build_umbra_tome(world_build& build)
	{
		convert_source_tome(build); // study only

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

		const auto target_margin = input.params.smallest_hole + 1.0f;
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
			input.models.emplace_back(make_target(model, target_margin));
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
			input.objects.push_back({add_box_model(input, dpvs.smodelInsts[i].bounds, target_margin), umbra::USER_ID_SMODEL | (i + 1), box_target});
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

		study_model_occluders(build, input);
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

		if (!dropped.empty() && (dropped.size() >= max_object_ids || !umbra::add_user_ids(result.data, dropped, always_visible)))
		{
			ZONETOOL_WARNING("umbra: %zu targets are missing, GfxWorld \"%s\" has no tome", dropped.size(), world->name);
			return;
		}

		world->umbraTomeSize = static_cast<unsigned int>(result.data.size());
		world->umbraTomeData = build.allocator.allocate_array<char>(result.data.size());
		std::memcpy(world->umbraTomeData, result.data.data(), result.data.size());
		ZONETOOL_INFO("umbra: %zu bytes, %u surfaces (%u occluders), %u static models, %zu dropped targets, hole %g, accurate distance %g (0: default), %.1f s", result.data.size(),
			dpvs.staticSurfaceCount, occluders, dpvs.smodelCount, dropped.size(), input.params.smallest_hole, input.params.minimum_accurate_distance, result.generation_seconds);
	}
}
