#include <std_include.hpp>

#include "../include.hpp"
#include "vision.hpp"
#include "scriptfile.hpp"

#include <utils/string.hpp>

namespace zonetool::iw7::converter::h1::vision
{
	namespace
	{
		using key_values = std::unordered_map<std::string, std::string>;

		key_values read_keys(const std::string& source)
		{
			static const std::regex key_line(R"re(\s*(\w+)\s+"([^"]*)"\s*)re");

			key_values values;
			for (const auto& line : utils::string::split(source, '\n'))
			{
				std::smatch match;
				if (std::regex_match(line, match, key_line))
				{
					values[utils::string::to_lower(match[1].str())] = match[2].str();
				}
			}

			return values;
		}

		void read(const key_values& values, const char* key, float& result)
		{
			const auto value = values.find(key);
			if (value != values.end() && !value->second.empty())
			{
				result = std::strtof(value->second.data(), nullptr);
			}
		}

		void read(const key_values& values, const char* key, vec3& result)
		{
			const auto value = values.find(key);
			if (value == values.end())
			{
				return;
			}

			std::istringstream stream(value->second);
			vec3 parsed{};
			if (stream >> parsed[0] >> parsed[1] >> parsed[2])
			{
				result = parsed;
			}
		}

		void read(const key_values& values, const char* key, std::string& result)
		{
			if (const auto value = values.find(key); value != values.end())
			{
				result = value->second;
			}
		}

		void read(const key_values& values, tonemap_set& result)
		{
			read(values, "tonemapmode", result.mode);
			read(values, "tonemapauto", result.automatic);
			read(values, "tonemapautoexposureadjustcurve", result.adjust_curve);
			read(values, "tonemapexposure", result.exposure);
			read(values, "tonemapautoexposureadjust", result.auto_exposure_adjust);
			read(values, "tonemapmaxexposure", result.max_exposure);
			read(values, "tonemapexposureadjust", result.exposure_adjust);
			read(values, "tonemapadaptspeed", result.adapt_speed);
			read(values, "tonemapblackpoint", result.black);
			read(values, "tonemapwhitepoint", result.white);
			read(values, "tonemapcrossover", result.crossover);
			read(values, "tonemapshoulder", result.shoulder);
			read(values, "tonemaptoe", result.toe);
			read(values, "tonemapdarkev", result.curve_ev[0]);
			read(values, "tonemapmidev", result.curve_ev[1]);
			read(values, "tonemaplightev", result.curve_ev[2]);
			read(values, "tonemapdarkexposureadjust", result.curve_adjust[0]);
			read(values, "tonemapmidexposureadjust", result.curve_adjust[1]);
			read(values, "tonemaplightexposureadjust", result.curve_adjust[2]);
			read(values, "tonemapminexposureadjust", result.min_adjust);
			read(values, "tonemapmaxexposureadjust", result.max_adjust);
			read(values, "tonemapgrainstrength", result.grain_strength);
			read(values, "veilstrength", result.veil_strength);
		}

		void read(const key_values& values, const std::string& band, color_band& result)
		{
			read(values, ("lmh" + band + "scale").data(), result.scale);
			read(values, ("lmh" + band + "balance").data(), result.balance);
			read(values, ("lmh" + band + "saturation").data(), result.saturation);
		}

		void read(const key_values& values, grading_set& result)
		{
			read(values, "tonewhitepoint", result.white_point);
			read(values, "clut0image", result.tables[0]);
			read(values, "clut1image", result.tables[1]);
			read(values, "low", result.low);
			read(values, "mid", result.mid);
			read(values, "high", result.high);
			read(values, "colorizationsetcurvelowmin", result.low_min);
			read(values, "colorizationsetcurvelowmax", result.low_max);
			read(values, "colorizationsetcurvehighmin", result.high_min);
			read(values, "colorizationsetcurvehighmax", result.high_max);
			read(values, "colorizationsetcurvemidmidpoint", result.mid_midpoint);
			read(values, "colorizationsetcurvemidrange", result.mid_range);
			read(values, "colorizationsetcurvemidfalloff", result.mid_falloff);
			read(values, "lmhbalancepreservelum", result.preserve_luminance);
			read(values, "levelsinmin", result.levels_in_min);
			read(values, "levelsingamma", result.levels_in_gamma);
			read(values, "levelsinmax", result.levels_in_max);
			read(values, "levelsoutmin", result.levels_out_min);
			read(values, "levelsoutmax", result.levels_out_max);
		}

		void read(const key_values& values, fog_set& result)
		{
			read(values, "fogdensity", result.density);
			read(values, "fogstartdist", result.start_distance);
			read(values, "fogcolorintensity", result.color_intensity);
			read(values, "fogcolor", result.color);
			read(values, "fogmaxopacity", result.max_opacity);
			read(values, "fogsundensity", result.sun_density);
			read(values, "fogsuncolorintensity", result.sun_color_intensity);
			read(values, "fogsuncolor", result.sun_color);
			read(values, "fogsundir", result.sun_direction);
			read(values, "fogsunbeginfadeangle", result.sun_begin_angle);
			read(values, "fogsunendfadeangle", result.sun_end_angle);
			read(values, "fogskyintensity", result.sky_intensity);
			read(values, "fogskyminangle", result.sky_min_angle);
			read(values, "fogskymaxangle", result.sky_max_angle);
		}

		void read(const key_values& values, rim_light_set& result)
		{
			read(values, "r_rimlightscale", result.scale);
			read(values, "r_rimlightstartdistance", result.start_distance);
			read(values, "r_rimlightdistance", result.distance);
			read(values, "r_rimlightfill", result.fill);
		}

		void read(const key_values& values, dust_set& result)
		{
			read(values, "r_dustheading", result.heading);
			read(values, "r_dustpitch", result.pitch);
			read(values, "r_dusttiling", result.tiling);
			read(values, "r_dustintensity", result.intensity);
			read(values, "r_dustpowercurv", result.power);
			read(values, "r_dustsmoothmin", result.smooth_min);
			read(values, "r_dustsmoothmax", result.smooth_max);
		}
	}

	vision_set parse(const std::string& source)
	{
		const auto values = read_keys(source);
		vision_set result;
		read(values, result.tonemap);
		read(values, result.grading);
		read(values, result.fog);
		read(values, result.rim_light);
		read(values, result.dust);
		read(values, "r_ssaostrength", result.ssao_strength);
		read(values, "r_mdaoculldistance", result.mdao_cull_distance);
		read(values, "r_mdaofadeoutdistance", result.mdao_fadeout_distance);
		read(values, "sunshadowsamplesizenear", result.sun_sample_size_near);
		read(values, "r_hdrskyintensity", result.sky_intensity);
		read(values, "r_hdrskycolortint", result.sky_tint);
		read(values, "r_evcompbounds", result.exposure_bounds);
		read(values, "r_evcompgrayreference", result.gray_reference);
		return result;
	}

	std::optional<vision_set> find(const std::string& name)
	{
		const auto* asset = static_cast<const RawFile*>(db_find_asset(ASSET_TYPE_RAWFILE, std::format("vision/{}.vision", name).data()));
		if (!asset || !asset->buffer)
		{
			return {};
		}

		return parse(scriptfile::read_rawfile(asset));
	}

	vision_set map_vision()
	{
		return find(filesystem::get_fastfile()).value_or(vision_set{});
	}
}
