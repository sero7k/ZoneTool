#pragma once
#include "clipmap.hpp"
#include "mapents.hpp"
#include "scene_props.hpp"
#include "train.hpp"

namespace zonetool::t9::converter::t7::script
{
	void dump(const std::vector<clipmap::ladder>& ladders, const std::map<std::string, int>& flag_rings, const std::string& end_camera,
		bool has_vehicles, const train::scripts& train, const scene_props::event_script& event, const std::vector<mapents::zip_line>& zip_lines,
		const std::vector<std::string>& scripts, const std::string& shared_script, const std::string& map_name);
	std::string write_shared(const std::string& name, const std::string& source); // server and client
	std::string dump_healing(const std::string& weapon_name, std::int32_t heal_time);
}
