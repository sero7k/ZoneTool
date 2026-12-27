#include <std_include.hpp>
#include "sound.hpp"
#include "streamed_data.hpp"

namespace zonetool::t10::converter::sat::sound
{
	namespace
	{
		unsigned short convert_vol_mod(const unsigned short index)
		{
			switch (index)
			{
			case 0x1E:
				return 0x07;
			case 0x2D:
				return 0x16;
			case 0x30:
				return 0x18;
			case 0x32:
				return 0x1A;
			case 0x4D:
				return 0x3E;
			case 0x4E:
				return 0x3F;
			case 0x4F:
				return 0x40;
			case 0x50:
				return 0x41;
			default:
				ZONETOOL_WARNING("sound volume modifier 0x%X has no known SAT index", index);
				return 0x3F;
			}
		}

		unsigned short convert_unknown_fe(const unsigned short index)
		{
			if (index >= 0x7B && index <= 0x9B)
			{
				return index - 0x1E;
			}

			if (index >= 0xE3 && index <= 0xED)
			{
				return index - 0x2C;
			}

			ZONETOOL_WARNING("sound index 0x%X has no known SAT index", index);
			return 0x7D;
		}

		unsigned char convert_ent_channel(const unsigned char channel)
		{
			return channel >= 0x8D ? channel + 1 : channel;
		}

		target::SndOcclusionSetting* convert_occlusion(SndOcclusionSetting* source, utils::memory::allocator& allocator)
		{
			if (source && source->name.value == 0x1F782DA31F818CCD)
			{
				return name_reference<target::SndOcclusionSetting>(0x0476BA6EA8138DC5, allocator);
			}

			return reference<target::SndOcclusionSetting>(source);
		}

		target::SndAliasModifierList* convert_modifier(SndModifier* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			auto* list = allocator.allocate<target::SndAliasModifierList>();
			list->modifiers = allocator.allocate_array<target::SndModifier*>(1);
			list->modifiers[0] = reference<target::SndModifier>(source);
			list->modifierCount = 1;
			return list;
		}

		void convert_alias(const SndAlias& source, target::SndAlias& result, std::unordered_map<const SndAliasData*, target::SndAliasData*>& alias_data,
			utils::memory::allocator& allocator)
		{
			result.unknown0 = source.unknown0;
			if (source.data)
			{
				auto& data = alias_data[source.data];
				data = data ? data : convert_alias_data(source.data, allocator);
				result.data = data;
			}

			result.unknown10 = reinterpret_cast<char(*)[0x20]>(source.unknown10);
			copy_field(result.unknown18, source.unknown20);
			result.asset = reference<target::SndAsset>(source.asset);
			result.unknown28 = source.unknown30;
		}

		void convert_alias_list(const SndAliasList& source, target::SndAliasList& result, std::unordered_map<const SndAliasData*, target::SndAliasData*>& alias_data,
			utils::memory::allocator& allocator)
		{
			copy_field(result.unknown0, source.unknown0);
			result.head = convert_array<target::SndAlias>(source.head, source.count, allocator, [&](const SndAlias& from, target::SndAlias& to)
			{
				convert_alias(from, to, alias_data, allocator);
			});
			result.aliasHash = source.aliasHash;
			copy_field(result.unknown28, source.unknown20);
			result.count = source.count;
			copy_field(result.unknown36, source.unknown2E);
			std::memcpy(result.unknown42, source.unknown39, sizeof(result.unknown42));
		}

		void convert_bank(const SndBank& source, target::SndBank& result, utils::memory::allocator& allocator)
		{
			std::unordered_map<const SndAliasData*, target::SndAliasData*> alias_data;
			result.name.value = source.name.value;
			copy_field(result.unknown8, source.unknown8);
			result.alias = convert_array<target::SndAliasList>(source.alias, source.aliasCount, allocator, [&](const SndAliasList& from, target::SndAliasList& to)
			{
				convert_alias_list(from, to, alias_data, allocator);
			});
			result.aliasIndex = source.aliasIndex;
			result.loadedAssetSize = source.loadedAssetSize;
			result.aliasCount = source.aliasCount;
			copy_field(result.unknown38, source.unknown58);

			if (source.unknown38Count || source.unknown40Count)
			{
				ZONETOOL_WARNING("sound bank \"%s\" loses %u+%u entries that SAT does not have", get_asset_name(ASSET_TYPE_SOUND_BANK, &source).data(), source.unknown38Count, source.unknown40Count);
			}
		}
	}

	target::SndAliasData* convert_alias_data(const SndAliasData* source, utils::memory::allocator& allocator)
	{
		if (!source)
		{
			return nullptr;
		}

		auto* result = allocator.allocate<target::SndAliasData>();
		result->submix = reference<target::SoundSubmix>(source->submix);
		result->speakerMap = reference<target::SoundSpeakerMap>(source->speakerMap);
		result->futz = reference<target::SndFutz>(source->futz);
		result->cone = reference<target::SoundCone>(source->cone);
		result->occlusionSetting = convert_occlusion(source->occlusionSetting, allocator);
		copy_field(result->unknown28, source->unknown28);
		result->modifiers = convert_modifier(source->modifier, allocator);
		copy_field(result->unknown40, source->unknown38);
		result->volModIndex = convert_vol_mod(source->volModIndex);
		result->unknown106 = convert_unknown_fe(source->unknownFE);
		result->unknown108 = source->unknown100;
		result->unknown109[0] = source->unknown101[0] == 0x8A ? 0x74 : source->unknown101[0]; // same name table entry
		result->unknown109[1] = source->unknown101[1] == 0x8A ? 0x74 : source->unknown101[1];
		result->unknown10B = source->unknown104;
		result->entChannel = convert_ent_channel(source->entChannel);
		copy_field(result->unknown10D, source->unknown106);
		result->unknown113 = source->unknown10C >= 0x32 ? source->unknown10C + 1 : source->unknown10C;
		copy_field(result->unknown114, source->unknown10D);
		result->unknown116 = source->unknown10F[0];
		std::memcpy(result->unknown117, source->unknown111, sizeof(source->unknown111));
		return result;
	}

	void dump(SndBank* asset)
	{
		utils::memory::allocator allocator;
		target::SndBank result{};
		convert_bank(*asset, result, allocator);
		dump_target<target::sound_bank>(target::ASSET_TYPE_SOUND_BANK, &result);
	}

	void dump(SndBankTransient* asset)
	{
		utils::memory::allocator allocator;
		target::SndBankTransient result{};
		convert_bank(*asset, result, allocator);
		dump_target<target::sound_bank_transient>(target::ASSET_TYPE_SOUND_BANK_TRANSIENT, &result);
	}

	void dump(SndAsset* asset)
	{
		target::SndAsset result{};
		copy_field(result, *asset);
		result.flags = (asset->flags & 7) | (asset->flags & 0xF8) << 1;
		if ((asset->flags & 0x18) >= 8)
		{
			streamed_data::dump_entry(result.streamed.key);
		}
		else if (!(result.data.flags & DATA_BLOB_RESIDENT))
		{
			streamed_data::dump_entry(result.data.size | static_cast<std::uint64_t>(result.data.flags) << 32);
		}

		dump_target<target::snd_asset>(target::ASSET_TYPE_SNDASSET, &result);
	}
}
