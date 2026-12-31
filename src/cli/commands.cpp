#include <std_include.hpp>
#include "commands.hpp"

namespace zonetool::cli
{
	namespace
	{
		bool is_flag(const std::string& arg)
		{
			return arg.size() > 1 && arg[0] == '-' && arg[1] != '-';
		}

		std::vector<std::string> without_flags(const std::span<const std::string> args)
		{
			std::vector<std::string> result;
			std::ranges::copy_if(args, std::back_inserter(result), [](const std::string& arg)
			{
				return !is_flag(arg);
			});
			return result;
		}

		const std::array dump_options
		{
			option{"-dds", "write images as DDS too"},
			option{"-dump_streamed_image", "read & write imagefile*.pak (streamed images)"},
			option{"-stream_images <file>", "write the loaded images named in <file> as streamed images (H1)"},
			option{"-stream_path <folder>", "adds the .xpak files of a second install of the source game (jup)"},
			option{"-dump_streamed_sound", "writes soundfile*.pak streams as loaded sounds (h1)"},
			option{"-dump_shaders", "writes the DXIL of each technique to techsets/<stage>/ (jup, t10 and sat)"},
			option{"-castdump", "writes .cast next to each xmodel/xanim"},
			option{"-lambert", "uses stock lambert techsets (iw8 -> iw7)"},
			option{"-max_image_size <n>", "limits images to pixels on the longest side (H1 -> IW7, T9 -> T7 and IW7+ only)"},
			option{"-stock_techsets", "uses stock techsets instead of the source shaders (iw8 -> iw9 -> jup -> t10)"},
			option{"-no_gpu", "compresses BC6H and BC7 images on CPU (iw7 -> iw8)"},
			option{"-display_name <name>", "map name shown in game (t9 -> t7)"},
			option{"-look <name=value,...>", "changes the matched light values: sky_picture, sun_red, sun_green, sun_blue, direct_light, sun_haze, highlight_knee, highlight_range, mist, mist_light (t9 -> t7)"},
			option{"-reference_map <zone>", "stock BO3 map with the same layout, fills game mode data that T9 lacks (t9 -> t7)"},
			option{"-convert_only <type>", "converts only one asset group (e.g. fx for t7 -> iw7)"},
			option{"-separate_static_models", "leaves out the IW7 static model limits, for a zone that goes on to H1 (t7 -> iw7)"},
			option{"-h1_shaders", "keeps the BO3 vertices of surfaces that t7 -> h1 draws (t7 -> iw7)"},
			option{"-direct <modules>", "converts only these parts of a map, joined with + (t7 -> h1)"},
			option{"-camos <sets>", "converts only these camo sets of a weapon, joined with + (t7 -> h1)"},
			option{"-menu_images <names>", "also converts these images, joined with + (t7 -> h1)"},
			option{"-camo_templates", "converts the camo sets of a weapon into one material each for guns of any game (t7 -> h1)"},
			option{"-all_assets", "converts every asset of a map zone, not only the ones the map uses (t7 -> iw7)"},
			option{"-map_script <file>", "adds a GSC file with the events of a zombies map (t7 -> iw7)"},
			option{"-iw7_map_name <name>", "names the converted map (t7 -> iw7)"},
			option{"-h1_map_name <name>", "names the converted map (iw7 -> h1, t7 -> h1)"},
		};

		const std::array build_options
		{
			option{"-use_usermaps", "writes zone to usermaps/<zone>/ (t7: usermaps/<zone>/zone/) instead of zone/"},
			option{"-copy_to <folder>", "copies .ff, .pak, _soundfile.pak, .xpak and .xsub to folder"},
			option{"-more_memory", "doubles zone memory limit"},
			option{"-keep_mp_traverse_nodes", "keeps invalid mp traverse nodes in aipaths (h2)"},
			option{"-uncompressed", "writes zone without compression (iw8/iw9/jup/t10)"},
			option{"-compression <level>", "Oodle level: superfast, veryfast, fast (default), normal, optimal, optimal2"},
			option{"-fast", "uses SuperFast Oodle compression (fastest builds)"},
			option{"-optimal", "uses Optimal1 Oodle compression (smallest .ff, slower)"},
		};
	}

	std::span<const option> global_options()
	{
		static const std::array list
		{
			option{"-game <name>", "source game"},
			option{"-path <folder>", "source game folder"},
			option{"-target_path <folder>", "target game folder"},
			option{"-cache_path <folder>", "cache folder (overrides %LOCALAPPDATA%/zonetool; also used for chain scratch)"},
			option{"-no_cache", "ignores cache and writes all files"},
			option{"-no_ram_chain", "disables in-RAM intermediate zones during multi-hop chain ports"},
			option{"-quiet", "suppresses info logs and progress bar (warnings and errors still print)"},
			option{"-threads <n>", "limit worker threads"},
		};

		return list;
	}

	std::span<const command> commands()
	{
		static const std::array list
		{
			command{"inspect", "inspect <zone> | inspect --all", "Shows the fastfile header and container data", inspect},
			command{"dumpzone", "dumpzone <zone> [--target <game>]", "Writes assets of a zone to dump/<zone>/ (supports multi-hop chains e.g. iw7 -> t10)", dump_zone, dump_options},
			command{"dumpmap", "dumpmap <map> [--target <game>] [--skip-common]", "Writes map zones to dump/<map>/ (h1, h2, iw6, s1, iw3/iw4/iw5 -> h1)",
				dump_map, dump_options},
			command{"dumpasset", "dumpasset <type> <name|*> <zone> [--target <game>]", "Writes one asset (* = all of the type) to dump/assets/",
				dump_asset, dump_options},
			command{"verifyzone", "verifyzone <zone> | verifyzone --all", "Reads every asset and checks the zone", verify_zone},
			command{"listzone", "listzone <zone> | listzone --all", "Writes the asset list to asset_listing/<game>/", list_zone},
			command{"listzones", "listzones", "Prints name of every zone the game has, one per line", list_zones},
			command{"buildzone", "buildzone <zone>", "Builds zone/<zone>.ff from zone_source/<zone>.csv and zonetool/<zone>/",
				build_zone, build_options},
			command{"generatecsv", "generatecsv <map> [sp] [--path <dir>]...", "Writes zone_source/<map>.csv from zonetool/<map>/",
				generate_csv},
		};

		return list;
	}

	bool execute(const settings& settings, const std::span<const std::string> all_args)
	{
		const auto args = without_flags(all_args);
		if (args.empty())
		{
			return true;
		}

		for (const auto& command : commands())
		{
			if (command.name == args.front())
			{
				command.handler(settings, std::span(args).subspan(1));
				return true;
			}
		}

		std::cout << std::format("unknown command \"{}\"\n", args.front());
		return false;
	}
}
