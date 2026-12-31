#include <std_include.hpp>

#include "../include.hpp"
#include "destructibles.hpp"
#include "glasses.hpp"
#include "mapents.hpp"
#include "material.hpp"
#include "scene_props.hpp"
#include "sound.hpp"
#include "sound_mix.hpp"
#include "train.hpp"

#include <t9/xpak.hpp>

#include <opus.h>
#include <FLAC/stream_encoder.h>
#include <tomcrypt.h>

namespace zonetool::t9::converter::t7::sound
{
	namespace
	{
		namespace target = zonetool::t7;

		struct bank_entry
		{
			std::string name;
			target::SndAssetBankEntry entry;
			std::string data;
		};

		struct converted_alias
		{
			const SndAliasInfo* info;
			std::string secondary;
			sound_mix::alias_contexts contexts;
			std::array<std::optional<std::size_t>, 3> entries;
		};

		struct converted_list
		{
			std::string name;
			bool looping;
			std::vector<converted_alias> aliases;
		};

		struct wanted_alias
		{
			XHash hash;
			std::string name;
			bool looping;
		};

		struct stock_alias
		{
			const target::SndAliasList* list;
			const target::SndAlias* alias;
		};

		std::vector<wanted_alias> added_aliases;
		std::unordered_map<std::uint64_t, const SndAliasList*> known_lists;

		std::string md5(const std::string_view data)
		{
			hash_state state{};
			md5_init(&state);
			md5_process(&state, reinterpret_cast<const unsigned char*>(data.data()), static_cast<unsigned long>(data.size()));
			std::string digest(16, '\0');
			md5_done(&state, reinterpret_cast<unsigned char*>(digest.data()));
			return digest;
		}

		const SndAsset* resolve(const SndAsset* asset) // a bank can name a file of another zone
		{
			if (!asset || !sound_asset::is_placeholder(asset))
			{
				return asset;
			}

			const auto* loaded = static_cast<const SndAsset*>(db_find_asset(ASSET_TYPE_SOUND_ASSET, xhash_name(asset->name)));
			return loaded ? loaded : asset;
		}

		std::optional<std::string> read_payload(const SndAsset* asset)
		{
			try
			{
				if (asset->streamKey)
				{
					const auto* key = asset->streamKey;
					if (key->flags & STREAM_KEY_FLAG_RESIDENT)
					{
						return key->data ? std::optional(std::string(reinterpret_cast<const char*>(key->data), key->size)) : std::nullopt;
					}

					return xpak::read(key->xpakKey, key->size);
				}

				if (asset->streamHash)
				{
					return xpak::read(asset->streamHash, asset->payloadSize);
				}
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("sound asset \"%s\": %s", xhash_name(asset->name).data(), e.what());
			}

			return {};
		}

		std::optional<std::vector<std::string_view>> split_packets(const std::string_view data, const std::size_t start)
		{
			std::vector<std::string_view> packets;
			auto position = start;
			while (position + 4 <= data.size())
			{
				std::uint32_t length{};
				std::memcpy(&length, data.data() + position, sizeof(length));
				if (!length || position + 4 + length > data.size())
				{
					break;
				}

				packets.emplace_back(data.substr(position + 4, length));
				position += 4 + length;
			}

			if (packets.empty() || data.size() - position > 8)
			{
				return {};
			}

			return packets;
		}

		std::optional<std::vector<std::string_view>> find_packets(const std::string_view data)
		{
			for (const auto start : {0x120ull, 0ull}) // stream keyed payloads start after a 0x120 byte header
			{
				if (auto packets = split_packets(data, start))
				{
					return packets;
				}
			}

			return {};
		}

		std::optional<std::vector<FLAC__int32>> decode_opus(const SndAsset* asset, const std::vector<std::string_view>& packets)
		{
			const auto channels = static_cast<int>(asset->channelCount);
			auto error = 0;
			const std::unique_ptr<OpusDecoder, decltype(&opus_decoder_destroy)> decoder(opus_decoder_create(48000, channels, &error), opus_decoder_destroy);
			if (error != OPUS_OK)
			{
				return {};
			}

			std::vector<FLAC__int32> samples;
			std::vector<opus_int16> frame(5760 * channels);
			for (const auto& packet : packets)
			{
				const auto count = opus_decode(decoder.get(), reinterpret_cast<const unsigned char*>(packet.data()), static_cast<opus_int32>(packet.size()),
					frame.data(), 5760, 0);
				if (count < 0)
				{
					return {};
				}

				samples.insert(samples.end(), frame.begin(), frame.begin() + count * channels);
			}

			samples.resize(std::min<std::size_t>(samples.size(), static_cast<std::size_t>(asset->frameCount) * channels)); // TODO: T9 Opus pre-skip
			return samples;
		}

		FLAC__StreamEncoderWriteStatus write_flac(const FLAC__StreamEncoder*, const FLAC__byte buffer[], const std::size_t bytes, unsigned, unsigned,
			void* data)
		{
			static_cast<std::string*>(data)->append(reinterpret_cast<const char*>(buffer), bytes);
			return FLAC__STREAM_ENCODER_WRITE_STATUS_OK;
		}

		std::optional<std::string> encode_flac(const std::vector<FLAC__int32>& samples, const unsigned int channels)
		{
			const std::unique_ptr<FLAC__StreamEncoder, decltype(&FLAC__stream_encoder_delete)> encoder(FLAC__stream_encoder_new(), FLAC__stream_encoder_delete);
			FLAC__stream_encoder_set_channels(encoder.get(), channels);
			FLAC__stream_encoder_set_bits_per_sample(encoder.get(), 16);
			FLAC__stream_encoder_set_sample_rate(encoder.get(), 48000);
			FLAC__stream_encoder_set_compression_level(encoder.get(), 5);
			FLAC__stream_encoder_set_blocksize(encoder.get(), 1024);
			const auto frames = static_cast<unsigned int>(samples.size() / channels);
			FLAC__stream_encoder_set_total_samples_estimate(encoder.get(), frames);

			std::string output;
			if (FLAC__stream_encoder_init_stream(encoder.get(), write_flac, nullptr, nullptr, nullptr, &output) != FLAC__STREAM_ENCODER_INIT_STATUS_OK
				|| !FLAC__stream_encoder_process_interleaved(encoder.get(), samples.data(), frames) || !FLAC__stream_encoder_finish(encoder.get()))
			{
				return {};
			}

			return output;
		}

		std::optional<bank_entry> copy_flac(const SndAsset* asset, const std::string& name, const bool looping) // BO3 plays it as it is
		{
			constexpr std::array frame_rates{8000u, 12000u, 16000u, 24000u, 32000u, 44100u, 48000u, 96000u, 192000u};
			auto payload = read_payload(asset);
			const auto start = payload ? payload->find("fLaC") : std::string::npos;
			if (start == std::string::npos || payload->size() < start + 26)
			{
				ZONETOOL_WARNING("sound asset \"%s\": %s", xhash_name(asset->name).data(), payload ? "no FLAC data" : "no data");
				return {};
			}

			payload->erase(0, start);
			const auto* info = reinterpret_cast<const std::uint8_t*>(payload->data()) + 18; // STREAMINFO: rate 20 bits, channels 3, bits 5, frames 36
			const auto rate = std::ranges::find(frame_rates, static_cast<unsigned int>(info[0] << 12 | info[1] << 4 | info[2] >> 4));
			if (rate == frame_rates.end())
			{
				ZONETOOL_WARNING("sound asset \"%s\": unknown frame rate", xhash_name(asset->name).data());
				return {};
			}

			bank_entry result{name};
			result.entry.id = sound_mix::hash_name(name);
			result.entry.size = static_cast<std::uint32_t>(payload->size());
			result.entry.frameCount = static_cast<std::uint32_t>(info[4] << 24 | info[5] << 16 | info[6] << 8 | info[7]);
			result.entry.frameRateIndex = static_cast<std::uint8_t>(rate - frame_rates.begin());
			result.entry.channelCount = static_cast<std::uint8_t>((info[2] >> 1 & 7) + 1);
			result.entry.looping = looping;
			result.entry.format = target::SND_ASSET_FORMAT_FLAC;
			result.data = std::move(*payload);
			return result;
		}

		std::optional<bank_entry> convert_asset(const SndAsset* asset, const std::string& name, const bool looping)
		{
			if (asset->format == target::SND_ASSET_FORMAT_FLAC) // T8
			{
				return copy_flac(asset, name, looping);
			}

			if (asset->format != 0x0D || asset->frameRateIndex != 6 || !asset->channelCount)
			{
				ZONETOOL_WARNING("sound asset \"%s\": format %u, rate index %u, %u channels not converted", xhash_name(asset->name).data(), asset->format,
					asset->frameRateIndex, asset->channelCount);
				return {};
			}

			const auto payload = read_payload(asset);
			const auto packets = payload ? find_packets(*payload) : std::nullopt;
			const auto samples = packets ? decode_opus(asset, *packets) : std::nullopt;
			const auto flac = samples ? encode_flac(*samples, asset->channelCount) : std::nullopt;
			if (!flac)
			{
				ZONETOOL_WARNING("sound asset \"%s\": no Opus payload decoded (%s)", xhash_name(asset->name).data(),
					!payload ? "no data" : !packets ? "no packet chain" : !samples ? "decode failed" : "flac failed");
				return {};
			}

			bank_entry result{name};
			result.entry.id = sound_mix::hash_name(name);
			result.entry.size = static_cast<std::uint32_t>(flac->size());
			result.entry.frameCount = static_cast<std::uint32_t>(samples->size() / asset->channelCount);
			result.entry.frameRateIndex = asset->frameRateIndex;
			result.entry.channelCount = asset->channelCount;
			result.entry.looping = looping;
			result.entry.format = target::SND_ASSET_FORMAT_FLAC;
			result.data = std::move(*flac);
			return result;
		}

		bool has_same_contexts(const SndAlias& left, const SndAlias& right)
		{
			return left.contexts && right.contexts && !std::memcmp(left.contexts, right.contexts, 4 * sizeof(SndAliasContext));
		}

		std::string get_file_name(const SndAsset* asset, const bool looping)
		{
			return std::format("t9\\{}.{}100.pc.snd", xhash_name(asset->name), looping ? "LL" : "LN");
		}

		std::vector<bool> find_streamed(const std::vector<bank_entry>& entries, const std::vector<converted_list>& lists) // no stock alias with a loop or a stop part is streamed
		{
			std::vector<bool> streamed(entries.size());
			for (auto i = 0ull; i < entries.size(); i++)
			{
				streamed[i] = !entries[i].entry.looping && entries[i].entry.frameCount > 5 * 48000;
			}

			for (const auto& list : lists)
			{
				for (const auto& alias : list.aliases)
				{
					for (const auto index : alias.entries)
					{
						if (index && (alias.entries[SND_ALIAS_ASSET_LOOP] || alias.entries[SND_ALIAS_ASSET_STOP]))
						{
							streamed[*index] = false;
						}
					}
				}
			}

			return streamed;
		}

		std::size_t align_up(const std::size_t value)
		{
			return (value + 0x7FF) & ~std::size_t{0x7FF};
		}

		std::string build_bank_file(const std::vector<const bank_entry*>& entries, const std::string& map_name)
		{
			std::string file(0x800, '\0');
			std::vector<target::SndAssetBankEntry> records;
			for (const auto* entry : entries)
			{
				auto& record = records.emplace_back(entry->entry);
				record.offset = file.size();
				file += entry->data;
			}

			const auto write_section = [&](const std::string& section)
			{
				file.resize(align_up(file.size()), '\0');
				const auto offset = file.size();
				file += section;
				return offset;
			};

			std::string entry_section(reinterpret_cast<const char*>(records.data()), records.size() * sizeof(target::SndAssetBankEntry));
			std::string checksums;
			std::string names;
			for (const auto* entry : entries)
			{
				checksums += md5(entry->data);
				std::string name_record(0x80, '\0');
				std::memcpy(name_record.data(), entry->name.data(), std::min<std::size_t>(entry->name.size(), 0x7F));
				names += name_record;
			}

			target::SndAssetBankHeader header{};
			header.entryOffset = write_section(entry_section);
			header.checksumOffset = write_section(checksums);
			header.unknownHashOffset = write_section(checksums); // TODO: second 16-byte block per entry, meaning unknown, not checked on load
			header.nameOffset = write_section(names);
			header.magic = target::SND_ASSET_BANK_MAGIC;
			header.version = target::SND_ASSET_BANK_VERSION;
			header.entrySize = sizeof(target::SndAssetBankEntry);
			header.checksumSize = 16;
			header.dependencySize = 0x40;
			header.entryCount = static_cast<std::uint32_t>(entries.size());
			header.dependencyCount = 8;
			header.buildVersion = 2;
			header.fileSize = file.size();
			std::memcpy(header.checksum, md5(checksums).data(), 16);
			std::strncpy(header.dependencies[0], "mp_common", 0x3F);
			std::strncpy(header.zoneName, map_name.data(), 0x3F);
			std::memcpy(header.platform, "pc", 2);
			std::memcpy(header.language, "al\x0c", 3);
			std::memcpy(file.data(), &header, sizeof(header));
			return file;
		}

		void write_file(const std::string& path, const std::string& data)
		{
			filesystem::file file(path);
			file.open("wb");
			file.write(data);
			file.close();
		}

		std::vector<std::uint32_t> build_alias_index(const std::vector<std::uint32_t>& hashes) // T9 SndIndexEntry layout: list index, next slot
		{
			const auto count = hashes.size();
			std::vector<std::uint32_t> index(count, 0xFFFFFFFF);
			std::vector<std::uint32_t> pending;
			for (auto i = 0u; i < static_cast<std::uint32_t>(count); i++)
			{
				auto& slot = index[hashes[i] % count];
				if (slot == 0xFFFFFFFF)
				{
					slot = 0xFFFF0000 | i;
				}
				else
				{
					pending.push_back(i);
				}
			}

			auto free_slot = 0u;
			for (const auto i : pending)
			{
				while (index[free_slot] != 0xFFFFFFFF)
				{
					free_slot++;
				}

				auto tail = static_cast<std::uint32_t>(hashes[i] % count);
				while ((index[tail] >> 16) != 0xFFFF)
				{
					tail = index[tail] >> 16;
				}

				index[tail] = (index[tail] & 0xFFFF) | (free_slot << 16);
				index[free_slot] = 0xFFFF0000 | i;
			}

			return index;
		}

		stock_alias find_stock_alias(const std::string& name)
		{
			stock_alias stock{};
			stock.alias = material::find_stock_sound_alias(name, &stock.list);
			return stock;
		}

		std::uint64_t get_key(const XHash hash)
		{
			return hash.value & 0x7FFFFFFFFFFFFFFFull;
		}

		std::vector<wanted_alias> find_wanted_aliases(const EntityList* entities, const TriggerList* triggers, const Glasses* glasses,
			const std::vector<const SndRoom*>& rooms)
		{
			std::vector<wanted_alias> wanted;
			for (const auto& [name, looping] : mapents::find_script_sounds(entities, triggers))
			{
				wanted.emplace_back(xhash_from_name(name), name, looping);
			}

			for (const auto hash : glasses::find_sounds(glasses))
			{
				wanted.emplace_back(hash, material::find_stock_sound_name(hash), false);
			}

			for (const auto* room : rooms)
			{
				if (room->tone.value)
				{
					wanted.emplace_back(room->tone, xhash_name(room->tone), true);
				}
			}

			for (const auto& [name, looping] : destructibles::find_sounds(entities))
			{
				wanted.emplace_back(name, material::find_stock_sound_name(name), looping);
			}

			for (const auto& name : train::find_sounds(entities))
			{
				wanted.emplace_back(xhash_from_name(name), name, name.starts_with("amb_train_lp") || name == "hash_2e622899c2b9f6fa");
			}

			for (const auto& name : scene_props::find_sounds())
			{
				wanted.emplace_back(xhash_from_name(name), name, true);
			}

			return wanted;
		}

		std::unordered_map<std::uint64_t, const SndAliasList*> index_aliases(const std::vector<const SndBank*>& banks)
		{
			std::unordered_map<std::uint64_t, const SndAliasList*> index;
			const auto add = [&](const SndBank* bank)
			{
				for (auto i = 0u; bank && bank->aliases && i < bank->aliasCount; i++)
				{
					const auto& list = bank->aliases[i];
					auto& known = index[get_key(list.name)];
					if (!known || !known->aliases)
					{
						known = &list;
					}
				}
			};

			std::ranges::for_each(banks, add);
			for (const auto* header : sound_mix::find_source_assets(ASSET_TYPE_SOUND_BANK))
			{
				add(static_cast<const SndBank*>(header));
			}

			return index;
		}
	}

	std::string add_alias(const XHash hash, const bool looping, const std::string& user)
	{
		if (!hash.value)
		{
			return {};
		}

		if (known_lists.empty())
		{
			known_lists = index_aliases({});
		}

		if (!known_lists.contains(get_key(hash)))
		{
			auto name = material::find_stock_sound_name(hash);
			if (find_stock_alias(name).alias)
			{
				return name;
			}

			ZONETOOL_WARNING("sound alias \"%s\" is in no loaded T9 or BO3 sound bank%s%s", xhash_name(hash).data(), user.empty() ? "" : ", used by ", user.data());
			return {};
		}

		return added_aliases.emplace_back(hash, xhash_name(hash), looping).name;
	}

	bool add_alias(const std::string& name)
	{
		if (known_lists.empty())
		{
			known_lists = index_aliases({});
		}

		const auto hash = xhash(name);
		if (!known_lists.contains(get_key(hash)))
		{
			return false;
		}

		added_aliases.emplace_back(hash, name, false);
		return true;
	}

	void dump(const std::vector<const SndBank*>& banks, const EntityList* entities, const TriggerList* triggers, const Glasses* glasses, const std::string& map_name)
	{
		std::vector<const SndRoom*> rooms;
		for (const auto* bank : banks)
		{
			for (auto i = 0u; bank && bank->rooms && i < bank->roomCount; i++)
			{
				rooms.emplace_back(&bank->rooms[i]);
			}
		}

		auto wanted = find_wanted_aliases(entities, triggers, glasses, rooms);
		wanted.insert(wanted.end(), added_aliases.begin(), added_aliases.end());
		added_aliases.clear();
		known_lists.clear();
		const auto stock_template = find_stock_alias("amb_rattle_metal");
		if (wanted.empty() || !stock_template.alias)
		{
			ZONETOOL_WARNING("sound \"%s\": %zu aliases, stock template alias is missing", map_name.data(), wanted.size());
			return;
		}

		std::vector<bank_entry> entries;
		std::vector<converted_list> lists;
		std::unordered_map<std::string, std::size_t> known_files;
		const auto source_lists = index_aliases(banks);
		std::unordered_set<std::uint64_t> done;
		for (auto i = 0ull; i < wanted.size(); i++) // secondary aliases are added on the way
		{
			const auto alias = wanted[i];
			if (!done.emplace(get_key(alias.hash)).second)
			{
				continue;
			}

			const auto found = source_lists.find(get_key(alias.hash));
			if (found == source_lists.end())
			{
				ZONETOOL_WARNING("sound \"%s\": alias \"%s\" is in no loaded T9 sound bank", map_name.data(), alias.name.data());
				continue;
			}

			const auto& source = *found->second;
			converted_list list{alias.name, alias.looping};
			auto empty = true;
			const auto any_known = std::any_of(source.aliases, source.aliases + (source.aliases ? source.count : 0), [](const SndAlias& version)
			{
				return version.assets[SND_ALIAS_ASSET_START] && sound_mix::convert_contexts(version.contexts);
			});
			for (auto k = 0; source.aliases && k < source.count; k++)
			{
				const auto& version = source.aliases[k];
				if (!version.assets[SND_ALIAS_ASSET_START])
				{
					continue;
				}

				empty = false;
				const auto contexts = sound_mix::convert_contexts(version.contexts);
				if (!contexts && (any_known || !has_same_contexts(version, source.aliases[0])))
				{
					ZONETOOL_INFO("sound \"%s\": alias \"%s\" version %d has a context that BO3 does not have", map_name.data(), alias.name.data(), k);
					continue;
				}

				converted_alias converted{version.info, xhash_name(version.secondary), contexts.value_or(sound_mix::alias_contexts{})};
				for (auto part = 0ull; part < converted.entries.size(); part++)
				{
					const auto* asset = resolve(version.assets[part]);
					const auto looping = list.looping || part == SND_ALIAS_ASSET_LOOP;
					const auto file_name = asset ? get_file_name(asset, looping) : std::string{};
					if (const auto known = known_files.find(file_name); known != known_files.end())
					{
						converted.entries[part] = known->second;
						continue;
					}

					if (auto entry = asset ? convert_asset(asset, file_name, looping) : std::nullopt)
					{
						converted.entries[part] = entries.size();
						known_files.emplace(file_name, entries.size());
						entries.emplace_back(std::move(*entry));
					}
				}

				if (!converted.entries[SND_ALIAS_ASSET_START])
				{
					continue;
				}

				if (version.secondary.value)
				{
					wanted.emplace_back(version.secondary, converted.secondary, alias.looping);
				}

				list.aliases.emplace_back(std::move(converted));
			}

			if (empty)
			{
				ZONETOOL_INFO("sound \"%s\": alias \"%s\" has no sound in T9", map_name.data(), alias.name.data());
			}
			else if (!list.aliases.empty())
			{
				lists.emplace_back(std::move(list));
			}
		}

		ZONETOOL_INFO("sound \"%s\": %zu of %zu aliases converted, %zu sound files", map_name.data(), lists.size(), done.size(), entries.size());
		if (lists.empty())
		{
			return;
		}

		const auto bank_name = map_name + ".all";
		const auto is_streamed = find_streamed(entries, lists);
		std::array<std::vector<const bank_entry*>, 2> files;
		for (auto i = 0ull; i < entries.size(); i++)
		{
			files[is_streamed[i]].push_back(&entries[i]);
		}

		write_file(std::format("zone_source/snd/all/{}.sabl", bank_name), build_bank_file(files[0], map_name));
		write_file(std::format("zone_source/snd/all/{}.sabs", bank_name), build_bank_file(files[1], map_name));

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::SndBank>();
		converted->name = allocator.duplicate_string(bank_name);
		converted->zone = allocator.duplicate_string(map_name);
		converted->language = allocator.duplicate_string("all");
		converted->unknown18 = converted->language;
		converted->aliasCount = static_cast<std::int32_t>(lists.size());
		converted->alias = allocator.allocate_array<target::SndAliasList>(lists.size());

		std::set<std::string> names;
		for (const auto& list : lists)
		{
			names.emplace(list.name);
		}

		auto room_names = mapents::find_room_names(triggers);
		room_names.emplace("final_kill_cam"); // forced by the stock scripts
		for (const auto& room : room_names)
		{
			if (std::ranges::none_of(rooms, [&](const SndRoom* candidate) { return get_key(candidate->name) == xhash(room).value; }))
			{
				ZONETOOL_INFO("sound \"%s\": room \"%s\" is in no T9 bank", map_name.data(), room.data());
			}
		}

		sound_mix::add_rooms(*converted, rooms, room_names, names, allocator);

		std::vector<std::uint32_t> hashes;
		for (auto i = 0u; i < lists.size(); i++)
		{
			const auto stock = find_stock_alias(lists[i].name);
			const auto& source = stock.alias ? stock : stock_template;
			auto& list = converted->alias[i];
			list = *source.list;
			list.name = allocator.duplicate_string(lists[i].name);
			list.id = sound_mix::hash_name(lists[i].name);
			list.count = static_cast<std::int32_t>(lists[i].aliases.size());
			list.head = allocator.allocate_array<target::SndAlias>(lists[i].aliases.size());
			hashes.push_back(list.id);
			for (auto k = 0u; k < lists[i].aliases.size(); k++)
			{
				const auto& version = lists[i].aliases[k];
				const auto set_file = [&](const std::size_t part, std::uint32_t& id, const char*& name)
				{
					const auto index = version.entries[part];
					id = index ? entries[*index].entry.id : 0;
					name = index ? allocator.duplicate_string(entries[*index].name) : nullptr;
				};

				auto& alias = list.head[k];
				alias = *source.alias;
				alias.name = list.name;
				alias.id = list.id;
				alias.subtitle = nullptr;
				alias.secondaryName = names.contains(version.secondary) ? allocator.duplicate_string(version.secondary) : nullptr;
				alias.secondaryId = alias.secondaryName ? sound_mix::hash_name(alias.secondaryName) : 0;
				alias.unknown28 = nullptr;
				alias.animName = 0;
				set_file(SND_ALIAS_ASSET_START, alias.assetId, alias.assetFileName);
				set_file(SND_ALIAS_ASSET_LOOP, alias.loopAssetId, alias.loopAssetFileName);
				set_file(SND_ALIAS_ASSET_STOP, alias.stopAssetId, alias.stopAssetFileName);
				std::ranges::copy(version.contexts, alias.contexts);
				sound_mix::set_parameters(alias, version.info, lists[i].looping);
				const auto storage = is_streamed[*version.entries[SND_ALIAS_ASSET_START]] ? target::SND_ALIAS_STORAGE_STREAMED : target::SND_ALIAS_STORAGE_LOADED;
				alias.flags = (alias.flags & ~target::SND_ALIAS_STORAGE_MASK) | storage;
				if (stock.alias) // the same alias in BO3 has the level of the BO3 mix
				{
					alias.volMin = stock.alias->volMin;
					alias.volMax = stock.alias->volMax;
				}

				list.radius = std::max(k ? list.radius : 0.0f, 2.0f * static_cast<float>(std::max(alias.distMaxDry, alias.distMaxWet)));
			}
		}

		const auto index = build_alias_index(hashes);
		converted->aliasIndex = allocator.allocate_array<std::uint32_t>(index.size());
		std::ranges::copy(index, converted->aliasIndex);
		write_asset(target::ASSET_TYPE_SOUND, converted, bank_name);
	}
}
