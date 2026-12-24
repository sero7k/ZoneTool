#pragma once

namespace zonetool::iw7::converter::h1::scriptfile
{
	struct sky_fog_params
	{
		bool enabled;
		std::array<float, 3> color;
		float color_intensity;
		bool sun_enabled;
		std::array<float, 3> sun_color;
		float sun_color_intensity;
		std::array<float, 3> sun_dir;
		float sun_begin_angle;
		float sun_end_angle;
		float sky_intensity;
		float sky_min_angle;
		float sky_max_angle;
	};

	void dump(ScriptFile* asset);
	void dump_rawfile(RawFile* asset);
	std::string read_rawfile(const RawFile* asset);
	std::set<std::string> script_models();
	std::array<float, 3> get_sky_color_scale();
	sky_fog_params get_sky_fog();
	void finish();
}
