#pragma once
#include "clipmap.hpp"
#include "mapents.hpp"
#include "scene_props.hpp"
#include "train.hpp"

namespace zonetool::t9::converter::t7::script
{
	void dump(const std::vector<clipmap::ladder>& ladders, const std::map<std::string, int>& flag_rings, const std::string& end_camera,
		bool has_vehicles, const train::scripts& train, const scene_props::event_script& event, const std::vector<mapents::zip_line>& zip_lines, const std::string& map_name);
}
