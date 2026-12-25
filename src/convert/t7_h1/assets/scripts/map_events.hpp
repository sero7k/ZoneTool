#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::scripts::map_events
{
	using vec3 = std::array<float, 3>;

	struct script_model
	{
		std::string name;
		vec3 origin;
		vec3 angles;
	};

	struct script_trigger
	{
		vec3 origin;
		float radius;
		float height;
	};

	struct trigger_sound
	{
		std::string targetname;
		std::string alias;
		float wait;
	};

	struct events // what the BO3 scripts of the map do with fixed values
	{
		std::vector<script_model> models;
		std::vector<script_model> clips; // spawncollision
		std::vector<script_trigger> kill_triggers;
		std::vector<script_trigger> out_of_bounds;
		std::vector<trigger_sound> sounds;
		std::set<std::string> exploders;
	};

	const events& get(const map_source& source); // read once
	bool starts_scenes(const map_source& source);
	void report(const map_source& source); // warns about each event without a conversion
	void clear();
}
