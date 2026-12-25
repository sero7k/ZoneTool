#include <std_include.hpp>
#include "createfx.hpp"
#include "../sound.hpp"

namespace zonetool::t7::converter::h1::effects
{
	namespace
	{
		constexpr auto max_effects = 256u; // 0x14020CF10
		constexpr auto max_id_length = 63u;
		constexpr auto max_exploder = 255u;

		std::string make_number(const float value) // no exponent, GSC cannot read one
		{
			auto text = std::format("{:.4f}", value);
			text.erase(text.find_last_not_of('0') + 1);
			if (text.ends_with('.'))
			{
				text.pop_back();
			}

			return text == "-0" ? "0" : text;
		}

		std::string make_vector(const std::array<float, 3>& value)
		{
			return std::format("({}, {}, {})", make_number(value[0]), make_number(value[1]), make_number(value[2]));
		}

		std::string make_seconds(const int milliseconds)
		{
			return make_number(static_cast<float>(milliseconds) / 1000.0f);
		}

		std::string make_entry(const std::string_view create, const std::string& id, const placement& place, const int delay_ms)
		{
			return std::format("\tent = {}( \"{}\" );\n\tent set_origin_and_angles( {}, {} );\n\tent.v[ \"fxid\" ] = \"{}\";\n\tent.v[ \"delay\" ] = {};\n",
				create, id, make_vector(place.origin), make_vector(place.angles), id, make_seconds(delay_ms));
		}

		std::string make_loop_sounds(const placement& place, const std::vector<effect_name>& effects)
		{
			std::string entries;
			const auto effect = std::ranges::find(effects, effect_key{place.effect, place.variant}, &effect_name::source);
			for (const auto& alias : effect->loop_sounds)
			{
				entries += std::format("\tent = createLoopSound();\n\tent set_origin_and_angles( {}, {} );\n\tent.v[ \"soundalias\" ] = \"{}\";\n\n\n", // 0x14020C5B0
					make_vector(place.origin), make_vector(place.angles), alias);
			}

			return entries;
		}

		std::string make_exploder_entry(const std::string& id, const placement& place, const exploder& source, const unsigned int number)
		{
			const auto delay = source.delay_ms > 0 ? source.delay_ms : place.delay_ms;
			auto entry = make_entry("createExploder", id, place, delay) + std::format("\tent.v[ \"exploder\" ] = \"{}\";\n", number);
			if (const auto alias = source.sound.empty() ? "" : sound::use(source.sound); !alias.empty())
			{
				entry += std::format("\tent.v[ \"soundalias\" ] = \"{}\";\n", alias);
			}

			return entry + "\n\n";
		}

		std::string make_game_mode(const std::string& mode)
		{
			static const std::unordered_map<std::string, std::string> renamed
			{
				{"tdm", "war"},
				{"dem", "dd"},
				{"koth", "hp"},
			};

			const auto found = renamed.find(mode);
			return found != renamed.end() ? found->second : mode;
		}

		std::string make_mode_effects(const std::vector<placement>& placements, const std::map<effect_key, std::string>& ids)
		{
			std::string script;
			for (const auto& place : placements)
			{
				const auto id = ids.find({place.effect, place.variant});
				if (place.game_modes.empty() || id == ids.end())
				{
					continue;
				}

				std::string condition;
				for (const auto& mode : place.game_modes)
				{
					condition += std::format("{}mode == \"{}\"", condition.empty() ? "" : " || ", make_game_mode(mode));
				}

				script += std::format("\tif ( {} )\n\t\tplay_effect( \"{}\", {}, {}, {} );\n", condition, id->second, make_vector(place.origin),
					make_vector(place.angles), make_seconds(place.delay_ms));
			}

			return script.empty() ? script : "\nplay_mode_effects()\n{\n\tmode = getdvar( \"g_gametype\" );\n" + script + "}\n"
				"\nplay_effect( id, origin, angles, delay )\n{\n"
				"\tent = spawnfx( level._effect[ id ], origin, anglestoforward( angles ), anglestoup( angles ) );\n"
				"\ttriggerfx( ent, delay );\n}\n";
		}

		void write_script(const std::string& name, const std::string& text)
		{
			filesystem::file file(name);
			file.open("wb");
			if (!file.get_fp())
			{
				ZONETOOL_ERROR("could not write \"%s\"", name.data());
				return;
			}

			file.write(text.data(), text.size(), 1);
			file.close();
			add_csv_row("rawfile", name);
		}
	}

	std::map<effect_key, std::string> effect_ids(const std::vector<effect_name>& effects)
	{
		const auto base_name = [](const std::string& name) { return name.substr(name.find_last_of('/') + 1); };
		std::map<std::string, int> counts;
		for (const auto& effect : effects)
		{
			counts[base_name(effect.source.name)]++;
		}

		std::map<effect_key, std::string> ids;
		for (const auto& effect : effects)
		{
			auto id = base_name(effect.source.name);
			if (counts[id] > 1 || id.size() > max_id_length)
			{
				id = effect.target.substr(effect.target.find('/') + 1);
				std::ranges::replace(id, '/', '_');
			}

			ids[effect.source] = id;
		}

		return ids;
	}

	std::map<std::string, unsigned int> exploder_ids(const std::vector<placement>& placements)
	{
		std::map<std::string, unsigned int> ids;
		for (const auto& place : placements)
		{
			for (const auto& source : place.exploders)
			{
				ids.emplace(source.name, 0);
			}
		}

		auto next = 1u;
		for (auto& [name, id] : ids)
		{
			id = next++;
			ZONETOOL_INFO("createfx: exploder %u is \"%s\"", id, name.data());
		}

		if (next > max_exploder + 1)
		{
			ZONETOOL_ERROR("createfx: %u exploders, H1 numbers them from 0 to 255", next - 1);
		}

		return ids;
	}

	void write_createfx(const map_source& source, const std::vector<placement>& placements, const std::vector<effect_name>& effects)
	{
		if (effects.size() > max_effects)
		{
			ZONETOOL_ERROR("createfx: %zu effects, the client reads the first %u", effects.size(), max_effects);
		}

		const auto ids = effect_ids(effects);
		const auto exploders = exploder_ids(placements);
		std::string entries;
		std::map<std::string, int> lost;
		auto count = 0, stopped = 0, silent = 0;
		for (const auto& place : placements)
		{
			const auto id = ids.find({place.effect, place.variant});
			lost[place.effect] += id == ids.end();
			if (id == ids.end() || !place.game_modes.empty())
			{
				continue;
			}

			const auto starts_on = place.exploders.empty() || std::ranges::any_of(place.exploders, &exploder::on_at_start);
			if (starts_on)
			{
				entries += make_entry("createOneshotEffect", id->second, place, place.delay_ms) + "\n\n" + make_loop_sounds(place, effects);
				stopped += !place.exploders.empty();
				count++;
			}

			silent += !starts_on && !make_loop_sounds(place, effects).empty();
			for (const auto& entry : place.exploders)
			{
				if (!entry.on_at_start)
				{
					entries += make_exploder_entry(id->second, place, entry, exploders.at(entry.name));
					count++;
				}
			}
		}

		for (const auto& [effect, places] : lost)
		{
			if (places)
			{
				ZONETOOL_WARNING("createfx: effect \"%s\" is left out at %d places", effect.data(), places);
			}
		}

		if (silent)
		{
			ZONETOOL_WARNING("createfx: %d effects play a looped sound with their exploder in BO3, H1 plays them without it", silent);
		}

		if (stopped)
		{
			ZONETOOL_WARNING("createfx: %d effects stop when their exploder plays in BO3, H1 cannot stop a placed effect", stopped);
		}

		const auto mode_effects = make_mode_effects(placements, ids);
		std::string loads = "main()\n{\n";
		for (const auto& effect : effects)
		{
			loads += std::format("\tlevel._effect[ \"{}\" ] = loadfx( \"{}\" );\n", ids.at(effect.source), effect.target);
		}

		loads += mode_effects.empty() ? "" : "\n\tthread play_mode_effects();\n";
		loads += std::format("\n/#\n    if ( getdvar( \"clientSideEffects\" ) != \"1\" )\n        maps\\createfx\\{}_fx::main();\n#/\n}}\n", source.map);
		write_script(std::format("maps/mp/{}_fx.gsc", source.map), loads + mode_effects);
		write_script(std::format("maps/createfx/{}_fx.gsc", source.map), std::format("//_createfx generated. Do not touch!!\n"
			"#include common_scripts\\utility;\n#include common_scripts\\_createfx;\n\n\nmain()\n{{\n\t// CreateFX fx entities placed: {}\n{}}}\n", count, entries));
		ZONETOOL_INFO("createfx: %d placed effects, %zu effects, %zu exploders", count, effects.size(), exploders.size());
	}
}
