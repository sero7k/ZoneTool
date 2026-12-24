#pragma once
#include "../include.hpp"

#include <t9/assets/gfxworld.hpp>

namespace zonetool::t9::converter::t7::map_rules
{
	struct prop_group // static models, volume decals and entities of one target name
	{
		std::string name;
		std::string modes; // the T9 map script shows it in these game modes only, empty for events that BO3 does not have
	};

	struct disabled_zone // players inside do not hold the hardpoint
	{
		std::array<int, 3> origin;
		int radius;
		int height;
	};

	struct scene_event // scenes that the T9 map script starts in the first round
	{
		std::vector<std::string> bundles; // they wait in their first shot and play the second one when the match starts
		std::string rumble;
	};

	struct out_of_bounds_area
	{
		std::array<int, 3> origin;
		int radius;
		int height;
	};

	struct script_clip // collision model that the T9 map script spawns
	{
		std::string model;
		std::array<float, 3> origin;
		std::array<float, 3> angles;
	};

	struct moved_spawn
	{
		std::string origin;
		std::string new_origin;
		std::string new_angles;
	};

	void set_map(const std::string& map_name, const GfxWorld* world);
	const prop_group* find_group(scr_string_t name);
	const prop_group* find_model_group(const static_model_instance& model);
	bool is_removed(std::string_view targetname);
	const moved_spawn* find_moved_spawn(std::string_view origin);
	std::vector<prop_group> find_used_groups();
	std::vector<disabled_zone> find_disabled_zones(const std::string& map_name);
	std::vector<out_of_bounds_area> find_out_of_bounds_areas(const std::string& map_name);
	bool is_started_exploder(const std::string& map_name, const std::string& exploder);
	const scene_event* find_scene_event();
	bool is_event_scene(std::string_view bundle);
	std::vector<script_clip> find_script_clips();
	std::vector<static_model_instance> read_static_models(const Districts* asset);
}
