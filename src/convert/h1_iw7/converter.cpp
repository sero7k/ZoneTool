#include <std_include.hpp>
#include "converter.hpp"

#include <game.hpp>
#include <timing.hpp>

namespace image_compress
{
	void print_and_reset_stats();
}
#include <utils/compression.hpp>
#include <utils/io.hpp>
#include <utils/string.hpp>

#include <h1/assets/loadedsound.hpp>
#include <iw7/assets/sound_bank.hpp>
#include <iw7/assets/sound_globals.hpp>
#include <iw7/common/level_builder.hpp>
#include <iw7/common/sound.hpp>

#include <algorithm>
#include <map>
#include <mutex>
#include <ranges>
#include <regex>
#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace zonetool::convert::h1_iw7
{
	namespace
	{
		template <typename S>
		S* header_as(void* header)
		{
			return static_cast<S*>(header);
		}

		std::string rawfile_text(const zonetool::h1::RawFile* asset)
		{
			if (!asset->buffer)
			{
				return {};
			}

			if (!asset->compressedLen)
			{
				return {asset->buffer, static_cast<std::size_t>(asset->len)};
			}

			return utils::compression::zlib::decompress({asset->buffer, static_cast<std::size_t>(asset->compressedLen)});
		}

		struct vision_cache_entry
		{
			std::string vision_name;
			std::string vision_text;
			std::string lightsets_hdr_text;
		};

		std::mutex g_vision_mutex;
		std::unordered_map<std::string, vision_cache_entry> g_vision_cache;
		float g_sky_intensity = 4.0f;
		std::array<float, 3> g_sun_color{1.0f, 1.0f, 1.0f};
		std::optional<float> g_playable_eye_z;
		std::string g_sky_image_name;
		std::string g_map_clut_image;
		std::string g_fog_hdr_text;

		float srgb_to_linear(const float c)
		{
			return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
		}

		float linear_to_srgb(const float c)
		{
			return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
		}

		float byte_color(const float c)
		{
			return std::round(std::clamp(c, 0.0f, 1.0f) * 255.0f) / 255.0f;
		}

		float iw7_fog_density(const float extinction)
		{
			return std::clamp(std::log(2.0f) / (extinction + 1e-5f), 1.0f, 70000.0f); // k = ln2 / fogDensity - 1e-5 (0x14008F51D)
		}

		float h1_fog_ev_to_linear(const float ev)
		{
			if (ev == -8.0f)
			{
				return 1.0f;
			}
			return std::clamp(std::exp2(ev - 2.84f) * 0.001f, 0.0f, 69.0f);
		}

		std::string map_from_path(const std::string& name, const std::string& prefix, const std::string& suffix)
		{
			if (!name.starts_with(prefix) || !name.ends_with(suffix))
			{
				return {};
			}
			return name.substr(prefix.size(), name.size() - prefix.size() - suffix.size());
		}

		std::string h1_vision_fog_block(const std::string& vision)
		{
			const auto clean = zonetool::iw7::level_builder::strip_script_comments(g_fog_hdr_text);
			const std::regex start_re(R"(create_vision_set_fog\s*\(\s*")" + vision + R"("\s*\))", std::regex_constants::icase);
			std::smatch m;
			if (vision.empty() || !std::regex_search(clean, m, start_re))
			{
				return {};
			}
			const auto begin = static_cast<std::size_t>(m.position(0) + m.length(0));
			const auto end = clean.find("create_vision_set_fog", begin);
			return clean.substr(begin, end == std::string::npos ? std::string::npos : end - begin);
		}

		std::string build_h1_fog_art_script(const std::string& clean)
		{
			if (clean.empty())
			{
				return {};
			}
			auto find_num = [&](const char* field, float& out) -> bool
			{
				const std::regex re(std::string(R"(ent\.)") + field + R"(\s*=\s*([-+]?\d*\.?\d+(?:[eE][-+]?\d+)?)\s*;)", std::regex_constants::icase);
				std::smatch m;
				if (!std::regex_search(clean, m, re))
				{
					return false;
				}
				out = std::strtof(m[1].str().c_str(), nullptr);
				return true;
			};

			float start_dist = 0.0f, half_dist = 0.0f, r = 1.0f, g = 1.0f, b = 1.0f, max_op = 0.0f;
			if (!find_num("halfwayDist", half_dist) || !find_num("maxOpacity", max_op))
			{
				return {};
			}
			find_num("startDist", start_dist);
			find_num("red", r);
			find_num("green", g);
			find_num("blue", b);
			return std::format("setExpFog({}, {}, {}, {}, {}, {});", start_dist, half_dist, r, g, b, max_op);
		}

		void flush_h1_vision(const vision_cache_entry& entry)
		{
			if (entry.vision_name.empty() || entry.vision_text.empty())
			{
				return;
			}

			const auto fog_block = h1_vision_fog_block(map_from_path(entry.vision_name, "vision/", ".vision"));
			const auto art_script = build_h1_fog_art_script(fog_block);
			zonetool::iw7::level_builder::dump_vision(entry.vision_name, entry.vision_text, art_script);

			std::string text;
			{
				const auto dump_file = std::filesystem::path(zonetool::filesystem::get_dump_path()) / entry.vision_name;
				std::ifstream rf(dump_file, std::ios::binary | std::ios::ate);
				if (rf.is_open())
				{
					const auto sz = rf.tellg();
					if (sz > 0)
					{
						text.resize(static_cast<std::size_t>(sz));
						rf.seekg(0, std::ios::beg);
						rf.read(text.data(), sz);
					}
				}
			}
			if (text.empty())
			{
				return;
			}

			auto set_key = [&](const std::string& key, const std::string& val)
			{
				const std::regex re("(^|\\r?\\n)" + key + R"(\s+"[^"]*")");
				if (std::regex_search(text, re))
				{
					text = std::regex_replace(text, re, "$1" + key + " \"" + val + "\"");
				}
			};

			if (!g_map_clut_image.empty())
			{
				const std::regex clut_re(R"((^|\r?\n)clut0Image\s+"[^"]*")");
				if (std::regex_search(text, clut_re))
				{
					set_key("clut0Image", g_map_clut_image);
				}
				else
				{
					if (!text.empty() && text.back() != '\n')
					{
						text += "\n";
					}
					text += std::format("clut0Image \"{}\"\n", g_map_clut_image);
				}
			}

			set_key("lmhLowBalance", "0 0 0");
			set_key("lmhMidBalance", "0 0 0");
			set_key("lmhHighBalance", "0 0 0");
			constexpr float min_iw7_sky_intensity = 0.05f;
			constexpr float max_iw7_sky_intensity = 10.0f;
			set_key("r_hdrSkyIntensity", std::format("{}", std::clamp(g_sky_intensity, min_iw7_sky_intensity, max_iw7_sky_intensity)));
			set_key("tonemapExposure", "10");
			set_key("tonemapMaxExposure", "-10");
			set_key("tonemapExposureAdjust", "0");
			set_key("veilStrength", "0.05");
			set_key("volumetricAirDensity", "0");

			{
				const std::regex sc_color_re(
					R"re((?:^|\r?\n)\s*r_volumeLightScatterColor\s+"?\s*([-+]?\d*\.?\d+(?:[eE][-+]?\d+)?)\s+([-+]?\d*\.?\d+(?:[eE][-+]?\d+)?)\s+([-+]?\d*\.?\d+(?:[eE][-+]?\d+)?)\s*"?)re",
					std::regex_constants::icase);
				const std::regex sc_ev_re(
					R"re((?:^|\r?\n)\s*r_volumeLightScatterEv\s+"?\s*([-+]?\d*\.?\d+(?:[eE][-+]?\d+)?)\s*"?)re",
					std::regex_constants::icase);
				std::smatch cm, em;
				if (std::regex_search(entry.vision_text, cm, sc_color_re) && std::regex_search(entry.vision_text, em, sc_ev_re))
				{
					const auto ev_scale = h1_fog_ev_to_linear(std::strtof(em[1].str().c_str(), nullptr));
					std::array<float, 3> out_sc{};
					for (auto c = 0u; c < 3; c++)
					{
						const auto h1_c = std::clamp(std::strtof(cm[c + 1].str().c_str(), nullptr), 0.0f, 1.0f);
						const auto h1_lin = srgb_to_linear(h1_c) * ev_scale;
						const auto sun_c = std::max(g_sun_color[c], 1e-4f);
						out_sc[c] = std::clamp(h1_lin / sun_c, 0.0f, 1.0f);
					}
					set_key("r_volumeLightScatterColor", std::format("{} {} {}", out_sc[0], out_sc[1], out_sc[2]));
				}
			}

			std::unordered_map<std::string, std::string> parsed_lightset;
			if (!entry.lightsets_hdr_text.empty())
			{
				std::istringstream ss(entry.lightsets_hdr_text);
				std::string line;
				while (std::getline(ss, line))
				{
					if (!line.empty() && line.back() == '\r') line.pop_back();
					const auto comma = line.find(',');
					if (comma == std::string::npos || comma + 1 == line.size())
					{
						continue;
					}

					const auto key = utils::string::to_lower(line.substr(0, comma));
					const auto next_comma = line.find(',', comma + 1);
					const auto val = next_comma == std::string::npos
						? line.substr(comma + 1)
						: line.substr(comma + 1, next_comma - (comma + 1));
					parsed_lightset[key] = val;
				}
			}

			if (!fog_block.empty())
			{
				const auto& clean = fog_block;
				auto find_num = [&](const char* field, float& out) -> bool
				{
					const std::regex re(std::string(R"(ent\.)") + field + R"(\s*=\s*([-+]?\d*\.?\d+(?:[eE][-+]?\d+)?)\s*;)", std::regex_constants::icase);
					std::smatch m;
					if (!std::regex_search(clean, m, re)) return false;
					out = std::strtof(m[1].str().c_str(), nullptr);
					return true;
				};
				auto find_vec3 = [&](const char* field, std::string& out) -> bool
				{
					const std::regex re(std::string(R"(ent\.)") + field + R"(\s*=\s*\(\s*([-+]?\d*\.?\d+(?:[eE][-+]?\d+)?)\s*,\s*([-+]?\d*\.?\d+(?:[eE][-+]?\d+)?)\s*,\s*([-+]?\d*\.?\d+(?:[eE][-+]?\d+)?)\s*\)\s*;)", std::regex_constants::icase);
					std::smatch m;
					if (!std::regex_search(clean, m, re)) return false;
					out = std::format("{} {} {}", m[1].str(), m[2].str(), m[3].str());
					return true;
				};
				auto find_vec3_values = [&](const char* field, std::array<float, 3>& out) -> bool
				{
					std::string text_value;
					if (!find_vec3(field, text_value))
					{
						return false;
					}
					std::istringstream values(text_value);
					return static_cast<bool>(values >> out[0] >> out[1] >> out[2]);
				};
				auto set_color = [&](const char* color_key, const char* intensity_key, const std::array<float, 3>& color)
				{
					const auto intensity = std::max({color[0], color[1], color[2]});
					if (intensity <= 0.0f)
					{
						set_key(intensity_key, "0");
						return;
					}
					set_key(color_key, std::format("{} {} {}", linear_to_srgb(color[0] / intensity), linear_to_srgb(color[1] / intensity), linear_to_srgb(color[2] / intensity)));
					set_key(intensity_key, std::format("{}", std::min(intensity, 100.0f)));
				};
				float v = 0.0f;
				std::string vec;
				float atmos_enabled = 0.0f;
				std::array<float, 3> sun_fog_color{}, haze_color{}, sun_dir{};
				float half_dist = 0.0f, haze_strength = 0.0f, haze_spread = 0.0f, inscatter = 0.0f, extinction = 0.0f;
				float start_dist = 0.0f, distance_scale = 0.0f, sky_distance = 0.0f;
				if (find_num("atmosFogEnabled", atmos_enabled) && atmos_enabled > 0.5f
					&& find_vec3_values("atmosFogSunFogColor", sun_fog_color) && find_vec3_values("atmosFogHazeColor", haze_color)
					&& find_vec3_values("atmosFogSunDirection", sun_dir) && find_num("atmosFogHalfPlaneDistance", half_dist) && half_dist > 0.0f
					&& find_num("atmosFogHazeStrength", haze_strength) && find_num("atmosFogHazeSpread", haze_spread)
					&& find_num("atmosFogInScatterStrength", inscatter) && find_num("atmosFogExtinctionStrength", extinction)
					&& find_num("atmosFogStartDistance", start_dist) && find_num("atmosFogDistanceScale", distance_scale) && distance_scale > 0.0f
					&& find_num("atmosFogSkyDistance", sky_distance))
				{
					float height_fog = 0.0f;
					float height_fog_scale = 1.0f;
					if (find_num("atmosFogHeightFogEnabled", height_fog) && height_fog > 0.5f)
					{
						float base_height = 0.0f, height_half_dist = 0.0f;
						if (find_num("atmosFogHeightFogBaseHeight", base_height)
							&& find_num("atmosFogHeightFogHalfPlaneDistance", height_half_dist) && height_half_dist > 0.0f
							&& g_playable_eye_z.has_value())
						{
							const auto dz = std::max(*g_playable_eye_z - base_height, 0.0f);
							height_fog_scale = std::exp(-(std::log(2.0f) / height_half_dist) * dz);
						}
						else
						{
							ZONETOOL_WARNING("Vision \"%s\": atmos height fog could not be evaluated", entry.vision_name.data());
						}
					}

					const auto haze_scale = std::log(2.0f) / half_dist;
					std::array<float, 3> rayleigh{}, mie{}, extinction_rgb{};
					for (auto c = 0u; c < 3; c++)
					{
						rayleigh[c] = srgb_to_linear(byte_color(sun_fog_color[c])) * (1.0f - haze_strength) * haze_scale; // sub_6D3140
						mie[c] = srgb_to_linear(byte_color(haze_color[c])) * haze_strength * haze_scale;
						extinction_rgb[c] = std::max(rayleigh[c] + mie[c], 1e-9f);
					}
					const auto g = std::min(2.0f * haze_spread - 1.0f, 0.999f);
					const auto peak_sign = g >= 0.0f ? -1.0f : 1.0f;
					const auto inscatter_scale = inscatter == -8.0f ? 1.0f : std::exp2(inscatter - 2.84f) * 0.001f;
					const auto extinction_luma = (0.2126f * extinction_rgb[0] + 0.7152f * extinction_rgb[1] + 0.0722f * extinction_rgb[2]) * height_fog_scale;

					auto inscatter_color = [&](const float cos_sun, const std::uint32_t c)
					{
						const auto rayleigh_phase = 0.059683f * (1.0f + cos_sun * cos_sun);
						const auto mie_phase = (1.0f - g * g) / (12.566371f * (1.0f + g * cos_sun) * (1.0f + g * cos_sun));
						return (rayleigh_phase * rayleigh[c] + mie_phase * mie[c]) * inscatter_scale / extinction_rgb[c];
					};

					constexpr auto sample_count = 201;
					auto best_error = std::numeric_limits<float>::max();
					auto best_angle = 90.0f;
					std::array<float, 3> base_color{}, peak_color{};
					for (auto tenth = 1; tenth < 1800; tenth++)
					{
						const auto angle = tenth * 0.1f;
						const auto cos_end = std::cos(angle * 0.017453292f);
						auto error = 0.0f;
						std::array<float, 3> base{}, peak{};
						for (auto c = 0u; c < 3; c++)
						{
							auto a11 = 0.0f, a12 = 0.0f, a22 = 0.0f, r1 = 0.0f, r2 = 0.0f;
							for (auto i = 0; i < sample_count; i++)
							{
								const auto cos_peak = -1.0f + 2.0f * static_cast<float>(i) / (sample_count - 1);
								const auto blend = std::clamp((cos_peak - cos_end) / (1.0f - cos_end), 0.0f, 1.0f);
								const auto target = inscatter_color(peak_sign * cos_peak, c);
								a11 += (1.0f - blend) * (1.0f - blend);
								a12 += (1.0f - blend) * blend;
								a22 += blend * blend;
								r1 += (1.0f - blend) * target;
								r2 += blend * target;
							}
							const auto det = a11 * a22 - a12 * a12;
							if (std::abs(det) < 1e-6f)
							{
								error = std::numeric_limits<float>::max();
								break;
							}
							base[c] = std::max((r1 * a22 - r2 * a12) / det, 0.0f);
							peak[c] = std::max((a11 * r2 - a12 * r1) / det, 0.0f);
							for (auto i = 0; i < sample_count; i++)
							{
								const auto cos_peak = -1.0f + 2.0f * static_cast<float>(i) / (sample_count - 1);
								const auto blend = std::clamp((cos_peak - cos_end) / (1.0f - cos_end), 0.0f, 1.0f);
								const auto diff = base[c] * (1.0f - blend) + peak[c] * blend - inscatter_color(peak_sign * cos_peak, c);
								error += diff * diff;
							}
						}
						if (error < best_error)
						{
							best_error = error;
							best_angle = angle;
							base_color = base;
							peak_color = peak;
						}
					}

					const auto extinction_strength = std::clamp(extinction, 0.0f, 1.0f);
					const auto density = iw7_fog_density(extinction_luma * distance_scale * extinction_strength);
					set_key("fogDensity", std::format("{}", density));
					set_key("fogSunDensity", std::format("{}", density));
					set_key("fogStartDist", std::format("{}", std::clamp(start_dist / distance_scale, 0.0f, 20000.0f)));
					set_key("fogMaxOpacity", std::format("{}", extinction_strength));
					set_color("fogColor", "fogColorIntensity", base_color);
					set_color("fogSunColor", "fogSunColorIntensity", peak_color);
					set_key("fogSunDir", std::format("{} {} {}", peak_sign * sun_dir[0], peak_sign * sun_dir[1], peak_sign * sun_dir[2]));
					set_key("fogSunBeginFadeAngle", "0");
					set_key("fogSunEndFadeAngle", std::format("{}", best_angle));
					set_key("fogSkyIntensity", std::format("{}", std::clamp(extinction_strength * (1.0f - std::exp(-extinction_luma * sky_distance)), 0.0f, 10.0f)));
					set_key("fogSkyMinAngle", "0");
					set_key("fogSkyMaxAngle", "0");
				}
				else
				{
					if (find_num("startDist", v))
					{
						set_key("fogStartDist", std::format("{}", std::clamp(v, 0.0f, 20000.0f)));
					}
					if (find_num("halfwayDist", v) && v > 0.0f)
					{
						set_key("fogDensity", std::format("{}", iw7_fog_density(std::log(2.0f) / v))); // setexpfog ln2 / halfway (0x1403738F3)
					}
					if (find_num("maxOpacity", v))
					{
						set_key("fogMaxOpacity", std::format("{}", std::clamp(v, 0.0f, 1.0f)));
					}
					if (find_num("HDRColorIntensity", v))
					{
						set_key("fogColorIntensity", std::format("{}", h1_fog_ev_to_linear(v)));
					}
					float sun_fog_enabled = 0.0f;
					if (find_num("sunFogEnabled", sun_fog_enabled) && sun_fog_enabled > 0.5f)
					{
						float sr = 1.0f, sg = 1.0f, sb = 1.0f;
						if (find_num("sunRed", sr) && find_num("sunGreen", sg) && find_num("sunBlue", sb))
						{
							set_key("fogSunColor", std::format("{} {} {}", sr, sg, sb));
						}
						if (find_num("HDRSunColorIntensity", v))
						{
							set_key("fogSunColorIntensity", std::format("{}", h1_fog_ev_to_linear(v)));
						}
						if (find_vec3("sunDir", vec))
						{
							set_key("fogSunDir", vec);
						}
						if (find_num("sunBeginFadeAngle", v))
						{
							set_key("fogSunBeginFadeAngle", std::format("{}", v));
						}
						if (find_num("sunEndFadeAngle", v))
						{
							set_key("fogSunEndFadeAngle", std::format("{}", v));
						}
					}
					else
					{
						set_key("fogSunColorIntensity", "0");
					}
					if (find_num("skyFogIntensity", v))
					{
						set_key("fogSkyIntensity", std::format("{}", std::clamp(v, 0.0f, 1.0f)));
					}
					if (find_num("skyFogMinAngle", v))
					{
						set_key("fogSkyMinAngle", std::format("{}", v));
					}
					if (find_num("skyFogMaxAngle", v))
					{
						set_key("fogSkyMaxAngle", std::format("{}", v));
					}
				}
			}

			set_key("tonemapBlackPoint", "0");
			set_key("tonemapAutoExposureAdjustCurve", "1");
			if (!parsed_lightset.empty())
			{
				const std::unordered_map<std::string, std::string> lightset_keys =
				{
					{"tonemap", "tonemapMode"},
					{"tonemapauto", "tonemapAuto"},
					{"tonemapautoexposureadjust", "tonemapAutoExposureAdjust"},
					{"tonemapexposureadjust", "tonemapExposureAdjust"},
					{"tonemapmaxexposure", "tonemapMaxExposure"},
					{"tonemapadaptspeed", "tonemapAdaptSpeed"},
					{"tonemapdarkev", "tonemapDarkEv"},
					{"tonemapmidev", "tonemapMidEv"},
					{"tonemaplightev", "tonemapLightEv"},
					{"tonemapdarkexposureadjust", "tonemapDarkExposureAdjust"},
					{"tonemapmidexposureadjust", "tonemapMidExposureAdjust"},
					{"tonemaplightexposureadjust", "tonemapLightExposureAdjust"},
					{"tonemapminexposureadjust", "tonemapMinExposureAdjust"},
					{"tonemapmaxexposureadjust", "tonemapMaxExposureAdjust"},
					{"tonemapwhite", "tonemapWhitePoint"},
					{"tonemapshoulder", "tonemapShoulder"},
					{"tonemapcrossover", "tonemapCrossover"},
					{"tonemaptoe", "tonemapToe"},
					{"veilstrength", "veilStrength"},
				};

				for (const auto& [key, val] : parsed_lightset)
				{
					if (key == "tonemaplockautoexposureadjust")
					{
						const int locked = std::atoi(val.c_str());
						set_key("tonemapAutoExposureAdjustCurve", locked ? "0" : "1");
						continue;
					}
					if (key == "tonemapexposure")
					{
						const float ev = std::strtof(val.c_str(), nullptr);
						if (ev >= 0.0f)
						{
							set_key("tonemapExposure", val);
						}
						continue;
					}
					if (const auto target = lightset_keys.find(key); target != lightset_keys.end())
					{
						set_key(target->second, val);
					}
				}
			}

			zonetool::filesystem::file wf(entry.vision_name);
			wf.open("wb");
			wf.write(text);
			wf.close();
		}

		std::unordered_map<std::string, std::string> g_level_scripts;
		std::unordered_map<std::string, std::string> g_map_ambience;
		std::string g_level_world;
		std::filesystem::path g_iw7_folder;
		std::set<std::string> g_script_models;
		std::vector<std::string> g_script_anims;

		template <typename T, std::size_t Size>
		unsigned int find_snd_index(const std::string_view name, const T(&table)[Size], const unsigned int fallback = 0)
		{
			const auto it = std::ranges::find(table, name);
			return it == std::end(table) ? fallback : static_cast<unsigned int>(it - std::begin(table));
		}

		bool dump_h1_xanim_to_iw7(const zonetool::h1::XAnimParts* src)
		{
			if (!src || !src->name)
			{
				return false;
			}

			zonetool::iw7::XAnimParts dst{};
			dst.name = src->name;
			dst.names = src->names;
			dst.dataByte = src->dataByte;
			dst.dataShort = src->dataShort;
			dst.dataInt = src->dataInt;
			dst.randomDataShort = src->randomDataShort;
			dst.randomDataByte = reinterpret_cast<char*>(src->randomDataByte);
			dst.randomDataInt = src->randomDataInt;
			dst.indices.data = src->indices.data;
			dst.notify = reinterpret_cast<zonetool::iw7::XAnimNotifyInfo*>(src->notify);
			dst.deltaPart = reinterpret_cast<zonetool::iw7::XAnimDeltaPart*>(src->deltaPart);
			dst.randomDataShortCount = src->randomDataShortCount;
			dst.randomDataByteCount = src->randomDataByteCount;
			dst.indexCount = src->indexCount;
			dst.framerate = src->framerate;
			dst.frequency = src->frequency;
			dst.dataByteCount = src->dataByteCount;
			dst.dataShortCount = src->dataShortCount;
			dst.dataIntCount = src->dataIntCount;
			dst.randomDataIntCount = static_cast<unsigned short>(src->randomDataIntCount);
			dst.numframes = src->numframes;
			dst.flags = src->flags;
			std::memcpy(dst.boneCount, src->boneCount, sizeof(dst.boneCount));
			dst.notifyCount = src->notifyCount;
			dst.assetType = src->assetType;
			dst.ikType = src->ikType;
			dst.fingerPoseType = 0;

			assetmanager::dumper dump;
			if (!dump.open("xanim\\"s + src->name + ".xab"))
			{
				return false;
			}

			dump.dump_single(&dst);
			dump.dump_string(src->name);

			if (src->names)
			{
				for (unsigned char bone = 0; bone < src->boneCount[9]; bone++)
				{
					dump.dump_string(zonetool::SL_ConvertToString(static_cast<std::uint32_t>(src->names[bone])));
				}
			}

			if (src->dataByte)
			{
				dump.dump_array(src->dataByte, src->dataByteCount);
			}
			if (src->dataShort)
			{
				dump.dump_array(src->dataShort, src->dataShortCount);
			}
			if (src->dataInt)
			{
				dump.dump_array(src->dataInt, src->dataIntCount);
			}
			if (src->randomDataShort)
			{
				dump.dump_array(src->randomDataShort, src->randomDataShortCount);
			}
			if (src->randomDataByte)
			{
				dump.dump_array(reinterpret_cast<char*>(src->randomDataByte), src->randomDataByteCount);
			}
			if (src->randomDataInt)
			{
				dump.dump_array(src->randomDataInt, dst.randomDataIntCount);
			}

			if (src->indices.data)
			{
				if (src->numframes >= 256)
				{
					dump.dump_array(src->indices._2, src->indexCount);
				}
				else
				{
					dump.dump_array(src->indices._1, src->indexCount);
				}
			}

			if (src->notify)
			{
				dump.dump_array(src->notify, src->notifyCount);
				for (unsigned char i = 0; i < src->notifyCount; i++)
				{
					dump.dump_string(zonetool::SL_ConvertToString(static_cast<std::uint32_t>(src->notify[i].name)));
				}
			}

			if (src->deltaPart)
			{
				dump.dump_single(src->deltaPart);

				if (src->deltaPart->trans)
				{
					std::size_t extra_size = 0;
					if (src->deltaPart->trans->size)
					{
						extra_size += src->numframes >= 256
							? (static_cast<std::size_t>(src->deltaPart->trans->size) * 2) + 2
							: static_cast<std::size_t>(src->deltaPart->trans->size) + 1;
					}
					dump.dump_raw(src->deltaPart->trans, static_cast<std::uint32_t>(sizeof(zonetool::h1::XAnimPartTrans) + extra_size));

					if (src->deltaPart->trans->size && src->deltaPart->trans->u.frames.frames._1)
					{
						if (src->deltaPart->trans->smallTrans)
						{
							dump.dump_raw(src->deltaPart->trans->u.frames.frames._1, (3u * src->deltaPart->trans->size) + 3u);
						}
						else
						{
							dump.dump_raw(src->deltaPart->trans->u.frames.frames._2, (6u * src->deltaPart->trans->size) + 6u);
						}
					}
				}

				if (src->deltaPart->quat2)
				{
					std::size_t extra_size = 0;
					if (src->deltaPart->quat2->size)
					{
						extra_size += src->numframes >= 256
							? (static_cast<std::size_t>(src->deltaPart->quat2->size) * 2) + 2
							: static_cast<std::size_t>(src->deltaPart->quat2->size) + 1;
					}
					dump.dump_raw(src->deltaPart->quat2, static_cast<std::uint32_t>(sizeof(zonetool::h1::XAnimDeltaPartQuat2) + extra_size));

					if (src->deltaPart->quat2->size && src->deltaPart->quat2->u.frames.frames)
					{
						dump.dump_raw(src->deltaPart->quat2->u.frames.frames, (4u * src->deltaPart->quat2->size) + 4u);
					}
				}

				if (src->deltaPart->quat)
				{
					std::size_t extra_size = 0;
					if (src->deltaPart->quat->size)
					{
						extra_size += src->numframes >= 256
							? (static_cast<std::size_t>(src->deltaPart->quat->size) * 2) + 2
							: static_cast<std::size_t>(src->deltaPart->quat->size) + 1;
					}
					else
					{
						extra_size += 4;
					}
					dump.dump_raw(src->deltaPart->quat, static_cast<std::uint32_t>(sizeof(zonetool::h1::XAnimDeltaPartQuat) + extra_size));

					if (src->deltaPart->quat->size && src->deltaPart->quat->u.frames.frames)
					{
						dump.dump_raw(src->deltaPart->quat->u.frames.frames, (8u * src->deltaPart->quat->size) + 8u);
					}
				}
			}

			dump.close();
			return true;
		}

		struct map_loop_sound
		{
			std::string origin;
			std::string alias;
		};

		struct map_interval_sound
		{
			std::string origin;
			std::string alias;
			float delay_min = 1.0f;
			float delay_max = 2.0f;
		};

		void parse_createfx_sounds(const std::string& createfx_source,
			std::vector<map_loop_sound>& loop_sounds,
			std::vector<map_interval_sound>& interval_sounds)
		{
			if (createfx_source.empty())
			{
				return;
			}

			const auto clean = zonetool::iw7::level_builder::strip_script_comments(createfx_source);
			const std::regex statement(
				R"re(ent\s*=\s*(?:[\w\\]+::)?create(\w+)\s*\([^)]*\)\s*;|ent\s+set_origin_and_angles\s*\(\s*(\([^)]+\))\s*,\s*\([^)]+\)\s*\)\s*;|ent\.v\s*\[\s*"([^"]+)"\s*\]\s*=\s*([^;]+);)re",
				std::regex_constants::icase);

			enum class mode_t { none, loop, interval, oneshot_fx };
			auto mode = mode_t::none;
			std::string cur_origin;
			std::string cur_alias;
			float cur_delay_min = 1.0f;
			float cur_delay_max = 2.0f;

			const auto flush = [&]
			{
				if (!cur_origin.empty() && !cur_alias.empty())
				{
					if (mode == mode_t::loop || mode == mode_t::oneshot_fx)
					{
						loop_sounds.push_back({cur_origin, cur_alias});
					}
					else if (mode == mode_t::interval)
					{
						interval_sounds.push_back({cur_origin, cur_alias, cur_delay_min, std::max(cur_delay_min, cur_delay_max)});
					}
				}
				mode = mode_t::none;
				cur_origin.clear();
				cur_alias.clear();
				cur_delay_min = 1.0f;
				cur_delay_max = 2.0f;
			};

			std::smatch match;
			for (auto begin = clean.cbegin(); std::regex_search(begin, clean.cend(), match, statement); begin = match[0].second)
			{
				if (match[1].matched)
				{
					flush();
					const auto kind = utils::string::to_lower(match[1].str());
					if (kind == "loopsound")
					{
						mode = mode_t::loop;
					}
					else if (kind == "intervalsound")
					{
						mode = mode_t::interval;
					}
					else if (kind == "oneshoteffect")
					{
						mode = mode_t::oneshot_fx;
					}
				}
				else if (match[2].matched && mode != mode_t::none)
				{
					cur_origin = match[2].str();
				}
				else if (match[3].matched && mode != mode_t::none)
				{
					const auto key = utils::string::to_lower(match[3].str());
					const auto val = match[4].str();
					if (key == "origin")
					{
						cur_origin = val;
					}
					else if (key == "soundalias")
					{
						const auto q1 = val.find('"');
						const auto q2 = val.rfind('"');
						if (q1 != std::string::npos && q2 > q1)
						{
							cur_alias = val.substr(q1 + 1, q2 - q1 - 1);
						}
					}
					else if (key == "delay_min")
					{
						cur_delay_min = std::strtof(val.c_str(), nullptr);
					}
					else if (key == "delay_max")
					{
						cur_delay_max = std::strtof(val.c_str(), nullptr);
					}
				}
			}
			flush();
		}

		std::string clean_snd_name(std::string path)
		{
			path = utils::string::to_lower(std::move(path));
			std::ranges::replace(path, '/', '\\');
			if (path.starts_with("sound\\"))
			{
				path.erase(0, 6);
			}
			const auto dot = path.find_last_of('.');
			if (dot != std::string::npos)
			{
				path.erase(dot);
			}
			return path;
		}

		bool extract_h1_sound_flac(const zonetool::h1::snd_alias_t& src,
			std::string& out_asset_name, std::string& out_flac, bool& out_streamed)
		{
			if (!src.soundFile)
			{
				return false;
			}

			out_asset_name.clear();
			out_flac.clear();
			out_streamed = false;

			auto read_loaded = [&](const zonetool::h1::LoadedSound* ls)
			{
				if (!ls)
				{
					return;
				}
				if (ls->name && *ls->name)
				{
					out_asset_name = clean_snd_name(ls->name);
				}
				if (ls->filename.fileIndex)
				{
					if (const auto data = zonetool::h1::loaded_sound::read_stream_file(ls->filename))
					{
						out_flac = *data;
					}
				}
				else if (ls->info.data && ls->info.loadedSize > 4)
				{
					out_flac.assign(ls->info.data, ls->info.loadedSize);
				}
			};

			if (src.soundFile->type == zonetool::h1::SAT_LOADED)
			{
				read_loaded(src.soundFile->u.loadSnd);
				out_streamed = false;
			}
			else if (src.soundFile->type == zonetool::h1::SAT_STREAMED)
			{
				const auto& fn = src.soundFile->u.streamSnd.filename;
				out_streamed = true;
				if (fn.fileIndex)
				{
					if (const auto data = zonetool::h1::loaded_sound::read_stream_file(fn))
					{
						out_flac = *data;
					}
					out_asset_name = std::format("h1_s{}_{}", fn.fileIndex, fn.info.packed.offset);
				}
				else if (fn.info.raw.name && *fn.info.raw.name)
				{
					const auto dir = fn.info.raw.dir && *fn.info.raw.dir ? std::string(fn.info.raw.dir) + "\\" : std::string{};
					out_asset_name = clean_snd_name(dir + fn.info.raw.name);
				}
			}
			else if (src.soundFile->type == zonetool::h1::SAT_PRIMED)
			{
				const auto& ps = src.soundFile->u.primedSnd;
				out_streamed = true;
				if (ps.loadedPart && ps.loadedPart->name && *ps.loadedPart->name)
				{
					out_asset_name = clean_snd_name(ps.loadedPart->name);
				}
				else if (ps.streamedPart.fileIndex)
				{
					out_asset_name = std::format("h1_p{}_{}", ps.streamedPart.fileIndex, ps.streamedPart.info.packed.offset);
				}

				if (ps.streamedPart.fileIndex)
				{
					if (const auto data = zonetool::h1::loaded_sound::read_stream_file(ps.streamedPart))
					{
						out_flac = *data;
					}
				}
				if (out_flac.empty() && ps.loadedPart)
				{
					read_loaded(ps.loadedPart);
				}
			}

			if (out_flac.size() <= 4 || !out_flac.starts_with("fLaC"))
			{
				ZONETOOL_WARNING("h1_iw7 sound \"%s\" is not FLAC (size=%zu, type=%d), skipping",
					src.aliasName ? src.aliasName : "", out_flac.size(), static_cast<int>(src.soundFile->type));
				return false;
			}

			if (out_asset_name.empty())
			{
				out_asset_name = std::format("h1_snd_{}_{}", clean_snd_name(src.aliasName ? src.aliasName : "snd"), out_flac.size());
			}
			return true;
		}

		std::unordered_set<std::string> dump_h1_map_soundbank(const std::string& map, const std::set<std::string>& wanted_aliases)
		{
			namespace source = zonetool::h1;
			namespace target = zonetool::iw7;

			std::unordered_set<std::string> converted_names;
			if (map.empty() || wanted_aliases.empty())
			{
				return converted_names;
			}

			std::vector<std::string> queue;
			std::unordered_set<std::string> queued;
			auto enqueue = [&](const std::string& name)
			{
				if (name.empty())
				{
					return;
				}
				const auto lower = utils::string::to_lower(name);
				if (queued.insert(lower).second)
				{
					queue.push_back(name);
				}
			};
			for (const auto& name : wanted_aliases)
			{
				enqueue(name);
			}

			const auto volmod_emitter = static_cast<int>(find_snd_index("emitter", target::VOLMODS));
			const auto volmod_ambience = static_cast<int>(find_snd_index("ambience", target::VOLMODS));
			const auto chan_3d = find_snd_index("amb_elm_unres_3d", target::ENTCHANNELS);
			const auto chan_2d = find_snd_index("amb_bed_2d", target::ENTCHANNELS);
			const auto vf_default = static_cast<unsigned char>(find_snd_index("default", target::vf_curves_s));
			const auto vf_exp40 = static_cast<unsigned char>(find_snd_index("exponential_40db", target::vf_curves_s, vf_default));
			const auto lpf_default = static_cast<unsigned char>(find_snd_index("default", target::lpf_curves_s));
			const auto hpf_default = static_cast<unsigned char>(find_snd_index("default", target::hpf_curves_s));
			const auto rvb_default = static_cast<unsigned char>(find_snd_index("default", target::rvb_curves_s));
			const auto spk_default = static_cast<unsigned char>(find_snd_index("default", target::speaker_maps_s));
			const auto occ_default = static_cast<unsigned char>(find_snd_index("default", target::occlusion_shapes_s));

			utils::memory::allocator allocator;
			std::vector<target::SndAliasList> lists;
			std::unordered_set<std::string> written_files;
			std::size_t total_aliases = 0;

			for (std::size_t q = 0; q < queue.size(); q++)
			{
				const auto& raw_name = queue[q];
				auto* list = source::db_find_x_asset_header_safe(source::ASSET_TYPE_SOUND, raw_name.c_str()).sound;
				if (!list)
				{
					const auto lower = utils::string::to_lower(raw_name);
					list = source::db_find_x_asset_header_safe(source::ASSET_TYPE_SOUND, lower.c_str()).sound;
				}
				if (!list || !list->head || list->count == 0)
				{
					continue;
				}

				std::vector<target::SndAlias> converted_entries;
				converted_entries.reserve(list->count);
				const char* canonical_alias_name = nullptr;

				for (unsigned char i = 0; i < list->count; i++)
				{
					const auto& src = list->head[i];
					std::string asset_file_name;
					std::string flac_bytes;
					bool streamed = false;
					if (!extract_h1_sound_flac(src, asset_file_name, flac_bytes, streamed))
					{
						continue;
					}
					std::ranges::replace(asset_file_name, '\\', '/');

					if (written_files.insert(asset_file_name).second)
					{
						const auto out_path = target::sound_path_assets + asset_file_name + ".flac";
						auto file = filesystem::file(out_path);
						file.open("wb");
						file.write(flac_bytes.data(), flac_bytes.size(), 1);
						file.close();
					}

					source::SoundAliasFlags h1_flags{};
					h1_flags.intValue = src.flags;
					// H1 sound JSON/binary has spatializedIs3D (bit 7) == 1 ONLY on 2D ambient beds (amb_quad/ambience) and 0 on 3D emitters.
					const bool is_3d = h1_flags.packed.spatializedIs3D == 0;
					const bool is_loop = h1_flags.packed.looping != 0;
					const bool is_rand_loop = h1_flags.packed.randomLooping != 0;

					target::SndAlias alias{};
					const auto* aname = (src.aliasName && *src.aliasName) ? src.aliasName : (list->aliasName ? list->aliasName : raw_name.c_str());
					alias.aliasName = allocator.duplicate_string(aname);
					canonical_alias_name = alias.aliasName;

					if (src.secondaryAliasName && *src.secondaryAliasName)
					{
						alias.secondaryAliasName = allocator.duplicate_string(src.secondaryAliasName);
						enqueue(src.secondaryAliasName);
					}
					if (src.chainAliasName && *src.chainAliasName)
					{
						enqueue(src.chainAliasName);
					}
					if (src.subtitle && *src.subtitle)
					{
						alias.subtitle = allocator.duplicate_string(src.subtitle);
					}
					alias.assetFileName = allocator.duplicate_string(asset_file_name);

					alias.volMin = std::clamp(src.volMin, 0.0f, 1.0f);
					alias.volMax = std::clamp(src.volMax, 0.0f, 1.0f);
					alias.volModIndex = is_3d ? volmod_emitter : volmod_ambience;
					alias.pitchMin = src.pitchMin > 0.0f ? src.pitchMin : 1.0f;
					alias.pitchMax = src.pitchMax > 0.0f ? src.pitchMax : 1.0f;
					alias.distMin = src.distMin > 0.0f ? src.distMin : 40.0f;
					alias.distMax = src.distMax > alias.distMin ? src.distMax : 800.0f;
					alias.donutFadeEnd = alias.distMin;

					alias.flags.channel = is_3d ? chan_3d : chan_2d;
					const bool stream_large_file = !(is_loop && is_3d) && flac_bytes.size() > 512u * 1024u;
					alias.flags.type = (streamed || stream_large_file) ? target::SAT_STREAMED : target::SAT_LOADED;
					alias.flags.looping = is_loop ? (is_rand_loop ? 3u : 1u) : 0u;
					alias.flags.ignoreDistanceCheck = 1u;

					alias.probability = src.probability > 0.0f ? src.probability : 1.0f;
					alias.volumeFalloffCurveIndex = is_3d ? vf_exp40 : vf_default;
					alias.lpfCurveIndex = lpf_default;
					alias.hpfCurveIndex = hpf_default;
					alias.reverbSendCurveIndex = rvb_default;
					alias.speakerMapIndex = spk_default;
					alias.occlusionShapeIndex = occ_default;
					alias.dopplerPresetIndex = 0xFF;
					alias.reverbMultiplier = is_3d ? 0.031622f : 0.0f;
					alias.farReverbMultiplier = 1.0f;
					alias.smartPanAttenuation2d = 1.0f;
					alias.masterPriority = 50;
					alias.slavePercentage = 1.0f;

					converted_entries.push_back(alias);
					total_aliases++;
				}

				if (converted_entries.empty())
				{
					continue;
				}

				target::SndAliasList out_list{};
				out_list.aliasName = canonical_alias_name;
				out_list.count = static_cast<int>(converted_entries.size());
				out_list.head = allocator.allocate_array<target::SndAlias>(converted_entries.size());
				std::ranges::copy(converted_entries, out_list.head);
				lists.push_back(out_list);
				converted_names.insert(utils::string::to_lower(raw_name));
			}

			if (lists.empty())
			{
				return converted_names;
			}

			const auto bank = allocator.allocate<target::SndBankResident>();
			bank->bank.name = allocator.duplicate_string(std::format("{}.all", map));
			bank->bank.zone = allocator.duplicate_string(map);
			bank->bank.gameLanguage = "all";
			bank->bank.soundLanguage = "all";
			bank->bank.aliasCount = static_cast<unsigned int>(lists.size());
			bank->bank.alias = allocator.allocate_array<target::SndAliasList>(lists.size());
			std::ranges::copy(lists, bank->bank.alias);

			if (const auto it = g_map_ambience.find(map); it != g_map_ambience.end() &&
				converted_names.contains(utils::string::to_lower(it->second)))
			{
				auto& table = bank->bank.soundTable;
				table.zoneCount = 1;
				table.zones = allocator.allocate<target::ZoneDef>();
				auto& zone = table.zones[0];
				zone.zoneName = bank->bank.zone;
				zone.ambientStream = allocator.duplicate_string(it->second);
				zone.reverbIndex = -1;
				zone.startOcclusionIndex = -1;
				zone.startFilterIndex = -1;
				zone.startMixIndex = -1;
				zone.startAdsrZoneIndex = -1;
				zone.startNPCAdsrZoneIndex = -1;
				zone.ambientDefIndex = -1;
				zone.unkIndex = -1;
				zone.startFullOccIndex = -1;
				zone.startPlayerBreathStateIndex = -1;
			}
			target::sound_bank::dump_data(&bank->bank);

			ZONETOOL_INFO("Converted H1 map soundbank \"%s\": %zu alias lists, %zu aliases, %zu FLAC files",
				bank->bank.name, lists.size(), total_aliases, written_files.size());

			return converted_names;
		}

		void dump_level(const char* world_name)
		{
			namespace source = zonetool::h1;
			namespace level = zonetool::iw7::level_builder;
			namespace target = zonetool::h1::converter::iw7;

			g_level_world = world_name;
			const auto map = utils::string::to_lower(std::filesystem::path(world_name).stem().string());
			const auto& fx_gsc = g_level_scripts[std::format("maps/mp/{}_fx.gsc", map)];
			const auto& createfx_gsc = g_level_scripts[std::format("maps/createfx/{}_fx.gsc", map)];
			auto effects = target::particle_system::port_createfx(fx_gsc, createfx_gsc);

			std::vector<map_loop_sound> loop_sounds;
			std::vector<map_interval_sound> interval_sounds;
			parse_createfx_sounds(createfx_gsc, loop_sounds, interval_sounds);

			std::set<std::string> wanted_sounds;
			std::string amb_alias;
			if (const auto it = g_map_ambience.find(map); it != g_map_ambience.end() && !it->second.empty())
			{
				amb_alias = it->second;
				wanted_sounds.insert(amb_alias);
			}
			for (const auto& s : loop_sounds)
			{
				wanted_sounds.insert(s.alias);
			}
			for (const auto& s : interval_sounds)
			{
				wanted_sounds.insert(s.alias);
			}
			const auto& anim_notetracks = target::clip_map::scriptable_anim_notetracks();
			for (const auto& [anim_name, nts] : anim_notetracks)
			{
				for (const auto& nt : nts)
				{
					if (nt.is_sound)
					{
						wanted_sounds.insert(nt.asset_name);
					}
				}
			}

			const auto available_sounds = dump_h1_map_soundbank(map, wanted_sounds);
			std::set<std::string> used_sound_aliases;

			std::vector<std::string> dumped_anims;
			std::unordered_set<std::string> dumped_anim_set;
			std::string anim_precache;
			std::string anim_body;
			std::string anim_notetrack_funcs;
			std::unordered_map<std::string, std::string> notetrack_fx_keys;
			std::size_t notetrack_func_index = 0;

			const auto add_precache_anim = [&](const std::string& anim) -> bool
			{
				if (anim.empty())
				{
					return false;
				}
				if (dumped_anim_set.contains(anim))
				{
					return true;
				}
				if (const auto* parts = source::db_find_x_asset_header_safe(source::ASSET_TYPE_XANIMPARTS, anim.c_str()).parts)
				{
					if (dump_h1_xanim_to_iw7(parts))
					{
						dumped_anim_set.insert(anim);
						dumped_anims.push_back(anim);
						anim_precache += std::format("\n    precachempanim( \"{}\" );", anim);
						return true;
					}
				}
				return false;
			};

			struct timed_notetrack
			{
				int time_ms;
				bool is_sound;
				std::string asset_key;
				std::string tag_name;
			};

			for (const auto& anim : target::clip_map::scriptable_anims())
			{
				if (!add_precache_anim(anim))
				{
					continue;
				}

				std::vector<timed_notetrack> events;
				int duration_ms = 0;
				if (const auto ntit = anim_notetracks.find(anim); ntit != anim_notetracks.end() && !ntit->second.empty())
				{
					if (const auto* parts = source::db_find_x_asset_header_safe(source::ASSET_TYPE_XANIMPARTS, anim.c_str()).parts;
						parts && parts->framerate > 0.0f && parts->numframes > 0 && parts->notify && parts->notifyCount > 0)
					{
						const float duration_sec = static_cast<float>(parts->numframes) / parts->framerate;
						duration_ms = std::max(static_cast<int>(std::lround(duration_sec * 1000.0f)), 50);
						for (unsigned char k = 0; k < parts->notifyCount; k++)
						{
							const auto* note_name = SL_ConvertToString(parts->notify[k].name);
							if (!note_name || !*note_name)
							{
								continue;
							}
							const int time_ms = static_cast<int>(std::lround(std::clamp(parts->notify[k].time, 0.0f, 1.0f) * duration_sec * 1000.0f));
							for (const auto& nt : ntit->second)
							{
								if (_stricmp(nt.notetrack.c_str(), note_name) != 0)
								{
									continue;
								}
								if (nt.is_sound)
								{
									if (available_sounds.contains(utils::string::to_lower(nt.asset_name)))
									{
										used_sound_aliases.insert(nt.asset_name);
										events.push_back({time_ms, true, nt.asset_name, {}});
									}
								}
								else
								{
									auto fx_it = notetrack_fx_keys.find(nt.asset_name);
									if (fx_it == notetrack_fx_keys.end())
									{
										const auto key = std::format("zt_nt_{}", notetrack_fx_keys.size());
										fx_it = notetrack_fx_keys.emplace(nt.asset_name, key).first;
										effects += std::format("\n    level._effect[\"{}\"] = loadfx( \"{}\" );",
											key, target::particle_system::asset_name(nt.asset_name));
									}
									events.push_back({time_ms, false, fx_it->second, nt.tag_name});
								}
							}
						}
						std::stable_sort(events.begin(), events.end(),
							[](const timed_notetrack& a, const timed_notetrack& b) { return a.time_ms < b.time_ms; });
					}
				}

				if (!events.empty() && duration_ms > 0)
				{
					const auto fn_idx = notetrack_func_index++;
					anim_body += std::format(
						"\n    foreach ( ent in getentarray( \"zt_anim_{}\", \"targetname\" ) )\n"
						"    {{\n"
						"        ent scriptmodelplayanim( \"{}\" );\n"
						"        ent thread zt_anim_notetracks_{}();\n"
						"    }}",
						anim, anim, fn_idx);

					anim_notetrack_funcs += std::format(
						"\nzt_anim_notetracks_{}()\n"
						"{{\n"
						"    start_time = gettime();\n"
						"    duration = {};\n"
						"    loop_idx = 0;\n"
						"    for ( ;; )\n"
						"    {{\n"
						"        cycle_start = start_time + loop_idx * duration;\n",
						fn_idx, duration_ms);

					int last_ms = -1;
					for (const auto& ev : events)
					{
						if (ev.time_ms != last_ms)
						{
							anim_notetrack_funcs += std::format("        zt_wait_until( cycle_start + {} );\n", ev.time_ms);
							last_ms = ev.time_ms;
						}
						if (ev.is_sound)
						{
							anim_notetrack_funcs += std::format("        playsoundatpos( self.origin, \"{}\" );\n", ev.asset_key);
						}
						else
						{
							anim_notetrack_funcs += std::format(
								"        playfxontag( level._effect[\"{}\"], self, \"{}\" );\n",
								ev.asset_key, ev.tag_name);
						}
					}

					anim_notetrack_funcs +=
						"        loop_idx++;\n"
						"        zt_wait_until( start_time + loop_idx * duration );\n"
						"    }\n"
						"}\n";
				}
				else
				{
					anim_body += std::format("\n    foreach ( ent in getentarray( \"zt_anim_{}\", \"targetname\" ) )\n        ent scriptmodelplayanim( \"{}\" );",
						anim, anim);
				}
			}

			g_script_models.clear();
			{
				const auto ents_path = filesystem::get_dump_path() + std::format("maps\\mp\\{}.d3dbsp.ents", map);
				std::string ents_text;
				if (utils::io::read_file(ents_path, &ents_text))
				{
					std::set<std::string> mdl_names;
					const std::regex mdl_re(R"re((?:^|\n)497\s+"([^"]+)")re");
					for (std::sregex_iterator it(ents_text.begin(), ents_text.end(), mdl_re), end; it != end; ++it)
					{
						const auto name = (*it)[1].str();
						if (name.empty() || name[0] == '*' || name[0] == '?')
						{
							continue;
						}
						if (utils::io::file_exists(filesystem::get_dump_path() + "xmodel\\" + name + ".xmb"))
						{
							mdl_names.insert(name);
						}
					}
					for (const auto& fl : target::clip_map::scriptable_flickers())
					{
						for (const auto& state : fl.states)
						{
							if (!state.model.empty() && utils::io::file_exists(filesystem::get_dump_path() + "xmodel\\" + state.model + ".xmb"))
							{
								mdl_names.insert(state.model);
							}
						}
					}
					g_script_models = mdl_names;

					std::vector<std::pair<std::string, std::string>> struct_fx_targets;
					{
						const std::regex struct_fx_re(
							R"re(getstructarray\s*\(\s*"([^"]+)"\s*,\s*"targetname"\s*\)[\s\S]{0,240}?playfx\s*\(\s*(?:[\w\\]+::)?getfx\s*\(\s*"([^"]+)"\s*\))re",
							std::regex_constants::icase);
						for (std::sregex_iterator it(fx_gsc.begin(), fx_gsc.end(), struct_fx_re), end; it != end; ++it)
						{
							struct_fx_targets.emplace_back((*it)[1].str(), (*it)[2].str());
						}
					}

					std::unordered_map<std::string, std::vector<std::pair<std::string, std::string>>> target_tag_fxs;
					{
						const auto* script = source::db_find_x_asset_header_safe(source::ASSET_TYPE_RAWFILE, std::format("maps/mp/{}.gsc", map)).rawfile;
						const auto map_gsc = script ? rawfile_text(script) : std::string{};
						const std::regex block_re(R"re(getentarray\s*\(\s*"([^"]+)"\s*,\s*"targetname"\s*\)\s*\)\s*\{([^}]*)\})re", std::regex_constants::icase);
						const std::regex tag_fx_re(R"re(playfxontag\s*\(\s*(?:level\._effect\s*\[\s*"([^"]+)"\s*\]|(?:[\w\\]+::)?getfx\s*\(\s*"([^"]+)"\s*\))\s*,\s*[\w\.]+\s*,\s*"([^"]+)"\s*\))re", std::regex_constants::icase);
						for (std::sregex_iterator it(map_gsc.begin(), map_gsc.end(), block_re), end; it != end; ++it)
						{
							const auto tname = (*it)[1].str();
							const auto blk = (*it)[2].str();
							for (std::sregex_iterator fit(blk.begin(), blk.end(), tag_fx_re), fend; fit != fend; ++fit)
							{
								const auto fx = (*fit)[1].matched ? (*fit)[1].str() : (*fit)[2].str();
								const std::pair<std::string, std::string> entry{fx, (*fit)[3].str()};
								auto& vec = target_tag_fxs[tname];
								if (std::ranges::find(vec, entry) == vec.end())
								{
									vec.push_back(entry);
								}
							}
						}
					}

					std::set<std::string> param_anim_targets;
					std::vector<std::pair<std::string, std::string>> struct_fx_spawns;
					bool has_roofvent = false;
					const std::regex kv_re(R"re((?:^|\n)(?:"([^"]+)"|(\d+))\s+"([^"]*)")re");
					std::size_t pos = 0;
					while ((pos = ents_text.find('{', pos)) != std::string::npos)
					{
						const auto end_pos = ents_text.find('}', pos + 1);
						if (end_pos == std::string::npos)
						{
							break;
						}
						const auto block = ents_text.substr(pos + 1, end_pos - pos - 1);
						pos = end_pos + 1;

						std::string classname, targetname, model_name, script_params, origin;
						for (std::sregex_iterator it(block.begin(), block.end(), kv_re), end; it != end; ++it)
						{
							const auto k = (*it)[1].matched ? (*it)[1].str() : (*it)[2].str();
							const auto v = (*it)[3].str();
							if (k == "157" || k == "classname") classname = v;
							else if (k == "822" || k == "targetname") targetname = v;
							else if (k == "497" || k == "model") model_name = v;
							else if (k == "543" || k == "origin") origin = v;
							else if (k == "61049" || k == "script_parameters") script_params = v;
						}
						if (classname == "script_struct" && !targetname.empty() && !origin.empty())
						{
							for (const auto& [st_tname, st_fx] : struct_fx_targets)
							{
								if (st_tname == targetname)
								{
									std::istringstream iss(origin);
									double ox = 0.0, oy = 0.0, oz = 0.0;
									if (iss >> ox >> oy >> oz)
									{
										struct_fx_spawns.emplace_back(st_fx, std::format("({}, {}, {})", ox, oy, oz));
									}
								}
							}
							continue;
						}
						if (classname != "script_model")
						{
							continue;
						}
						if (!targetname.empty() && !script_params.empty() && add_precache_anim(script_params))
						{
							param_anim_targets.insert(targetname);
						}
						if (model_name == "com_roofvent2_animated" && targetname == "animated_model")
						{
							has_roofvent = true;
						}
					}

					for (const auto& tname : param_anim_targets)
					{
						anim_body += std::format(
							"\n    foreach ( ent in getentarray( \"{}\", \"targetname\" ) )\n"
							"    {{\n"
							"        if ( isdefined( ent.script_parameters ) )\n"
							"            ent scriptmodelplayanim( ent.script_parameters );\n",
							tname);
						if (const auto fit = target_tag_fxs.find(tname); fit != target_tag_fxs.end())
						{
							for (const auto& [fx_name, tag_name] : fit->second)
							{
								anim_body += std::format(
									"        if ( isdefined( level._effect ) && isdefined( level._effect[\"{}\"] ) )\n"
									"            playfxontag( level._effect[\"{}\"], ent, \"{}\" );\n",
									fx_name, fx_name, tag_name);
							}
						}
						anim_body += "    }";
					}
					if (has_roofvent && add_precache_anim("roofvent_rotate"))
					{
						anim_body +=
							"\n    foreach ( ent in getentarray( \"animated_model\", \"targetname\" ) )\n"
							"    {\n"
							"        if ( ent.model == \"com_roofvent2_animated\" )\n"
							"            ent scriptmodelplayanim( \"roofvent_rotate\" );\n"
							"    }";
					}
					for (const auto& [st_fx, st_origin] : struct_fx_spawns)
					{
						anim_body += std::format(
							"\n    if ( isdefined( level._effect ) && isdefined( level._effect[\"{}\"] ) )\n"
							"        playfx( level._effect[\"{}\"], {} );",
							st_fx, st_fx, st_origin);
					}
					const auto& flickers = target::clip_map::scriptable_flickers();
					for (auto i = 0u; i < flickers.size(); i++)
					{
						anim_body += std::format(
							"\n    foreach ( ent in getentarray( \"{}\", \"targetname\" ) )\n"
							"        ent thread zt_flicker( zt_flicker_states_{}() );",
							flickers[i].targetname, i);
					}
				}
			}

			std::string anim_func;
			if (!anim_body.empty())
			{
				anim_func = std::format("\nzt_play_animated_models()\n{{\n    wait( 0.05 );{}\n}}\n", anim_body);
				if (!anim_notetrack_funcs.empty())
				{
					anim_func += anim_notetrack_funcs;
					anim_func += R"(
zt_wait_until( target_ms )
{
    rem = ( target_ms - gettime() ) / 1000.0;
    if ( rem > 0.0 )
        wait( rem );
}
)";
				}
				const auto& flickers = target::clip_map::scriptable_flickers();
				for (auto i = 0u; i < flickers.size(); i++)
				{
					anim_func += std::format("\nzt_flicker_states_{}()\n{{\n    states = [];", i);
					for (auto s = 0u; s < flickers[i].states.size(); s++)
					{
						const auto& state = flickers[i].states[s];
						const auto model = state.model.empty() ? std::string{"undefined"} : std::format("\"{}\"", state.model);
						if (state.has_light)
						{
							anim_func += std::format("\n    states[{}] = zt_flicker_state( {}, {:.6f}, {:.6f}, {}, {}, {} );", s, model,
								state.light_scale_min, state.light_scale_max, state.transition_min, state.transition_max, state.transition_until_change ? 1 : 0);
						}
						else
						{
							anim_func += std::format("\n    states[{}] = zt_flicker_state( {} );", s, model);
						}

						for (const auto& change : state.changes)
						{
							anim_func += std::format("\n    states[{}] zt_flicker_change( {}, {}, {} );", s, change.target, change.delay_min, change.delay_max);
						}
					}
					anim_func += "\n    return states;\n}\n";
				}

				if (!flickers.empty())
				{
					anim_func += R"(
zt_flicker_state( model, scale_min, scale_max, transition_min, transition_max, transition_until_change )
{
    state = spawnstruct();
    state.model = model;
    state.scale_min = scale_min;
    state.scale_max = scale_max;
    state.transition_min = transition_min;
    state.transition_max = transition_max;
    state.transition_until_change = transition_until_change;
    state.changes = [];
    return state;
}

zt_flicker_change( target, delay_min, delay_max )
{
    change = spawnstruct();
    change.target = target;
    change.delay_min = delay_min;
    change.delay_max = delay_max;
    self.changes[self.changes.size] = change;
}

zt_flicker( states )
{
    light = undefined;
    base = 0;
    if ( isdefined( self.target ) )
        light = getent( self.target, "targetname" );
    if ( isdefined( light ) )
        base = light getlightintensity();

    scale = 1.0;
    from = 1.0;
    to = 1.0;
    start = 0;
    transition = 0;
    index = 0;
    for ( ;; )
    {
        state = states[index];
        if ( isdefined( state.model ) )
            self setmodel( state.model );

        next = undefined;
        delay = 0;
        foreach ( change in state.changes )
        {
            change_delay = randomintrange( change.delay_min, change.delay_max + 1 );
            if ( !isdefined( next ) || change_delay < delay )
            {
                next = change.target;
                delay = change_delay;
            }
        }

        if ( isdefined( state.scale_min ) )
        {
            from = scale;
            to = state.scale_min;
            if ( state.scale_max > state.scale_min )
                to = randomfloatrange( state.scale_min, state.scale_max );
            start = gettime();
            transition = randomintrange( state.transition_min, state.transition_max + 1 );
            if ( state.transition_until_change )
                transition = delay;
        }

        end = gettime() + delay;
        for ( ;; )
        {
            now = gettime();
            if ( isdefined( light ) )
            {
                scale = to;
                if ( now - start < transition )
                    scale = from + ( to - from ) * ( now - start ) / transition;
                light setlightintensity( base * scale );
            }

            if ( isdefined( next ) && now >= end )
                break;
            if ( !isdefined( next ) && ( !isdefined( light ) || now - start >= transition ) )
                return;
            wait( 0.05 );
        }

        index = next;
    }
}
)";
				}
			}
			level::dump_net_const_strings(dumped_anims);
			if (!g_script_models.empty())
			{
				ordered_json ncs_mdl;
				ncs_mdl["stringType"] = 0;
				ncs_mdl["sourceType"] = 0;
				ncs_mdl["stringList"] = std::vector<std::string>(g_script_models.begin(), g_script_models.end());
				utils::io::write_file(filesystem::get_dump_path() + "netconststrings\\ncs_mdl_level.json", ncs_mdl.dump(4), false);
			}
			g_script_anims = dumped_anims;

			std::string shadow_refresh_call;
			std::string shadow_refresh_func;
			{
				const auto map_vision_path = filesystem::get_dump_path() + std::format("vision\\{}.vision", map);
				std::string map_vision_text;
				if (utils::io::read_file(map_vision_path, &map_vision_text) && !map_vision_text.empty())
				{
					const std::regex sample_re(R"re((^|\r?\n)sunshadowSampleSizeNear\s+"([^"]*)")re");
					std::smatch sm;
					std::string target_sample = "1.0";
					if (std::regex_search(map_vision_text, sm, sample_re) && sm[2].str() == "1.0")
					{
						target_sample = "1.01";
					}
					std::string zt_vision_text = std::regex_search(map_vision_text, sample_re)
						? std::regex_replace(map_vision_text, sample_re, "$1sunshadowSampleSizeNear \"" + target_sample + "\"")
						: map_vision_text + std::format("\r\nsunshadowSampleSizeNear \"{}\"\r\n", target_sample);
					const auto zt_vision_rel = std::format("vision/{}_zt.vision", map);
					zonetool::filesystem::file wf(zt_vision_rel);
					wf.open("wb");
					wf.write(zt_vision_text);
					wf.close();

					ordered_json ncs_vsn;
					ncs_vsn["stringType"] = static_cast<int>(zonetool::iw7::NETCONSTSTRINGTYPE_VISION);
					ncs_vsn["sourceType"] = 0;
					ncs_vsn["stringList"] = std::vector<std::string>{
						std::format("vision/{}.vision", map),
						zt_vision_rel
					};
					utils::io::write_file(filesystem::get_dump_path() + "netconststrings\\ncs_vsn_level.json", ncs_vsn.dump(4), false);

					shadow_refresh_call = "\n    level thread zt_refresh_sunshadow();";
					shadow_refresh_func = std::format(R"(
zt_refresh_sunshadow()
{{
    for ( ;; )
    {{
        level waittill( "connected", player );
        player thread zt_refresh_sunshadow_player();
    }}
}}

zt_refresh_sunshadow_player()
{{
    self endon( "disconnect" );
    self waittill( "spawned_player" );
    wait( 0.5 );
    self visionsetnakedforplayer( "{0}_zt", 0 );
}}
)", map);
				}
			}

			std::string sound_body;
			if (!amb_alias.empty() && available_sounds.contains(utils::string::to_lower(amb_alias)))
			{
				used_sound_aliases.insert(amb_alias);
			}
			for (const auto& s : loop_sounds)
			{
				if (available_sounds.contains(utils::string::to_lower(s.alias)))
				{
					used_sound_aliases.insert(s.alias);
					sound_body += std::format("\n    e = spawn( \"script_origin\", {} );\n    e playloopsound( \"{}\" );", s.origin, s.alias);
				}
			}
			bool has_interval = false;
			for (const auto& s : interval_sounds)
			{
				if (available_sounds.contains(utils::string::to_lower(s.alias)))
				{
					used_sound_aliases.insert(s.alias);
					sound_body += std::format("\n    level thread zt_interval_sound( {}, \"{}\", {}, {} );",
						s.origin, s.alias, s.delay_min, s.delay_max);
					has_interval = true;
				}
			}
			std::string sound_precache;
			for (const auto& alias : used_sound_aliases)
			{
				sound_precache += std::format("\n    precachesound( \"{}\" );", alias);
			}
			std::string sound_func;
			if (!sound_body.empty())
			{
				sound_func = std::format("\nzt_play_map_sounds()\n{{\n    wait( 0.5 );{}\n}}\n", sound_body);
				if (has_interval)
				{
					sound_func += R"(
zt_interval_sound( origin, alias, min_delay, max_delay )
{
    for ( ;; )
    {
        wait( randomfloatrange( min_delay, max_delay ) );
        playsoundatpos( origin, alias );
    }
}
)";
				}
			}

			const auto anim_call = anim_func.empty() ? std::string{} : "\n    level thread zt_play_animated_models();";
			const auto sound_call = sound_func.empty() ? std::string{} : "\n    level thread zt_play_map_sounds();";

			level::dump_script(std::format("scripts/mp/maps/{}/{}", map, map), std::format(R"(main()
{{{}{}{}
    scripts\mp\load::main();{}{}{}
    scripts\mp\compass::setupminimap( "compass_map_{}" );
    game["attackers"] = "allies";
    game["defenders"] = "axis";
    game["allies_outfit"] = "urban";
    game["axis_outfit"] = "woodland";
}}
{}{}{})", effects, anim_precache, sound_precache, shadow_refresh_call, anim_call, sound_call, map, shadow_refresh_func, anim_func, sound_func));
		}

		void dump_asset(const std::int32_t type, void* header)
		{
			namespace source = zonetool::h1;
			namespace target = zonetool::h1::converter::iw7;

			switch (type)
			{
			case source::ASSET_TYPE_IMAGE:
			{
				const auto img = header_as<source::GfxImage>(header);
				{
					static std::mutex mark_img_mutex;
					std::lock_guard lock(mark_img_mutex);
					target::particle_system::mark_dumped_image(img->name);
				}
				target::gfximage::dump(img);
				break;
			}
			case source::ASSET_TYPE_MATERIAL:
			{
				const auto material = header_as<source::Material>(header);
				{
					static std::mutex mat_state_mutex;
					std::lock_guard lock(mat_state_mutex);
					target::particle_system::mark_dumped_material(material->name);
					if (material->techniqueSet && material->techniqueSet->name
						&& std::string_view(material->techniqueSet->name).starts_with("wc_sky") && material->constantCount == 1)
					{
						std::lock_guard vision_lock(g_vision_mutex);
						g_sky_intensity = material->constantTable[0].literal[0];
						target::particle_system::set_sky_intensity(g_sky_intensity);
						if (material->textureCount >= 1 && material->textureTable && material->textureTable[0].u.image
							&& material->textureTable[0].u.image->name)
						{
							g_sky_image_name = material->textureTable[0].u.image->name;
						}
						ZONETOOL_INFO("sky material \"%s\" constant \"%.12s\" = %g", material->name, material->constantTable[0].name, g_sky_intensity);
						for (const auto& [map, entry] : g_vision_cache)
						{
							flush_h1_vision(entry);
						}
					}
				}
				target::material::dump(material);
				break;
			}
			case source::ASSET_TYPE_XMODEL:
			{
				const auto mdl = header_as<source::XModel>(header);
				{
					static std::mutex mdl_state_mutex;
					std::lock_guard lock(mdl_state_mutex);
					target::particle_system::mark_dumped_model(mdl->name);
				}
				target::xmodel::dump(mdl);
				break;
			}
			case source::ASSET_TYPE_XMODEL_SURFS:
			{
				const auto surfs = header_as<source::XModelSurfs>(header);
				{
					static std::mutex surf_state_mutex;
					std::lock_guard lock(surf_state_mutex);
					target::particle_system::mark_dumped_surfs(surfs->name);
				}
				target::xsurface::dump(surfs);
				break;
			}
			case source::ASSET_TYPE_PATHDATA:
				target::path_data::dump(header_as<source::PathData>(header));
				break;
			case source::ASSET_TYPE_CLIPMAP:
			{
				const auto clipmap = header_as<source::clipMap_t>(header);
				target::clip_map::dump(clipmap);
				if (const auto eye_z = target::clip_map::playable_eye_z(); eye_z.has_value())
				{
					std::lock_guard vision_lock(g_vision_mutex);
					g_playable_eye_z = eye_z;
					for (const auto& [map, entry] : g_vision_cache)
					{
						flush_h1_vision(entry);
					}
				}
				break;
			}
			case source::ASSET_TYPE_COMWORLD:
			{
				const auto world = header_as<source::ComWorld>(header);
				if (world && world->primaryLights && world->primaryLightCount > 1)
				{
					for (auto i = 1u; i < world->primaryLightCount; i++)
					{
						if (world->primaryLights[i].type == source::GFX_LIGHT_TYPE_DIR)
						{
							std::lock_guard vision_lock(g_vision_mutex);
							g_sun_color = {world->primaryLights[i].color[0], world->primaryLights[i].color[1], world->primaryLights[i].color[2]};
							for (const auto& [map, entry] : g_vision_cache)
							{
								flush_h1_vision(entry);
							}
							break;
						}
					}
				}
				target::com_world::dump(world);
				break;
			}
			case source::ASSET_TYPE_FX:
				target::particle_system::dump(header_as<source::FxEffectDef>(header));
				break;
			case source::ASSET_TYPE_FXWORLD:
				target::fx_world::dump(header_as<source::FxWorld>(header));
				break;
			case source::ASSET_TYPE_GFXWORLD:
			{
				const auto world = header_as<source::GfxWorld>(header);
				target::gfx_world::dump(world);
				{
					static std::mutex world_name_mutex;
					std::lock_guard lock(world_name_mutex);
					g_level_world = world->name ? world->name : "";
				}
				break;
			}
			case source::ASSET_TYPE_GLASSWORLD:
				target::glass_world::dump(header_as<source::GlassWorld>(header));
				break;
			case source::ASSET_TYPE_LOCALIZE_ENTRY:
				source::localize::dump(header_as<source::LocalizeEntry>(header));
				break;
			case source::ASSET_TYPE_RAWFILE:
			{
				const auto rawfile = header_as<source::RawFile>(header);
				const auto name = utils::string::to_lower(rawfile->name);
				if (name.starts_with("vision/") && name.ends_with(".vision"))
				{
					const auto map = map_from_path(name, "vision/", ".vision");
					std::lock_guard vision_lock(g_vision_mutex);
					auto& entry = g_vision_cache[map];
					entry.vision_name = name;
					entry.vision_text = rawfile_text(rawfile);
					flush_h1_vision(entry);
					break;
				}
				if (const auto map = map_from_path(name, "maps/createart/", "_fog_hdr.gsc"); !map.empty())
				{
					std::lock_guard vision_lock(g_vision_mutex);
					g_fog_hdr_text = rawfile_text(rawfile);
					for (const auto& [vision, entry] : g_vision_cache)
					{
						flush_h1_vision(entry);
					}
				}
				if (name.ends_with("_fx.gsc") && (name.starts_with("maps/mp/") || name.starts_with("maps/createfx/")))
				{
					g_level_scripts[name] = rawfile_text(rawfile);
				}

				source::rawfile::dump(rawfile);
				break;
			}
			case source::ASSET_TYPE_STRINGTABLE:
			{
				const auto* st = header_as<source::StringTable>(header);
				if (st && st->name)
				{
					const auto name = utils::string::to_lower(st->name);
					if (const auto map = map_from_path(name, "maps/createart/", "_lightsets_hdr.csv"); !map.empty())
					{
						std::string csv;
						for (int r = 0; r < st->rowCount; r++)
						{
							for (int c = 0; c < st->columnCount; c++)
							{
								if (c > 0) csv.push_back(',');
								const auto* val = st->values[r * st->columnCount + c].string;
								if (val) csv.append(val);
							}
							csv.push_back('\n');
						}
						std::lock_guard vision_lock(g_vision_mutex);
						auto& entry = g_vision_cache[map];
						entry.lightsets_hdr_text = std::move(csv);
						flush_h1_vision(entry);
					}
					else if (const auto snd_map = map_from_path(name, "soundtables/", ".csv"); !snd_map.empty())
					{
						for (int r = 1; r < st->rowCount; r++)
						{
							if (st->columnCount >= 3)
							{
								const auto* c0 = st->values[r * st->columnCount + 0].string;
								const auto* stream = st->values[r * st->columnCount + 1].string;
								if (!stream || !*stream)
								{
									stream = st->values[r * st->columnCount + 2].string;
								}
								if (c0 && stream && *stream && utils::string::to_lower(c0) == snd_map)
								{
									g_map_ambience[snd_map] = stream;
									break;
								}
							}
						}
					}
				}
				source::string_table::dump(header_as<source::StringTable>(header));
				break;
			}
			case source::ASSET_TYPE_STRUCTURED_DATA_DEF:
				source::structured_data_def_set::dump(header_as<source::StructuredDataDefSet>(header));
				break;
			case source::ASSET_TYPE_TTF:
				source::ttf_def::dump(header_as<source::TTFDef>(header));
				break;
			default:
				break;
			}
		}
		void write_build_csv(const std::string& zone_name, const zonetool::h1::converter::iw7::techset::stock_techsets& stock_techsets)
		{
			const auto map = utils::string::to_lower(std::filesystem::path(g_level_world).stem().string());
			const auto dump_path = std::filesystem::path(filesystem::get_dump_path());
			const auto world = std::format("maps/mp/{}.d3dbsp", map);

			std::vector<std::string> rows;
			for (const auto& zone : stock_techsets.zones)
			{
				rows.emplace_back("require," + zone);
			}

			const auto list_files = [&](const std::string& folder, const std::string& extension, const std::string& type)
			{
				std::vector<std::string> names;
				if (!std::filesystem::is_directory(dump_path / folder))
				{
					return;
				}

				for (const auto& entry : std::filesystem::recursive_directory_iterator(dump_path / folder))
				{
					const auto path = entry.path().generic_string();
					if (entry.is_regular_file() && path.ends_with(extension))
					{
						const auto relative = std::filesystem::relative(entry.path(), dump_path / folder).generic_string();
						names.emplace_back(relative.substr(0, relative.size() - extension.size()));
					}
				}

				std::ranges::sort(names);
				for (const auto& name : names)
				{
					rows.emplace_back(type + "," + name);
				}
			};

			list_files("netconststrings", ".json", "netconststrings");
			if (std::filesystem::exists(dump_path / "materials" / std::format("compass_map_{}.json", map)))
			{
				rows.emplace_back(std::format("material,compass_map_{}", map));
			}
			if (std::filesystem::exists(dump_path / "vision" / std::format("{}.vision", map)))
			{
				rows.emplace_back(std::format("rawfile,vision/{}.vision", map));
			}
			if (std::filesystem::exists(dump_path / "vision" / std::format("{}_zt.vision", map)))
			{
				rows.emplace_back(std::format("rawfile,vision/{}_zt.vision", map));
			}
			if (!g_map_clut_image.empty())
			{
				rows.emplace_back("image," + g_map_clut_image);
			}
			rows.emplace_back(std::format("scriptfile,scripts/mp/maps/{}/{}", map, map));
			for (const auto* type : {"com_map", "fx_map", "gfx_map", "map_ents", "glass_map"})
			{
				rows.emplace_back(std::format("{},{}", type, world));
			}
			if (std::filesystem::exists(dump_path / std::format("{}.navmesh", world)))
			{
				rows.emplace_back(std::format("navmesh,{}", world));
			}
			rows.emplace_back(std::format("col_map,{}", world));
			for (const auto& techset : stock_techsets.names)
			{
				rows.emplace_back("techset," + techset);
			}
			for (const auto* techset : {"wc_h1_ocean", "wc_h1_ocean_foam"})
			{
				if (std::filesystem::exists(dump_path / "techsets" / std::format("{}.techset", techset)))
				{
					rows.emplace_back(std::format("techset,{}", techset));
				}
			}
			for (const auto& model : g_script_models)
			{
				rows.emplace_back("xmodel," + model);
			}
			for (const auto& anim : g_script_anims)
			{
				rows.emplace_back("xanim," + anim);
			}
			if (std::filesystem::exists(dump_path / "soundbank" / std::format("{}.all.json", map)))
			{
				rows.emplace_back(std::format("soundbank,{}.all", map));
			}
			list_files("particlesystem", ".iw7VFX", "vfx");

			std::string text;
			for (const auto& row : rows)
			{
				text += row + "\n";
			}

			utils::io::write_file((dump_path / (zone_name + ".csv")).string(), text, false);
			ZONETOOL_INFO("Wrote IW7 build CSV \"%s.csv\" with %zu rows", zone_name.data(), rows.size());
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			g_iw7_folder = target_game_path;
		}

		void finish(const std::string& map_name)
		{
			namespace source = zonetool::h1;
			namespace target = zonetool::h1::converter::iw7;
			zonetool::timing::accumulator finish_acc;

			{
				const auto map = utils::string::to_lower(g_level_world.empty() ? map_name : std::filesystem::path(g_level_world).stem().string());
				const auto clut_name = "clut_" + map;
				if (auto* clut = source::db_find_x_asset_header_safe(source::ASSET_TYPE_CLUT, clut_name.c_str()).clut; clut && target::gfximage::dump_clut(clut, map + "_clut"))
				{
					g_map_clut_image = map + "_clut";
				}
			}

			{
				std::lock_guard vision_lock(g_vision_mutex);
				for (const auto& [map, entry] : g_vision_cache)
				{
					flush_h1_vision(entry);
				}
			}

			if (g_sky_intensity > 10.0f && !g_sky_image_name.empty())
			{
				if (auto* sky_img = source::db_find_x_asset_header_safe(source::ASSET_TYPE_IMAGE, g_sky_image_name.c_str()).image)
				{
					const zonetool::timing::scoped_bucket b(finish_acc, "dump_scaled_bc6h_cube");
					target::gfximage::dump_scaled_bc6h_cube(sky_img, g_sky_intensity / 10.0f);
				}
			}

			if (!g_level_world.empty())
			{
				const auto map = utils::string::to_lower(std::filesystem::path(g_level_world).stem().string());
				const auto ents_path = filesystem::get_dump_path() + std::format("maps\\mp\\{}.d3dbsp.ents", map);
				std::string ents_text;
				if (utils::io::read_file(ents_path, &ents_text))
				{
					const std::regex mdl_re(R"re((?:^|\n)497\s+"([^"]+)")re");
					for (std::sregex_iterator it(ents_text.begin(), ents_text.end(), mdl_re), end; it != end; ++it)
					{
						const auto name = (*it)[1].str();
						if (!name.empty() && name[0] != '*' && name[0] != '?')
						{
							target::particle_system::require_model(name.c_str());
						}
					}
				}
			}

			target::particle_system::set_sky_intensity(g_sky_intensity);
			{
				const zonetool::timing::scoped_bucket b(finish_acc, "particle_system::finish");
				target::particle_system::finish();
			}
			if (!g_level_world.empty())
			{
				const zonetool::timing::scoped_bucket b(finish_acc, "dump_level");
				const auto world = g_level_world;
				dump_level(world.c_str());
			}
			target::techset::stock_techsets stock_techsets;
			{
				const zonetool::timing::scoped_bucket b(finish_acc, "dump_stock_techsets");
				stock_techsets = target::techset::dump_stock_techsets(g_iw7_folder);
			}
			if (!g_level_world.empty())
			{
				const zonetool::timing::scoped_bucket b(finish_acc, "write_build_csv");
				write_build_csv(map_name, stock_techsets);
			}
			finish_acc.print_summary("h1_iw7 converter finish");
			target::gfximage::print_and_reset_stats();
			image_compress::print_and_reset_stats();
			target::xmodel::clear_dynamic_physics();
			target::clip_map::clear_scriptable_anims();
			g_vision_cache.clear();
			g_level_scripts.clear();
			g_map_ambience.clear();
			g_level_world.clear();
			g_script_models.clear();
			g_script_anims.clear();
			g_sky_intensity = 4.0f;
			g_sun_color = {1.0f, 1.0f, 1.0f};
			g_playable_eye_z.reset();
			g_sky_image_name.clear();
			g_map_clut_image.clear();
			g_fog_hdr_text.clear();
		}

		std::vector<std::string> required_zones(const std::string&)
		{
			return {"code_post_gfx_mp", "techsets_common_core_mp", "common_core_mp", "patch_common_core_mp", "techsets_common_mp", "common_mp", "patch_common_mp"};
		}
	}

	const converter& definition()
	{
		static const converter h1_iw7
		{
			.source = "h1",
			.target = "iw7",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return h1_iw7;
	}
}
