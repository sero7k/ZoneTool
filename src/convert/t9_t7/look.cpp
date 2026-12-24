#include <std_include.hpp>

#include "include.hpp"
#include "look.hpp"

#include <utils/flags.hpp>

namespace zonetool::t9::converter::t7
{
	namespace
	{
		look_settings read_settings()
		{
			look_settings settings;
			const std::pair<std::string_view, float*> fields[] =
			{
				{"sky_red", &settings.sky_light[0]},
				{"sky_green", &settings.sky_light[1]},
				{"sky_blue", &settings.sky_light[2]},
				{"haze_red", &settings.sky_haze[0]},
				{"haze_green", &settings.sky_haze[1]},
				{"haze_blue", &settings.sky_haze[2]},
				{"clear_red", &settings.sky_clear[0]},
				{"clear_green", &settings.sky_clear[1]},
				{"clear_blue", &settings.sky_clear[2]},
				{"sky_white", &settings.sky_white},
				{"sun_glow", &settings.sun_glow},
				{"sun_red", &settings.sun_light[0]},
				{"sun_green", &settings.sun_light[1]},
				{"sun_blue", &settings.sun_light[2]},
				{"direct_light", &settings.direct_light},
				{"exposure", &settings.exposure},
				{"shade", &settings.shade},
				{"shade_limit", &settings.shade_limit},
				{"sun_haze", &settings.sun_haze},
				{"highlight_knee", &settings.highlight_knee},
				{"highlight_range", &settings.highlight_range},
				{"mist", &settings.mist},
				{"mist_light", &settings.mist_light},
				{"leaf_light", &settings.leaf_light},
				{"leaf_shadow_offset", &settings.leaf_shadow_offset},
				{"effect_glow", &settings.effect_glow},
				{"effect_flash", &settings.effect_flash},
				{"lens_flare", &settings.lens_flare},
			};

			for (const auto& entry : utils::string::split(utils::flags::get_flag("look").value_or(""), ','))
			{
				if (entry.empty())
				{
					continue;
				}

				const auto separator = entry.find('=');
				const auto field = std::ranges::find(fields, std::string_view(entry).substr(0, separator), &std::pair<std::string_view, float*>::first);
				if (separator == std::string::npos || field == std::end(fields))
				{
					throw std::runtime_error(std::format("unknown look setting \"{}\"", entry));
				}

				*field->second = std::stof(entry.substr(separator + 1));
				ZONETOOL_INFO("look: %s", entry.data());
			}

			return settings;
		}
	}

	const look_settings& get_look()
	{
		static const auto settings = read_settings();
		return settings;
	}
}
