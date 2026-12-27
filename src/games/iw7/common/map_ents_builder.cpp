#include <std_include.hpp>
#include "iw7.hpp"
#include "map_ents_builder.hpp"

#include <xsk/gsc/engine/iw7.hpp>

namespace zonetool::iw7
{
	namespace map_ents_builder
	{
		namespace
		{
			namespace builder = havok::builder;

			constexpr auto brushmodel_physics_asset = "scriptbrushmodeldummydefault";
			constexpr auto physics_asset_key = "51961";
			constexpr auto trigger_physics_asset = "triggermodeldummydefault";
			constexpr auto ents_trigger_contents = 0xC7FFBFFFu;
			constexpr auto ents_brush_basis = 1ull << 48;
			constexpr auto ents_trigger_surface_flags = 0x40080ull;

			bool same_bounds(const Bounds& left, const clip_collision::bounds& right)
			{
				constexpr auto epsilon = 0.01f;
				for (auto axis = 0; axis < 3; axis++)
				{
					if (std::fabs(left.midPoint[axis] - right.mid_point[axis]) > epsilon ||
						std::fabs(left.halfSize[axis] - right.half_size[axis]) > epsilon)
					{
						return false;
					}
				}
				return true;
			}

			int trigger_for_cmodel(const std::vector<clip_collision::bounds>& cmodel_bounds, const MapTriggers& triggers,
				const unsigned int cmodel)
			{
				if (cmodel >= cmodel_bounds.size())
				{
					return -1;
				}

				const auto& bounds = cmodel_bounds[cmodel];
				auto match = -1;
				for (unsigned int model = 0; model < triggers.count; model++)
				{
					const auto& trigger = triggers.models[model];
					for (unsigned int hull = trigger.firstHull; hull < static_cast<unsigned int>(trigger.firstHull) + trigger.hullCount; hull++)
					{
						if (hull >= triggers.hullCount || !same_bounds(triggers.hulls[hull].bounds, bounds))
						{
							continue;
						}

						if (match != -1 && match != static_cast<int>(model))
						{
							return -1;
						}
						match = static_cast<int>(model);
					}
				}
				return match;
			}

			bool is_spawn_classname(const std::string& classname)
			{
				return classname.starts_with("mp_") && classname.find("_spawn") != std::string::npos;
			}

			builder::polytope to_polytope(clip_collision::convex_hull& hull)
			{
				builder::polytope convex{};
				convex.verts = std::move(hull.verts);
				for (auto& face : hull.faces)
				{
					builder::polytope_face out{};
					std::memcpy(out.plane, face.plane, sizeof(float[4]));
					out.indices = std::move(face.indices);
					convex.faces.emplace_back(std::move(out));
				}
				return convex;
			}

			const xsk::gsc::iw7::context& iw7_tokens()
			{
				static const auto context = []
				{
					auto result = std::make_unique<xsk::gsc::iw7::context>(xsk::gsc::instance::server);
					result->init(xsk::gsc::build::prod, {});
					return result;
				}();
				return *context;
			}
		}

		PhysicsAsset* generate_physics_asset(const char* name, const char* body_name, utils::memory::allocator& allocator,
			const std::uint32_t body_quality_crc)
		{
			const auto physics_asset = allocator.allocate<PhysicsAsset>();
			physics_asset->name = name;

			builder::physics_asset_input physics{};
			physics.body_name = body_name;
			physics.body_quality_crc = body_quality_crc;

			const auto blob = builder::build_physics_asset(physics);
			if (!blob.empty())
			{
				const auto memory = allocator.allocate_array<char>(blob.size());
				std::memcpy(memory, blob.data(), blob.size());
				physics_asset->havokData = memory;
				physics_asset->havokDataSize = static_cast<unsigned int>(blob.size());
			}

			physics_asset->numRigidBodies = 1;
			physics_asset->numConstraints = 0;
			physics_asset->numSFXEventAssets = 1;
			physics_asset->sfxEventAssets = allocator.allocate_array<PhysicsSFXEventAsset*>(1);
			physics_asset->numVFXEventAssets = 1;
			physics_asset->vfxEventAssets = allocator.allocate_array<PhysicsVFXEventAsset*>(1);

			return physics_asset;
		}

		std::string fix_entity_model_references(const std::string& source, const std::vector<clip_collision::bounds>& cmodel_bounds,
			const MapTriggers& triggers)
		{
			static const std::regex classname_expr(R"entity("classname"\s+"([^"]*)")entity");
			static const std::regex model_expr(R"entity("model"\s+"([*?])(\d+)")entity");

			std::string result;
			result.reserve(source.size() + 128);
			std::size_t cursor = 0;
			auto rewritten_triggers = 0;
			auto wired_triggers = 0;
			auto wired_brushmodels = 0;

			while (cursor < source.size())
			{
				const auto open = source.find('{', cursor);
				if (open == std::string::npos)
				{
					result.append(source, cursor, std::string::npos);
					break;
				}

				const auto close = source.find('}', open + 1);
				if (close == std::string::npos)
				{
					result.append(source, cursor, std::string::npos);
					break;
				}

				result.append(source, cursor, open - cursor);
				auto entity = source.substr(open, close - open + 1);
				std::smatch classname;
				std::smatch model;
				if (std::regex_search(entity, classname, classname_expr) &&
					std::regex_search(entity, model, model_expr))
				{
					const auto entity_class = classname[1].str();
					const auto model_kind = model[1].str()[0];
					const auto model_index = static_cast<unsigned int>(std::strtoul(model[2].str().c_str(), nullptr, 10));

					auto is_trigger_model = model_kind == '?';
					if (entity_class.starts_with("trigger_") && model_kind == '*')
					{
						const auto trigger = trigger_for_cmodel(cmodel_bounds, triggers, model_index);
						if (trigger >= 0)
						{
							entity.replace(static_cast<std::size_t>(model.position(2)), static_cast<std::size_t>(model.length(2)), std::to_string(trigger));
							entity[static_cast<std::size_t>(model.position(1))] = '?';
							rewritten_triggers++;
							is_trigger_model = true;
						}
					}

					const auto has_asset_key = entity.find(std::string("\n") + physics_asset_key + " ") != std::string::npos;
					if (is_trigger_model && !has_asset_key)
					{
						entity.insert(entity.size() - 1, std::string(physics_asset_key) + " \"" + trigger_physics_asset + "\"\n");
						wired_triggers++;
					}
					else if (entity_class == "script_brushmodel" && model_kind == '*' && !has_asset_key)
					{
						entity.insert(entity.size() - 1, std::string(physics_asset_key) + " \"" + brushmodel_physics_asset + "\"\n");
						wired_brushmodels++;
					}
				}

				result.append(entity);
				cursor = close + 1;
			}

			if (rewritten_triggers || wired_brushmodels || wired_triggers)
			{
				ZONETOOL_INFO("mapents: rewrote %d trigger model reference(s), wired %d script brush model and %d trigger physics asset(s)",
					rewritten_triggers, wired_brushmodels, wired_triggers);
			}

			return result;
		}

		std::string make_spawn_list(const std::string& source, SpawnPointRecordList& list, utils::memory::allocator& allocator)
		{
			static const std::regex pair_expr(R"entity("([^"]*)"\s+"([^"]*)")entity");

			struct spawn_point
			{
				std::string classname;
				std::string target;
				std::string script_noteworthy;
				float origin[3]{};
				float angles[3]{};
			};

			std::vector<spawn_point> spawns;
			std::string result;
			result.reserve(source.size());
			std::size_t cursor = 0;

			while (cursor < source.size())
			{
				const auto open = source.find('{', cursor);
				const auto close = open == std::string::npos ? std::string::npos : source.find('}', open + 1);
				if (close == std::string::npos)
				{
					result.append(source, cursor, std::string::npos);
					break;
				}

				const auto entity = source.substr(open, close - open + 1);
				spawn_point spawn{};
				for (auto it = std::sregex_iterator(entity.begin(), entity.end(), pair_expr); it != std::sregex_iterator(); ++it)
				{
					const auto key = (*it)[1].str();
					const auto value = (*it)[2].str();
					if (key == "classname") spawn.classname = value;
					else if (key == "target") spawn.target = value;
					else if (key == "script_noteworthy") spawn.script_noteworthy = value;
					else if (key == "origin") std::sscanf(value.data(), "%f %f %f", &spawn.origin[0], &spawn.origin[1], &spawn.origin[2]);
					else if (key == "angles") std::sscanf(value.data(), "%f %f %f", &spawn.angles[0], &spawn.angles[1], &spawn.angles[2]);
				}

				result.append(source, cursor, close + 1 - cursor);
				cursor = close + 1;
				if (is_spawn_classname(spawn.classname))
				{
					spawns.emplace_back(std::move(spawn));
				}
			}

			const auto has_class = [&](const std::string_view prefix)
			{
				return std::ranges::any_of(spawns, [&](const spawn_point& spawn) { return spawn.classname.starts_with(prefix); });
			};

			struct mode_names
			{
				const char* prefix;
				const char* spawn[2];
				const char* allies_start;
				const char* axis_start;
			};
			static const mode_names modes[] =
			{
				{"mp_dm_spawn", {"mp_dm_spawn", nullptr}, "mp_dm_spawn_start", "mp_dm_spawn_start"},
				{"mp_dom_spawn", {"mp_dom_spawn", nullptr}, "mp_dom_spawn_allies_start", "mp_dom_spawn_axis_start"},
				{"mp_koth_spawn", {"mp_koth_spawn", nullptr}, "mp_koth_spawn_allies_start", "mp_koth_spawn_axis_start"},
				{"mp_ctf_spawn", {"mp_ctf_spawn", nullptr}, "mp_ctf_spawn_allies_start", "mp_ctf_spawn_axis_start"},
				{"mp_arena_spawn", {"mp_arena_spawn", nullptr}, "mp_arena_spawn_allies_start", "mp_arena_spawn_axis_start"},
				{"mp_sd_spawn", {nullptr, nullptr}, "mp_sd_spawn_attacker", "mp_sd_spawn_defender"},
				{"mp_dd_spawn", {"mp_dd_spawn_attacker", "mp_dd_spawn_defender"}, "mp_dd_spawn_attacker_start", "mp_dd_spawn_defender_start"},
			};

			const auto tdm_count = spawns.size();
			for (const auto& mode : modes)
			{
				if (has_class(mode.prefix))
				{
					continue;
				}

				for (std::size_t i = 0; i < tdm_count; i++)
				{
					std::vector<const char*> names;
					if (spawns[i].classname == "mp_tdm_spawn")
					{
						for (const auto* name : mode.spawn)
						{
							if (name) names.push_back(name);
						}
					}
					else if (spawns[i].classname == "mp_tdm_spawn_allies_start")
					{
						names.push_back(mode.allies_start);
					}
					else if (spawns[i].classname == "mp_tdm_spawn_axis_start")
					{
						names.push_back(mode.axis_start);
					}

					for (const auto* name : names)
					{
						auto copy = spawns[i];
						copy.classname = name;
						spawns.emplace_back(std::move(copy));
					}
				}
			}

			list.spawnsCount = static_cast<unsigned short>(spawns.size());
			list.spawns = allocator.allocate_array<SpawnPointEntityRecord>(spawns.size());
			for (std::size_t i = 0; i < spawns.size(); i++)
			{
				auto& record = list.spawns[i];
				record.index = static_cast<unsigned short>(i);
				record.name = static_cast<scr_string_t>(SL_GetString(spawns[i].classname.data()));
				record.target = static_cast<scr_string_t>(SL_GetString(spawns[i].target.data()));
				record.script_noteworthy = static_cast<scr_string_t>(SL_GetString(spawns[i].script_noteworthy.data()));
				std::memcpy(record.origin, spawns[i].origin, sizeof(record.origin));
				std::memcpy(record.angles, spawns[i].angles, sizeof(record.angles));
			}

			const auto has_intermission = source.find("\"mp_global_intermission\"") != std::string::npos;
			ZONETOOL_INFO("mapents: %zu spawn point(s) copied to the spawn list%s", spawns.size(),
				has_intermission ? "" : ", no mp_global_intermission entity");
			if (!has_class("mp_tdm_spawn"))
			{
				ZONETOOL_WARNING("mapents: no mp_tdm_spawn entities, players cannot spawn in team modes");
			}

			return result;
		}

		std::string add_default_entities(const std::string& source, const clip_collision::bounds* world)
		{
			static const std::regex pair_expr(R"entity("([^"]*)"\s+"([^"]*)")entity");
			using vector3 = std::array<float, 3>;

			struct entity_info
			{
				std::string classname;
				std::string targetname;
				vector3 origin{};
				vector3 angles{};
				bool has_origin = false;
			};

			std::vector<entity_info> entities;
			for (auto open = source.find('{'); open != std::string::npos; open = source.find('{', open + 1))
			{
				const auto close = source.find('}', open + 1);
				if (close == std::string::npos)
				{
					break;
				}

				const auto entity = source.substr(open, close - open + 1);
				entity_info info{};
				for (auto it = std::sregex_iterator(entity.begin(), entity.end(), pair_expr); it != std::sregex_iterator(); ++it)
				{
					const auto key = (*it)[1].str();
					const auto value = (*it)[2].str();
					if (key == "classname") info.classname = value;
					else if (key == "targetname") info.targetname = value;
					else if (key == "origin") info.has_origin = std::sscanf(value.data(), "%f %f %f", &info.origin[0], &info.origin[1], &info.origin[2]) == 3;
					else if (key == "angles") std::sscanf(value.data(), "%f %f %f", &info.angles[0], &info.angles[1], &info.angles[2]);
				}

				entities.emplace_back(std::move(info));
				open = close;
			}

			const auto find_class = [&](const std::string_view name)
			{
				const auto found = std::ranges::find_if(entities, [&](const entity_info& entity) { return entity.classname == name; });
				return found == entities.end() ? nullptr : &*found;
			};
			const auto count_targetname = [&](const std::string_view name)
			{
				return std::ranges::count_if(entities, [&](const entity_info& entity) { return entity.targetname == name; });
			};

			const auto inside_world = [&](vector3 point)
			{
				for (auto i = 0; world && i < 3; i++)
				{
					const auto margin = std::min(32.0f, world->half_size[i]);
					point[i] = std::clamp(point[i], world->mid_point[i] - world->half_size[i] + margin, world->mid_point[i] + world->half_size[i] - margin);
				}
				return point;
			};

			vector3 mins{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), 0.0f};
			vector3 maxs{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), 0.0f};
			std::vector<float> heights;
			const entity_info* first_spawn = nullptr;
			for (const auto& entity : entities)
			{
				if (!entity.has_origin || !is_spawn_classname(entity.classname))
				{
					continue;
				}

				first_spawn = first_spawn ? first_spawn : &entity;
				mins = {std::min(mins[0], entity.origin[0]), std::min(mins[1], entity.origin[1]), 0.0f};
				maxs = {std::max(maxs[0], entity.origin[0]), std::max(maxs[1], entity.origin[1]), 0.0f};
				heights.emplace_back(entity.origin[2]);
			}

			const auto* player_start = find_class("info_player_start");
			const auto* anchor = first_spawn ? first_spawn : (player_start && player_start->has_origin ? player_start : nullptr);
			if (heights.empty())
			{
				if (!anchor && !world)
				{
					ZONETOOL_WARNING("mapents: no spawns and no world bounds, default entities not added");
					return source;
				}

				const vector3 point = anchor ? anchor->origin : vector3{world->mid_point[0], world->mid_point[1], world->mid_point[2] - world->half_size[2] + 64.0f};
				mins = maxs = {point[0], point[1], 0.0f};
				heights.emplace_back(point[2]);
			}

			std::ranges::nth_element(heights, heights.begin() + heights.size() / 2);
			const auto ground = heights[heights.size() / 2];
			const vector3 center{(mins[0] + maxs[0]) * 0.5f, (mins[1] + maxs[1]) * 0.5f, ground};
			const auto reach = std::max(384.0f, std::max(maxs[0] - mins[0], maxs[1] - mins[1]) * 0.5f + 512.0f);
			const vector3 look_point{center[0], center[1], center[2] + 32.0f};

			const auto look_at = [](const vector3& from, const vector3& to)
			{
				constexpr auto degrees = 57.2957795f;
				const auto dx = to[0] - from[0];
				const auto dy = to[1] - from[1];
				const auto dz = to[2] - from[2];
				return vector3{std::atan2(-dz, std::sqrt(dx * dx + dy * dy)) * degrees, std::atan2(dy, dx) * degrees, 0.0f};
			};
			const auto format_vector = [](const vector3& value)
			{
				return std::format("{} {} {}", std::round(value[0] * 100.0f) / 100.0f, std::round(value[1] * 100.0f) / 100.0f, std::round(value[2] * 100.0f) / 100.0f);
			};

			std::string added;
			std::vector<std::string> names;
			const auto add_entity = [&](const std::string& name, const std::vector<std::pair<std::string, std::string>>& pairs)
			{
				added += "{\n";
				for (const auto& [key, value] : pairs)
				{
					added += std::format("\"{}\" \"{}\"\n", key, value);
				}
				added += "}\n";
				names.emplace_back(name);
			};

			const auto camera_start = inside_world({center[0] - reach, center[1] - reach * 0.5f, center[2] + reach * 0.75f});
			const auto camera_end = inside_world({center[0] - reach * 0.35f, center[1] - reach * 0.2f, center[2] + reach * 0.3f + 64.0f});
			const auto camera_travel = std::hypot(camera_end[0] - camera_start[0], camera_end[1] - camera_start[1], camera_end[2] - camera_start[2]);

			if (!find_class("info_player_start") && anchor)
			{
				add_entity("info_player_start", {{"origin", format_vector(anchor->origin)}, {"angles", format_vector(anchor->angles)}, {"classname", "info_player_start"}});
			}

			if (!find_class("mp_global_intermission"))
			{
				add_entity("mp_global_intermission", {{"origin", format_vector(camera_end)}, {"angles", format_vector(look_at(camera_end, look_point))},
					{"classname", "mp_global_intermission"}});
			}

			if (!count_targetname("camera_intro") && camera_travel >= 16.0f)
			{
				add_entity("camera_intro", {{"origin", format_vector(camera_start)}, {"angles", format_vector(look_at(camera_start, look_point))},
					{"target", "camera_intro_end"}, {"targetname", "camera_intro"}, {"classname", "script_struct"}});
				add_entity("camera_intro_end", {{"origin", format_vector(camera_end)}, {"angles", format_vector(look_at(camera_end, look_point))},
					{"targetname", "camera_intro_end"}, {"classname", "script_struct"}});
			}

			if (!count_targetname("minimap_corner"))
			{
				const auto low_x = world ? world->mid_point[0] - world->half_size[0] : mins[0] - 1024.0f;
				const auto low_y = world ? world->mid_point[1] - world->half_size[1] : mins[1] - 1024.0f;
				const auto high_x = world ? world->mid_point[0] + world->half_size[0] : maxs[0] + 1024.0f;
				const auto high_y = world ? world->mid_point[1] + world->half_size[1] : maxs[1] + 1024.0f;
				add_entity("minimap_corner", {{"origin", format_vector({high_x, low_y, ground})}, {"targetname", "minimap_corner"}, {"classname", "script_origin"}});
				add_entity("minimap_corner", {{"origin", format_vector({low_x, high_y, ground})}, {"targetname", "minimap_corner"}, {"classname", "script_origin"}});
			}

			if (!count_targetname("airstrikeheight"))
			{
				add_entity("airstrikeheight", {{"origin", format_vector({center[0], center[1], ground + 2500.0f})},
					{"targetname", "airstrikeheight"}, {"classname", "script_origin"}});
			}

			if (added.empty())
			{
				return source;
			}

			std::string names_text;
			for (const auto& name : names)
			{
				names_text += (names_text.empty() ? "" : ", ") + name;
			}
			ZONETOOL_INFO("mapents: added default entities: %s", names_text.data());

			auto result = source;
			while (!result.empty() && (result.back() == '\n' || result.back() == '\0' || result.back() == ' '))
			{
				result.pop_back();
			}
			result += "\n" + added;
			return result;
		}

		void audit_trigger_references(const char* entity_string, const int character_count, const unsigned int model_count)
		{
			if (!entity_string || character_count <= 0)
			{
				return;
			}

			const std::string entities{entity_string, static_cast<std::size_t>(character_count)};

			auto references = 0;
			auto out_of_range = 0;
			auto highest = -1;

			for (auto position = entities.find("\"?"); position != std::string::npos; position = entities.find("\"?", position + 2))
			{
				const auto digits = position + 2;
				auto end = digits;
				while (end < entities.size() && entities[end] >= '0' && entities[end] <= '9')
				{
					end++;
				}

				if (end == digits || end >= entities.size() || entities[end] != '"')
				{
					continue;
				}

				const auto index = std::atoi(entities.substr(digits, end - digits).data());
				references++;
				highest = std::max(highest, index);
				if (index < 0 || static_cast<unsigned int>(index) >= model_count)
				{
					out_of_range++;
				}
			}

			ZONETOOL_INFO("mapents: %u trigger models, %d referenced by entities (highest \"?%d\")", model_count, references, highest);

			if (out_of_range > 0)
			{
				ZONETOOL_WARNING("mapents: %d entity trigger reference(s) point past the end of the %u-model trigger array", out_of_range, model_count);
			}
		}

		std::string convert_entity_keys(const std::string& source)
		{
			static const std::regex line_expr(R"entity(^\s*"([^"]+)"(\s+"[^"]*"\s*)$)entity");

			std::string result;
			result.reserve(source.size());
			auto converted = 0;
			for (const auto& line : utils::string::split(source, '\n'))
			{
				std::smatch match{};
				if (std::regex_match(line, match, line_expr))
				{
					const auto key = utils::string::to_lower(match[1].str());
					if (const auto id = iw7_tokens().token_id(key); id != 0)
					{
						result.append(std::to_string(id));
						result.append(match[2].str());
						result.push_back('\n');
						converted++;
						continue;
					}
				}

				result.append(line);
				result.push_back('\n');
			}

			while (result.ends_with("\n\n"))
			{
				result.pop_back();
			}

			ZONETOOL_INFO("mapents: %d key(s) written as IW7 token ids", converted);
			return result;
		}

		std::vector<std::array<float, 3>> find_spawn_origins(const std::string& source)
		{
			static const std::regex pair_expr(R"entity("([^"]*)"\s+"([^"]*)")entity");

			std::vector<std::array<float, 3>> origins;
			std::size_t cursor = 0;
			while (true)
			{
				const auto open = source.find('{', cursor);
				const auto close = open == std::string::npos ? std::string::npos : source.find('}', open + 1);
				if (close == std::string::npos)
				{
					break;
				}

				const auto entity = source.substr(open, close - open + 1);
				cursor = close + 1;

				std::string classname;
				std::array<float, 3> origin{};
				auto has_origin = false;
				for (auto it = std::sregex_iterator(entity.begin(), entity.end(), pair_expr); it != std::sregex_iterator(); ++it)
				{
					const auto key = (*it)[1].str();
					const auto value = (*it)[2].str();
					if (key == "classname") classname = value;
					else if (key == "origin") has_origin = std::sscanf(value.data(), "%f %f %f", &origin[0], &origin[1], &origin[2]) == 3;
				}

				if (has_origin && is_spawn_classname(classname))
				{
					origins.push_back(origin);
				}
			}
			return origins;
		}

		void build_world_shape(clip_collision::world_collision world, clipMap_t* clip, utils::memory::allocator& allocator,
			std::vector<builder::shape_tag>& world_tags)
		{
			if (world.triangles.empty() && world.convexes.empty())
			{
				return;
			}

			builder::mesh_input input{};
			input.convexes.reserve(world.convexes.size());
			for (auto& source : world.convexes)
			{
				builder::convex convex{};
				convex.verts = std::move(source.verts);
				convex.surface_tag = source.surface_tag;
				convex.contents = source.contents;
				convex.material_crc = source.material_crc;
				convex.user_data = source.user_data;
				input.convexes.emplace_back(std::move(convex));
			}
			input.triangles = std::move(world.triangles);

			const auto blob = builder::build_world_shape(input, &world_tags);
			if (blob.empty())
			{
				ZONETOOL_WARNING("clipmap: no havok world shape generated for \"%s\"", clip->name);
				return;
			}

			const auto memory = allocator.allocate_array<char>(blob.size());
			std::memcpy(memory, blob.data(), blob.size());
			clip->havokWorldShapeData = memory;
			clip->havokWorldShapeDataSize = static_cast<unsigned int>(blob.size());
		}

		std::vector<unsigned short> build_entity_shapes(MapEnts* ents, const clip_collision::source& clip,
			const std::vector<builder::shape_tag>& world_tags, utils::memory::allocator& allocator)
		{
			std::vector<unsigned short> cmodel_shape_index(clip.cmodels.size(), 0xFFFF);

			ents->havokEntsShapeDataSize = 0;
			ents->havokEntsShapeData = nullptr;

			builder::ents_input input{};
			input.world_tags = world_tags;
			if (world_tags.empty())
			{
				ZONETOOL_WARNING("mapents: no world shape tag table for \"%s\", world surfaces will resolve against the ents table", ents->name);
			}

			auto brush_models = clip_collision::extract_brush_models(clip);
			for (auto& model : brush_models)
			{
				builder::ents_shape shape{};
				shape.contents = model.contents;
				shape.entity_contents = static_cast<unsigned int>(model.contents);
				shape.material_crc = model.material_crc;
				shape.user_data = ents_brush_basis | model.surface_flags;
				shape.name = utils::string::va("%s:brushmodel %u", ents->name, model.index);

				for (auto& hull : model.hulls)
				{
					shape.convexes.emplace_back(to_polytope(hull));
				}

				if (model.index < cmodel_shape_index.size())
				{
					cmodel_shape_index[model.index] = static_cast<unsigned short>(input.shapes.size());
				}
				input.shapes.emplace_back(std::move(shape));
			}
			std::vector<clip_collision::brush_model>{}.swap(brush_models);

			std::vector<unsigned short> trigger_shape_index(ents->trigger.count, 0xFFFF);
			for (unsigned int t = 0; t < ents->trigger.count; t++)
			{
				auto hulls = clip_collision::extract_trigger_hulls(ents->trigger, t);
				if (hulls.empty())
				{
					continue;
				}

				builder::ents_shape shape{};
				shape.contents = static_cast<int>(ents_trigger_contents);
				shape.entity_contents = ents_trigger_contents;
				shape.user_data = ents_brush_basis | ents_trigger_surface_flags;
				shape.name = utils::string::va("%s:trigger %u", ents->name, t);

				for (auto& hull : hulls)
				{
					shape.convexes.emplace_back(to_polytope(hull));
				}

				trigger_shape_index[t] = static_cast<unsigned short>(input.shapes.size());
				input.shapes.emplace_back(std::move(shape));
			}

			builder::ents_tag_merge tag_merge{};
			const auto blob = builder::build_ents_shape_list(input, &tag_merge);

			if (!blob.empty())
			{
				ZONETOOL_INFO("mapents: havok tag table, world %zu entries, ents %zu (%zu reused from the world table, %zu appended)",
					tag_merge.prefix, tag_merge.total, tag_merge.reused, tag_merge.appended);

				const auto memory = allocator.allocate_array<char>(blob.size());
				std::memcpy(memory, blob.data(), blob.size());
				ents->havokEntsShapeData = memory;
				ents->havokEntsShapeDataSize = static_cast<unsigned int>(blob.size());
			}
			else
			{
				ZONETOOL_WARNING("mapents: no havok ents shape list generated for \"%s\", brush model entities may fault on link", ents->name);
				std::fill(cmodel_shape_index.begin(), cmodel_shape_index.end(), static_cast<unsigned short>(0xFFFF));
				std::fill(trigger_shape_index.begin(), trigger_shape_index.end(), static_cast<unsigned short>(0xFFFF));
			}

			PhysicsAsset* trigger_physics = nullptr;
			auto shaped_triggers = 0;
			for (unsigned int t = 0; t < ents->trigger.count; t++)
			{
				if (t >= trigger_shape_index.size() || trigger_shape_index[t] == 0xFFFF)
				{
					continue;
				}

				if (!trigger_physics)
				{
					trigger_physics = generate_physics_asset(trigger_physics_asset, "triggermodeldummy", allocator);
				}

				ents->trigger.models[t].physicsShapeOverrideIdx = trigger_shape_index[t];
				ents->trigger.models[t].physicsAsset = trigger_physics;
				shaped_triggers++;
			}

			if (shaped_triggers)
			{
				ZONETOOL_INFO("mapents: %d triggers given havok shapes, backed by \"%s\"", shaped_triggers, trigger_physics_asset);
			}

			return cmodel_shape_index;
		}

		void build_cmodels(MapEnts* ents, const clip_collision::source& clip, const cplane_s* planes, const int plane_count,
			const std::vector<unsigned short>& cmodel_shape_index, utils::memory::allocator& allocator)
		{
			const auto info = allocator.allocate<ClipInfo>();
			info->planeCount = plane_count;
			info->planes = allocator.allocate_array<cplane_s>(plane_count);
			std::memcpy(info->planes, planes, sizeof(cplane_s) * plane_count);

			PhysicsAsset* brushmodel_physics = nullptr;
			const auto shaped = static_cast<int>(std::count_if(cmodel_shape_index.begin(), cmodel_shape_index.end(),
				[](const unsigned short index) { return index != 0xFFFF; }));

			if (shaped > 0)
			{
				brushmodel_physics = generate_physics_asset(brushmodel_physics_asset, "scriptbrushmodeldummy", allocator);
				ZONETOOL_INFO("mapents: %d brush models given havok shapes, backed by a generated \"%s\"", shaped, brushmodel_physics_asset);
			}

			const auto count = static_cast<unsigned int>(clip.cmodels.size());
			ents->numSubModels = count;
			ents->cmodels = allocator.allocate_array<cmodel_t>(count);
			for (unsigned int i = 0; i < count; i++)
			{
				std::memcpy(ents->cmodels[i].bounds.midPoint, clip.cmodels[i].bounds.mid_point, sizeof(float[3]));
				std::memcpy(ents->cmodels[i].bounds.halfSize, clip.cmodels[i].bounds.half_size, sizeof(float[3]));
				ents->cmodels[i].radius = clip.cmodels[i].radius;
				ents->cmodels[i].info = info;

				const auto shape_index = i == 0 ? static_cast<unsigned short>(0xFFFF) : cmodel_shape_index[i];
				ents->cmodels[i].physicsShapeOverrideIdx = shape_index;
				ents->cmodels[i].physicsAsset = shape_index != 0xFFFF ? brushmodel_physics : nullptr;
				ents->cmodels[i].navObstacleIdx = i == 0 ? 0 : 0xFFFF;
			}
		}

		void dump_navmesh(const char* name, const std::vector<navpower::builder::triangle>& floors,
			const std::vector<std::array<float, 3>>& spawn_origins)
		{
			auto result = navpower::builder::build_graph(floors, spawn_origins);
			if (result.graph.empty())
			{
				ZONETOOL_WARNING("clipmap: no navmesh generated for \"%s\"", name);
				return;
			}

			nav_resource_s resource{};
			resource.modelIdx = -1;
			resource.graphSize = static_cast<int>(result.graph.size());
			resource.pGraphBuffer = reinterpret_cast<char*>(result.graph.data());

			std::vector<nav_link_creation_data_s> links(result.traversals.size());
			for (auto i = 0u; i < links.size(); i++)
			{
				auto& link = links[i];
				std::memcpy(link.m_Start.m_Pt1, result.traversals[i].start, sizeof(link.m_Start.m_Pt1));
				std::memcpy(link.m_Start.m_Pt2, result.traversals[i].start, sizeof(link.m_Start.m_Pt2));
				std::memcpy(link.m_End.m_Pt1, result.traversals[i].end, sizeof(link.m_End.m_Pt1));
				std::memcpy(link.m_End.m_Pt2, result.traversals[i].end, sizeof(link.m_End.m_Pt2));
				link.m_Animscript = static_cast<scr_string_t>(SL_GetString("jump_up_40"));
				link.m_Target = static_cast<scr_string_t>(SL_GetString(utils::string::va("auto_traverse_%u", i)));
				link.m_UsageFlags = 0xEF;
				link.m_PenaltyMult = 1.0f;
				link.m_bBidirectional = false;
			}

			NavMeshData navmesh{};
			navmesh.name = name;
			navmesh.version = 15;
			navmesh.hasExposureData = 1;
			navmesh.numNavResources = 1;
			navmesh.navResources = &resource;
			navmesh.numLinkCreationData = static_cast<int>(links.size());
			navmesh.linkCreationData = links.empty() ? nullptr : links.data();

			nav_mesh::dump(&navmesh);
		}
	}
}
