#pragma once

namespace zonetool::iw8::converter::iw9::scriptfile
{
	void add_loop_sound(const vec3_t& origin, std::string_view alias);
	void add_interval_sound(const vec3_t& origin, std::string_view alias, int delay_min_msec, int delay_max_msec);
	void add_ambient_element(std::string_view alias);
	void dump(ScriptFile* asset);
	void dump_generated_map_script();
}
