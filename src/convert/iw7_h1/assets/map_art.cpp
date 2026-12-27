#include <std_include.hpp>

#include "../include.hpp"
#include "map_art.hpp"
#include "clipmap.hpp"
#include "color_grading.hpp"

#include <utils/string.hpp>

namespace zonetool::iw7::converter::h1::map_art
{
	namespace
	{
		using vision::vec3;

		constexpr std::pair<std::string_view, std::string_view> stock_lightset_rows[]
		{
			{"sunenable", "1"},
			{"sunshadowscale", "1"},
			{"spotlimit", "4"},
			{"qualityspotshadow", "1"},
			{"usedsuncascadecount", "3"},
			{"sunfilterradius", "0.2"},
			{"spotfilterradius", "1.5"},
			{"specularcolorscale", "1"},
			{"diffusecolorscale", "1"},
			{"tonemapblend", "1"},
			{"aodiminish", "1"},
			{"ssaopower", "12"},
			{"ssaominstrengthdepth", "25"},
			{"ssaomaxstrengthdepth", "40"},
			{"hemiaostrength", "0.5"},
			{"hemiaopower", "1"},
			{"hemiaorejectionfalloff", "0.5"},
			{"mdao", "1"},
			{"mdaocapsulestrength", "1"},
			{"mdaovolumestrength", "1"},
			{"ssaowidth", "36"},
			{"ssaogapfalloff", "0.25"},
			{"ssaogradientfalloff", "0.05"},
			{"tessellationfactor", "60"},
			{"tessellationcutoffdistance", "960"},
			{"tessellationcutofffalloff", "320"},
			{"ssaomode", "1"},
			{"ssaofadedepth", "2500"},
			{"ssaorejectdepth", "2500"},
		};

		constexpr std::string_view untimed_lightset_rows[]
		{
			"sunenable", "spotlimit", "qualityspotshadow", "usedsuncascadecount", "veil", "tonemap", "tonemapauto", "tonemapblend",
			"tonemaplockautoexposureadjust", "mdao", "ssaomode",
		};

		std::string format_number(const float value)
		{
			auto text = std::format("{:.6f}", value);
			text.erase(text.find_last_not_of('0') + 1);
			if (text.ends_with('.'))
			{
				text.pop_back();
			}

			return text;
		}

		vec3 make_increasing(const vec3& values) // IW7 0x140E3DD10
		{
			const auto high = std::max(values[2], values[0] + 0.000001f);
			const auto mid = std::min(std::max(values[1], values[0] + 0.0000005f), high - 0.0000005f);
			return {values[0], mid, high};
		}

		std::vector<std::pair<std::string_view, float>> convert_lightset(const vision::vision_set& source)
		{
			const auto& tonemap = source.tonemap;
			const auto curve_ev = make_increasing(tonemap.curve_ev);
			const auto curve_adjust = make_increasing(tonemap.curve_adjust);
			return
			{
				{"sunsamplesizenear", source.sun_sample_size_near},
				{"veil", tonemap.veil_strength > 0.0f ? 1.0f : 0.0f},
				{"veilstrength", tonemap.veil_strength},
				{"veilbackgroundstrength", 1.0f - tonemap.veil_strength},
				{"tonemap", tonemap.mode},
				{"tonemapauto", tonemap.automatic > 0.5f ? 1.0f : 0.0f},
				{"tonemaplockautoexposureadjust", tonemap.adjust_curve < 0.5f ? 1.0f : 0.0f},
				{"tonemapautoexposureadjust", tonemap.auto_exposure_adjust},
				{"tonemapexposure", tonemap.exposure},
				{"tonemapexposureadjust", tonemap.exposure_adjust},
				{"tonemapmaxexposure", tonemap.max_exposure},
				{"tonemapadaptspeed", tonemap.adapt_speed},
				{"tonemapdarkev", curve_ev[0]},
				{"tonemapmidev", curve_ev[1]},
				{"tonemaplightev", curve_ev[2]},
				{"tonemapdarkexposureadjust", curve_adjust[0]},
				{"tonemapmidexposureadjust", curve_adjust[1]},
				{"tonemaplightexposureadjust", curve_adjust[2]},
				{"tonemapminexposureadjust", tonemap.min_adjust},
				{"tonemapmaxexposureadjust", tonemap.max_adjust},
				{"tonemapwhite", tonemap.white},
				{"tonemapshoulder", std::min(tonemap.shoulder, 0.9999f)},
				{"tonemapcrossover", tonemap.crossover},
				{"tonemaptoe", std::min(tonemap.toe, 0.9999f)},
				{"tonemapblack", tonemap.black},
				{"ssaostrength", 0.45f * source.ssao_strength},
				{"mdaooccluderculldistance", source.mdao_cull_distance},
				{"mdaooccluderfadeoutstartdistance", source.mdao_fadeout_distance},
			};
		}

		std::string make_lightsets(const std::vector<map_vision>& visions)
		{
			std::string names = "name";
			std::vector<std::vector<std::pair<std::string_view, float>>> lightsets;
			for (const auto& vision : visions)
			{
				names += "," + vision.name;
				lightsets.emplace_back(convert_lightset(vision.values));
			}

			auto csv = names + "\n";
			const auto add_time_row = [&](const std::string_view key)
			{
				if (std::ranges::contains(untimed_lightset_rows, key))
				{
					return;
				}

				csv += std::format("{}_time", key);
				for (const auto& vision : visions)
				{
					csv += "," + format_number(vision.blend_time);
				}

				csv += "\n";
			};

			for (const auto& [key, value] : stock_lightset_rows)
			{
				csv += key;
				for (std::size_t i = 0; i < visions.size(); i++)
				{
					csv += std::format(",{}", value);
				}

				csv += "\n";
				add_time_row(key);
			}

			for (std::size_t row = 0; row < lightsets.front().size(); row++)
			{
				const auto key = lightsets.front()[row].first;
				csv += key;
				for (const auto& lightset : lightsets)
				{
					csv += "," + format_number(lightset[row].second);
				}

				csv += "\n";
				add_time_row(key);
			}

			return csv;
		}

		float scene_unit(const std::string& map)
		{
			const auto* asset = static_cast<const clipMap_t*>(db_find_asset(ASSET_TYPE_CLIPMAP, std::format("maps/mp/{}.d3dbsp", map).data()));
			return clipmap::get_radiometric_scale(asset, 0);
		}

		std::string make_fog_entry(const std::string& name, const vision::fog_set& fog, const float unit)
		{
			const auto falloff = [](const float density)
			{
				return std::max(std::numbers::ln2_v<float> / std::clamp(density, 1.0f, 70000.0f) - 0.00001f, 0.0000000001f); // IW7 0x140E606B0
			};
			const auto exposure_value = [&](const float intensity)
			{
				return 2.84f + std::log2(intensity / unit);
			};

			const auto density = falloff(fog.density);
			const auto color = fog.color_intensity > 0.0f ? fog.color : vec3{};
			const auto sun_color = fog.sun_color_intensity > 0.0f ? fog.sun_color : vec3{};
			const std::pair<std::string_view, std::string> fields[]
			{
				{"startDist", format_number(fog.start_distance)},
				{"halfwayDist", format_number(std::numbers::ln2_v<float> / density)},
				{"red", format_number(color[0])},
				{"green", format_number(color[1])},
				{"blue", format_number(color[2])},
				{"HDRColorIntensity", format_number(exposure_value(fog.color_intensity > 0.0f ? fog.color_intensity : 1.0f))},
				{"maxOpacity", format_number(fog.max_opacity)},
				{"transitionTime", "0"},
				{"sunFogEnabled", "1"},
				{"sunRed", format_number(sun_color[0])},
				{"sunGreen", format_number(sun_color[1])},
				{"sunBlue", format_number(sun_color[2])},
				{"HDRSunColorIntensity", format_number(exposure_value(fog.sun_color_intensity > 0.0f ? fog.sun_color_intensity : 1.0f))},
				{"sunDir", std::format("( {}, {}, {} )", format_number(fog.sun_direction[0]), format_number(fog.sun_direction[1]),
					format_number(fog.sun_direction[2]))},
				{"sunBeginFadeAngle", format_number(fog.sun_begin_angle)},
				{"sunEndFadeAngle", format_number(fog.sun_end_angle)},
				{"normalFogScale", format_number(falloff(fog.sun_density) / density)},
				{"skyFogIntensity", format_number(fog.sky_intensity)},
				{"skyFogMinAngle", format_number(fog.sky_min_angle)},
				{"skyFogMaxAngle", format_number(fog.sky_max_angle)},
			};

			auto entry = std::format("\tent = maps\\mp\\_art::create_vision_set_fog( \"{}\" );\n", name);
			for (const auto& [key, value] : fields)
			{
				entry += std::format("\tent.{} = {};\n", key, value);
			}

			return entry;
		}

		std::string make_fog_script(const std::string& map, const std::vector<map_vision>& visions)
		{
			const auto unit = scene_unit(map);
			std::string script = "main()\n{\n";
			for (const auto& vision : visions)
			{
				if (vision.fog == vision.name)
				{
					script += make_fog_entry(vision.fog, vision.values.fog, unit) + "\n";
				}
			}

			script += make_fog_entry("", visions.front().values.fog, unit);
			script += "}\n\nsetupfog()\n{\n}\n";
			if (script.size() > 0x8000)
			{
				ZONETOOL_WARNING("fog script: %zu bytes, the H1 parser holds 32768", script.size());
			}

			return script;
		}

		std::string make_art_script(const std::string& map)
		{
			return std::format("main()\n{{\n    level.tweakfile = 1;\n    maps\\createart\\{}_fog_hdr::setupfog();\n    visionsetnaked( \"{}\", 0 );\n}}\n", map, map);
		}

		std::string make_neutral_vision()
		{
			return
				"r_glow \"0\"\n"
				"r_glowRadius0 \"0\"\n"
				"r_glowBloomPinch \"0\"\n"
				"r_glowBloomCutoff \"0\"\n"
				"r_glowBloomDesaturation \"0\"\n"
				"r_glowBloomIntensity0 \"0\"\n"
				"r_glowUseAltCutoff \"0\"\n"
				"r_filmEnable \"0\"\n"
				"r_filmContrast \"1\"\n"
				"r_filmBrightness \"0\"\n"
				"r_filmDesaturation \"0\"\n"
				"r_filmDesaturationDark \"0\"\n"
				"r_filmInvert \"0\"\n"
				"r_filmLightTint \"1 1 1\"\n"
				"r_filmMediumTint \"1 1 1\"\n"
				"r_filmDarkTint \"1 1 1\"\n"
				"r_volumeLightScatter \"0\"\n"
				"r_unlitSurfaceHDRScalar \"1\"\n"
				"r_chromaticAberrationMode \"0\"\n";
		}

		void dump_rawfile(const std::string& name, const std::string& data)
		{
			write_file(name, data);
			add_csv_row("rawfile", name);
		}

		void add_trigger_visions(std::vector<map_vision>& visions, const ClientTriggers& triggers)
		{
			for (auto i = 0u; i < triggers.trigger.count; i++)
			{
				if (!(triggers.triggerType[i] & CLIENT_TRIGGER_VISIONSET) || triggers.visionSetTriggers[i] < 0)
				{
					continue;
				}

				const auto name = utils::string::to_lower(triggers.triggerString + triggers.visionSetTriggers[i]);
				const auto known = std::ranges::find(visions, name == filesystem::get_fastfile() ? get_map_name() : name, &map_vision::name);
				if (known != visions.end())
				{
					known->blend_time = std::max(known->blend_time, triggers.scriptDelay[i]);
					continue;
				}

				if (const auto values = vision::find(name))
				{
					visions.emplace_back(map_vision{name, *values, triggers.scriptDelay[i], name, "clut_" + name});
				}
			}
		}
	}

	std::vector<map_vision> map_visions()
	{
		const auto map = get_map_name();
		std::vector<map_vision> visions{{map, vision::map_vision(), 0.0f, map, "clut_" + map}};
		if (const auto* ents = static_cast<const MapEnts*>(db_find_asset(ASSET_TYPE_MAP_ENTS, std::format("maps/mp/{}.d3dbsp", filesystem::get_fastfile()).data())))
		{
			add_trigger_visions(visions, ents->clientTrigger);
		}

		for (auto& vision : visions)
		{
			visions.front().blend_time = std::max(visions.front().blend_time, vision.blend_time);
			vision.fog = std::ranges::find(visions, vision.values.fog, [](const map_vision& other) { return other.values.fog; })->name;
			vision.clut = "clut_" + std::ranges::find(visions, vision.values.grading, [](const map_vision& other) { return other.values.grading; })->name;
		}

		return visions;
	}

	void dump(const std::set<std::string>& script_visions)
	{
		const auto source_map = filesystem::get_fastfile();
		const auto map = get_map_name();
		const auto visions = map_visions();
		if (!vision::find(source_map))
		{
			ZONETOOL_WARNING("vision \"vision/%s.vision\" is not in the zone, the map uses the default values", source_map.data());
		}

		dump_rawfile(std::format("maps/createart/{}_art.gsc", map), make_art_script(map));
		dump_rawfile(std::format("maps/createart/{}_fog_hdr.gsc", map), make_fog_script(source_map, visions));
		for (const auto& vision : visions)
		{
			if (vision.fog == vision.name)
			{
				dump_rawfile(std::format("vision/{}.vision", vision.name), make_neutral_vision());
			}

			if (vision.clut == "clut_" + vision.name)
			{
				color_grading::dump(vision.clut, vision.values.grading);
			}
		}

		for (const auto& name : script_visions)
		{
			if (std::ranges::contains(visions, name, &map_vision::fog))
			{
				continue;
			}

			dump_rawfile(std::format("vision/{}.vision", name), make_neutral_vision());
			if (const auto values = vision::find(name); values && *values != visions.front().values)
			{
				ZONETOOL_WARNING("a map script sets the vision \"%s\", its exposure and colors are not converted", name.data());
			}
		}

		const auto lightsets = std::format("maps/createart/{}_lightsets_hdr.csv", map);
		write_file(lightsets, make_lightsets(visions));
		add_csv_row("stringtable", lightsets);
		ZONETOOL_INFO("map art: %zu visions of \"%s\"", visions.size(), map.data());
	}
}
