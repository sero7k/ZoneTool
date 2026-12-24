#include <std_include.hpp>
#include "atmosphere.hpp"
#include "atmosphere/color_grading.hpp"
#include "atmosphere/fog.hpp"
#include "atmosphere/sky.hpp"

#include <iw7_h1/include.hpp>
#include <iw7_h1/assets/vision.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/exposure_zones.hpp>

namespace zonetool::t7::converter::h1::atmosphere
{
	namespace
	{
		namespace exposure_zones = zonetool::t7::converter::iw7::exposure_zones;
		namespace stage = zonetool::iw7::converter::h1;

		std::optional<light_settings> map_settings;

		constexpr auto exposure_blend_time = 0.5f;

		constexpr std::pair<std::string_view, float> common_settings[]
		{
			{"sunenable", 1.0f},
			{"sunshadowscale", 1.0f},
			{"spotlimit", 4.0f},
			{"qualityspotshadow", 1.0f},
			{"usedsuncascadecount", 3.0f},
			{"sunfilterradius", 0.2f},
			{"spotfilterradius", 1.5f},
			{"sunsamplesizenear", 0.25f},
			{"specularcolorscale", 1.0f},
			{"diffusecolorscale", 1.0f},
			{"aodiminish", 1.0f},
			{"ssaomode", 1.0f},
			{"ssaostrength", 0.45f},
			{"ssaopower", 12.0f},
			{"ssaominstrengthdepth", 25.0f},
			{"ssaomaxstrengthdepth", 40.0f},
			{"ssaowidth", 36.0f},
			{"ssaogapfalloff", 0.25f},
			{"ssaogradientfalloff", 0.05f},
			{"ssaofadedepth", 2500.0f},
			{"ssaorejectdepth", 2500.0f},
			{"hemiaostrength", 0.5f},
			{"hemiaopower", 1.0f},
			{"hemiaorejectionfalloff", 0.5f},
			{"mdao", 1.0f},
			{"mdaocapsulestrength", 1.0f},
			{"mdaovolumestrength", 1.0f},
			{"mdaooccluderculldistance", 1000.0f},
			{"mdaooccluderfadeoutstartdistance", 900.0f},
			{"tessellationfactor", 60.0f},
			{"tessellationcutoffdistance", 960.0f},
			{"tessellationcutofffalloff", 320.0f},
			{"veil", 1.0f},
			{"veilstrength", 0.04f},
			{"veilbackgroundstrength", 0.96f},
			{"tonemap", 2.0f},
			{"tonemapblend", 1.0f},
			{"tonemapautoexposureadjust", 0.0f},
			{"tonemapexposureadjust", 0.0f},
			{"tonemapwhite", 92.5391f}, // BO3 tone curve, 0.18 * exposure at 1
			{"tonemapcrossover", 0.2855f},
			{"tonemapshoulder", 0.7754f},
			{"tonemaptoe", 0.3688f},
			{"tonemapblack", 0.0f},
		};

		constexpr std::string_view untimed_settings[]
		{
			"sunenable", "spotlimit", "qualityspotshadow", "usedsuncascadecount", "veil", "tonemap", "tonemapauto", "tonemapblend",
			"tonemaplockautoexposureadjust", "mdao", "ssaomode",
		};

		struct lightset
		{
			std::string name;
			stage::vision::tonemap_set tonemap;
		};

		using setting_row = std::pair<std::string_view, std::function<float(const stage::vision::tonemap_set&)>>;

		const std::vector<setting_row>& exposure_settings()
		{
			using tonemap_set = stage::vision::tonemap_set;
			static const std::vector<setting_row> settings
			{
				{"tonemapauto", [](const tonemap_set& set) { return set.automatic > 0.5f ? 1.0f : 0.0f; }},
				{"tonemaplockautoexposureadjust", [](const tonemap_set& set) { return set.adjust_curve > 0.5f ? 0.0f : 1.0f; }},
				{"tonemapexposure", [](const tonemap_set& set) { return set.exposure; }},
				{"tonemapmaxexposure", [](const tonemap_set& set) { return set.max_exposure; }},
				{"tonemapadaptspeed", [](const tonemap_set& set) { return set.adapt_speed; }},
				{"tonemapdarkev", [](const tonemap_set& set) { return set.curve_ev[0]; }},
				{"tonemapmidev", [](const tonemap_set& set) { return set.curve_ev[1]; }},
				{"tonemaplightev", [](const tonemap_set& set) { return set.curve_ev[2]; }},
				{"tonemapdarkexposureadjust", [](const tonemap_set& set) { return set.curve_adjust[0]; }},
				{"tonemapmidexposureadjust", [](const tonemap_set& set) { return set.curve_adjust[1]; }},
				{"tonemaplightexposureadjust", [](const tonemap_set& set) { return set.curve_adjust[2]; }},
				{"tonemapminexposureadjust", [](const tonemap_set& set) { return set.min_adjust; }},
				{"tonemapmaxexposureadjust", [](const tonemap_set& set) { return set.max_adjust; }},
			};

			return settings;
		}

		const exposure_zones::map_exposure& get_exposure(const map_source& source)
		{
			if (!exposure_zones::current().base_level)
			{
				exposure_zones::build(source.gfx_world);
			}

			return exposure_zones::current();
		}

		std::vector<lightset> make_lightsets(const map_source& source)
		{
			const auto& exposure = get_exposure(source);
			const auto read_tonemap = [](const int level)
			{
				return stage::vision::parse(exposure_zones::vision_keys(level)).tonemap;
			};

			std::vector<lightset> lightsets{{source.map, exposure.base_level ? read_tonemap(*exposure.base_level) : stage::vision::tonemap_set{}}};
			std::set<int> levels;
			for (const auto& zone : exposure.zones)
			{
				if (levels.insert(zone.level).second)
				{
					lightsets.emplace_back(exposure_zones::vision_name(source.map, zone.level), read_tonemap(zone.level));
				}
			}

			return lightsets;
		}

		std::string make_lightset_table(const std::vector<lightset>& lightsets, const float blend_time)
		{
			std::string table = "name";
			for (const auto& set : lightsets)
			{
				table += "," + set.name;
			}

			table += "\n";
			const auto add_row = [&](const std::string_view key, const auto& get_value)
			{
				table += key;
				for (const auto& set : lightsets)
				{
					table += std::format(",{:g}", get_value(set.tonemap));
				}

				table += "\n";
				if (std::ranges::contains(untimed_settings, key))
				{
					return;
				}

				table += std::format("{}_time", key);
				for (std::size_t i = 0; i < lightsets.size(); i++)
				{
					table += std::format(",{:g}", blend_time);
				}

				table += "\n";
			};

			for (const auto& [key, value] : common_settings)
			{
				add_row(key, [&](const auto&) { return value; });
			}

			for (const auto& [key, get_value] : exposure_settings())
			{
				add_row(key, get_value);
			}

			return table;
		}

		std::string make_neutral_vision()
		{
			constexpr std::pair<std::string_view, std::string_view> settings[]
			{
				{"r_glow", "0"},
				{"r_glowRadius0", "0"},
				{"r_glowBloomPinch", "0"},
				{"r_glowBloomCutoff", "0"},
				{"r_glowBloomDesaturation", "0"},
				{"r_glowBloomIntensity0", "0"},
				{"r_glowUseAltCutoff", "0"},
				{"r_filmEnable", "0"},
				{"r_filmContrast", "1"},
				{"r_filmBrightness", "0"},
				{"r_filmDesaturation", "0"},
				{"r_filmDesaturationDark", "0"},
				{"r_filmInvert", "0"},
				{"r_filmLightTint", "1 1 1"},
				{"r_filmMediumTint", "1 1 1"},
				{"r_filmDarkTint", "1 1 1"},
				{"r_volumeLightScatter", "0"},
				{"r_unlitSurfaceHDRScalar", "1"},
				{"r_chromaticAberrationMode", "0"},
			};

			std::string vision;
			for (const auto& [key, value] : settings)
			{
				vision += std::format("{} \"{}\"\n", key, value);
			}

			return vision;
		}

		std::string make_art_script(const std::string& map)
		{
			return std::format("main()\n{{\n    level.tweakfile = 1;\n    maps\\createart\\{}_fog_hdr::setupfog();\n    visionsetnaked( \"{}\", 0 );\n}}\n", map, map);
		}

		void dump_file(const std::string_view type, const std::string& name, const std::string& data)
		{
			stage::write_file(name, data);
			add_csv_row(type, name);
		}

		gfxworld::world_surface make_sky_surface(const GfxWorld* world, const std::string& material)
		{
			gfxworld::world_surface surface{};
			surface.material = material;
			surface.is_sky = true;
			const float uv[2]{};
			for (auto side = 0; side < 6; side++)
			{
				const auto axis = side / 2;
				const auto tangent_axis = (axis + 1) % 3;
				const auto binormal_axis = (axis + 2) % 3;
				const auto facing = side % 2 ? 1.0f : -1.0f; // the box faces the map
				float normal[3]{};
				float tangent[3]{};
				normal[axis] = -facing;
				tangent[tangent_axis] = 1.0f;

				const auto first = static_cast<unsigned short>(surface.vertices.size());
				for (auto corner = 0; corner < 4; corner++)
				{
					float position[3]{};
					const auto offset = [&](const int at, const float sign) { position[at] = sign > 0.0f ? world->maxs[at] : world->mins[at]; };
					offset(axis, facing);
					offset(tangent_axis, corner & 1 ? 1.0f : -1.0f);
					offset(binormal_axis, corner & 2 ? 1.0f : -1.0f);
					surface.vertices.push_back(gfxworld::make_vertex(position, uv, normal, tangent, 1.0f));
				}

				const auto add_triangle = [&](const int a, const int b, const int c)
				{
					for (const auto corner : {a, facing > 0.0f ? b : c, facing > 0.0f ? c : b})
					{
						surface.indices.push_back(static_cast<unsigned short>(first + corner));
					}
				};

				add_triangle(0, 1, 2);
				add_triangle(2, 1, 3);
			}

			return surface;
		}
	}

	const light_settings& get_light_settings(const map_source& source)
	{
		if (!map_settings)
		{
			light_settings result{.lightset = source.map, .clut = "clut_" + source.map, .blend_time = exposure_blend_time};
			for (const auto& zone : get_exposure(source).zones)
			{
				auto& volume = result.volumes.emplace_back();
				std::ranges::copy(zone.mins, volume.mins);
				std::ranges::copy(zone.maxs, volume.maxs);
				volume.lightset = exposure_zones::vision_name(source.map, zone.level);
			}

			map_settings = std::move(result);
		}

		return *map_settings;
	}

	void clear()
	{
		map_settings.reset();
		sky::clear();
	}

	void build_sky(gfxworld::world_build& build)
	{
		const auto& sky = sky::get(build.source);
		if (!sky)
		{
			return;
		}

		build.sky_image = gfxworld::sky{sky->image, sky->sampler_state};
		build.surfaces.push_back(make_sky_surface(build.source.gfx_world, sky->material));
	}

	void dump(const map_source& source)
	{
		if (!source.gfx_world)
		{
			return;
		}

		const auto& settings = get_light_settings(source);
		const auto lightsets = make_lightsets(source);
		dump_file("rawfile", std::format("maps/createart/{}_art.gsc", source.map), make_art_script(source.map));
		dump_file("rawfile", std::format("maps/createart/{}_fog_hdr.gsc", source.map), fog::make_script(source));
		dump_file("rawfile", std::format("vision/{}.vision", source.map), make_neutral_vision());
		dump_file("stringtable", std::format("maps/createart/{}_lightsets_hdr.csv", source.map), make_lightset_table(lightsets, settings.blend_time));
		color_grading::dump(source, settings.clut);
		ZONETOOL_INFO("atmosphere: %zu lightsets, %zu exposure volumes", lightsets.size(), settings.volumes.size());
	}
}
