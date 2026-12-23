#include <std_include.hpp>

#include "../include.hpp"
#include "destructibles.hpp"
#include "glasses.hpp"
#include "mapents.hpp"
#include "material.hpp"
#include "sound.hpp"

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

		struct converted_list
		{
			std::string name;
			bool looping;
			std::vector<const SndAliasInfo*> infos;
			std::vector<std::size_t> entries;
		};

		struct wanted_alias
		{
			std::string name;
			bool looping;
		};

		struct stock_alias
		{
			const target::SndAliasList* list;
			const target::SndAlias* alias;
		};

		std::uint32_t hash_sound_name(const std::string_view name) // sub_142595ED0
		{
			std::uint32_t hash = 0x1505;
			for (const auto c : name)
			{
				hash = hash * 0x1003F + static_cast<std::uint32_t>(std::tolower(static_cast<unsigned char>(c)));
			}

			return hash;
		}

		std::string md5(const std::string_view data)
		{
			hash_state state{};
			md5_init(&state);
			md5_process(&state, reinterpret_cast<const unsigned char*>(data.data()), static_cast<unsigned long>(data.size()));
			std::string digest(16, '\0');
			md5_done(&state, reinterpret_cast<unsigned char*>(digest.data()));
			return digest;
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

		std::optional<bank_entry> convert_asset(const SndAsset* asset, const std::string& name, const bool looping)
		{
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
			result.entry.id = hash_sound_name(name);
			result.entry.size = static_cast<std::uint32_t>(flac->size());
			result.entry.frameCount = static_cast<std::uint32_t>(samples->size() / asset->channelCount);
			result.entry.frameRateIndex = asset->frameRateIndex;
			result.entry.channelCount = asset->channelCount;
			result.entry.looping = looping;
			result.entry.format = target::SND_ASSET_FORMAT_FLAC;
			result.data = std::move(*flac);
			return result;
		}

		std::size_t align_up(const std::size_t value)
		{
			return (value + 0x7FF) & ~std::size_t{0x7FF};
		}

		std::string build_bank_file(const std::vector<bank_entry>& entries, const std::string& map_name)
		{
			std::string file(0x800, '\0');
			std::vector<target::SndAssetBankEntry> records;
			for (const auto& entry : entries)
			{
				auto& record = records.emplace_back(entry.entry);
				record.offset = file.size();
				file += entry.data;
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
			for (const auto& entry : entries)
			{
				checksums += md5(entry.data);
				std::string name_record(0x80, '\0');
				std::memcpy(name_record.data(), entry.name.data(), std::min<std::size_t>(entry.name.size(), 0x7F));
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
			header.unknown1C = 2;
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

		std::map<std::string, wanted_alias> find_wanted_aliases(const EntityList* entities, const Glasses* glasses)
		{
			std::map<std::string, wanted_alias> wanted;
			for (const auto& [name, looping] : mapents::find_script_sounds(entities))
			{
				wanted[name] = {name, looping};
			}

			auto hashes = glasses::find_sounds(glasses);
			std::ranges::copy(destructibles::find_sounds(entities), std::back_inserter(hashes));
			for (const auto hash : hashes)
			{
				wanted[xhash_name(hash)] = {material::find_stock_sound_name(hash), false};
			}

			return wanted;
		}

		void set_parameters(target::SndAlias& alias, const SndAliasInfo* info)
		{
			if (!info)
			{
				return;
			}

			alias.volumeMin = info->volumeMin;
			alias.volumeMax = info->volumeMax;
			alias.unknownAC = info->unknown74;
			alias.pitchMin = info->pitchMin;
			alias.pitchMax = info->pitchMax;
			alias.distMin = info->distMin;
			alias.distMax = info->distMax;
			alias.distReverbMax = info->distReverbMax;
			alias.unknownBE = info->unknown9E;
			alias.unknownC0 = info->unknownA0;
		}
	}

	void dump(const std::vector<const SndBank*>& banks, const EntityList* entities, const Glasses* glasses, const std::string& map_name)
	{
		const auto wanted = find_wanted_aliases(entities, glasses);
		const auto loop_template = find_stock_alias("dst_gas_pipe_lp"); // TODO: the remaining alias parameters from T9
		const auto shot_template = find_stock_alias("amb_rattle_metal");
		if (wanted.empty() || !loop_template.alias || !shot_template.alias)
		{
			ZONETOOL_WARNING("sound \"%s\": %zu aliases, stock template alias is missing", map_name.data(), wanted.size());
			return;
		}

		auto all_banks = banks;
		db_enum_assets(ASSET_TYPE_SOUND_BANK, [&](void* header)
		{
			const auto* bank = static_cast<const SndBank*>(header);
			if (std::ranges::find(all_banks, bank) == all_banks.end())
			{
				all_banks.push_back(bank);
			}
		});

		std::vector<bank_entry> entries;
		std::vector<converted_list> lists;
		for (const auto* bank : all_banks)
		{
			for (auto i = 0u; bank && bank->aliases && i < bank->aliasCount; i++)
			{
				const auto& source = bank->aliases[i];
				const auto name = xhash_name(source.name);
				const auto alias = wanted.find(name);
				if (alias == wanted.end() || std::ranges::any_of(lists, [&](const converted_list& list) { return list.name == alias->second.name; }))
				{
					continue;
				}

				converted_list list{alias->second.name, alias->second.looping};
				for (auto k = 0; source.aliases && k < source.count; k++)
				{
					const auto* asset = source.aliases[k].assets[0];
					if (!asset)
					{
						continue;
					}

					if (auto entry = convert_asset(asset, std::format("t9\\{}_{}.{}100.pc.snd", list.name, k, list.looping ? "LL" : "LN"), list.looping))
					{
						list.infos.push_back(source.aliases[k].info);
						list.entries.push_back(entries.size());
						entries.emplace_back(std::move(*entry));
					}
				}

				if (!list.entries.empty())
				{
					lists.emplace_back(std::move(list));
				}
			}
		}

		ZONETOOL_INFO("sound \"%s\": %zu of %zu aliases converted, %zu sound files", map_name.data(), lists.size(), wanted.size(), entries.size());
		for (const auto& [name, alias] : wanted)
		{
			if (std::ranges::none_of(lists, [&](const converted_list& list) { return list.name == alias.name; }))
			{
				ZONETOOL_WARNING("sound \"%s\": alias \"%s\" is in no loaded T9 sound bank", map_name.data(), alias.name.data());
			}
		}

		if (lists.empty())
		{
			return;
		}

		const auto bank_name = map_name + ".all";
		write_file(std::format("zone_source/snd/all/{}.sabl", bank_name), build_bank_file(entries, map_name));
		write_file(std::format("zone_source/snd/all/{}.sabs", bank_name), build_bank_file({}, map_name));

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::SndBank>();
		converted->name = allocator.duplicate_string(bank_name);
		converted->unknown8 = allocator.duplicate_string(map_name);
		converted->unknown10 = allocator.duplicate_string("all");
		converted->unknown18 = converted->unknown10;
		converted->aliasCount = static_cast<std::int32_t>(lists.size());
		converted->alias = allocator.allocate_array<target::SndAliasList>(lists.size());

		std::vector<std::uint32_t> hashes;
		for (auto i = 0u; i < lists.size(); i++)
		{
			const auto stock = find_stock_alias(lists[i].name);
			const auto& source = stock.alias && (stock.alias->flags & target::SND_ALIAS_LOOPING) == static_cast<std::uint32_t>(lists[i].looping) ? stock
				: lists[i].looping ? loop_template : shot_template;
			auto& list = converted->alias[i];
			list = *source.list;
			list.name = allocator.duplicate_string(lists[i].name);
			list.id = hash_sound_name(lists[i].name);
			list.count = static_cast<std::int32_t>(lists[i].entries.size());
			list.head = allocator.allocate_array<target::SndAlias>(lists[i].entries.size());
			hashes.push_back(list.id);
			for (auto k = 0u; k < lists[i].entries.size(); k++)
			{
				const auto& entry = entries[lists[i].entries[k]];
				auto& alias = list.head[k];
				alias = *source.alias;
				alias.name = list.name;
				alias.id = list.id;
				alias.unknown10 = nullptr;
				alias.unknown18 = nullptr;
				alias.unknown28 = nullptr;
				alias.unknown34 = 0;
				alias.assetId = entry.entry.id;
				alias.assetFileName = allocator.duplicate_string(entry.name);
				alias.unknown50 = nullptr;
				alias.unknown60 = nullptr;
				set_parameters(alias, lists[i].infos[k]);
				list.radius = std::max(k ? list.radius : 0.0f, 2.0f * static_cast<float>(alias.distReverbMax));
			}
		}

		const auto index = build_alias_index(hashes);
		converted->aliasIndex = allocator.allocate_array<std::uint32_t>(index.size());
		std::ranges::copy(index, converted->aliasIndex);
		write_asset(target::ASSET_TYPE_SOUND, converted, bank_name);
	}
}
