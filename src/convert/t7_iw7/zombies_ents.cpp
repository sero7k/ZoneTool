#include <std_include.hpp>
#include "include.hpp"
#include "zombies_ents.hpp"

#include "assets/xmodel.hpp"

#include <utils/string.hpp>

#include <numbers>

namespace zonetool::t7
{
	namespace converter::iw7::zombies_ents
	{
		namespace
		{
			using map_entities::entity;

			const scriptable_size boards{ "zmb_core_wood_board", 7, 7, 48, 264, 28034 };
			const scriptable_size wheel{ "zmb_magicwheel", 3, 3, 0, 32, 3415 };
			const scriptable_size upgrade_machine{ "zmb_pap_machine", 4, 4, 4, 84, 5247 };

			const perk perks[]
			{
				{ "specialty_quickrevive", "perk_machine_revive" },
				{ "specialty_staminup", "perk_machine_run" },
				{ "specialty_phdflopper", "perk_machine_boom" },
				{ "specialty_fastreload", "perk_machine_flash" },
				{ "specialty_additionalprimaryweapon", "perk_machine_more" },
				{ "specialty_electriccherry", "perk_machine_zap" },
				{ "specialty_armorvest", "perk_machine_tough" },
				{ "specialty_doubletap2", "perk_machine_rat_a_tat" },
				{ "specialty_nottargetedbyairsupport", "perk_machine_smack" },
			};

			const wall_gun wall_guns[]
			{
				{ "iw7_hailstorm", "iw7_revolver_zm" },
				{ "iw7_oni", "iw7_nrg_zm" },
				{ "iw7_erad", "iw7_erad_zm" },
				{ "iw7_volk", "iw7_ake_zml" },
				{ "iw7_vpr", "iw7_crdb_zm" },
				{ "iw7_nv4", "iw7_m4_zm" },
				{ "iw7_banshee", "iw7_sonic_zmr" },
				{ "iw7_hvr", "iw7_ump45_zml" },
				{ "iw7_m1", "iw7_m1c_zm" },
			};

			std::string text(const position& p)
			{
				return utils::string::va("%g %g %g", p[0], p[1], p[2]);
			}

			std::string yaw_text(const float yaw)
			{
				return utils::string::va("0 %g 0", yaw);
			}

			float yaw_of(const entity& e)
			{
				return vec3(e.get("angles"))[1];
			}

			float distance(const position& a, const position& b)
			{
				return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
			}

			std::string value(const entity& e, const char* key)
			{
				const auto* v = e.get(key);
				return v ? *v : std::string{};
			}

			bool is_zone_volume(const entity& e)
			{
				return e.is("classname", "info_volume") && e.is("script_noteworthy", "player_volume");
			}

			bool is_zbarrier(const entity& e)
			{
				return value(e, "classname").starts_with("zbarrier_") || value(e, "script_type").starts_with("zbarrier_");
			}

			bool is_door(const entity& e)
			{
				return e.is("targetname", "zombie_door") || e.is("targetname", "zombie_debris");
			}

			entity make_struct(const std::string& targetname, const position& origin, const float yaw)
			{
				entity e{};
				e.set("classname", "script_struct");
				e.set("targetname", targetname);
				e.set("origin", text(origin));
				e.set("angles", yaw_text(yaw));
				return e;
			}

			entity make_interaction(const std::string& name, const position& origin, const float yaw)
			{
				auto e = make_struct("interaction", origin, yaw);
				e.set("script_noteworthy", name);
				return e;
			}

			const entity* find_target(const std::vector<entity>& ents, const entity& e)
			{
				const auto* target = e.get("target");
				const auto found = target ? std::ranges::find_if(ents, [&](const entity& o) { return o.is("targetname", *target); }) : ents.end();
				return found == ents.end() ? nullptr : &*found;
			}

			void convert_volumes(std::vector<entity>& ents, std::unordered_set<std::string>& spawners)
			{
				const auto volumes = zone_volumes(ents);
				auto k = 0u;
				for (auto& e : ents)
				{
					if (!is_zone_volume(e))
					{
						continue;
					}
					e.set("script_linkname", volumes[k++].name);
					e.set("targetname", "spawn_volume");
					e.erase("script_noteworthy");
					if (const auto* target = e.get("target"))
					{
						spawners.insert(*target);
					}
				}
				ZONETOOL_INFO("zombies: %u zone volumes", k);
			}

			void convert_spawners(std::vector<entity>& ents, const std::unordered_set<std::string>& spawners, const std::vector<window>& holes)
			{
				std::unordered_set<std::string> window_ids;
				for (const auto& hole : holes)
				{
					window_ids.insert(hole.id);
				}
				std::map<std::string, unsigned int> kinds;
				std::vector<entity> added;
				for (auto& e : ents)
				{
					const auto riser = e.is("script_noteworthy", "riser_location");
					if (!e.is("classname", "script_struct") || !spawners.contains(value(e, "targetname"))
						|| (!riser && !e.is("script_noteworthy", "spawn_location")))
					{
						continue;
					}
					const auto at_window = window_ids.contains(value(e, "script_string"));
					e.set("script_noteworthy", "static");
					if (riser)
					{
						e.set("script_animation", "spawn_ground");
						e.set("script_parameters", at_window ? "ground_spawn" : "ground_spawn_no_boards");
					}
					else if (!at_window)
					{
						e.set("script_parameters", "no_boards");
					}
					if (!e.get("angles"))
					{
						e.set("angles", "0 0 0");
					}
					if (riser && !at_window)
					{
						added.push_back(make_struct("dog_spawner", vec3(e.get("origin")), yaw_of(e)));
					}
					kinds[(riser ? "rising"s : "standing"s) + (at_window ? " at a window" : "")]++;
				}
				std::ranges::move(added, std::back_inserter(ents));
				for (const auto& [kind, count] : kinds)
				{
					ZONETOOL_INFO("zombies: %u spawners %s", count, kind.data());
				}
			}

			void convert_starts(std::vector<entity>& ents)
			{
				const entity* first = nullptr;
				std::vector<entity> idle_spots;
				for (auto& e : ents)
				{
					if (!e.is("classname", "script_struct"))
					{
						continue;
					}
					if (e.is("targetname", "initial_spawn_points"))
					{
						e.set("targetname", "default_player_start");
						if (!e.get("angles"))
						{
							e.set("angles", "0 0 0");
						}
						first = first ? first : &e;
					}
					else if (e.is("targetname", "player_respawn_point"))
					{
						e.set("targetname", "player_respawn_loc");
						idle_spots.push_back(make_struct("zombie_idle_spot", vec3(e.get("origin")), yaw_of(e)));
					}
				}
				if (!first || !first->get("origin"))
				{
					throw std::runtime_error("map entities: no BO3 initial spawn point for the CP player starts");
				}
				entity intermission{};
				intermission.set("classname", "mp_global_intermission");
				intermission.set("origin", text(offset(vec3(first->get("origin")), 0.0f, { 0.0f, 0.0f, 64.0f })));
				intermission.set("angles", *first->get("angles"));
				ents.push_back(std::move(intermission));
				std::ranges::move(idle_spots, std::back_inserter(ents));
			}

			void add_windows(std::vector<entity>& ents, const std::vector<window>& holes, std::vector<scriptable>& scriptables)
			{
				for (auto i = 0u; i < holes.size(); i++)
				{
					const auto& hole = holes[i];
					const auto name = std::format("t7_window_{}", i);
					const auto at = [&](const float x, const float y, const float z)
					{
						return offset(hole.origin, hole.yaw, { x, y, z });
					};
					auto entrance = make_struct("window_entrance", at(0.0f, 0.0f, 40.0f), hole.yaw);
					entrance.set("target", name);
					ents.push_back(std::move(entrance));
					ents.push_back(make_struct(name, at(0.0f, 32.0f, 40.0f), hole.yaw));
					ents.push_back(make_struct(name, at(0.0f, -32.0f, 40.0f), hole.yaw));
					auto repair = make_interaction("secure_window", at(40.0f, 0.0f, 52.0f), hole.yaw + 180.0f);
					repair.set("target", name + "_repair");
					ents.push_back(std::move(repair));
					ents.push_back(make_struct(name + "_repair", at(30.0f, 0.0f, 44.0f), hole.yaw));
					scriptables.push_back({ &boards, name, "", at(19.5f, 4.0f, 0.0f), { 0.0f, hole.yaw + 180.0f, 0.0f } });
				}
				ZONETOOL_INFO("zombies: %zu windows with boards", holes.size());
			}

			void convert_doors(std::vector<entity>& ents, const std::vector<zone_link>& links)
			{
				std::vector<entity> interactions;
				std::set<std::string> groups;
				for (auto& e : ents)
				{
					if (!is_door(e) || !e.get("target"))
					{
						continue;
					}
					const auto name = "t7_door_" + value(e, "zombie_cost");
					const auto link = std::ranges::find(links, value(e, "script_flag"), &zone_link::flag);
					if (link == links.end())
					{
						ZONETOOL_WARNING("zombies: door \"%s\" opens no zone", value(e, "target").data());
					}
					auto interaction = make_interaction(name, vec3(e.get("origin")), 0.0f);
					interaction.set("target", *e.get("target"));
					interaction.set("script_area", link == links.end() ? "none" : link->from);
					interactions.push_back(std::move(interaction));
					groups.insert(*e.get("target"));
					if (e.is("script_noteworthy", "electric_buyable_door"))
					{
						e.set("script_parameters", "t7_power_" + value(e, "script_int"));
					}
					e.set("targetname", "door_buy");
					e.set("script_noteworthy", name);
				}
				for (auto& e : ents)
				{
					if (!groups.contains(value(e, "targetname")))
					{
						continue;
					}
					if (e.is("script_string", "rotate"))
					{
						e.set("script_parameters", value(e, "script_angles"));
					}
					if (e.is("classname", "script_brushmodel"))
					{
						e.set("spawnflags", "1"); // disconnectpaths needs it (0x140B49475)
					}
				}
				std::ranges::move(interactions, std::back_inserter(ents));
				ZONETOOL_INFO("zombies: %zu door groups", groups.size());
			}

			void convert_perks(std::vector<entity>& ents)
			{
				std::vector<entity> added;
				for (auto& e : ents)
				{
					if (!e.is("targetname", "zm_perk_machine") || !e.is("classname", "script_struct"))
					{
						continue;
					}
					const auto known = std::ranges::find_if(perks, [&](const perk& p) { return e.is("script_noteworthy", p.bo3); });
					if (known == std::end(perks))
					{
						ZONETOOL_WARNING("zombies: IW7 has no perk for \"%s\"", value(e, "script_noteworthy").data());
						continue;
					}
					const auto origin = vec3(e.get("origin"));
					const auto* spot = find_target(ents, e);
					const auto front = spot ? vec3(spot->get("origin")) : offset(origin, yaw_of(e), { 0.0f, -1.0f, 0.0f });
					const auto facing = std::atan2(front[1] - origin[1], front[0] - origin[0]) * 180.0f / std::numbers::pi_v<float>;
					const auto power = "t7_power_" + value(e, "script_int");

					auto interaction = make_interaction(known->iw7, offset(origin, facing, { 36.0f, 0.0f, 32.0f }), facing + 180.0f);
					interaction.set("script_parameters", "requires_power");
					interaction.set("script_area", power);
					added.push_back(std::move(interaction));

					const auto model = value(e, "model");
					if (!model.empty() && find_asset<XModel>(ASSET_TYPE_XMODEL, model.data()))
					{
						entity machine{};
						machine.set("classname", "script_model");
						machine.set("targetname", "t7_perk_machine");
						machine.set("script_noteworthy", known->iw7);
						machine.set("script_area", power);
						machine.set("model", xmodel::iw7_name(model.data()));
						machine.set("origin", text(origin));
						machine.set("angles", yaw_text(yaw_of(e)));
						added.push_back(std::move(machine));
					}
				}
				std::ranges::move(added, std::back_inserter(ents));
			}

			void convert_power(std::vector<entity>& ents)
			{
				std::set<std::string> handles;
				for (auto& e : ents)
				{
					if (!e.is("targetname", "use_elec_switch"))
					{
						continue;
					}
					auto generator = make_interaction("generator", vec3(e.get("origin")), 0.0f);
					generator.set("script_parameters", "t7_power_" + value(e, "script_int"));
					if (const auto* target = e.get("target"))
					{
						generator.set("target", *target);
						handles.insert(*target);
					}
					e = std::move(generator);
				}
				for (auto& e : ents)
				{
					if (e.is("classname", "script_model") && handles.contains(value(e, "targetname")))
					{
						e.set("script_noteworthy", "-pitch");
					}
				}
			}

			void convert_boxes(std::vector<entity>& ents, std::vector<scriptable>& scriptables)
			{
				std::vector<entity> added;
				for (const auto& e : ents)
				{
					const auto name = value(e, "script_noteworthy");
					if (!is_zbarrier(e) || !name.ends_with("_zbarrier"))
					{
						continue;
					}
					const auto chest = name.substr(0, name.size() - "_zbarrier"s.size());
					const auto use = std::ranges::find_if(ents, [&](const entity& o)
					{
						return o.is("targetname", "treasure_chest_use") && o.is("script_noteworthy", chest);
					});
					const auto origin = vec3(e.get("origin"));
					auto yaw = yaw_of(e);
					if (use != ents.end())
					{
						const auto front = vec3(use->get("origin"));
						if (std::hypot(front[0] - origin[0], front[1] - origin[1]) > 4.0f)
						{
							const auto facing = std::atan2(front[1] - origin[1], front[0] - origin[0]) * 180.0f / std::numbers::pi_v<float>;
							yaw += 5.0f * std::round((facing - yaw) / 5.0f);
						}
					}
					scriptables.push_back({ &wheel, "t7_" + chest, "magic_wheel", origin, { 0.0f, yaw, 0.0f } });
					auto spinner = make_struct("t7_" + chest + "_spinner", offset(origin, yaw, { 8.0f, 0.0f, 55.4f }), yaw + 90.0f);
					spinner.set("script_noteworthy", "spinner");
					spinner.set("model", "zmb_magic_wheel_spinner");
					added.push_back(std::move(spinner));
					added.push_back(make_struct("wheel_fx_spot", offset(origin, yaw, { 22.0f, 0.0f, 55.0f }), yaw + 90.0f));
					entity broken{};
					broken.set("classname", "script_origin");
					broken.set("script_noteworthy", "out_of_order");
					broken.set("origin", text(offset(origin, yaw, { 13.0f, 0.0f, 37.0f })));
					added.push_back(std::move(broken));
				}
				ZONETOOL_INFO("zombies: %zu magic wheels", added.size() / 3);
				std::ranges::move(added, std::back_inserter(ents));
			}

			void convert_upgrade_machine(std::vector<entity>& ents, std::vector<scriptable>& scriptables)
			{
				const auto machine = std::ranges::find_if(ents, [](const entity& e) { return e.is("targetname", "zm_pack_a_punch"); });
				if (machine == ents.end())
				{
					ZONETOOL_WARNING("zombies: the map has no Pack-a-Punch machine");
					return;
				}
				const auto origin = vec3(machine->get("origin"));
				const auto yaw = yaw_of(*machine);
				ents.erase(machine);
				std::erase_if(ents, [&](const entity& e)
				{
					return e.is("classname", "script_model") && distance(vec3(e.get("origin")), origin) < 8.0f;
				});
				scriptables.push_back({ &upgrade_machine, "pap_machine", "", origin, { 0.0f, yaw, 0.0f } });
				auto interaction = make_interaction("weapon_upgrade", offset(origin, yaw, { -4.0f, 27.5f, 37.5f }), yaw - 90.0f);
				interaction.set("target", "t7_upgrade_gun");
				ents.push_back(std::move(interaction));
				auto gun = make_struct("t7_upgrade_gun", offset(origin, yaw, { -6.0f, -4.5f, 51.5f }), yaw + 180.0f);
				gun.set("model", "weapon_e_ak47_rare_wm");
				ents.push_back(std::move(gun));
			}

			void convert_wall_guns(std::vector<entity>& ents)
			{
				auto count = 0u;
				std::vector<position> placed;
				for (auto& e : ents)
				{
					if (!e.is("targetname", "weapon_upgrade") || !e.get("zombie_weapon_upgrade"))
					{
						continue;
					}
					const auto bo3 = value(e, "zombie_weapon_upgrade");
					const auto gun = std::ranges::find_if(wall_guns, [&](const wall_gun& g) { return bo3 == g.bo3; });
					if (gun == std::end(wall_guns))
					{
						ZONETOOL_WARNING("zombies: IW7 has no wall gun for \"%s\"", bo3.data());
						continue;
					}
					auto origin = vec3(e.get("origin"));
					auto angles = vec3(e.get("angles"));
					const auto model = std::ranges::find_if(ents, [&](const entity& o)
					{
						return o.is("targetname", "wallbuy_model") && o.is("script_noteworthy", bo3) && distance(vec3(o.get("origin")), origin) < 64.0f;
					});
					if (model != ents.end())
					{
						origin = vec3(model->get("origin"));
						angles = vec3(model->get("angles"));
						angles[2] -= 90.0f * std::round(angles[2] / 90.0f);
						placed.push_back(origin);
					}
					auto interaction = make_interaction(gun->iw7, origin, 0.0f);
					interaction.set("angles", text(angles));
					interaction.set("name", "wall_buy");
					interaction.set("radius", "256");
					e = std::move(interaction);
					count++;
				}
				std::erase_if(ents, [&](const entity& e)
				{
					return e.is("targetname", "wallbuy_model") && std::ranges::any_of(placed, [&](const position& at)
					{
						return distance(vec3(e.get("origin")), at) < 1.0f;
					});
				});
				ZONETOOL_INFO("zombies: %u wall guns", count);
			}
		}

		position vec3(const std::string* text)
		{
			position v{};
			if (text)
			{
				std::istringstream in(*text);
				in >> v[0] >> v[1] >> v[2];
			}
			return v;
		}

		position offset(const position& origin, const float yaw, const position& local)
		{
			const auto radians = yaw * std::numbers::pi_v<float> / 180.0f;
			const auto c = std::cos(radians);
			const auto s = std::sin(radians);
			return { origin[0] + local[0] * c - local[1] * s, origin[1] + local[0] * s + local[1] * c, origin[2] + local[2] };
		}

		std::vector<zone_volume> zone_volumes(const std::vector<entity>& ents)
		{
			std::vector<zone_volume> volumes;
			std::unordered_map<std::string, unsigned int> uses;
			for (const auto& e : ents)
			{
				if (!is_zone_volume(e))
				{
					continue;
				}
				const auto zone = value(e, "targetname");
				if (zone.empty())
				{
					throw std::runtime_error("map entities: a BO3 zone volume without a targetname");
				}
				const auto use = ++uses[zone];
				volumes.push_back({ use == 1 ? zone : std::format("{}_v{}", zone, use), zone });
			}
			return volumes;
		}

		std::vector<window> windows(const std::vector<entity>& ents)
		{
			std::vector<window> out;
			for (const auto& e : ents)
			{
				if (!e.is("targetname", "exterior_goal"))
				{
					continue;
				}
				const auto* target = e.get("target");
				const auto barrier = std::ranges::find_if(ents, [&](const entity& o)
				{
					return target && o.is("targetname", *target) && is_zbarrier(o);
				});
				if (barrier == ents.end())
				{
					continue;
				}
				const auto goal = vec3(e.get("origin"));
				auto origin = vec3(barrier->get("origin"));
				origin[2] = goal[2] - 31.0f;
				out.push_back({ origin, yaw_of(e), value(e, "script_string") });
			}
			return out;
		}

		std::vector<zone_link> zone_links(const std::vector<entity>& ents, const std::string& t7_map)
		{
			const auto* script = find_asset<ScriptParseTree>(ASSET_TYPE_SCRIPTPARSETREE, ("scripts/zm/" + t7_map + ".gsc").data());
			if (!script || !script->buffer)
			{
				ZONETOOL_WARNING("zombies: the zone has no script \"scripts/zm/%s.gsc\", the doors open no zones", t7_map.data());
				return {};
			}
			const std::string_view code(reinterpret_cast<const char*>(script->buffer), script->len);
			const auto read = [&]<typename T>(const std::size_t at, T value)
			{
				if (at + sizeof(T) <= code.size())
				{
					std::memcpy(&value, code.data() + at, sizeof(T));
				}
				return value;
			};
			const auto header = code.find("\x80GSC\r\n");
			if (header == std::string_view::npos)
			{
				throw std::runtime_error("the BO3 script \"" + t7_map + "\" has no GSC header");
			}

			std::unordered_map<std::uint32_t, std::string> strings;
			auto at = header + read(header + 0x18, 0u);
			const auto count = read(header + 0x38, std::uint16_t{});
			for (auto i = 0u; i < count; i++)
			{
				const auto text_at = header + read(at, 0u);
				const auto uses = read(at + 4, std::uint8_t{});
				at += 8;
				const auto text = text_at < code.size() ? std::string(code.data() + text_at) : std::string{};
				for (auto k = 0u; k < uses; k++, at += 4)
				{
					strings[read(at, 0u)] = text;
				}
			}

			std::unordered_set<std::string> zones;
			for (const auto& e : ents)
			{
				if (is_zone_volume(e))
				{
					zones.insert(value(e, "targetname"));
				}
			}

			std::vector<std::pair<std::uint32_t, std::string>> flags(strings.begin(), strings.end());
			std::ranges::sort(flags);
			std::vector<zone_link> links;
			for (const auto& [address, flag] : flags) // zone_a, zone_b and the flag are pushed in reverse
			{
				const auto to = strings.find(address + 8);
				const auto from = strings.find(address + 16);
				if (to != strings.end() && from != strings.end() && zones.contains(to->second) && zones.contains(from->second) && !zones.contains(flag))
				{
					links.push_back({ from->second, to->second, flag });
				}
			}
			ZONETOOL_INFO("zombies: %zu zone links in the BO3 script", links.size());
			return links;
		}

		std::vector<const XModel*> models(const std::vector<entity>& ents)
		{
			std::vector<const XModel*> out;
			for (const auto& e : ents)
			{
				auto name = value(e, "model");
				if (!e.is("targetname", "zm_perk_machine") || !name.ends_with("_off"))
				{
					continue;
				}
				name.replace(name.size() - 4, 4, "_on");
				if (const auto* model = find_asset<XModel>(ASSET_TYPE_XMODEL, name.data()))
				{
					out.push_back(model);
				}
			}
			return out;
		}

		std::vector<entity> use_triggers(const std::vector<entity>& ents, const std::size_t trigger_model)
		{
			const auto start = std::ranges::find_if(ents, [](const entity& e) { return e.is("targetname", "initial_spawn_points"); });
			const auto origin = start != ents.end() ? vec3(start->get("origin")) : position{};
			std::vector<entity> out(4); // one per player, IW7 script moves them (cp_interaction.gsc)
			for (auto& e : out)
			{
				e.set("classname", "trigger_use");
				e.set("targetname", "player_use_trigger");
				e.set("model", "?" + std::to_string(trigger_model));
				e.set("origin", text(origin));
			}
			return out;
		}

		std::vector<scriptable> convert(std::vector<entity>& ents, const std::string& t7_map)
		{
			std::vector<scriptable> scriptables;
			const auto holes = windows(ents);
			const auto links = zone_links(ents, t7_map);
			std::unordered_set<std::string> spawners;
			convert_volumes(ents, spawners);
			convert_spawners(ents, spawners, holes);
			convert_starts(ents);
			convert_doors(ents, links);
			convert_perks(ents);
			convert_power(ents);
			convert_boxes(ents, scriptables);
			convert_upgrade_machine(ents, scriptables);
			convert_wall_guns(ents);
			add_windows(ents, holes, scriptables);
			for (auto& e : ents)
			{
				if (const auto* text = e.get("script_string"); text && !e.get("script_parameters")) // script_string has no token
				{
					e.set("script_parameters", *text);
				}
			}
			return scriptables;
		}
	}
}
