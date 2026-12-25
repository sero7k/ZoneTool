#include <std_include.hpp>
#include "../include.hpp"
#include "sound.hpp"

#include <io/game_files.hpp>
#include <io/output_cache.hpp>
#include <iw7/assets/sound_bank.hpp>
#include <iw7/assets/sound_globals.hpp>
#include <iw7/common/level_builder.hpp>
#include <iw7/common/sound.hpp>
#include <t7/xpak.hpp>

#include <utils/string.hpp>

namespace zonetool::t7
{
	namespace converter::iw7::sound
	{
		namespace
		{
			std::unordered_map<std::string, std::pair<const SndBank*, const SndAliasList*>> alias_lists;
			std::unordered_map<std::string, std::vector<asset_bank>> asset_banks;
			std::map<std::string, wanted_sound> wanted;

			const std::pair<const SndBank*, const SndAliasList*>* find_list(const std::string& name)
			{
				if (alias_lists.empty())
				{
					db_enum_assets(ASSET_TYPE_SOUND, [](void* header)
					{
						const auto* bank = static_cast<const SndBank*>(header);
						for (auto i = 0; bank->alias && i < bank->aliasCount; i++)
						{
							const auto& list = bank->alias[i];
							if (list.name && list.head && list.count > 0)
							{
								alias_lists.try_emplace(utils::string::to_lower(list.name), bank, &list);
							}
						}
					});
				}
				const auto list = alias_lists.find(utils::string::to_lower(name));
				return list != alias_lists.end() ? &list->second : nullptr;
			}

			const std::vector<const SndBank*>& loaded_banks()
			{
				static const auto banks = []
				{
					std::vector<const SndBank*> result;
					db_enum_assets(ASSET_TYPE_SOUND, [&](void* header)
					{
						const auto* bank = static_cast<const SndBank*>(header);
						if (bank->name && bank->language)
						{
							result.push_back(bank);
						}
					});
					return result;
				}();
				return banks;
			}

			const std::vector<asset_bank>& open_banks(const std::string& name, const std::string& language)
			{
				const auto [banks, inserted] = asset_banks.try_emplace(name);
				if (!inserted)
				{
					return banks->second;
				}
				std::vector<std::filesystem::path> files;
				for (const auto& folder : xpak::folders())
				{
					for (const auto* extension : { ".p.sabl", ".sabl", ".p.sabs", ".sabs" })
					{
						files.push_back(folder / "snd" / language / (name + extension));
					}
				}
				for (const auto& path : files)
				{
					asset_bank bank{ path.string(), path.extension() == ".sabs" };
					SndAssetBankHeader header{};
					if (!std::filesystem::exists(path) || !game_files::read(path, 0, sizeof(header), &header))
					{
						continue;
					}
					if (header.magic != 0x23585532 || header.entrySize != sizeof(SndAssetBankEntry))
					{
						ZONETOOL_WARNING("sound file \"%s\" has an unknown header", bank.path.data());
						continue;
					}
					std::vector<SndAssetBankEntry> entries(header.entryCount);
					if (!entries.empty() && game_files::read(path, header.entryOffset, entries.size() * sizeof(SndAssetBankEntry), entries.data()))
					{
						for (const auto& entry : entries)
						{
							bank.entries.emplace(entry.id, entry);
						}
					}
					for (auto i = 0u; i < std::min(header.dependencyCount, 8u); i++)
					{
						if (header.dependencies[i][0])
						{
							bank.dependencies.emplace_back(header.dependencies[i], strnlen(header.dependencies[i], sizeof(header.dependencies[i])));
						}
					}
					banks->second.push_back(std::move(bank));
				}
				if (banks->second.empty())
				{
					ZONETOOL_WARNING("sound bank \"%s\" has no file in zone/snd/%s, its sounds have no audio", name.data(), language.data());
				}
				return banks->second;
			}

			struct audio_location
			{
				const asset_bank* file;
				SndAssetBankEntry entry;
			};

			std::optional<audio_location> find_audio_location(const SndBank* bank, const SndAlias& alias)
			{
				const std::string language = bank->language;
				std::vector<std::pair<std::string, std::string>> names{ { bank->name, language } };
				const auto add_name = [&](const std::string& name, const std::string& bank_language)
				{
					if (std::ranges::find(names, std::pair{ name, bank_language }) == names.end())
					{
						names.emplace_back(name, bank_language);
					}
				};
				for (const auto* other : loaded_banks()) // the game searches every loaded bank (0x14258A6F0)
				{
					add_name(other->name, other->language);
				}
				for (auto i = 0u; i < names.size(); i++)
				{
					const auto [bank_name, bank_language] = names[i];
					for (const auto& file : open_banks(bank_name, bank_language))
					{
						for (const auto& dependency : file.dependencies)
						{
							add_name(dependency + "." + bank_language, bank_language);
						}
						const auto entry = file.entries.find(alias.assetId);
						if (entry == file.entries.end())
						{
							continue;
						}
						if (entry->second.format != SND_ASSET_FORMAT_FLAC || entry->second.size <= 42)
						{
							ZONETOOL_WARNING("sound \"%s\" in \"%s\" is not FLAC (format %u)", alias.assetFileName, file.path.data(), entry->second.format);
							return {};
						}
						return audio_location{ &file, entry->second };
					}
				}
				return {};
			}

			bool has_audio(const SndBank* bank, const SndAlias& alias)
			{
				return find_audio_location(bank, alias).has_value();
			}

			std::optional<audio> read_audio(const audio_location& loc, const SndAlias& alias)
			{
				audio result{ std::string(loc.entry.size, '\0'), loc.file->streamed };
				if (!game_files::read(loc.file->path, loc.entry.offset, result.flac.size(), result.flac.data())
					|| !result.flac.starts_with("fLaC"))
				{
					ZONETOOL_WARNING("sound \"%s\" in \"%s\" is not FLAC (format %u)", alias.assetFileName, loc.file->path.data(), loc.entry.format);
					return {};
				}
				return result;
			}

			std::uint64_t read_big_endian(const std::uint8_t* data, const std::size_t size)
			{
				std::uint64_t value = 0;
				for (auto i = 0u; i < size; i++)
				{
					value = value << 8 | data[i];
				}
				return value;
			}

			void write_big_endian(std::string& out, const std::uint64_t value, const std::size_t size)
			{
				for (auto i = size; i > 0; i--)
				{
					out.push_back(static_cast<char>(value >> (i - 1) * 8));
				}
			}

			bool is_flac_frame(const std::uint8_t* data, const std::size_t size, const std::uint64_t number)
			{
				if (size < 16 || data[0] != 0xFF || data[1] != 0xF8)
				{
					return false;
				}
				const auto continued = data[4] < 0x80 ? 0u : static_cast<unsigned int>(std::countl_one(data[4])) - 1;
				if (continued > 6 || (data[4] >= 0x80 && !continued))
				{
					return false;
				}
				std::uint64_t coded = continued ? data[4] & (0x3Fu >> continued) : data[4];
				for (auto i = 0u; i < continued; i++)
				{
					coded = coded << 6 | (data[5 + i] & 0x3F);
				}
				const auto block_code = data[2] >> 4;
				const auto rate_code = data[2] & 0xF;
				auto header_size = 5 + continued;
				header_size += block_code == 6 ? 1 : block_code == 7 ? 2 : 0;
				header_size += rate_code == 12 ? 1 : rate_code == 13 || rate_code == 14 ? 2 : 0;
				if (coded != number)
				{
					return false;
				}
				std::uint8_t crc = 0;
				for (auto i = 0u; i < header_size; i++)
				{
					crc ^= data[i];
					for (auto bit = 0; bit < 8; bit++)
					{
						crc = static_cast<std::uint8_t>(crc & 0x80 ? crc << 1 ^ 0x07 : crc << 1);
					}
				}
				return crc == data[header_size];
			}

			std::string add_seek_table(const std::string& flac, const std::string& name)
			{
				const auto* data = reinterpret_cast<const std::uint8_t*>(flac.data());
				const auto block_size = read_big_endian(data + 10, 2);
				const auto sample_count = read_big_endian(data + 21, 5) & 0xFFFFFFFFF;

				std::size_t start = 4;
				auto last = false;
				while (!last && start + 4 <= flac.size())
				{
					last = (data[start] & 0x80) != 0;
					start += 4 + read_big_endian(data + start + 1, 3);
				}

				std::string points;
				const auto frames_per_point = 16u;
				const auto point_count = block_size ? sample_count / (block_size * frames_per_point) : 0;
				auto position = start;
				for (std::uint64_t frame = 0; frame < point_count * frames_per_point; frame++, position++)
				{
					while (position < flac.size())
					{
						const auto* found = static_cast<const std::uint8_t*>(
							std::memchr(data + position, 0xFF, flac.size() - position));
						if (!found)
						{
							position = flac.size();
							break;
						}
						position = static_cast<std::size_t>(found - data);
						if (is_flac_frame(data + position, flac.size() - position, frame))
						{
							break;
						}
						position++;
					}
					if (position >= flac.size())
					{
						break;
					}
					if (frame % frames_per_point == 0)
					{
						write_big_endian(points, frame * block_size, 8);
						write_big_endian(points, position - start, 8);
						write_big_endian(points, block_size, 2);
					}
				}
				if (points.size() != point_count * 18)
				{
					ZONETOOL_WARNING("sound file \"%s\" has broken FLAC frames, it gets no seek table", name.data());
					points.clear();
				}

				auto out = flac.substr(0, 42);
				out[4] = points.empty() ? static_cast<char>(0x80) : 0;
				std::ranges::copy(flac.substr(10, 2), out.begin() + 8); // the minimum can count the last frame
				if (!points.empty())
				{
					out.push_back(static_cast<char>(0x83));
					write_big_endian(out, points.size(), 3);
					out += points;
				}
				return out + flac.substr(start);
			}

			template <std::size_t N>
			unsigned int index_of(const std::string_view name, const std::string (&table)[N])
			{
				return static_cast<unsigned int>(std::ranges::find(table, name) - std::begin(table));
			}

			float iw7_volume(const float volume, const std::uint8_t group)
			{
				static constexpr float group_levels[]
				{
					77, 94, 80, 90, 100, 97, 96, 83, 95, 94, 100, 89, 95, 94, 94, 97, 94, 83, 82, 100, 94, 94, 94, 96, 92, 93, 93, 95, 80
				};
				if (volume <= 1.5e-5f)
				{
					return 0.0f;
				}
				const auto level = 20.0f * std::log10(volume) + (group < std::size(group_levels) ? group_levels[group] : 95.0f) - 100.0f;
				return std::min(1.0f, std::pow(10.0f, (0.24f * level - 4.42f) / 20.0f));
			}

			std::uint8_t iw7_falloff(const SndAlias& alias)
			{
				const auto curve = alias.curveFlags >> 2 & 0x3F;
				const auto* name = "weapon3";
				switch (curve)
				{
				case 0:
					if (alias.distMaxDry * 2 >= 10000)
					{
						name = "c12_servos"; // closest to inverse distance
					}
					break;
				case 1:
				case 2:
					name = "no_falloff";
					break;
				case 7:
				case 8:
				case 9:
					name = "voiceover_xfade_far";
					break;
				case 10:
					name = "bullet_impacts";
					break;
				case 12:
				case 14:
					name = "donut_flattener";
					break;
				default:
					ZONETOOL_WARNING("sound \"%s\": falloff curve %u has no close IW7 curve", alias.name, curve);
					break;
				}
				return static_cast<std::uint8_t>(index_of(name, zonetool::iw7::vf_curves_s));
			}

			std::uint8_t iw7_low_pass(const SndAlias& alias)
			{
				static const std::vector<std::pair<std::string_view, std::vector<std::array<float, 2>>>> curves
				{
					{ "default", { { 0.0f, 20000.0f }, { 1.0f, 20000.0f } } },
					{ "footsteps_zmb", { { 0.0f, 24000.0f }, { 0.1663f, 14576.0f }, { 0.4941f, 3393.0f }, { 1.0f, 754.0f } } },
					{ "concave_steep", { { 0.0f, 22241.0f }, { 0.0523f, 13445.0f }, { 0.1544f, 7414.0f }, { 0.3183f, 3016.0f }, { 0.4964f, 1382.0f }, { 1.0f, 0.0f } } },
					{ "zmb_footstep", { { 0.0f, 24000.0f }, { 0.1401f, 3895.0f }, { 0.4751f, 880.0f }, { 1.0f, 0.0f } } },
					{ "flat_lpf", { { 0.0f, 24000.0f }, { 0.0143f, 628.0f }, { 1.0f, 628.0f } } },
				};
				auto best = curves.front().first;
				if ((alias.flags & (SND_ALIAS_3D | SND_ALIAS_DISTANCE_LPF)) == (SND_ALIAS_3D | SND_ALIAS_DISTANCE_LPF) && alias.lpfDistMax > alias.lpfDistMin)
				{
					auto best_error = std::numeric_limits<float>::max();
					for (const auto& [name, points] : curves)
					{
						auto error = 0.0f;
						for (auto x = 0.0f; x < 1.0f; x += 1.0f / 32.0f)
						{
							const auto distance = std::lerp(alias.distMin * 2.0f, alias.distMaxDry * 2.0f, x);
							const auto amount = std::clamp((distance - alias.lpfDistMin) / static_cast<float>(alias.lpfDistMax - alias.lpfDistMin), 0.0f, 1.0f);
							const auto cutoff = std::min(20000.0f, 12000.0f / std::sqrt(std::max(std::pow(10.0f, 3.0f * amount) - 1.0f, 1e-6f))); // -30 dB at 12 kHz
							const auto next = std::ranges::find_if(points, [&](const auto& point) { return point[0] > x; });
							const auto last = next - 1;
							const auto value = std::lerp((*last)[1], (*next)[1], (x - (*last)[0]) / ((*next)[0] - (*last)[0]));
							const auto octaves = std::log2(std::max(value, 20.0f) / cutoff);
							error += (1.0f - x) * (1.0f - x) * octaves * octaves;
						}
						if (error < best_error)
						{
							best_error = error;
							best = name;
						}
					}
				}
				return static_cast<std::uint8_t>(index_of(best, zonetool::iw7::lpf_curves_s));
			}

			std::string iw7_file_name(const SndAlias& alias)
			{
				auto name = utils::string::to_lower(alias.assetFileName);
				std::ranges::replace(name, '\\', '/');
				for (const auto* suffix : { ".snd", ".pc" })
				{
					if (name.ends_with(suffix))
					{
						name.resize(name.size() - std::strlen(suffix));
					}
				}
				return name;
			}

			zonetool::iw7::SndAlias convert_alias(const SndAlias& src, const std::string& name, const bool loop, const bool streamed,
				utils::memory::allocator& allocator)
			{
				const auto is_3d = (src.flags & SND_ALIAS_3D) != 0;
				zonetool::iw7::SndAlias alias{};
				alias.aliasName = allocator.duplicate_string(name);
				alias.assetFileName = allocator.duplicate_string(iw7_file_name(src));
				if (src.subtitle && *src.subtitle)
				{
					alias.subtitle = allocator.duplicate_string(src.subtitle);
				}
				alias.volMin = iw7_volume(src.volMin, src.volumeGroup);
				alias.volMax = iw7_volume(src.volMax, src.volumeGroup);
				alias.volModIndex = static_cast<int>(index_of(is_3d ? "emitter" : "ambience", zonetool::iw7::VOLMODS));
				alias.pitchMin = static_cast<float>(src.pitchMin) / 32767.0f;
				alias.pitchMax = static_cast<float>(src.pitchMax) / 32767.0f;
				const auto silent_when_near = (src.curveFlags >> 14 & 0x3F) == 3;
				alias.distMin = silent_when_near ? 7.0f : src.distMin * 2.0f; // smallest stock value
				alias.distMax = src.distMaxDry * 2.0f;
				alias.donutFadeEnd = alias.distMin;
				alias.envelopMin = src.envelopMin * 2.0f;
				alias.envelopMax = src.envelopMax * 2.0f;
				alias.envelopPercentage = src.envelopPercentage;
				alias.flags.channel = index_of(is_3d ? "amb_elm_unres_3d" : "amb_bed_2d", zonetool::iw7::ENTCHANNELS);
				alias.flags.type = streamed && !(loop && is_3d) ? zonetool::iw7::SAT_STREAMED : zonetool::iw7::SAT_LOADED;
				alias.flags.looping = loop ? 1 : 0;
				alias.flags.ignoreDistanceCheck = 1;
				alias.masterPriority = 50;
				alias.slavePercentage = 1.0f;
				alias.probability = static_cast<float>(src.probability) / 255.0f;
				alias.volumeFalloffCurveIndex = iw7_falloff(src);
				alias.lpfCurveIndex = iw7_low_pass(src);
				alias.hpfCurveIndex = static_cast<std::uint8_t>(index_of("default", zonetool::iw7::hpf_curves_s));
				alias.reverbSendCurveIndex = static_cast<std::uint8_t>(index_of("default", zonetool::iw7::rvb_curves_s));
				alias.speakerMapIndex = static_cast<std::uint8_t>(index_of("default", zonetool::iw7::speaker_maps_s));
				alias.occlusionShapeIndex = static_cast<std::uint8_t>(index_of("default", zonetool::iw7::occlusion_shapes_s));
				alias.dopplerPresetIndex = 0xFF;
				alias.reverbMultiplier = is_3d ? 1.0f : 0.0f;
				alias.farReverbMultiplier = 1.0f;
				alias.smartPanAttenuation2d = 1.0f;
				return alias;
			}

			std::optional<std::array<float, 3>> read_vector(const std::string* text)
			{
				std::array<float, 3> value{};
				if (!text || std::sscanf(text->data(), "%f %f %f", &value[0], &value[1], &value[2]) != 3)
				{
					return {};
				}
				return value;
			}

			std::string gsc_vector(const std::array<float, 3>& v)
			{
				return std::format("( {:.1f}, {:.1f}, {:.1f} )", v[0], v[1], v[2]);
			}

			float read_float(const std::string* text, const float fallback)
			{
				return text ? std::strtof(text->data(), nullptr) : fallback;
			}
		}

		std::optional<found_sound> find(const std::string& alias)
		{
			const auto* found = find_list(alias);
			return found ? std::optional{found_sound{found->first, found->second}} : std::nullopt;
		}

		std::string file_name(const SndAlias& alias)
		{
			return iw7_file_name(alias);
		}

		std::optional<std::string> read_flac(const SndBank* bank, const SndAlias& alias)
		{
			const auto location = alias.assetFileName ? find_audio_location(bank, alias) : std::nullopt;
			const auto data = location ? read_audio(*location, alias) : std::nullopt;
			return data ? std::optional{add_seek_table(data->flac, iw7_file_name(alias))} : std::nullopt;
		}

		std::optional<played_sound> use_alias(const std::string& alias, const bool can_loop, const bool must_loop)
		{
			const auto* found = find_list(alias);
			if (!found)
			{
				ZONETOOL_INFO("sound \"%s\" is in no bank of the map, BO3 is silent too", alias.data()); // 0x14258AA70
				return {};
			}
			const auto* list = found->second;
			if (std::none_of(list->head, list->head + list->count, [&](const SndAlias& src)
			{
				return src.assetFileName && has_audio(found->first, src);
			}))
			{
				ZONETOOL_WARNING("sound \"%s\" has no audio in the BO3 sound files", alias.data());
				return {};
			}
			const auto loops = (list->head->flags & SND_ALIAS_LOOPING) != 0;
			const auto name = utils::string::to_lower(alias);
			const auto* suffix = must_loop && !loops ? "_loop" : loops && !can_loop ? "_once" : "";
			played_sound played{ name + suffix, can_loop && (must_loop || loops), list->head->distMaxDry * 2.0f };
			wanted.try_emplace(played.name, name, played.loop);
			return played;
		}

		std::optional<played_sound> use(const std::string& alias, const bool loop)
		{
			return use_alias(alias, true, loop);
		}

		std::optional<played_sound> use_once(const std::string& alias)
		{
			return use_alias(alias, false, false);
		}

		std::vector<std::string> used()
		{
			std::vector<std::string> names;
			for (const auto& [name, sound] : wanted)
			{
				names.push_back(name);
			}
			return names;
		}

		const script_sound* find_script_sound(const std::string& notify)
		{
			static constexpr script_sound sounds[]
			{
				{ "snd_rtl_mtl", "amb_train_metal_rattle", { 1362.0f, 1603.0f, 23.0f }, 15.0f }, // mp_western_sound.csc
			};
			const auto* sound = std::ranges::find_if(sounds, [&](const script_sound& entry) { return notify == entry.notify; });
			return sound != std::end(sounds) ? sound : nullptr;
		}

		std::vector<std::string> dump_emitters(const std::string& script, const std::vector<map_entities::entity>& ents)
		{
			std::string body;
			std::map<std::pair<std::string, bool>, std::optional<played_sound>> known;
			auto loops = 0u, randoms = 0u;
			for (const auto& ent : ents)
			{
				const auto* label = ent.get("script_label");
				const auto* alias = ent.get("script_sound");
				const auto origin = read_vector(ent.get("origin"));
				if (!label || !alias || alias->empty() || !origin || !ent.is("classname", "script_struct")
					|| (*label != "looper" && *label != "line_emitter" && *label != "random"))
				{
					continue;
				}
				const auto end = read_vector(ent.get("targetOrigin"));
				if (*label == "line_emitter" && !end)
				{
					continue;
				}
				if (ent.get("script_string") || ent.is("script_int", "0"))
				{
					ZONETOOL_WARNING("sound \"%s\" at %s waits for a script notify; it plays from the start", alias->data(), ent.get("origin")->data());
				}
				const auto loop = *label != "random";
				const auto [sound, first] = known.try_emplace({ *alias, loop });
				if (first)
				{
					sound->second = use(*alias, loop);
				}
				if (!sound->second)
				{
					continue;
				}
				const auto& [name, loops_always, range] = *sound->second;
				if (*label == "line_emitter")
				{
					const auto length = std::hypot((*end)[0] - (*origin)[0], (*end)[1] - (*origin)[1], (*end)[2] - (*origin)[2]);
					const auto count = std::max(1, static_cast<int>(std::ceil(length / std::max(range * 0.5f, 1.0f))));
					for (auto i = 0; i < count; i++)
					{
						auto point = *origin;
						for (auto axis = 0; axis < 3; axis++)
						{
							point[axis] = std::lerp((*origin)[axis], (*end)[axis], (static_cast<float>(i) + 0.5f) / static_cast<float>(count));
						}
						body += std::format("    loop_sound( \"{}\", {} );\n", name, gsc_vector(point));
						loops++;
					}
				}
				else if (loops_always)
				{
					body += std::format("    loop_sound( \"{}\", {} );\n", name, gsc_vector(*origin));
					loops++;
				}
				else
				{
					const auto wait_min = std::max(0.05f, read_float(ent.get("script_wait_min"), 1.0f));
					const auto wait_max = std::max(wait_min + 0.05f, read_float(ent.get("script_wait_max"), 3.0f));
					body += std::format("    thread random_sound( \"{}\", {}, {:.2f}, {:.2f}, {:.0f} );\n", name, gsc_vector(*origin), wait_min, wait_max, range);
					randoms++;
				}
			}
			ZONETOOL_INFO("map sounds: %u loops and %u random emitters from the BO3 entities", loops, randoms);
			if (body.empty())
			{
				return {};
			}

			zonetool::iw7::level_builder::dump_script(script, "main()\n{\n" + body + "}\n" + R"(
loop_sound( alias, origin )
{
    ent = spawn( "script_origin", origin );
    ent playloopsound( alias );
    ent willneverchange();
}

random_sound( alias, origin, wait_min, wait_max, range )
{
    for (;;)
    {
        wait( randomfloatrange( wait_min, wait_max ) );

        if ( !isdefined( level.players ) )
            continue;

        foreach ( player in level.players )
        {
            if ( distancesquared( player.origin, origin ) < range * range )
            {
                playsoundatpos( origin, alias );
                break;
            }
        }
    }
}
)");
			return { "scriptfile," + script };
		}

		std::vector<std::string> dump_bank(const std::string& map)
		{
			utils::memory::allocator allocator;
			std::vector<zonetool::iw7::SndAliasList> lists;
			std::unordered_set<std::string> files;
			std::set<std::string> missing;
			std::size_t alias_count = 0;
			std::size_t audio_size = 0;

			std::vector<std::pair<std::string, wanted_sound>> queue(wanted.begin(), wanted.end());
			for (auto i = 0u; i < queue.size(); i++)
			{
				const auto [name, sound] = queue[i];
				const auto* found = find_list(sound.alias);
				std::vector<zonetool::iw7::SndAlias> aliases;
				for (const auto& src : std::span(found->second->head, found->second->count))
				{
					const auto loc = src.assetFileName ? find_audio_location(found->first, src) : std::nullopt;
					if (!loc)
					{
						ZONETOOL_WARNING("sound \"%s\": no audio for \"%s\"", name.data(), src.assetFileName ? src.assetFileName : "");
						continue;
					}
					const auto file_name = iw7_file_name(src);
					if (files.insert(file_name).second)
					{
						const auto rel_path = zonetool::iw7::sound_path_assets + file_name + ".flac";
						const auto full_path = std::filesystem::path(filesystem::get_dump_path()) / rel_path;
						const auto fp = fingerprint()
							.add_value(cache_revision::t7_iw7_sound)
							.add(file_name)
							.add_value(loc->entry.id)
							.add_value(loc->entry.offset)
							.add_value(loc->entry.size)
							.add_file_stamp(loc->file->path)
							.value();
						if (is_dump_current(full_path, fp))
						{
							std::error_code ec;
							audio_size += std::filesystem::file_size(filesystem::long_path(full_path), ec);
						}
						else
						{
							const auto data = read_audio(*loc, src);
							if (!data)
							{
								continue;
							}
							const auto flac = add_seek_table(data->flac, file_name);
							filesystem::file file(rel_path);
							file.open("wb");
							file.write(flac.data(), flac.size(), 1);
							file.close();
							audio_size += flac.size();
							update_dump_cache(full_path, fp);
						}
					}
					aliases.push_back(convert_alias(src, name, sound.loop, loc->file->streamed, allocator));
					if (src.secondaryName && *src.secondaryName)
					{
						const auto secondary = utils::string::to_lower(src.secondaryName);
						const auto* second = find_list(secondary);
						if (!second)
						{
							missing.insert(secondary);
							continue;
						}
						aliases.back().secondaryAliasName = allocator.duplicate_string(secondary);
						if (std::ranges::none_of(queue, [&](const auto& entry) { return entry.first == secondary; }))
						{
							queue.push_back({ secondary, { secondary, (second->second->head->flags & SND_ALIAS_LOOPING) != 0 } });
						}
					}
				}
				if (aliases.empty())
				{
					continue;
				}
				zonetool::iw7::SndAliasList list{};
				list.aliasName = aliases[0].aliasName;
				list.count = static_cast<int>(aliases.size());
				list.head = allocator.allocate_array<zonetool::iw7::SndAlias>(aliases.size());
				std::ranges::copy(aliases, list.head);
				lists.push_back(list);
				alias_count += aliases.size();
			}
			for (const auto& name : missing)
			{
				ZONETOOL_INFO("secondary sound \"%s\" is in no bank of the map, BO3 is silent too", name.data());
			}
			if (lists.empty())
			{
				return {};
			}

			const auto bank = allocator.allocate<zonetool::iw7::SndBankResident>();
			bank->bank.name = allocator.duplicate_string(map + ".all");
			bank->bank.zone = allocator.duplicate_string(map);
			bank->bank.gameLanguage = "all";
			bank->bank.soundLanguage = "all";
			bank->bank.aliasCount = static_cast<unsigned int>(lists.size());
			bank->bank.alias = lists.data();
			zonetool::iw7::sound_bank::dump_data(&bank->bank);
			ZONETOOL_INFO("sound bank \"%s\": %zu sounds, %zu aliases, %zu FLAC files, %.1f MB", bank->bank.name, lists.size(), alias_count,
				files.size(), static_cast<double>(audio_size) / (1024.0 * 1024.0));
			return { "soundbank," + map + ".all" };
		}

		void clear()
		{
			alias_lists.clear();
			asset_banks.clear();
			wanted.clear();
		}
	}
}
