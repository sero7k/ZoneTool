#include <std_include.hpp>
#include "../include.hpp"
#include "map_rules.hpp"

#include <t9/zone/loader.hpp>

namespace zonetool::t9::converter::t7::map_rules
{
	namespace
	{
		const std::unordered_map<std::string, std::vector<prop_group>> map_groups // from the T9 map scripts
		{
			{
				"mp_nuketown6",
				{
					{"nt6_xmas_props", ""},
					{"nt6_xmas_props_no_zm", ""},
					{"nt6_halloween_props", ""},
					{"nt6_halloween_props_no_zm", ""},
					{"nt6_onslaught_props", ""},
					{"jack_in_box_1_clip", ""},
					{"dom_bounds", "dom sd"},
				},
			},
			{
				"mp_raid_rm",
				{
					{"dom_bounds", "tdm conf dm ctf koth oic shrp gun"},
				},
			},
			{
				"mp_drivein_rm",
				{
					{"sd_table", "tdm dm dom ctf koth conf gun ball escort prop sas infect oic shrp"},
				},
			},
			{
				"mp_black_sea",
				{
					{"12v12_bounds", "ctf"},
					{"pole_turret", "ctf"},
					{"zipline_flags", "ctf"},
					{"6v6_bounds", "tdm dm dom koth conf gun ball escort prop sas infect oic shrp sd dem"},
					{"magicbox_zbarrier", ""},
					{"sv_holdout_aetherfungus", ""},
					{"defend_corpses_1", ""},
					{"defend_corpses_2", ""},
					{"defend_corpses_3", ""},
					{"hvt_mechz_corpses", ""},
					{"hvt_mimic_corpses", ""},
					{"hvt_raz_corpses", ""},
					{"hvt_steiner_corpses", ""},
					{"payload_teleport_corpses", ""},
					{"payload_noteleport_corpses", ""},
					{"retrieval_corpses", ""},
					{"secure_corpses", ""},
					{"hordehunt_corpses_1", ""},
					{"hordehunt_corpses_2", ""},
					{"hordehunt_corpses_3", ""},
					{"fishing_setup", ""},
				},
			},
		};

		const std::unordered_map<std::string, std::vector<disabled_zone>> map_disabled_zones // from the T9 map scripts
		{
			{"mp_village_rm", {{{-843, -1039, 120}, 50, 100}}},
			{"mp_raid_rm", {{{2645, 1883, 100}, 50, 50}, {{2417, 2117, 100}, 50, 50}, {{2067, 2119, 100}, 50, 50}, {{1835, 1886, 100}, 50, 50}}},
			{"mp_hijacked_rm", {{{395, 185, 28}, 55, 300}}},
			{"mp_express_rm", {{{1248, 1658, -30}, 50, 150}, {{1296, 1708, -30}, 50, 150}}},
		};

		const std::unordered_map<std::string, scene_event> map_scene_events // from the T9 map scripts
		{
			{
				"mp_jungle_rm",
				{
					{
						"p8_fxanim_mp_jun_napalm_drop_bundle",
						"p8_fxanim_mp_seaside_parrots_orange_flock_01_bundle",
						"p8_fxanim_mp_seaside_parrots_orange_flock_02_bundle",
						"p8_fxanim_mp_seaside_parrots_scarlet_flock_01_bundle",
						"p8_fxanim_mp_seaside_parrots_scarlet_flock_02_bundle",
						"p8_fxanim_mp_seaside_parrots_yellow_flock_01_bundle",
						"p8_fxanim_mp_seaside_parrots_yellow_flock_02_bundle",
					},
					"napalm_rumble",
				},
			},
		};

		const std::unordered_map<std::string, std::vector<out_of_bounds_area>> map_out_of_bounds_areas // from the T9 map scripts
		{
			{"mp_nuketown6", {{{-735, 1592, -50}, 200, 200}}},
			{"mp_raid_rm", {{{1030, 4860, 54}, 50, 50}}},
		};

		const std::unordered_map<std::string, std::vector<script_clip>> map_script_clips // from the T9 map scripts
		{
			{"mp_nuketown6", {{"collision_clip_wall_64x64x10", {-729.0f, 643.0f, -36.0f}, {0.0f, 340.0f, -90.0f}}}},
			{
				"mp_raid_rm",
				{
					{"collision_bullet_wall_256x256x10", {2396.0f, 3464.0f, 124.0f}, {0.0f, 0.0f, 0.0f}},
					{"collision_bullet_wall_256x256x10", {2396.0f, 3680.0f, 124.0f}, {0.0f, 0.0f, 0.0f}},
					{"collision_bullet_wall_256x256x10", {2520.0f, 3804.0f, 124.0f}, {0.0f, 90.0f, 0.0f}},
					{"collision_bullet_wall_256x256x10", {2616.0f, 3804.0f, 124.0f}, {0.0f, 90.0f, 0.0f}},
				},
			},
			{
				"mp_hijacked_rm",
				{
					{"collision_clip_wall_128x128x10", {869.0f, 204.0f, -44.0f}, {0.0f, 0.0f, 0.0f}},
					{"collision_clip_wall_128x128x10", {869.0f, 360.0f, -44.0f}, {0.0f, 0.0f, 0.0f}},
					{"collision_clip_wall_128x128x10", {-1245.0f, 266.0f, -108.0f}, {0.0f, 0.0f, 0.0f}},
					{"collision_clip_wall_128x128x10", {-1245.0f, 110.0f, -108.0f}, {0.0f, 0.0f, 0.0f}},
				},
			},
		};

		const std::unordered_map<std::string, std::unordered_set<std::string>> map_started_exploders // from the T9 map scripts
		{
			{"mp_black_sea", {"fxexp_main_ship_oil_fire_level"}},
		};

		const std::unordered_map<std::string, moved_spawn> map_moved_spawns // from the T9 map scripts
		{
			{"mp_village_rm", {"1251 -1009 8", "1287 -955 68", "0 105 0"}},
		};

		const scene_event* event = nullptr;
		const moved_spawn* spawn = nullptr;
		const std::vector<prop_group>* groups = nullptr;
		std::vector<script_clip> clips;
		std::unordered_map<std::uint32_t, const prop_group*> model_groups;

		bool is_same_name(const char* text, const std::string& name) // some script strings are scrambled, their length is not
		{
			const auto* bytes = reinterpret_cast<const std::uint8_t*>(text);
			if (!bytes || bytes[0] < 0x80 || bytes[2] != name.size() + 1)
			{
				return text && text == name;
			}

			const std::string_view value(text + 3);
			return value == name || std::ranges::any_of(value, [](const char c) { return c < ' ' || c > '~'; });
		}
	}

	void set_map(const std::string& map_name, const GfxWorld* world)
	{
		const auto found = map_groups.find(map_name);
		groups = found != map_groups.end() ? &found->second : nullptr;
		const auto found_event = map_scene_events.find(map_name);
		event = found_event != map_scene_events.end() ? &found_event->second : nullptr;
		const auto moved = map_moved_spawns.find(map_name);
		spawn = moved != map_moved_spawns.end() ? &moved->second : nullptr;
		const auto found_clips = map_script_clips.find(map_name);
		clips = found_clips != map_script_clips.end() ? found_clips->second : std::vector<script_clip>{};
		model_groups.clear();
		for (auto i = 0ull; world && world->draw.namedValues.values && i < world->draw.namedValues.count; i++)
		{
			const auto& entry = world->draw.namedValues.values[i];
			const auto* group = find_group(entry.name);
			ZONETOOL_INFO("map \"%s\": %llu static models of the group \"%s\"%s", map_name.data(), entry.values.count, group ? group->name.data() : "?",
				!group ? "" : group->modes.empty() ? " are left out" : " depend on the game mode");
			for (auto k = 0ull; group && entry.values.values && k < entry.values.count; k++)
			{
				model_groups[entry.values.values[k]] = group;
			}
		}
	}

	const prop_group* find_group(const scr_string_t name)
	{
		const auto* text = groups && name ? zonetool::t9::get_script_string(name) : nullptr;
		const auto found = text ? std::ranges::find_if(*groups, [text](const prop_group& group) { return is_same_name(text, group.name); }) : std::vector<prop_group>::const_iterator{};
		return text && found != groups->end() ? &*found : nullptr;
	}

	const prop_group* find_model_group(const static_model_instance& model)
	{
		const auto found = model_groups.find(model.index);
		return found != model_groups.end() ? found->second : nullptr;
	}

	bool is_removed(const std::string_view targetname)
	{
		return groups && std::ranges::any_of(*groups, [targetname](const prop_group& group) { return group.modes.empty() && group.name == targetname; });
	}

	const moved_spawn* find_moved_spawn(const std::string_view origin)
	{
		return spawn && spawn->origin == origin ? spawn : nullptr;
	}

	std::vector<prop_group> find_used_groups()
	{
		std::vector<prop_group> used;
		std::ranges::copy_if(groups ? *groups : std::vector<prop_group>{}, std::back_inserter(used), [](const prop_group& group) { return !group.modes.empty(); });
		return used;
	}

	std::vector<disabled_zone> find_disabled_zones(const std::string& map_name)
	{
		const auto found = map_disabled_zones.find(map_name);
		return found != map_disabled_zones.end() ? found->second : std::vector<disabled_zone>{};
	}

	std::vector<out_of_bounds_area> find_out_of_bounds_areas(const std::string& map_name)
	{
		const auto found = map_out_of_bounds_areas.find(map_name);
		return found != map_out_of_bounds_areas.end() ? found->second : std::vector<out_of_bounds_area>{};
	}

	bool is_started_exploder(const std::string& map_name, const std::string& exploder)
	{
		const auto found = map_started_exploders.find(map_name);
		return found != map_started_exploders.end() && found->second.contains(exploder);
	}

	const scene_event* find_scene_event()
	{
		return event;
	}

	bool is_event_scene(const std::string_view bundle)
	{
		return event && std::ranges::any_of(event->bundles, [bundle](const std::string& name) { return xhash_name(xhash_from_name(name)) == bundle; });
	}

	std::vector<script_clip> find_script_clips()
	{
		return clips;
	}

	std::vector<static_model_instance> read_static_models(const Districts* asset)
	{
		auto models = zonetool::t9::read_static_models(asset);
		std::erase_if(models, [](const static_model_instance& model)
		{
			const auto* group = find_model_group(model);
			return group && group->modes.empty();
		});

		return models;
	}
}
