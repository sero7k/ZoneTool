#include <std_include.hpp>

#include "../include.hpp"
#include "sound.hpp"
#include "sound_zones.hpp"
#include "techset.hpp"

#include <iw7/assets/sound_bank.hpp>
#include <iw7/assets/sound_globals.hpp>
#include <h1/assets/lpfcurve.hpp>
#include <h1/assets/reverbcurve.hpp>
#include <h1/assets/sound.hpp>
#include <h1/assets/soundcurve.hpp>

#include <formats/audio.hpp>
#include <utils/string.hpp>

namespace zonetool::iw7::converter::h1::sound
{
	namespace
	{
		namespace target = zonetool::h1;

		std::vector<SndBank*> banks;
		std::unordered_set<std::string> dumped_sounds;
		std::unordered_map<std::string, float> audio_lengths;
		std::unordered_set<std::string> dumped_curves;
		std::optional<std::unordered_map<std::string, float>> h1_volmod_values;

		const std::unordered_map<std::string_view, std::string_view> volmod_renames
		{
			{"interface", "frontend_sfx"},
			{"ambience", "amb_quad"},
			{"ambience_dist", "amb_dist"},
			{"element", "amb_damb"},
			{"emitter", "amb_emitter"},
			{"rex_emitters", "amb_emitter"},
			{"music_emitter_pa", "music_emitter"},
			{"foleymp_plr", "mp_foley_plr"},
			{"foley_wpn_plr", "wpn_foley_plr"},
			{"foley_wpn_npc", "wpn_foley_npc"},
			{"footstepmp_plr", "mp_footstep_plr"},
			{"footstepmp_npc", "mp_footstep_npc"},
			{"chatteral", "chatter_friendly"},
			{"chatterax", "chatter_enemy"},
			{"reactional", "vox_friendly"},
			{"reactionax", "vox_enemy"},
			{"voiceover", "dialog"},
			{"voiceover_radio", "dialog_radio"},
			{"voiceover_radio_3d", "dialog_radio"},
			{"voiceover_critical", "dialog_critical"},
			{"voiceover_amb", "dialog_amb"},
			{"deathsdoor", "deaths_door"},
		};

		const std::vector<std::pair<std::string_view, target::SoundDspBus>> dsp_bus_prefixes
		{
			{"amb_bed", target::SND_DSPBUS_AMBIENCE},
			{"amb_elm", target::SND_DSPBUS_EMITTERS},
			{"explo", target::SND_DSPBUS_EXPLOSIONS},
			{"weap_", target::SND_DSPBUS_WEAPONS},
			{"bullet", target::SND_DSPBUS_WEAPONS},
			{"physics", target::SND_DSPBUS_PHYSICS},
			{"bodyfalls", target::SND_DSPBUS_FOLEY},
			{"foley", target::SND_DSPBUS_FOLEY},
			{"voice", target::SND_DSPBUS_VOICES},
			{"vehicle", target::SND_DSPBUS_VEHICLES},
			{"music", target::SND_DSPBUS_MUSIC},
			{"mus_", target::SND_DSPBUS_MUSIC},
			{"menu", target::SND_DSPBUS_INTERFACE},
		};

		template <typename T>
		T* make_stub(const char* name, utils::memory::allocator& allocator)
		{
			auto* stub = allocator.allocate<T>();
			stub->name = name;
			return stub;
		}

		const SndGlobals* source_globals()
		{
			return static_cast<SndGlobals*>(db_find_asset(ASSET_TYPE_SOUND_GLOBALS, "singleton"));
		}

		const std::unordered_map<std::string, float>& get_h1_volmod_values()
		{
			if (h1_volmod_values)
			{
				return *h1_volmod_values;
			}

			h1_volmod_values.emplace();
			const auto data = techset::read_h1_rawfile("code_post_gfx_mp", "sounddata/volumemodgroups.def");
			if (!data)
			{
				ZONETOOL_WARNING("H1 sounddata/volumemodgroups.def is missing, alias volumes keep the IW7 value");
				return *h1_volmod_values;
			}

			for (const auto& line : utils::string::split(*data, '\n'))
			{
				if (line.empty() || line[0] == '#')
				{
					continue;
				}

				const auto fields = utils::string::split(line, ',');
				if (fields.size() >= 2)
				{
					const auto value = std::stof(fields[1]);
					const auto headroom = fields.size() >= 3 ? std::stof(fields[2]) : 1.0f;
					h1_volmod_values->try_emplace(fields[0], value * headroom);
				}
			}

			return *h1_volmod_values;
		}

		std::optional<float> iw7_volmod_value(const std::string& name)
		{
			const auto* globals = source_globals();
			for (auto i = 0u; globals && i < globals->volmodinfoCount; i++)
			{
				if (name == globals->volmodinfo[i].name)
				{
					return globals->volmodinfo[i].value;
				}
			}

			return {};
		}

		std::string h1_volmod_name(const SndAlias& alias)
		{
			const std::string iw7_name = alias.volModIndex >= 0 && alias.volModIndex < static_cast<int>(std::extent_v<decltype(VOLMODS)>)
				? VOLMODS[alias.volModIndex] : "default";
			const auto rename = volmod_renames.find(iw7_name);
			const auto name = rename != volmod_renames.end() ? std::string(rename->second) : iw7_name;
			return target::sound::get_vol_mod_index_from_name(name.data()) >= 0 ? name : "default";
		}

		float volume_scale(const SndAlias& alias, const std::string& h1_name)
		{
			const std::string iw7_name = alias.volModIndex >= 0 && alias.volModIndex < static_cast<int>(std::extent_v<decltype(VOLMODS)>)
				? VOLMODS[alias.volModIndex] : "default";
			const auto iw7_value = iw7_volmod_value(iw7_name);
			const auto& h1_values = get_h1_volmod_values();
			const auto h1_value = h1_values.find(h1_name);
			if (!iw7_value || h1_value == h1_values.end() || h1_value->second <= 0.0f)
			{
				return 1.0f;
			}

			return *iw7_value / h1_value->second;
		}

		const snd_entchannel_info_t& find_channel(const SndAlias& alias)
		{
			const auto* globals = source_globals();
			if (!globals || alias.flags.channel >= globals->entchannelCount)
			{
				ZONETOOL_FATAL("%s: sound channel %u is not in the IW7 sound globals", alias.aliasName, alias.flags.channel);
			}

			return globals->entchannelInfo[alias.flags.channel];
		}

		unsigned char convert_dsp_bus(const std::string_view channel)
		{
			for (const auto& [prefix, bus] : dsp_bus_prefixes)
			{
				if (channel.starts_with(prefix))
				{
					return static_cast<unsigned char>(bus);
				}
			}

			return target::SND_DSPBUS_DEFAULT;
		}

		int convert_flags(const SndAlias& alias, const bool is_2d)
		{
			target::SoundAliasFlags flags{};
			flags.packed.looping = alias.flags.looping == 1 || alias.flags.looping == 3;
			flags.packed.randomLooping = flags.packed.looping;
			flags.packed.spatializedIs3D = is_2d; // 1 is 2D
			flags.packed.fullDryLevel = alias.flags.reverb;
			flags.packed.noWetLevel = true; // uses wetMixOverride
			flags.packed.unk9 = 1;
			flags.packed.type = target::SAT_LOADED;
			return static_cast<int>(flags.intValue);
		}

		const SndCurve* find_curve(const SndCurve* curves, const unsigned int count, const unsigned char index)
		{
			return index < count ? &curves[index] : nullptr;
		}

		bool is_default(const SndCurve* curve)
		{
			return !curve || !std::strcmp(curve->name, "default");
		}

		float evaluate_curve(const SndCurve& curve, const float fraction)
		{
			for (auto i = 1; i < curve.numPoints; i++)
			{
				const auto& start = curve.points[i - 1];
				const auto& end = curve.points[i];
				if (fraction <= end[0])
				{
					return end[0] > start[0] ? std::lerp(start[1], end[1], std::max(fraction - start[0], 0.0f) / (end[0] - start[0])) : end[1];
				}
			}

			return curve.numPoints > 0 ? curve.points[curve.numPoints - 1][1] : 1.0f;
		}

		SndCurve make_reverb_curve(const SndCurve& reverb, const SndCurve& falloff)
		{
			std::set<float> fractions;
			for (const auto* curve : {&reverb, &falloff})
			{
				for (auto i = 0; i < curve->numPoints; i++)
				{
					fractions.insert(curve->points[i][0]);
				}
			}

			SndCurve result{};
			std::snprintf(result.name, sizeof(result.name), "%s_%s", reverb.name, falloff.name);
			for (const auto fraction : fractions | std::views::take(16))
			{
				auto& point = result.points[result.numPoints++];
				point[0] = fraction;
				point[1] = evaluate_curve(reverb, fraction) / std::max(evaluate_curve(falloff, fraction), 0.01f); // H1 multiplies by the falloff
			}

			return result;
		}

		template <typename Asset>
		target::SndCurve* convert_curve(const std::string& type, const SndCurve& source, utils::memory::allocator& allocator)
		{
			const auto name = std::format("{}_iw7", source.name);
			if (dumped_curves.insert(type + name).second)
			{
				target::SndCurve curve{};
				curve.name = name.data();
				curve.knotCount = static_cast<unsigned short>(std::min(source.numPoints, 16));
				for (auto i = 0; i < curve.knotCount; i++)
				{
					curve.knots[i][0] = source.points[i][0];
					curve.knots[i][1] = source.points[i][1];
				}

				Asset::dump(&curve);
				add_csv_row(type, name);
			}

			return make_stub<target::SndCurve>(allocator.duplicate_string(name), allocator);
		}

		void convert_curves(const SndAlias& alias, target::snd_alias_t& result, utils::memory::allocator& allocator)
		{
			result.volumeFalloffCurve = make_stub<target::SndCurve>("$default", allocator);
			result.lpfCurve = make_stub<target::SndCurve>("$default", allocator);
			result.reverbSendCurve = make_stub<target::SndCurve>("$default", allocator);

			const auto* globals = source_globals();
			const auto* falloff = find_curve(globals->vfCurves, globals->vfCurveCount, alias.volumeFalloffCurveIndex);
			if (falloff && falloff->numPoints > 1)
			{
				result.volumeFalloffCurve = convert_curve<target::sound_curve>("sndcurve", *falloff, allocator);
			}

			const auto* low_pass = find_curve(globals->lpfCurves, globals->lpfCurveCount, alias.lpfCurveIndex);
			if (!is_default(low_pass))
			{
				result.lpfCurve = convert_curve<target::lpf_curve>("lpfcurve", *low_pass, allocator);
			}

			const auto* reverb = find_curve(globals->rvbCurves, globals->rvbCurveCount, alias.reverbSendCurveIndex);
			if (falloff && !is_default(reverb))
			{
				result.reverbSendCurve = convert_curve<target::reverb_curve>("reverbsendcurve", make_reverb_curve(*reverb, *falloff), allocator);
			}

			if (!is_default(find_curve(globals->hpfCurves, globals->hpfCurveCount, alias.hpfCurveIndex)))
			{
				ZONETOOL_WARNING("%s: H1 has no high-pass curve", alias.aliasName);
			}
		}

		void fill_channel_map(target::ChannelMap& map, const float* levels, const int speaker_count, const int input_count)
		{
			map.speakerCount = speaker_count;
			for (auto speaker = 0; speaker < speaker_count; speaker++)
			{
				map.speakers[speaker].speaker = static_cast<char>(speaker);
				map.speakers[speaker].numLevels = static_cast<char>(input_count);
				for (auto input = 0; input < input_count; input++)
				{
					map.speakers[speaker].levels[input] = levels[input * speaker_count + speaker];
				}
			}
		}

		target::SpeakerMap* convert_speaker_map(const unsigned char index, utils::memory::allocator& allocator)
		{
			const auto* globals = source_globals();
			const auto* source = globals && index < globals->speakerMapCount ? &globals->speakerMaps[index] : nullptr;
			if (!source)
			{
				ZONETOOL_FATAL("speaker map %u is not in the IW7 sound globals", index);
			}

			auto* map = allocator.allocate<target::SpeakerMap>();
			map->isDefault = !std::strcmp(source->name, "default");
			map->name = map->isDefault ? "" : allocator.duplicate_string(source->name);
			fill_channel_map(map->channelMaps[0][0], source->monoToStereo, 2, 1);
			fill_channel_map(map->channelMaps[0][1], source->monoTo51, 6, 1);
			fill_channel_map(map->channelMaps[1][0], source->stereoToStereo, 2, 2);
			fill_channel_map(map->channelMaps[1][1], source->stereoTo51, 6, 2);
			return map;
		}

		std::string audio_name(const std::string& file)
		{
			auto name = file;
			const auto folder_end = name.find_last_of("\\/");
			const auto suffix = name.find('.', folder_end == std::string::npos ? 0 : folder_end);
			if (suffix != std::string::npos)
			{
				name.resize(suffix);
			}

			std::ranges::replace(name, '\\', '/');
			return "iw7/" + name;
		}

		target::SoundFile* convert_sound_file(const SndAlias& alias, utils::memory::allocator& allocator)
		{
			auto* file = allocator.allocate<target::SoundFile>();
			file->type = target::SAT_LOADED;
			file->u.loadSnd = make_stub<target::LoadedSound>("null", allocator);
			if (!alias.assetFileName || !*alias.assetFileName)
			{
				add_csv_row("loaded_sound", "null", true);
				return file;
			}

			const auto name = audio_name(alias.assetFileName);
			if (!audio_lengths.contains(name))
			{
				const auto data = iw7::sound_asset_bank::read_flac(alias.assetId);
				if (!data)
				{
					ZONETOOL_WARNING("%s: the audio \"%s\" is missing or not FLAC", alias.aliasName, alias.assetFileName);
					add_csv_row("loaded_sound", "null", true);
					return file;
				}

				write_file("loaded_sound\\" + name + ".flac", *data);
				const auto info = audio::read_flac_stream_info(*data);
				audio_lengths[name] = info && info->sample_rate ? static_cast<float>(info->sample_count) / static_cast<float>(info->sample_rate) : 0.0f;
			}

			file->exists = true;
			file->u.loadSnd = make_stub<target::LoadedSound>(allocator.duplicate_string(name), allocator);
			return file;
		}

		void convert_alias(const SndAlias& alias, target::snd_alias_t& result, utils::memory::allocator& allocator)
		{
			const auto& channel = find_channel(alias);
			const auto is_2d = channel.spatialType == SND_ENTCHAN_TYPE_2D;
			const auto is_ambience_bed = std::string_view(channel.name).starts_with("amb_bed");
			const auto volmod = h1_volmod_name(alias);
			const auto scale = volume_scale(alias, volmod);

			result.aliasName = alias.aliasName;
			result.subtitle = alias.subtitle;
			result.secondaryAliasName = alias.secondaryAliasName;
			result.soundFile = convert_sound_file(alias, allocator);
			result.polyCount = 174;
			result.polyGlobalCount = 174;
			result.dspBusIndex = convert_dsp_bus(channel.name);
			result.priority = is_ambience_bed ? 255 : 5;
			result.volMin = std::min(alias.volMin * scale, 1.0f);
			result.volMax = std::min(alias.volMax * scale, 1.0f);
			result.volModIndex = target::sound::get_vol_mod_index_from_name(volmod.data());
			result.pitchMin = alias.pitchMin;
			result.pitchMax = alias.pitchMax;
			result.distMin = alias.distMin;
			result.distMax = alias.distMax;
			result.velocityMin = alias.velocityMin;
			result.flags = convert_flags(alias, is_2d);
			result.masterPriority = static_cast<unsigned char>(alias.masterPriority);
			result.masterPercentage = alias.masterPercentage;
			result.slavePercentage = alias.slavePercentage;
			result.playbackPercentage = 100;
			result.probability = alias.probability;
			result.variationType = 4;
			result.lfePercentage = alias.lfePercentage;
			result.centerPercentage = alias.centerPercentage;
			result.startDelay = alias.startDelay;
			convert_curves(alias, result, allocator);
			result.envelopMin = is_2d ? 0.0f : alias.envelopMin; // streamed ambience needs 0
			result.envelopMax = is_2d ? 0.0f : alias.envelopMax;
			result.wetMixOverride = alias.reverbMultiplier;
			result.focusPercentage = 1.0f;
			result.smartpanDistance2d = alias.smartPanDistance2d;
			result.smartpanDistance3d = alias.smartPanDistance3d;
			result.smartpanAttenuation3d = 1.0f;
			result.threshold = 0.5011872f;
			result.speakerMap = convert_speaker_map(alias.speakerMapIndex, allocator);
		}

		const SndAliasList* find_in_bank(const SndBank* bank, const std::string& name)
		{
			for (auto i = 0u; i < bank->aliasCount; i++)
			{
				if (bank->alias[i].aliasName && name == bank->alias[i].aliasName)
				{
					return &bank->alias[i];
				}
			}

			return nullptr;
		}

		const SndAliasList* find_alias(const std::string& name)
		{
			for (const auto* bank : banks | std::views::reverse)
			{
				if (const auto* list = find_in_bank(bank, name))
				{
					return list;
				}
			}

			const SndAliasList* result{};
			db_enum_assets(ASSET_TYPE_SOUND_BANK, [&](void* header)
			{
				if (!result)
				{
					result = find_in_bank(static_cast<SndBank*>(header), name);
				}
			});

			return result;
		}
	}

	void add_bank(SndBank* asset)
	{
		banks.emplace_back(asset);
	}

	bool exists(const std::string& name)
	{
		return dumped_sounds.contains(name) || find_alias(name);
	}

	bool dump_used(const std::string& name, const voice_limit* limit)
	{
		if (name.empty() || dumped_sounds.contains(name))
		{
			return !name.empty();
		}

		const auto* list = find_alias(name);
		if (!list || !list->head || list->count <= 0)
		{
			ZONETOOL_WARNING("sound alias \"%s\" is in no loaded IW7 sound bank", name.data());
			return false;
		}

		dumped_sounds.insert(name);

		utils::memory::allocator allocator;
		target::snd_alias_list_t result{};
		result.name = list->aliasName;
		result.count = static_cast<unsigned char>(std::min(list->count, 255));
		result.head = allocator.allocate_array<target::snd_alias_t>(result.count);
		for (auto i = 0; i < result.count; i++)
		{
			convert_alias(list->head[i], result.head[i], allocator);
			result.head[i].sequence = i + 1;
			if (auto*& secondary = result.head[i].secondaryAliasName; secondary && !exists(secondary))
			{
				if (*secondary)
				{
					ZONETOOL_WARNING("sound alias \"%s\": the secondary alias \"%s\" is in no loaded IW7 sound bank", name.data(), secondary);
				}

				secondary = nullptr;
			}

			if (limit)
			{
				result.head[i].polyCount = limit->poly_count;
				result.head[i].polyGlobalCount = limit->poly_global_count;
				result.head[i].polyGlobalType = limit->poly_global_type;
				result.head[i].priority = limit->priority;
			}
		}

		target::sound::dump(&result);
		add_csv_row("sound", name);

		for (auto i = 0; i < result.count; i++)
		{
			if (const auto* secondary = result.head[i].secondaryAliasName)
			{
				if (limit)
				{
					const voice_limit secondary_limit{limit->poly_count, limit->poly_global_count, limit->poly_global_type, limit->secondary_priority,
						limit->secondary_priority};
					dump_used(secondary, &secondary_limit);
				}
				else
				{
					dump_used(secondary);
				}
			}
		}

		return true;
	}

	std::vector<std::string> channel_buses()
	{
		std::vector<std::string> buses;
		const auto* globals = source_globals();
		for (auto i = 0u; globals && i < globals->entchannelCount; i++)
		{
			buses.emplace_back(target::sound::get_dsp_bus_name(static_cast<char>(convert_dsp_bus(globals->entchannelInfo[i].name))));
		}

		return buses;
	}

	float average_length(const std::string& name)
	{
		auto length = 0.0f;
		auto probability = 0.0f;
		const auto* list = find_alias(name);
		for (auto i = 0; list && i < list->count; i++)
		{
			const auto& alias = list->head[i];
			const auto audio = audio_lengths.find(alias.assetFileName ? audio_name(alias.assetFileName) : "");
			if (audio != audio_lengths.end())
			{
				length += alias.probability * audio->second;
				probability += alias.probability;
			}
		}

		return probability > 0.0f ? length / probability : 0.0f;
	}

	void finish()
	{
		sound_zones::dump();
		banks.clear();
		dumped_sounds.clear();
		audio_lengths.clear();
		dumped_curves.clear();
		h1_volmod_values.reset();
	}
}
