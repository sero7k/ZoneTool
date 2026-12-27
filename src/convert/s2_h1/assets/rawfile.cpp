#include <std_include.hpp>

#include "../include.hpp"
#include "rawfile.hpp"
#include "scriptfile.hpp"

#include <utils/compression.hpp>
#include <utils/string.hpp>

namespace zonetool::s2::converter::h1::rawfile
{
	namespace
	{
		const std::unordered_map<std::string, std::string> h1_vision_dvars =
		{
			{"4389", "r_filmEnable"},
			{"1485", "r_filmContrast"},
			{"5216", "r_filmBrightness"},
			{"1558", "r_filmDesaturation"},
			{"191", "r_filmDesaturationDark"},
			{"2437", "r_filmInvert"},
			{"283", "r_filmLightTint"},
			{"4713", "r_filmMediumTint"},
			{"1168", "r_filmDarkTint"},
			{"2534", "r_glow"},
			{"3804", "r_glowRadius0"},
			{"470", "r_glowBloomPinch"},
			{"2579", "r_glowBloomCutoff"},
			{"4522", "r_glowBloomDesaturation"},
			{"5303", "r_glowBloomIntensity0"},
			{"5235", "r_glowUseAltCutoff"},
			{"2696", "r_volumeLightScatter"},
			{"2564", "r_volumeLightScatterLinearAtten"},
			{"3758", "r_volumeLightScatterQuadraticAtten"},
			{"750", "r_volumeLightScatterAngularAtten"},
			{"3070", "r_volumeLightScatterDepthAttenNear"},
			{"5444", "r_volumeLightScatterDepthAttenFar"},
			{"4506", "r_volumeLightScatterBackgroundDistance"},
			{"3200", "r_volumeLightScatterColor"},
			{"4638", "r_volumeLightScatterEv"},
			{"5332", "r_rimLightBias"},
			{"915", "r_rimLightFalloffMinDistance"},
			{"5574", "r_rimLightFalloffMaxDistance"},
			{"284", "r_unlitSurfaceHDRScalar"},
			{"1097", "r_litSurfaceHDRScalar"},
			{"5622", "r_chromaticAberrationMode"},
			{"2844", "r_chromaticSeparation"},
			{"700", "r_chromaticAberrationAlpha"},
		};

		const std::unordered_set<std::string_view> h1_lighting_dvars =
		{
			"r_filmenable", "r_filmcontrast", "r_filmbrightness", "r_filmdesaturation", "r_filmdesaturationdark", "r_filminvert",
			"r_filmlighttint", "r_filmmediumtint", "r_filmdarktint", "r_glow", "r_glowradius0", "r_glowbloompinch",
			"r_glowbloomcutoff", "r_glowbloomdesaturation", "r_glowbloomintensity0", "r_glowusealtcutoff", "r_glowaltcutoff",
			"r_glowaltcolorscaler", "r_glowaltcolorscaleg", "r_glowaltcolorscaleb", "r_volumelightscatter",
			"r_volumelightscatterlinearatten", "r_volumelightscatterquadraticatten", "r_volumelightscatterangularatten",
			"r_volumelightscatterdepthattennear", "r_volumelightscatterdepthattenfar", "r_volumelightscatterbackgrounddistance",
			"r_volumelightscattercolor", "r_volumelightscatterev", "r_rimlight0pitch", "r_rimlight0heading",
			"r_rimlightdiffuseintensity", "r_rimlightspecintensity", "r_rimlightbias", "r_rimlightpower", "r_rimlight0color",
			"r_rimlightfalloffmindistance", "r_rimlightfalloffmaxdistance", "r_rimlightfalloffminintensity",
			"r_unlitsurfacehdrscalar", "r_litsurfacehdrscalar", "r_chromaticaberrationmode", "r_chromaticseparation",
			"r_chromaticaberrationalpha", "r_hdrskyintensity", "r_hdrskycolortint", "r_primarylightusetweaks",
			"r_primarylighttweakdiffusestrength", "r_primarylighttweakspecularstrength", "r_charlightambient",
			"r_viewmodelprimarylightusetweaks", "r_viewmodelprimarylighttweakdiffusestrength",
			"r_viewmodelprimarylighttweakspecularstrength", "r_viewmodellightambient", "r_lightoverride",
		};

		const std::unordered_set<std::string> h1_fog_fields = // CG_ParseClientVisionSetTriggers ends the set at an unknown field
		{
			"startdist", "halfwaydist", "red", "green", "blue", "maxopacity", "transitiontime", "stagedvisionsets", "sunfogenabled", "sunred",
			"sungreen", "sunblue", "sundir", "sunbeginfadeangle", "sunendfadeangle", "normalfogscale", "hdrcolorintensity", "hdrsuncolorintensity",
			"hdroverride", "skyfogintensity", "skyfogminangle", "skyfogmaxangle", "heightfogenabled", "heightfogbaseheight",
			"heightfoghalfplanedistance", "atmosfogenabled", "atmosfogsunfogcolor", "atmosfoghazecolor", "atmosfoghalfplanedistance",
			"atmosfoghazestrength", "atmosfoghazespread", "atmosfoginscatterstrength", "atmosfogextinctionstrength", "atmosfogstartdistance",
			"atmosfogdistancescale", "atmosfogskydistance", "atmosfogskyangularfalloffenabled", "atmosfogskyfalloffstartangle",
			"atmosfogskyfalloffanglerange", "atmosfogsundirection", "atmosfogheightfogenabled", "atmosfogheightfoghalfplanedistance",
			"atmosfogheightfogbaseheight",
		};

		std::string read_rawfile(const RawFile& asset)
		{
			if (!asset.compressedLen)
			{
				return {asset.buffer, static_cast<std::size_t>(asset.len)};
			}

			return utils::compression::zlib::decompress({asset.buffer, static_cast<std::size_t>(asset.compressedLen)});
		}

		std::string convert_vision(const RawFile& asset)
		{
			std::string text;
			for (auto line : utils::string::split(read_rawfile(asset), '\n'))
			{
				if (line.ends_with('\r'))
				{
					line.pop_back();
				}

				const auto separator = line.find(' ');
				const auto dvar = h1_vision_dvars.find(line.substr(0, separator));
				if (dvar != h1_vision_dvars.end() && separator != std::string::npos)
				{
					text += dvar->second + line.substr(separator) + "\n";
				}
			}

			return text;
		}

		std::string remove_dev_blocks(std::string source)
		{
			for (auto start = source.find("/$"); start != std::string::npos; start = source.find("/$", start))
			{
				const auto end = source.find("$/", start + 2);
				source.erase(start, end == std::string::npos ? std::string::npos : end + 2 - start);
			}

			return source;
		}

		std::string convert_fog(const std::string& source)
		{
			static const std::regex field(R"re(^\s*ent\.(\w+)\s*=)re");

			std::string text;
			for (auto line : utils::string::split(remove_dev_blocks(source), '\n'))
			{
				if (line.ends_with('\r'))
				{
					line.pop_back();
				}

				if (line.find("setupfog") != std::string::npos)
				{
					break;
				}

				std::smatch match;
				if (!std::regex_search(line, match, field) || h1_fog_fields.contains(utils::string::to_lower(match[1].str())))
				{
					text += line + "\n";
				}
			}

			return text + "setupfog()\n{\n}\n";
		}
	}

	std::optional<std::string> convert_dvar_name(const std::string_view name)
	{
		if (const auto dvar = h1_vision_dvars.find(std::string(name)); dvar != h1_vision_dvars.end())
		{
			return dvar->second;
		}

		if (h1_lighting_dvars.contains(utils::string::to_lower(std::string(name))))
		{
			return std::string(name);
		}

		return {};
	}

	void dump(RawFile* asset)
	{
		if (!asset->buffer)
		{
			return;
		}

		const std::string name = asset->name;
		if (name.ends_with(".gsc") && scriptfile::dump_source(name, read_rawfile(*asset)))
		{
			return;
		}

		if (name.starts_with("vision/") && name.ends_with(".vision"))
		{
			write_file(name, convert_vision(*asset));
		}
		else if (name.starts_with("maps/createart/") && name.ends_with("_fog_hdr.gsc"))
		{
			write_file(name, convert_fog(read_rawfile(*asset)));
		}
		else
		{
			return;
		}

		add_csv_row("rawfile", name);
	}
}
