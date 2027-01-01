#include <std_include.hpp>
#include "mix.hpp"
#include "../stock.hpp"

#include <h1/assets/sound.hpp>
#include <utils/compression.hpp>
#include <utils/string.hpp>

namespace zonetool::h1::converter::t7::sound::mix
{
	namespace
	{
		namespace target = zonetool::t7;

		const target::SndDriverGlobals& get_globals()
		{
			static const auto* globals = static_cast<const target::SndDriverGlobals*>(stock::find_asset(target::ASSET_TYPE_SNDDRIVER_GLOBALS, "singleton"));
			if (!globals)
			{
				throw std::runtime_error("the sound globals of BO3 are not in its stock zones");
			}

			return *globals;
		}

		template <typename Row>
		std::uint8_t find_row(const Row* rows, const std::uint32_t count, const std::string_view name)
		{
			const auto row = std::ranges::find_if(std::span(rows, count), [&](const Row& candidate) { return candidate.name == name; });
			if (row == std::span(rows, count).end())
			{
				throw std::runtime_error(std::format("the sound globals of BO3 have no \"{}\"", name));
			}

			return static_cast<std::uint8_t>(row - std::span(rows, count).begin());
		}

		std::unordered_map<std::string, float> read_volume_mods()
		{
			std::unordered_map<std::string, float> mods;
			constexpr auto name = "sounddata/volumemodgroups.def";
			const auto* source = static_cast<const RawFile*>(db_find_asset(ASSET_TYPE_RAWFILE, name));
			if (!source || !source->buffer)
			{
				ZONETOOL_WARNING("sound: \"%s\" is not loaded, all volume groups of MWR count the same", name);
				return mods;
			}

			const auto text = source->compressedLen > 0 ? utils::compression::zlib::decompress({source->buffer, static_cast<std::size_t>(source->compressedLen)})
				: std::string(source->buffer, source->len);
			for (const auto& line : utils::string::split(text, '\n'))
			{
				const auto fields = utils::string::split(line, ','); // name, value, headroom
				if (fields.size() >= 3 && !fields[0].starts_with('#'))
				{
					mods.try_emplace(fields[0], std::strtof(fields[1].data(), nullptr) * std::strtof(fields[2].data(), nullptr));
				}
			}

			return mods;
		}

		float get_volume_mod(const snd_alias_t& source)
		{
			constexpr auto ambience = 0.384f * 0.8f;
			static const auto mods = read_volume_mods();
			const auto mod = source.volModIndex >= 0 && source.volModIndex < SND_VOLMOD_COUNT ? mods.find(zonetool::h1::sound::get_vol_mod_name(source.volModIndex)) : mods.end();
			return mod != mods.end() ? mod->second : ambience;
		}

		template <typename Knot>
		float sample(const Knot* knots, const std::size_t count, const float x)
		{
			for (std::size_t i = 1; i < count; i++)
			{
				if (x <= knots[i][0])
				{
					const auto width = knots[i][0] - knots[i - 1][0];
					return width > 0.0f ? std::lerp(knots[i - 1][1], knots[i][1], std::clamp((x - knots[i - 1][0]) / width, 0.0f, 1.0f)) : knots[i][1];
				}
			}

			return count ? knots[count - 1][1] : 0.0f;
		}

		std::uint8_t find_falloff(const SndCurve* source) // the stock curve that is nearest over the whole way
		{
			constexpr float linear[][2]{{0.0f, 1.0f}, {1.0f, 0.0f}};
			if (source && source->name && source->name[0] == ',')
			{
				source = static_cast<const SndCurve*>(db_find_asset(ASSET_TYPE_SOUND_CURVE, source->name + 1));
			}

			const auto is_known = source && source->knotCount;
			const auto& globals = get_globals();
			auto best = 0u;
			auto best_error = std::numeric_limits<float>::max();
			for (auto i = 0u; i < globals.curveCount; i++)
			{
				constexpr auto steps = 32;
				auto error = 0.0f;
				for (auto step = 0; step < steps; step++)
				{
					const auto x = static_cast<float>(step) / steps;
					const auto wanted = is_known ? sample(source->knots, source->knotCount, x) : sample(linear, std::size(linear), x);
					error += std::pow(wanted - sample(globals.curves[i].points, std::size(globals.curves[i].points), x), 2.0f);
				}

				if (error < best_error)
				{
					best = i;
					best_error = error;
				}
			}

			static std::set<std::string> logged;
			if (const std::string name = source && source->name ? source->name : "$default"; logged.insert(name).second)
			{
				ZONETOOL_INFO("sound curve \"%s\"%s: \"%s\", mean difference %.3f", name.data(), is_known ? "" : " (linear)", globals.curves[best].name, std::sqrt(best_error / 32.0f));
			}

			return static_cast<std::uint8_t>(best);
		}

		std::string_view find_pan(const snd_alias_t& source)
		{
			if (!is_2d(source) || !source.speakerMap)
			{
				return "default";
			}

			std::array<float, 6> levels{};
			for (const auto& speaker : source.speakerMap->channelMaps[1][1].speakers) // stereo on six speakers
			{
				if (speaker.speaker >= 0 && speaker.speaker < static_cast<int>(levels.size()))
				{
					levels[speaker.speaker] = std::max(speaker.levels[0], speaker.levels[1]);
				}
			}

			const auto front = std::max(levels[0], levels[1]);
			const auto rear = std::max(levels[4], levels[5]);
			return front > 0.0f && rear > 0.0f ? "quad" : rear > 0.0f ? "back" : "front";
		}

		std::uint16_t make_distance(const float units)
		{
			return static_cast<std::uint16_t>(std::clamp(std::round(units * distance_scale), 0.0f, 65535.0f));
		}

		std::uint16_t make_pitch(const float pitch)
		{
			return static_cast<std::uint16_t>(std::clamp(std::round(pitch * 32767.0f), 1.0f, 65535.0f));
		}

		std::uint8_t make_limit(const int count)
		{
			constexpr auto largest_stock_limit = 25;
			return static_cast<std::uint8_t>(std::clamp(count, 1, largest_stock_limit));
		}
	}

	bool is_2d(const snd_alias_t& source)
	{
		SoundAliasFlags flags{};
		flags.intValue = source.flags;
		return flags.packed.spatializedIs3D; // 1 is 2D
	}

	void convert(const snd_alias_t& source, const bool looping, target::SndAlias& result)
	{
		constexpr auto level_scale = 0.5f; // brings the loops of Shipment to the median of the stock maps (0.05) and its bed to the one of Nuketown
		const auto& globals = get_globals();
		const auto volume = get_volume_mod(source) * level_scale;
		const auto flat = is_2d(source);

		result.flags = target::SND_ALIAS_PAUSEABLE | target::SND_ALIAS_TIMESCALE | 3 << target::SND_ALIAS_LIMIT_TYPE_SHIFT | 1 << target::SND_ALIAS_ENTITY_LIMIT_TYPE_SHIFT;
		result.flags |= looping ? target::SND_ALIAS_LOOPING : 0;
		result.flags |= flat ? 0 : target::SND_ALIAS_3D;
		const auto falloff = find_row(globals.curves, globals.curveCount, "default");
		const auto near_curve = find_row(globals.curves, globals.curveCount, "allon");
		const auto far_curve = flat ? falloff : find_falloff(source.volumeFalloffCurve);
		result.curveFlags = target::SND_ALIAS_CONTINUOUS_PAN | far_curve << 2 | falloff << 8 | near_curve << 14 | near_curve << 20;
		result.volumeGroup = find_row(globals.groups, globals.groupCount, "grp_ambience");
		result.duckGroup = find_row(globals.duckGroups, globals.duckGroupCount, "snp_ambience");
		result.pan = find_row(globals.pans, globals.panCount, find_pan(source));
		result.bus = target::SND_BUS_FX;

		result.volMin = std::min(1.0f, source.volMin * volume);
		result.volMax = std::min(1.0f, source.volMax * volume);
		result.pitchMin = make_pitch(source.pitchMin);
		result.pitchMax = make_pitch(source.pitchMax);
		result.reverbSend = flat ? 0.0f : source.wetMixOverride;
		result.centerSend = source.centerPercentage;
		result.distMin = flat ? 0 : make_distance(source.distMin);
		result.distMaxDry = flat ? 5000 : std::max<std::uint16_t>(make_distance(source.distMax), result.distMin + 1); // 5000: all stock beds
		result.distMaxWet = result.distMaxDry;
		result.envelopMin = make_distance(source.envelopMin);
		result.envelopMax = make_distance(source.envelopMax);
		result.envelopPercentage = source.envelopMax > 0.0f ? 1.0f : 0.0f;
		result.lpfDistMin = 800; // all stock maps, not used without the low pass flag
		result.lpfDistMax = 3000;
		result.fadeIn = flat ? 300 : 0; // stock beds
		result.fadeOut = flat ? 1000 : 0;
		result.startDelay = static_cast<std::uint16_t>(std::clamp(source.startDelay, 0, 65535));
		result.dopplerScale = 1;
		result.priorityThresholdMax = 255;
		result.priorityMin = 50; // all ambience of the stock maps
		result.priorityMax = 60;
		result.probability = static_cast<std::uint8_t>(std::clamp(source.probability, 0.0f, 1.0f) * 255.0f);
		result.limitCount = make_limit(source.polyGlobalCount);
		result.entityLimitCount = make_limit(source.polyCount);
	}
}
