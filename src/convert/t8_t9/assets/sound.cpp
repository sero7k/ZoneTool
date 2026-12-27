#include <std_include.hpp>
#include "sound.hpp"

#include <t8/xpak.hpp>
#include <io/game_files.hpp>

namespace zonetool::t8::converter::t9::sound
{
	namespace
	{
		namespace target = zonetool::t9;

		constexpr auto sound_format_flac = 8;
		constexpr std::uint64_t sound_id_mask = INT64_MAX;

		struct bank_sound
		{
			const StreamKey* loaded_file;
			std::string streamed_file;
			SndAssetBankEntry entry;
		};

		std::unordered_map<std::uint64_t, bank_sound> bank_sounds;
		std::unordered_map<const StreamKey*, std::string> loaded_files;

		const std::string& read_loaded_file(const StreamKey* key)
		{
			const auto [file, is_new] = loaded_files.try_emplace(key);
			if (is_new)
			{
				file->second = xpak::read(key->pakEntry.key, key->size).value_or("");
			}

			return file->second;
		}

		bool is_bank_file(const std::string_view data)
		{
			if (data.size() < sizeof(SndAssetBankHeader))
			{
				return false;
			}

			const auto& header = *reinterpret_cast<const SndAssetBankHeader*>(data.data());
			return header.magic == 0x23585532 && header.entrySize == sizeof(SndAssetBankEntry); // 2UX#
		}

		void add_entries(const std::string_view data, const std::uint64_t offset, const std::uint32_t count, const bank_sound& file)
		{
			if (offset + count * sizeof(SndAssetBankEntry) > data.size())
			{
				ZONETOOL_WARNING("a sound bank file has %u entries at 0x%llX of 0x%zX bytes", count, offset, data.size());
				return;
			}

			const auto* entries = reinterpret_cast<const SndAssetBankEntry*>(data.data() + offset);
			for (auto i = 0u; i < count; i++)
			{
				auto sound = file;
				sound.entry = entries[i];
				bank_sounds.try_emplace(entries[i].id & sound_id_mask, std::move(sound));
			}
		}

		std::string find_streamed_file(const std::string& bank_file)
		{
			for (const auto& file : game_files::get().list(".sabs"))
			{
				const auto name = std::filesystem::path(file).stem().string();
				if (_stricmp(name.data(), bank_file.data()) == 0)
				{
					return file;
				}
			}

			return {};
		}

		void index_bank(const SndBank* bank)
		{
			for (const auto is_patch : {false, true})
			{
				const auto& keys = bank->streamKeys[is_patch];
				if (const auto* index = keys.streamKey; index && index->data && is_bank_file({reinterpret_cast<const char*>(index->data), index->size}))
				{
					const std::string_view data(reinterpret_cast<const char*>(index->data), index->size);
					const auto count = reinterpret_cast<const SndAssetBankHeader*>(index->data)->entryCount;
					const auto file = count ? find_streamed_file(std::string(bank->name) + (is_patch ? ".p" : "")) : std::string();
					if (count && file.empty())
					{
						ZONETOOL_WARNING("sound bank \"%s\": no file for its %u streamed sounds", bank->name, count);
						continue;
					}

					add_entries(data, 0x800, count, {nullptr, file});
				}

				if (keys.fileKey)
				{
					const auto& data = read_loaded_file(keys.fileKey);
					if (!is_bank_file(data))
					{
						ZONETOOL_WARNING("sound bank \"%s\": its loaded file is not a bank file", bank->name);
						continue;
					}

					const auto& header = *reinterpret_cast<const SndAssetBankHeader*>(data.data());
					add_entries(data, header.entryOffset, header.entryCount, {keys.fileKey, {}});
				}
			}
		}

		std::uint32_t convert_flags(const std::uint32_t flags)
		{
			std::uint32_t converted{};
			for (const auto& [bit, target_bit] : std::initializer_list<std::pair<std::uint32_t, std::uint32_t>>{{SND_ALIAS_IN_WORLD, target::SND_ALIAS_IN_WORLD},
				{SND_ALIAS_DISTANCE_LOW_PASS, target::SND_ALIAS_DISTANCE_LOW_PASS}, {SND_ALIAS_DOPPLER, target::SND_ALIAS_DOPPLER}, {SND_ALIAS_PAUSEABLE, target::SND_ALIAS_PAUSEABLE},
				{SND_ALIAS_TIMESCALE, target::SND_ALIAS_TIMESCALE}})
			{
				converted |= flags & bit ? target_bit : 0;
			}

			converted |= (flags >> SND_ALIAS_LIMIT_TYPE_SHIFT & 3) << target::SND_ALIAS_LIMIT_TYPE_SHIFT;
			converted |= (flags >> SND_ALIAS_ENTITY_LIMIT_TYPE_SHIFT & 3) << target::SND_ALIAS_ENTITY_LIMIT_TYPE_SHIFT;
			converted |= (flags >> SND_ALIAS_RANDOMIZE_SHIFT & 7) << target::SND_ALIAS_RANDOMIZE_SHIFT;
			return converted;
		}

		void convert_alias(const SndAlias& source, target::SndAlias& converted, utils::memory::allocator& allocator)
		{
			converted.name = convert_name(source.name);
			converted.secondary = convert_name(source.secondary);
			if (source.assetId)
			{
				auto* asset = allocator.allocate<target::SndAsset>();
				asset->name.value = source.assetId;
				asset->format = sound_format_flac;
				asset->streamHash = source.assetId;
				converted.assets[0] = asset;
			}

			auto* info = allocator.allocate<target::SndAliasInfo>();
			info->flags = convert_flags(source.flags);
			info->reverbSend = source.reverbSend;
			info->centerSend = source.centerSend;
			info->volumeMin = source.volumeMin;
			info->volumeMax = source.volumeMax;
			info->envelopeShare = source.envelopeShare;
			info->fluxTime = source.fluxTime;
			info->startDelay = source.startDelay;
			info->pitchMin = source.pitchMin;
			info->pitchMax = source.pitchMax;
			info->distMin = source.distMin;
			info->distMax = source.distMax;
			info->distReverbMax = source.distReverbMax;
			info->envelopeMin = source.envelopeMin;
			info->envelopeMax = source.envelopeMax;
			info->lowPassMin = source.lowPassMin;
			info->lowPassMax = source.lowPassMax;
			converted.info = info;
		}
	}

	zonetool::t9::SndBank* convert(const SndBank* source, converted_assets& assets)
	{
		auto& allocator = assets.allocator;
		auto* converted = allocator.allocate<target::SndBank>();
		converted->name.value = xhash(source->name).value;
		converted->aliasCount = source->aliases ? source->aliasCount : 0;
		converted->aliases = allocator.allocate_array<target::SndAliasList>(converted->aliasCount);
		for (auto i = 0u; i < converted->aliasCount; i++)
		{
			const auto& list = source->aliases[i];
			auto& target_list = converted->aliases[i];
			target_list.name = convert_name(list.name);
			target_list.count = list.aliases ? list.count : 0;
			target_list.aliases = allocator.allocate_array<target::SndAlias>(target_list.count);
			for (auto k = 0; k < target_list.count; k++)
			{
				convert_alias(list.aliases[k], target_list.aliases[k], allocator);
			}
		}

		index_bank(source);

		return converted;
	}

	std::optional<std::string> read(const std::uint64_t id)
	{
		const auto sound = bank_sounds.find(id & sound_id_mask);
		if (sound == bank_sounds.end())
		{
			return {};
		}

		const auto& [loaded_file, streamed_file, entry] = sound->second;
		if (!loaded_file)
		{
			std::string data(entry.size, '\0');
			return game_files::get().read(streamed_file, entry.offset, data.size(), data.data()) ? std::optional(data) : std::nullopt;
		}

		const auto& file = read_loaded_file(loaded_file);
		return entry.offset + entry.size <= file.size() ? std::optional(file.substr(entry.offset, entry.size)) : std::nullopt;
	}

	void clear()
	{
		bank_sounds.clear();
		loaded_files.clear();
	}
}
