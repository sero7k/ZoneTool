#include <std_include.hpp>
#include "sound.hpp"

#include <t8/xpak.hpp>

namespace zonetool::t8::converter::t9::sound
{
	namespace
	{
		namespace target = zonetool::t9;

		constexpr auto sound_format_flac = 8;
		constexpr std::uint64_t sound_id_mask = INT64_MAX;

		struct bank_sound
		{
			const StreamKey* file;
			SndAssetBankEntry entry;
		};

		std::unordered_map<std::uint64_t, bank_sound> bank_sounds;
		std::unordered_map<const StreamKey*, std::string> bank_files;

		void index_bank_file(const SndBankStreamKeys& keys)
		{
			const auto* index = keys.streamKey;
			if (!index || !index->data || !keys.fileKey || index->size < 0x800)
			{
				return;
			}

			const auto& header = *reinterpret_cast<const SndAssetBankHeader*>(index->data);
			if (header.magic != 0x23585532 || header.entrySize != sizeof(SndAssetBankEntry) || 0x800 + header.entryCount * sizeof(SndAssetBankEntry) > index->size) // 2UX#
			{
				ZONETOOL_WARNING("sound bank file \"%s\": unknown header", xhash_name(index->name).data());
				return;
			}

			const auto* entries = reinterpret_cast<const SndAssetBankEntry*>(index->data + 0x800);
			for (auto i = 0u; i < header.entryCount; i++)
			{
				bank_sounds.try_emplace(entries[i].id & sound_id_mask, bank_sound{keys.fileKey, entries[i]});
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

		for (const auto& keys : source->streamKeys)
		{
			index_bank_file(keys);
		}

		return converted;
	}

	std::optional<std::string> read(const std::uint64_t id)
	{
		const auto sound = bank_sounds.find(id & sound_id_mask);
		if (sound == bank_sounds.end())
		{
			return {};
		}

		const auto& [key, entry] = sound->second;
		auto& file = bank_files[key];
		if (file.empty())
		{
			file = xpak::read(key->pakEntry.key, key->size).value_or("");
		}

		return entry.offset + entry.size <= file.size() ? std::optional(file.substr(entry.offset, entry.size)) : std::nullopt;
	}

	void clear()
	{
		bank_sounds.clear();
		bank_files.clear();
	}
}
