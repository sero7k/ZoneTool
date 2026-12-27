#include <std_include.hpp>
#include "include.hpp"
#include "zombies_level.hpp"

#include "assets/sound.hpp"
#include "assets/xmodel.hpp"
#include "map_common.hpp"
#include "zombies_ents.hpp"

#include <iw7/assets/impactfx.hpp>
#include <iw7/assets/stringtable.hpp>
#include <iw7/common/level_builder.hpp>
#include <iw7/zone/loader.hpp>
#include <utils/io.hpp>
#include <utils/string.hpp>

namespace zonetool::t7
{
	namespace converter::iw7::zombies_level
	{
		namespace
		{
			using map_entities::entity;

			const char* level_script()
			{
				return R"(
on_player_connect( player )
{
    player.num_tickets = 0;
    player scripts\cp\zombies\zombies_wor::wor_init();

    if ( player scripts\cp\utility::isplayingsolo() || level.only_one_player )
        player setclientomnvar( "zombie_afterlife_self_revive_count", 3 );
    else
        player setclientomnvar( "zombie_afterlife_self_revive_count", 1 );

    player thread scripts\cp\zombies\zombie_afterlife_arcade::update_player_revives_every_ten_waves( player );
}

use_stock_voices()
{
    while ( !isdefined( level.vo_table ) )
        wait 0.05;

    level.vo_table = "cp/cp_zmb_vo_table.csv";
    level thread scripts\cp\cp_vo::parse_vo_table();
}

name_volumes()
{
    foreach ( volume in getentarray( "spawn_volume", "targetname" ) )
        volume.basename = volume.script_linkname;
}

pre_game()
{
    if ( !isdefined( level.agent_funcs ) )
        level.agent_funcs = [];

    wait 0.2;
    scripts\engine\utility::flag_set( "zombie_drop_powerups" );
    scripts\engine\utility::flag_set( "pillage_enabled" );

    if ( isdefined( level.t7_first_wheel ) )
    {
        area = scripts\cp\zombies\interaction_magicwheel::get_area( level.t7_first_wheel );

        if ( isdefined( area ) )
            scripts\cp\zombies\interaction_magicwheel::set_magic_wheel_starting_location( area );
    }

    scripts\engine\utility::flag_set( "pre_game_over" );
}

zone_volumes( name )
{
    if ( isdefined( level.t7_zone_volumes[name] ) )
        return level.t7_zone_volumes[name];

    return [];
}

connect_volumes( from, to )
{
    foreach ( a in from )
    {
        foreach ( b in to )
        {
            if ( a != b )
                scripts\cp\zombies\zombies_spawning::update_volume_adjacency_by_name( a, b );
        }
    }
}

activate_zone( name )
{
    volumes = zone_volumes( name );
    connect_volumes( volumes, volumes );

    foreach ( volume in volumes )
        scripts\cp\zombies\zombies_spawning::activate_volume_by_name( volume );
}

connect_zones( a, b )
{
    connect_volumes( zone_volumes( a ), zone_volumes( b ) );
    connect_volumes( zone_volumes( b ), zone_volumes( a ) );
    activate_zone( a );
    activate_zone( b );
}

zone_of_volume( name )
{
    foreach ( zone, volumes in level.t7_zone_volumes )
    {
        if ( scripts\engine\utility::array_contains( volumes, name ) )
            return zone;
    }

    return undefined;
}

watch_zones()
{
    while ( !scripts\engine\utility::flag_exist( "init_spawn_volumes_done" ) )
        wait 0.05;

    scripts\engine\utility::flag_wait( "init_spawn_volumes_done" );
    level.initial_active_volumes = [];
    starts = scripts\engine\utility::getstructarray( "default_player_start", "targetname" );

    foreach ( name, volume in level.spawn_volume_array )
    {
        if ( !ispointinvolume( starts[0].origin + ( 0, 0, 32 ), volume ) )
            continue;

        zone = zone_of_volume( name );

        if ( isdefined( zone ) )
            level.initial_active_volumes = scripts\engine\utility::array_combine( level.initial_active_volumes, zone_volumes( zone ) );
    }

    connect_volumes( level.initial_active_volumes, level.initial_active_volumes );

    while ( !isdefined( level.players ) || level.players.size == 0 )
        wait 1;

    wait 20;

    for (;;)
    {
        foreach ( player in level.players )
        {
            if ( !isalive( player ) || scripts\cp\zombies\zombie_afterlife_arcade::is_in_afterlife_arcade( player ) )
                continue;

            foreach ( name, volume in level.spawn_volume_array )
            {
                if ( scripts\engine\utility::is_true( volume.active ) || !ispointinvolume( player.origin + ( 0, 0, 32 ), volume ) )
                    continue;

                zone = zone_of_volume( name );

                if ( isdefined( zone ) )
                    activate_zone( zone );
            }
        }

        wait 1;
    }
}

init_doors()
{
    foreach ( trigger in getentarray( "door_buy", "targetname" ) )
    {
        foreach ( part in getentarray( trigger.target, "targetname" ) )
        {
            if ( part.classname == "script_brushmodel" && !scripts\engine\utility::is_true( part.t7_closed ) )
            {
                part.t7_closed = 1;
                part disconnectpaths();
            }
        }

        if ( isdefined( trigger.script_parameters ) && issubstr( trigger.script_parameters, "t7_power_" ) )
            trigger thread wait_for_door_power();
    }
}

wait_for_door_power()
{
    self endon( "death" );
    self scripts\engine\utility::trigger_off();
    scripts\engine\utility::flag_wait( self.script_parameters + " power_on" );
    self scripts\engine\utility::trigger_on();
}

open_door( struct, player )
{
    if ( scripts\engine\utility::is_true( level.t7_open_doors[struct.target] ) )
        return;

    level.t7_open_doors[struct.target] = 1;
    playsoundatpos( struct.origin, "zmb_clear_barricade" );

    foreach ( part in getentarray( struct.target, "targetname" ) )
        part thread open_door_part();

    if ( isdefined( level.t7_door_zones[struct.target] ) )
    {
        foreach ( link in level.t7_door_zones[struct.target] )
        {
            connect_zones( link[0], link[1] );
            wait 0.05;
        }
    }
}

open_door_part()
{
    if ( self.classname == "script_brushmodel" )
    {
        self connectpaths();
        self notsolid();
        self hide();
        return;
    }

    if ( self.classname != "script_model" )
        return;

    self notsolid();

    if ( isdefined( self.script_parameters ) )
    {
        angles = strtok( self.script_parameters, " " );

        if ( angles.size == 3 )
        {
            self rotateto( ( float( angles[0] ), float( angles[1] ), float( angles[2] ) ), 1 );
            return;
        }
    }

    self movez( 128, 1.5, 0.5, 0 );
    wait 1.5;
    self delete();
}

watch_power()
{
    foreach ( power in level.t7_powers )
        scripts\engine\utility::flag_init( power + " power_on" );

    while ( !isdefined( level.generators ) )
        wait 0.05;

    wait 0.5;

    foreach ( generator in level.generators )
    {
        if ( isdefined( generator.handle ) || !isdefined( generator.target ) )
            continue;

        foreach ( ent in getentarray( generator.target, "targetname" ) )
        {
            if ( ent.classname == "script_model" )
                generator.handle = ent;
        }
    }

    foreach ( power in level.t7_powers )
        scripts\engine\utility::flag_wait( power + " power_on" );

    if ( scripts\engine\utility::flag_exist( "power_on" ) )
        scripts\engine\utility::flag_set( "power_on" );

    level notify( "power_on" );
}

init_perk_machines()
{
    while ( !scripts\engine\utility::flag_exist( "init_interaction_done" ) )
        wait 0.05;

    scripts\engine\utility::flag_wait( "init_interaction_done" );

    foreach ( machine in getentarray( "t7_perk_machine", "targetname" ) )
    {
        struct = scripts\engine\utility::getclosest( machine.origin, scripts\engine\utility::getstructarray( machine.script_noteworthy, "script_noteworthy" ) );

        if ( isdefined( struct ) )
            struct.perk_machine_top = machine;

        if ( machine.script_noteworthy == "perk_machine_revive" )
            place_revive_sound( machine.origin + ( 0, 0, 50 ) );

        machine thread turn_on_perk_machine();
    }
}

place_revive_sound( origin )
{
    if ( !isdefined( level.ambient_sound_queue ) )
        return;

    foreach ( sound in level.ambient_sound_queue )
    {
        if ( !isdefined( sound.play_origin ) )
            sound.play_origin = origin;
    }
}

init_no_portals()
{
    level.end_portal_name = "main_street";
    level.fast_travel_spots = [];

    foreach ( flag in [ "fast_travel_init_done", "disable_portals", "pap_portal_used" ] )
        scripts\engine\utility::flag_init( flag );

    scripts\engine\utility::flag_set( "fast_travel_init_done" );
}

turn_on_perk_machine()
{
    scripts\engine\utility::flag_wait( self.script_area + " power_on" );

    if ( isdefined( level.t7_powered_models[self.model] ) )
        self setmodel( level.t7_powered_models[self.model] );
}

register_interactions()
{
    scripts\cp\maps\cp_zmb\cp_zmb_interactions::register_interactions();

    if ( scripts\engine\utility::getstructarray( "fast_travel", "script_noteworthy" ).size == 0 )
        level.interactions["fast_travel"].init_func = ::init_no_portals;

    foreach ( cost in level.t7_door_costs )
    {
        name = "t7_door_" + cost;
        level.interaction_hintstrings[name] = &"CP_ZMB_INTERACTIONS_PURCHASE_AREA";
        scripts\cp\cp_interaction::register_interaction( name, "door_buy", 1, undefined, ::open_door, cost );
    }

    if ( !isdefined( level.interactions["iw7_crdb_zm"] ) )
    {
        scripts\cp\zombies\coop_wall_buys::create_default_struct( 42, "iw7_crdb_zm", scripts\cp\utility::getrawbaseweaponname( "iw7_crdb_zm" ), "wall", "" );
        level.interaction_hintstrings["iw7_crdb_zm"] = &"CP_ZMB_INTERACTIONS_BUY_WEAPON";
        scripts\cp\cp_interaction::register_interaction( "iw7_crdb_zm", "wall_buy", 1, scripts\cp\zombies\coop_wall_buys::get_wall_buy_hint_func, scripts\cp\zombies\coop_wall_buys::interaction_purchase_weapon, 1250 );
    }

    foreach ( struct in scripts\engine\utility::getstructarray( "interaction", "targetname" ) )
    {
        if ( isdefined( struct.script_area ) && issubstr( struct.script_area, "t7_power_" ) )
            struct.power_area = struct.script_area;
    }
}
)";
			}

			std::string value(const entity& e, const char* key)
			{
				const auto* v = e.get(key);
				return v ? *v : std::string{};
			}

			std::string quoted_list(const auto& values)
			{
				std::string out;
				for (const auto& v : values)
				{
					out += std::format("{}\"{}\"", out.empty() ? "" : ", ", v);
				}
				return "[ " + out + " ]";
			}

			std::string zone_table(const std::vector<entity>& ents)
			{
				std::map<std::string, std::vector<std::string>> zones;
				for (const auto& volume : zombies_ents::zone_volumes(ents))
				{
					zones[volume.zone].push_back(volume.name);
				}
				std::string out;
				for (const auto& [zone, volumes] : zones)
				{
					out += std::format("    level.t7_zone_volumes[\"{}\"] = {};\n", zone, quoted_list(volumes));
				}
				return out;
			}

			std::string door_table(const std::vector<entity>& ents, const std::string& t7_map)
			{
				const auto links = zombies_ents::zone_links(ents, t7_map);
				std::map<std::string, std::set<std::pair<std::string, std::string>>> doors;
				std::set<std::string> costs;
				for (const auto& e : ents)
				{
					if ((!e.is("targetname", "zombie_door") && !e.is("targetname", "zombie_debris")) || !e.get("target"))
					{
						continue;
					}
					costs.insert(value(e, "zombie_cost"));
					for (const auto& link : links)
					{
						if (e.is("script_flag", link.flag))
						{
							doors[value(e, "target")].emplace(link.from, link.to);
						}
					}
				}
				std::string out;
				for (const auto& [group, zones] : doors)
				{
					std::string pairs;
					for (const auto& [from, to] : zones)
					{
						pairs += std::format("{}[ \"{}\", \"{}\" ]", pairs.empty() ? "" : ", ", from, to);
					}
					out += std::format("    level.t7_door_zones[\"{}\"] = [ {} ];\n", group, pairs);
				}
				std::string list;
				for (const auto& cost : costs)
				{
					list += (list.empty() ? "" : ", ") + cost;
				}
				return out + "    level.t7_door_costs = [ " + list + " ];\n";
			}

			std::string machine_table(const std::vector<entity>& ents)
			{
				std::set<std::string> powers;
				for (const auto& e : ents)
				{
					if (e.is("targetname", "use_elec_switch"))
					{
						powers.insert("t7_power_" + value(e, "script_int"));
					}
				}
				auto out = "    level.t7_powers = " + quoted_list(powers) + ";\n";
				for (const auto* model : zombies_ents::models(ents))
				{
					const std::string on = model->name;
					const auto off = on.substr(0, on.size() - 3) + "_off";
					out += std::format("    level.t7_powered_models[\"{}\"] = \"{}\";\n", xmodel::iw7_name(off.data()), xmodel::iw7_name(on.data()));
				}
				const auto wheel = std::ranges::find_if(ents, [](const entity& e) { return e.is("script_noteworthy", "start_chest_zbarrier"); });
				if (wheel != ents.end())
				{
					const auto at = zombies_ents::vec3(wheel->get("origin"));
					out += std::format("    level.t7_first_wheel = spawnstruct();\n    level.t7_first_wheel.origin = ( {}, {}, {} );\n", at[0], at[1], at[2]);
				}
				return out;
			}
		}

		std::string main_body()
		{
			std::string body = R"(    scripts\cp\maps\cp_zmb\cp_zmb::registerscriptedagents();
    setdvar( "sm_sunSampleSizeNear", 0.6 );
    setdvar( "player_limitedMovementLeftStickInputScale", 0 );
    init_tables();
    scripts\cp\utility::coop_mode_enable( [ "portal" ] );
    level.avoidance_radius = 15;
    level.suicider_avoidance_radius = 40;
    level.use_adjacent_volumes = 1;
    scripts\mp\agents\c6\c6_agent::registerscriptedagent();
    scripts\mp\agents\zombie_cop\zombie_cop::zombie_cop_init();
    scripts\mp\agents\zombie_clown\zombie_clown::zombie_clown_init();
    level.disable_zombie_exo_abilities = 1;
    level.power_up_table = "cp/zombies/cp_zmb_loot.csv";
    level.tutorial_message_table = "cp/zombies/cp_zmb_tutorial.csv";
    level.coop_weapontable = "cp/cp_weapontable.csv";
    level.custom_onplayerconnect_func = ::on_player_connect;
    level.custom_onspawnplayer_func = scripts\cp\maps\cp_zmb\cp_zmb::cp_zmb_onplayerspawned;
    level.should_drop_pillage = scripts\cp\maps\cp_zmb\cp_zmb::cp_zmb_should_drop_pillage;
    level.magic_wheel_spin_hint = &"CP_ZMB_INTERACTIONS_SPIN_WHEEL";
    level.reboard_barriers_hint = &"CP_ZMB_INTERACTIONS_SECURE_WINDOW";
    scripts\cp\cp_weapon_autosentry::init();
    scripts\cp\cp_weapon_medusa::init();
    scripts\cp\crafted_trap_electric::init();
    scripts\cp\crafted_trap_boombox::init();
    scripts\cp\crafted_trap_revocator::init();
    scripts\cp\maps\cp_zmb\cp_zmb_fx::main();

    if ( level.createfx_enabled )
        return;

    level.custom_pillageinitfunc = scripts\cp\maps\cp_zmb\cp_zmb::cp_zmb_pillage_init;
    level.challenge_registration_func = scripts\cp\maps\cp_zmb\cp_zmb_challenges::register_default_challenges;
    level.challenge_scalar_func = scripts\cp\maps\cp_zmb\cp_zmb_challenges::challenge_scalar_func;
    level.custom_death_challenge_func = scripts\cp\maps\cp_zmb\cp_zmb_challenges::default_death_challenge_func;
    level.custom_playerdamage_challenge_func = scripts\cp\maps\cp_zmb\cp_zmb_challenges::default_playerdamage_challenge_func;
    level.scriptablestatefunc = scripts\cp\zombies\zombie_scriptable_states::applyzombiescriptablestate;
    level.laststand_enter_levelspecificaction = scripts\cp\maps\cp_zmb\cp_zmb::zmb_last_stand_handler;
    level.map_interaction_func = ::register_interactions;
    level.wait_for_interaction_func = scripts\cp\maps\cp_zmb\cp_zmb_interactions::zmb_wait_for_interaction_triggered;
    level.player_interaction_monitor = scripts\cp\maps\cp_zmb\cp_zmb_interactions::zmb_player_interaction_monitor;
    level.char_intro_gesture = scripts\cp\maps\cp_zmb\cp_zmb::play_char_intro_gesture;
    level.force_song_func = scripts\cp\zombies\zombie_jukebox::force_song;
    level.drop_max_ammo_func = scripts\cp\loot::drop_loot;
    level.update_player_tickets_func = scripts\cp\zombies\arcade_game_utility::update_player_tickets_earned;
    level.wave_complete_dialogues_func = scripts\cp\zombies\zombies_spawning::wave_complete_dialogues;
    level.cac_vo_male = scripts\engine\utility::array_randomize( [ "p1_", "p3_" ] );
    level.cac_vo_female = [ "p2_" ];
    level thread scripts\cp\maps\cp_zmb\cp_zmb_vo::zmb_vo_init();
    level thread use_stock_voices();
    scripts\cp\cp_challenge::init_coop_challenge();
    level.crafting_table = "scripts/cp/maps/cp_zmb/cp_zmb_crafting.csv";
    level.weapon_rank_event_table = "scripts/cp/maps/cp_zmb/cp_zmb_weaponrank_event.csv";
    level.additional_laststand_weapon_exclusion = [];
    level.last_stand_weapons = [ "iw7_g18_zm", "iw7_mag_zm", "iw7_g18_zmr", "iw7_g18_zml", "iw7_g18c_zm", "iw7_revolver_zm", "iw7_revolver_zmr", "iw7_revolver_zmr_explosive", "iw7_revolver_zml", "iw7_revolver_zml_single", "iw7_emc_zm", "iw7_emc_zmr", "iw7_emc_zmr_burst", "iw7_emc_zml", "iw7_emc_zml_spread", "iw7_nrg_zm", "iw7_nrg_zmr", "iw7_nrg_zmr_smart", "iw7_nrg_zml", "iw7_nrg_zml_charge" ];
    level.alt_mode_weapons_allowed = [ "iw7_g18_zm", "iw7_g18_zmr" ];
    scripts\cp\powers\coop_armageddon::init_armageddon();
    scripts\cp\maps\cp_zmb\cp_zmb_player_character_setup::init_player_characters();
    scripts\cp\maps\cp_zmb\cp_zmb::setup_generic_zombie_model_list();
    level thread scripts\cp\maps\cp_zmb\cp_zmb::agent_definition_override();
    level thread scripts\cp\maps\cp_zmb\cp_zmb::setup_pap_camos();
    setminimap( "", 3072, 3072, -3072, -3072 );
    scripts\engine\utility::flag_init( "team_doors_initialized" );
    scripts\engine\utility::flag_set( "team_doors_initialized" );
    level thread watch_power();
    level thread watch_zones();
    level thread init_doors();
    level thread init_perk_machines();
    name_volumes();
    level thread pre_game();
)";
			return body;
		}

		std::string functions(const std::vector<entity>& ents, const std::string& t7_map)
		{
			auto out = "\ninit_tables()\n{\n    level.t7_zone_volumes = [];\n    level.t7_door_zones = [];\n    level.t7_open_doors = [];\n"
				"    level.t7_powered_models = [];\n"s;
			out += zone_table(ents) + door_table(ents, t7_map) + machine_table(ents) + "}\n";
			return out + level_script();
		}

		std::vector<std::string> dump_map_script(const std::string& map)
		{
			const auto* path = option("map_script");
			if (!path || !*path)
			{
				return {};
			}
			std::string source;
			if (!utils::io::read_file(path, &source))
			{
				throw std::runtime_error("the map script \""s + path + "\" could not be read");
			}

			static const std::regex played(R"re((playloopsound|playsound\w*|playlocalsound)\( "([^"]+)")re");
			std::map<std::string, std::string> renamed;
			for (std::sregex_iterator found(source.begin(), source.end(), played), end; found != end; ++found)
			{
				const auto alias = (*found)[2].str();
				if (const auto sound = sound::use(alias, (*found)[1] == "playloopsound"); sound && sound->name != alias)
				{
					renamed[alias] = sound->name;
				}
			}
			for (const auto& [from, to] : renamed)
			{
				source = utils::string::replace(source, "\"" + from + "\"", "\"" + to + "\"");
			}
			const auto script = std::format("scripts/cp/maps/{}/{}_events", map, map);
			zonetool::iw7::level_builder::dump_script(script, source);
			return { "scriptfile," + script };
		}

		void dump_base(const std::string& map)
		{
			filesystem::file file(map + ".base");
			file.open("wb");
			const auto text = "// IW7 zombies zones: weapons, AI, scripts\r\ncp_zmb\r\n"s;
			file.write(text.data(), text.size(), 1);
			file.close();
		}

		namespace
		{
			std::filesystem::path language_zone(const std::string& name)
			{
				for (const auto& folder : std::filesystem::directory_iterator(iw7_folder() / "zone"))
				{
					if (!folder.is_directory())
					{
						continue;
					}
					for (const auto& entry : std::filesystem::directory_iterator(folder))
					{
						const auto file = entry.path().filename().string();
						if (file.ends_with("_" + name + ".ff") && !file.ends_with("_patch_" + name + ".ff"))
						{
							return entry.path();
						}
					}
				}
				throw std::runtime_error("the IW7 folder has no language zone " + name);
			}
		}

		std::vector<std::string> dump_hud_tables(const std::string& map)
		{
			const std::map<std::string, std::string> names =
			{
				{"cp/zombies/cp_zmb_loot.csv", "cp/zombies/" + map + "_loot.csv"},
				{"cp/zombies/cp_zmb_challenges.csv", "cp/zombies/" + map + "_challenges.csv"},
				{"cp/zombies/cp_zmb_playercash_images.csv", "cp/zombies/" + map + "_playercash_images.csv"},
				{"scripts/cp/maps/cp_zmb/cp_zmb_crafting.csv", "scripts/cp/maps/" + map + "/" + map + "_crafting.csv"},
			};

			std::vector<std::string> rows;
			for (const auto& path : {iw7_folder() / "zone" / "patch_cp_zmb.ff", language_zone("code_post_gfx")})
			{
				const auto database = db_create();
				db_scope _(*database);
				const auto zone = zonetool::iw7::load_zone(path);
				for (const auto& asset : zone->assets)
				{
					if (asset.referenced || asset.type != zonetool::iw7::ASSET_TYPE_STRINGTABLE)
					{
						continue;
					}
					auto table = *static_cast<const zonetool::iw7::StringTable*>(asset.header);
					if (const auto name = names.find(table.name); name != names.end())
					{
						table.name = name->second.data();
						zonetool::iw7::string_table::dump(&table);
						rows.emplace_back("stringtable," + name->second);
					}
				}
			}
			if (rows.size() != names.size())
			{
				throw std::runtime_error("the IW7 zones do not hold every table of the zombies HUD");
			}
			return rows;
		}

		std::vector<std::string> dump_impact_effects(const std::string& map)
		{
			const auto zone_path = iw7_folder() / "zone" / "cp_zmb.ff";
			const auto signature = std::format("cp_zmb {}\n", std::filesystem::file_size(zone_path));
			const auto cache_path = filesystem::get_cache_path("iw7_cp_zmb_impactfx.txt");
			const auto table_path = filesystem::get_dump_path() + "impactfx\\" + map + ".json";

			std::string data;
			if (utils::io::read_file(cache_path, &data) && data.starts_with(signature))
			{
				data.erase(0, signature.size());
				utils::io::write_file(table_path, data);
			}
			else
			{
				const auto database = db_create();
				db_scope _(*database);
				const auto zone = zonetool::iw7::load_zone(zone_path);
				for (const auto& asset : zone->assets)
				{
					if (!asset.referenced && asset.type == zonetool::iw7::ASSET_TYPE_IMPACT_FX)
					{
						auto table = *static_cast<const zonetool::iw7::FxImpactTable*>(asset.header);
						table.name = map.data();
						zonetool::iw7::impact_fx::dump(&table);
					}
				}
				if (!utils::io::read_file(table_path, &data))
				{
					throw std::runtime_error("the IW7 zone cp_zmb does not hold the impact effects");
				}
				utils::io::write_file(cache_path, signature + data);
			}

			for (const auto& entry : json::parse(data))
			{
				for (const auto& effects : entry)
				{
					for (const auto& effect : effects)
					{
						if (!effect.is_null())
						{
							map::reference_stock_asset(effect["type"] == zonetool::iw7::FX_COMBINED_VFX ? "vfx" : "fx", effect["fx"]);
						}
					}
				}
			}
			return {"impactfx," + map};
		}
	}
}
