#include <std_include.hpp>
#include "alias.hpp"

#include <h1/assets/lpfcurve.hpp>
#include <h1/assets/sound.hpp>
#include <h1/assets/soundcurve.hpp>
#include <iw7_h1/include.hpp>
#include <iw7_h1/assets/techset.hpp>
#include <t7_iw7/assets/sound.hpp>

#include <utils/string.hpp>

namespace zonetool::t7::converter::h1::sound::alias
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7::sound;

		constexpr std::array<float, 6> front_only{1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f};

		const std::vector<group_target> group_targets
		{
			{"grp_ambience", target::SND_DSPBUS_EMITTERS, "amb_emitter"},
			{"grp_announcer", target::SND_DSPBUS_VOICES, "dialog"},
			{"grp_destructible", target::SND_DSPBUS_EXPLOSIONS, "destruct"},
			{"grp_explosion", target::SND_DSPBUS_EXPLOSIONS, "explosion"},
			{"grp_foley", target::SND_DSPBUS_FOLEY, "foley_npc"},
			{"grp_impacts", target::SND_DSPBUS_WEAPONS, "bullet_impact_geo"},
			{"grp_menu", target::SND_DSPBUS_INTERFACE, "frontend_sfx"},
			{"grp_music", target::SND_DSPBUS_MUSIC, "music"},
			{"grp_physics", target::SND_DSPBUS_PHYSICS, "physics"},
			{"grp_player_foley", target::SND_DSPBUS_FOLEY, "foley_plr"},
			{"grp_player_impacts", target::SND_DSPBUS_WEAPONS, "bullet_impact_plr"},
			{"grp_vehicle", target::SND_DSPBUS_VEHICLES, "vehicle_npc"},
			{"grp_voice", target::SND_DSPBUS_VOICES, "dialog"},
			{"grp_weapon", target::SND_DSPBUS_WEAPONS, "wpn_plr"},
			{"grp_weapon_3p", target::SND_DSPBUS_WEAPONS, "wpn_npc"},
			{"grp_weapon_decay_3p", target::SND_DSPBUS_WEAPONS, "wpn_npc"},
			{"grp_whizby", target::SND_DSPBUS_WEAPONS, "bullet_whizby"},
		};

		struct context_state
		{
			std::string_view type;
			std::string_view value;
		};

		constexpr context_state context_states[]
		{
			{"water", "over"},
			{"ringoff_plr", "outdoor"},
			{"plr_body", ""}, // prophet and reaper have servos
			{"plr_vehicle", ""},
			{"boot", ""},
			{"movement", "loud"},
			{"foley", "normal"},
			{"perspective", "player"},
			{"mode", "mp"},
			{"plr_gender", "male"},
			{"plr_stance", "stand"},
			{"healthstate", "human"},
			{"battle", "silent"},
			{"mature", "explicit"},
			{"laststand", ""},
			{"igc", ""},
		};

		std::unordered_map<std::string, std::uint32_t> audio_files;
		std::unordered_set<std::string> dumped_curves;

		template <typename T>
		T* make_stub(const std::string& name, utils::memory::allocator& allocator)
		{
			auto* stub = allocator.allocate<T>();
			stub->name = allocator.duplicate_string(name);
			return stub;
		}

		const SndDriverGlobals* driver_globals()
		{
			return iw7::find_asset<SndDriverGlobals>(ASSET_TYPE_SNDDRIVER_GLOBALS, "singleton");
		}

		constexpr std::uint32_t hash_name(const std::string_view name) // SND_HashName
		{
			auto hash = name.empty() ? 0u : 5381u;
			for (const auto character : name)
			{
				hash = static_cast<unsigned char>(character) + 65599u * hash;
			}

			return hash;
		}

		bool is_active(const SndAlias& source)
		{
			return std::ranges::all_of(source.contexts, [](const auto& context)
			{
				const auto state = std::ranges::find_if(context_states, [&](const context_state& entry) { return hash_name(entry.type) == context[0]; });
				return state == std::end(context_states) || hash_name(state->value) == context[1];
			});
		}

		const SndVolumeGroup* find_group(const SndAlias& source)
		{
			const auto* globals = driver_globals();
			return globals && source.volumeGroup < globals->volumeGroupCount ? &globals->volumeGroups[source.volumeGroup] : nullptr;
		}

		float volume_mod(const std::string& name)
		{
			static const auto values = []
			{
				std::unordered_map<std::string, float> result;
				const auto data = zonetool::iw7::converter::h1::techset::read_h1_rawfile("code_post_gfx_mp", "sounddata/volumemodgroups.def");
				for (const auto& line : utils::string::split(data.value_or(""), '\n'))
				{
					const auto fields = utils::string::split(line, ',');
					if (fields.size() >= 2 && !fields[0].starts_with('#'))
					{
						const auto headroom = fields.size() >= 3 ? std::strtof(fields[2].data(), nullptr) : 1.0f;
						result.try_emplace(fields[0], std::strtof(fields[1].data(), nullptr) * headroom);
					}
				}

				return result;
			}();

			const auto value = values.find(name);
			return value == values.end() || value->second <= 0.0f ? 1.0f : value->second;
		}

		float convert_volume(const float volume, const SndVolumeGroup* group, const float mod)
		{
			if (volume <= 1.5e-5f)
			{
				return 0.0f;
			}

			const auto level = 20.0f * std::log10(volume * (group ? group->levels[1] : 1.0f));
			const auto loudness = std::pow(10.0f, (0.24f * level - 4.42f) / 20.0f); // t7_iw7 sound.cpp iw7_volume
			return std::min(1.0f, 0.5f * loudness / mod);
		}

		float find_level(const SndAlias& source)
		{
			const auto* group = find_group(source);
			return source.volMax * (group ? group->levels[1] : 1.0f);
		}

		template <typename Asset>
		target::SndCurve* use_curve(const std::string& type, const std::string& name, const std::vector<std::array<float, 2>>& points,
			utils::memory::allocator& allocator)
		{
			if (dumped_curves.insert(type + name).second)
			{
				target::SndCurve curve{};
				curve.name = name.data();
				curve.knotCount = static_cast<unsigned short>(points.size());
				for (std::size_t i = 0; i < points.size(); i++)
				{
					std::ranges::copy(points[i], curve.knots[i]);
				}

				Asset::dump(&curve);
				add_csv_row(type, name);
			}

			return make_stub<target::SndCurve>(name, allocator);
		}

		target::SndCurve* convert_falloff(const SndAlias& source, utils::memory::allocator& allocator)
		{
			const auto* globals = driver_globals();
			const auto index = source.curveFlags >> 2 & 0x3F;
			if (!globals || index >= globals->curveCount)
			{
				ZONETOOL_WARNING("sound \"%s\": falloff curve %u is not loaded", source.name, index);
				return make_stub<target::SndCurve>("$default", allocator);
			}

			const auto& curve = globals->curves[index];
			std::vector<std::array<float, 2>> points;
			for (const auto& point : curve.points)
			{
				if (points.size() > 1 && point[0] <= points.back()[0])
				{
					if (point[1] == points.back()[1])
					{
						continue;
					}

					points.back()[0] = std::min(points.back()[0], point[0] - 0.001f);
				}

				points.push_back({point[0], point[1]});
			}

			return use_curve<target::sound_curve>("sndcurve", std::format("{}_t7", curve.name), points, allocator);
		}

		target::SndCurve* convert_low_pass(const SndAlias& source, utils::memory::allocator& allocator)
		{
			const auto needed = SND_ALIAS_3D | SND_ALIAS_DISTANCE_LPF;
			if ((source.flags & needed) != needed || source.lpfDistMax <= source.lpfDistMin || source.distMaxDry <= source.lpfDistMin)
			{
				return make_stub<target::SndCurve>("$default", allocator);
			}

			constexpr auto steps = 15;
			std::vector<std::array<float, 2>> points;
			for (auto i = 0; i <= steps; i++)
			{
				const auto fraction = static_cast<float>(i) / steps;
				const auto distance = std::lerp(static_cast<float>(source.distMin), static_cast<float>(source.distMaxDry), fraction) * 2.0f;
				const auto range = static_cast<float>(source.lpfDistMax - source.lpfDistMin);
				const auto amount = std::clamp((distance - static_cast<float>(source.lpfDistMin)) / range, 0.0f, 1.0f);
				const auto cutoff = 12000.0f / std::sqrt(std::max(std::pow(10.0f, 3.0f * amount) - 1.0f, 1e-6f)); // -30 dB at 12 kHz
				points.push_back({fraction, std::min(20000.0f, cutoff)});
			}

			const auto name = std::format("t7_{}_{}_{}_{}", source.distMin, source.distMaxDry, source.lpfDistMin, source.lpfDistMax);
			return use_curve<target::lpf_curve>("lpfcurve", name, points, allocator);
		}

		const SndPan* find_pan(const SndAlias& source)
		{
			const auto* globals = driver_globals();
			return globals && source.pan < globals->panCount ? &globals->pans[source.pan] : nullptr;
		}

		bool is_subwoofer_only(const SndAlias& source)
		{
			const auto* pan = find_pan(source);
			return pan && pan->lfe > 0.0f && !pan->front && !pan->surround && !pan->center;
		}

		const SndAlias* find_active(const std::string& alias)
		{
			const auto found = stage::find(alias);
			const auto variants = found ? std::span(found->list->head, found->list->count) : std::span<const SndAlias>{};
			const auto source = std::ranges::find_if(variants, is_active);
			return source == variants.end() ? nullptr : &*source;
		}

		std::string find_secondary(const SndAlias& source, const bool is_weapon)
		{
			auto name = source.secondaryName ? utils::string::to_lower(source.secondaryName) : "";
			for (const auto* layer = find_active(name); is_weapon && layer && layer->flags & SND_ALIAS_3D && is_subwoofer_only(*layer); layer = find_active(name))
			{
				name = layer->secondaryName ? utils::string::to_lower(layer->secondaryName) : ""; // H1 pans no 3D sound to the subwoofer alone
			}

			return name;
		}

		std::array<float, 6> get_speaker_levels(const SndPan& pan, const bool is_surround)
		{
			if (is_surround)
			{
				return {pan.front * pan.left, pan.front * pan.right, pan.center, pan.lfe, pan.surround * pan.left, pan.surround * pan.right};
			}

			const auto level = std::max({pan.front, pan.center, pan.surround});
			return {level * pan.left, level * pan.right, 0.0f, 0.0f, 0.0f, 0.0f};
		}

		target::SpeakerMap* make_speaker_map(const SndPan& pan, utils::memory::allocator& allocator)
		{
			auto* map = allocator.allocate<target::SpeakerMap>();
			map->name = allocator.duplicate_string(std::format("t7_{}", pan.name)); // isDefault is false in stock guns
			for (auto inputs = 1; inputs <= 2; inputs++)
			{
				for (auto layout = 0; layout < 2; layout++)
				{
					auto& channels = map->channelMaps[inputs - 1][layout];
					channels.speakerCount = layout ? 6 : 2;
					const auto speaker_levels = get_speaker_levels(pan, layout != 0);
					for (auto speaker = 0; speaker < channels.speakerCount; speaker++)
					{
						auto& levels = channels.speakers[speaker];
						levels.speaker = static_cast<char>(speaker);
						levels.numLevels = static_cast<char>(inputs);
						const auto is_shared = speaker == 2 || speaker == 3;
						for (auto input = 0; input < inputs; input++)
						{
							levels.levels[input] = speaker_levels[speaker] * (inputs == 1 ? 1.0f : is_shared ? 0.5f : speaker % 2 == input ? 1.0f : 0.0f);
						}
					}
				}
			}

			return map;
		}

		target::SpeakerMap* make_speaker_map(const float mono_level, utils::memory::allocator& allocator)
		{
			auto* map = allocator.allocate<target::SpeakerMap>();
			map->isDefault = true;
			map->name = "";
			for (auto inputs = 1; inputs <= 2; inputs++)
			{
				for (auto layout = 0; layout < 2; layout++)
				{
					auto& channels = map->channelMaps[inputs - 1][layout];
					channels.speakerCount = layout ? 6 : 2;
					for (auto speaker = 0; speaker < channels.speakerCount; speaker++)
					{
						auto& levels = channels.speakers[speaker];
						levels.speaker = static_cast<char>(speaker);
						levels.numLevels = static_cast<char>(inputs);
						for (auto input = 0; input < inputs; input++)
						{
							levels.levels[input] = inputs == 1 ? mono_level * front_only[speaker] : speaker == input ? 1.0f : 0.0f;
						}
					}
				}
			}

			return map;
		}

		std::string audio_name(const SndAlias& source)
		{
			auto name = "t7/" + stage::file_name(source);
			const auto suffix = name.find('.', name.find_last_of('/'));
			if (suffix != std::string::npos)
			{
				name.resize(suffix);
			}

			const auto entry = audio_files.find(name);
			return entry == audio_files.end() || entry->second == source.assetId ? name : std::format("{}_{:08x}", name, source.assetId);
		}

		target::SoundFile* convert_file(const SndBank* bank, const SndAlias& source, utils::memory::allocator& allocator)
		{
			const auto name = audio_name(source);
			if (!audio_files.contains(name))
			{
				const auto data = stage::read_flac(bank, source);
				if (!data)
				{
					return nullptr;
				}

				zonetool::iw7::converter::h1::write_file("loaded_sound\\" + name + ".flac", *data);
				audio_files.emplace(name, source.assetId);
			}

			auto* file = allocator.allocate<target::SoundFile>();
			file->type = target::SAT_LOADED;
			file->exists = true;
			file->u.loadSnd = make_stub<target::LoadedSound>(name, allocator);
			return file;
		}

		int make_flags(const bool is_3d, const bool loop)
		{
			target::SoundAliasFlags flags{};
			flags.packed.looping = loop;
			flags.packed.randomLooping = loop;
			flags.packed.spatializedIs3D = !is_3d; // 1 is 2D
			flags.packed.fullDryLevel = !is_3d;
			flags.packed.noWetLevel = true; // uses wetMixOverride
			flags.packed.unk9 = 1;
			flags.packed.type = target::SAT_LOADED;
			return static_cast<int>(flags.intValue);
		}

		void convert_mix(const SndAlias& source, const weapon_mix& mix, target::snd_alias_t& result)
		{
			const auto is_3d = (source.flags & SND_ALIAS_3D) != 0;
			const auto* mod = mix.layer == weapon_layer::shot ? is_3d ? "wpn_npc_shot" : "wpn_plr_shot" : is_3d ? "wpn_foley_npc" : "wpn_foley_plr";
			const auto level = find_level(source) * mix.scale;
			result.volMax = std::min(1.0f, level);
			result.volMin = std::min(1.0f, source.volMax > 0.0f ? level * source.volMin / source.volMax : 0.0f);
			result.volModIndex = target::sound::get_vol_mod_index_from_name(mod);
			result.dspBusIndex = static_cast<unsigned char>(target::SND_DSPBUS_WEAPONS);
		}

		void convert(const SndAlias& source, const sound_list& sound, target::snd_alias_t& result, utils::memory::allocator& allocator)
		{
			const auto is_3d = (source.flags & SND_ALIAS_3D) != 0;
			const auto* group = find_group(source);
			const auto entry = std::ranges::find(group_targets, group ? std::string_view(group->name) : "", &group_target::group);
			const auto known = entry != group_targets.end();
			const auto is_ambience = !known || entry->bus == target::SND_DSPBUS_EMITTERS;
			const std::string mod(is_ambience ? is_3d ? "amb_emitter" : "amb_quad" : entry->volume_mod);

			result.aliasName = allocator.duplicate_string(sound.name);
			result.subtitle = source.subtitle && *source.subtitle ? allocator.duplicate_string(source.subtitle) : nullptr;
			result.polyCount = 174;
			result.polyGlobalCount = 174;
			result.dspBusIndex = static_cast<unsigned char>(!is_ambience ? entry->bus : is_3d ? target::SND_DSPBUS_EMITTERS : target::SND_DSPBUS_AMBIENCE);
			result.priority = is_3d ? 5 : 255;
			result.volMin = convert_volume(source.volMin, group, volume_mod(mod));
			result.volMax = convert_volume(source.volMax, group, volume_mod(mod));
			result.volModIndex = target::sound::get_vol_mod_index_from_name(mod.data());
			result.pitchMin = static_cast<float>(source.pitchMin) / 32767.0f;
			result.pitchMax = static_cast<float>(source.pitchMax) / 32767.0f;
			const auto silent_when_near = (source.curveFlags >> 14 & 0x3F) == 3; // alloff
			result.distMin = silent_when_near ? 7.0f : source.distMin * 2.0f; // smallest stock value
			result.distMax = std::max(source.distMaxDry * 2.0f, result.distMin + 1.0f);
			result.flags = make_flags(is_3d, sound.loop);
			result.masterPriority = 50;
			result.slavePercentage = 1.0f;
			result.playbackPercentage = 100;
			result.probability = static_cast<float>(source.probability) / 255.0f;
			result.variationType = 4;
			result.volumeFalloffCurve = is_3d ? convert_falloff(source, allocator) : make_stub<target::SndCurve>("$default", allocator);
			result.lpfCurve = convert_low_pass(source, allocator);
			result.reverbSendCurve = make_stub<target::SndCurve>("$default", allocator);
			result.envelopMin = is_3d ? source.envelopMin * 2.0f : 0.0f; // streamed ambience needs 0
			result.envelopMax = is_3d ? source.envelopMax * 2.0f : 0.0f;
			result.wetMixOverride = is_3d ? source.reverbSend : 0.0f;
			result.focusPercentage = 1.0f;
			result.smartpanAttenuation3d = 1.0f;
			result.threshold = 0.5011872f; // stock value
			const auto* pan = sound.mix ? find_pan(source) : nullptr;
			result.speakerMap = pan ? make_speaker_map(*pan, allocator) : make_speaker_map(sound.mix ? 1.0f : 0.5f, allocator);
			if (sound.mix)
			{
				convert_mix(source, *sound.mix, result);
			}
		}
	}

	bool has_variant(const std::string& alias)
	{
		const auto found = stage::find(alias);
		return found && std::ranges::any_of(std::span(found->list->head, found->list->count), is_active);
	}

	float find_loudest(const std::string& alias)
	{
		auto loudest = 0.0f;
		std::set<std::string> layers;
		for (auto name = alias; !name.empty() && layers.insert(name).second;)
		{
			const auto* source = find_active(name);
			if (!source)
			{
				break;
			}

			loudest = is_subwoofer_only(*source) ? loudest : std::max(loudest, find_level(*source));
			name = source->secondaryName ? utils::string::to_lower(source->secondaryName) : "";
		}

		return loudest;
	}

	bool dump(const sound_list& sound, const std::function<bool(const std::string&)>& use_secondary)
	{
		const auto found = stage::find(sound.alias);
		if (!found)
		{
			return false;
		}

		utils::memory::allocator allocator;
		std::vector<target::snd_alias_t> aliases;
		for (const auto& source : std::span(found->list->head, found->list->count))
		{
			if (!is_active(source))
			{
				continue;
			}

			auto* file = source.assetFileName ? convert_file(found->bank, source, allocator) : nullptr;
			if (!file)
			{
				ZONETOOL_WARNING("sound \"%s\": no audio for \"%s\"", sound.name.data(), source.assetFileName ? source.assetFileName : "");
				continue;
			}

			if (aliases.size() == std::numeric_limits<unsigned char>::max())
			{
				ZONETOOL_WARNING("sound \"%s\": H1 keeps the first %zu of %d variants", sound.name.data(), aliases.size(), found->list->count);
				break;
			}

			auto& result = aliases.emplace_back();
			convert(source, sound, result, allocator);
			result.soundFile = file;
			result.sequence = static_cast<int>(aliases.size());
			if (const auto secondary = find_secondary(source, sound.mix.has_value()); !secondary.empty())
			{
				result.secondaryAliasName = use_secondary(secondary) ? allocator.duplicate_string(secondary) : nullptr;
			}
		}

		if (aliases.empty())
		{
			return false;
		}

		target::snd_alias_list_t list{};
		list.name = aliases.front().aliasName;
		list.count = static_cast<unsigned char>(aliases.size());
		list.head = aliases.data();
		target::sound::dump(&list);
		add_csv_row("sound", sound.name);
		return true;
	}

	void finish()
	{
		ZONETOOL_INFO("sound: %zu audio files, %zu curves", audio_files.size(), dumped_curves.size());
		audio_files.clear();
		dumped_curves.clear();
	}
}
