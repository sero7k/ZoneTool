#include <std_include.hpp>

#include "../include.hpp"
#include "sound.hpp"

#include "streamed_data.hpp"

namespace zonetool::iw9::converter::jup::sound
{
	namespace
	{
		namespace target = zonetool::jup;

		constexpr unsigned char IW9_SND_FORMAT_OPUS = 15;
		constexpr unsigned char JUP_SND_FORMAT_OPUS = 5;

		constexpr unsigned char entchannel_map[] = {
			0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
			17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
			33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
			49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64,
			65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80,
			81, 82, 83, 84, 85, 86, 87, 89, 90, 91, 92, 93, 94, 95, 98, 99,
			100, 101, 102, 104, 105, 106, 107, 108, 109, 110, 111, 113, 114, 115, 116, 117,
			118, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134,
			135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150,
			151, 152, 153, 155, 156, 157, 158, 161, 164, 165, 166, 167, 168, 169, 170, 171,
			172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187,
			188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203,
			204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219,
			220, 221, 222, 223, 224, 225, 226, 227, 228, 229, 230, 231, 234, 235, 236, 237,
			238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 255, 255, 255, 255, 255,
			255, 249, 250,
		};

		constexpr unsigned char volmod_map[] = {
			0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
			17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 33,
			34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49,
			50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65,
			66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81,
			82, 83, 84, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 123,
			124, 125, 126, 127, 128,
		};

		constexpr unsigned char occlusion_map[] = {
			0, 1, 3, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 22, 23, 27, 28,
		};

		const std::unordered_map<unsigned char, std::uint64_t> reverb_preset_map = {
			{1, 0x7B8B26CE221F3896ULL},
			{2, 0x69D10A18E0A2B20EULL},
			{4, 0x2DB3E00D85BAC4FEULL},
			{5, 0x0E4BE8DF184318D0ULL},
			{6, 0x1A1009A719FD2BE4ULL},
			{7, 0x306AAED0916A10E6ULL},
			{8, 0x3450B91D0C3330DEULL},
			{9, 0x305E10657D16F1BDULL},
			{10, 0x01D40F4FC996B953ULL},
			{11, 0x6B0D9FF483FD9DDDULL},
			{13, 0x64E37E87EB6F20CAULL},
			{14, 0x2BF80422AF797FE7ULL},
			{22, 0x1B31216B2C13E9B3ULL},
			{23, 0x3B0ADFCE2F1BE6B6ULL},
			{24, 0x5CA07C816D65F1C9ULL},
			{25, 0x1C64E5D5897E9AABULL},
			{26, 0x7462F2BED6F01975ULL},
			{27, 0x7DC9E994F6336D98ULL},
			{30, 0x1EA81ADE01D3B5CAULL},
			{31, 0x1C64E5D5897E9AABULL},
			{32, 0x67E3DD84E7036526ULL},
			{33, 0x3C9054FF3F957D4BULL},
			{34, 0x10A9D6454C809481ULL},
			{38, 0x16970F640BBD1A74ULL},
			{57, 0x22AEEE818425405DULL},
			{64, 0x0338DF729AEDD8C5ULL},
			{65, 0x22712044C4F7415EULL},
			{66, 0x7A9A0308ECB96DC9ULL},
			{70, 0x7741F599434085C0ULL},
			{71, 0x2AC497A292E65909ULL},
			{75, 0x7741F599434085C0ULL},
			{76, 0x2AC497A292E65909ULL},
			{78, 0x7741F599434085C0ULL},
			{79, 0x22AEEE818425405DULL},
			{80, 0x2F37A9458985E22DULL},
			{82, 0x6323B0FD5944E3B7ULL},
			{83, 0x6323ABFD5944DB38ULL},
			{84, 0x63199EFD593C709CULL},
			{86, 0x169399188031098EULL},
			{87, 0x201440F567E810B4ULL},
			{88, 0x2010B7F567E4F212ULL},
			{89, 0x2010B4F567E4ECF9ULL},
			{90, 0x200D31F567E1D889ULL},
			{92, 0x2010B7F567E4F212ULL},
		};

		std::uint64_t fnv64_unmasked(const char* str)
		{
			if (!str || !*str)
			{
				return 0;
			}

			std::uint64_t hash = 0xCBF29CE484222325ULL;
			for (const auto* p = reinterpret_cast<const unsigned char*>(str); *p; p++)
			{
				const auto c = (*p >= 'A' && *p <= 'Z') ? static_cast<unsigned char>(*p + 32) : *p;
				hash ^= c;
				hash *= 0x100000001B3ULL;
			}
			return hash;
		}

		unsigned char map_ent_channel(const unsigned char channel)
		{
			if (channel < std::size(entchannel_map) && entchannel_map[channel] != 255)
			{
				return entchannel_map[channel];
			}
			ZONETOOL_WARNING("sound entchannel %u has no JUP channel", channel);
			return 0;
		}

		unsigned char map_volmod(const unsigned char volmod)
		{
			return volmod < std::size(volmod_map) ? volmod_map[volmod] : volmod;
		}

		unsigned char map_occlusion(const unsigned char occlusion, const unsigned char channel)
		{
			if (occlusion == 255)
			{
				switch (channel)
				{
				case 113:
				case 117:
				case 118:
					return 4;
				case 230:
					return 28;
				default:
					return 255;
				}
			}
			if (occlusion == 23 && (channel == 225 || channel == 226))
			{
				return 29;
			}
			return occlusion < std::size(occlusion_map) ? occlusion_map[occlusion] : 255;
		}

		unsigned char map_curve(const unsigned char curve)
		{
			if (curve <= 57 || curve > 137)
			{
				return curve;
			}
			return static_cast<unsigned char>(curve + (curve <= 115 ? 2 : curve <= 126 ? 3 : 5));
		}

		target::SndAsset* make_snd_asset_ref(const SndAsset* src, utils::memory::allocator& allocator)
		{
			if (!src)
			{
				return nullptr;
			}

			auto* dst = allocator.allocate<target::SndAsset>();
			dst->name.value = src->name.value;
			return dst;
		}

		target::SndModifier* make_snd_modifier_ref(const SndModifier* src, utils::memory::allocator& allocator)
		{
			if (!src)
			{
				return nullptr;
			}

			auto* dst = allocator.allocate<target::SndModifier>();
			dst->name.value = src->name.value;
			return dst;
		}

		const target::XHash default_reverb_preset{ 0x5C949DDF87763BA7 }; // sub_7FF747F4E760

		target::SndReverbPreset* make_reverb_preset_ref(const unsigned char index, utils::memory::allocator& allocator)
		{
			auto* dst = allocator.allocate<target::SndReverbPreset>();
			const auto preset = reverb_preset_map.find(index);
			dst->name = preset != reverb_preset_map.end() ? target::XHash{preset->second} : default_reverb_preset;
			return dst;
		}

		target::SndAliasModifiers* convert_modifiers(const SndAliasModifiers* src, utils::memory::allocator& allocator)
		{
			if (!src)
			{
				return nullptr;
			}

			auto* dst = allocator.allocate<target::SndAliasModifiers>();
			std::memcpy(dst->unknown0, src->unknown0, sizeof(dst->unknown0));
			dst->reverbPreset = make_reverb_preset_ref(src->flagsBytes[6], allocator);
			std::memcpy(dst->unknown10, src->unknown0 + 8, sizeof(dst->unknown10));
			dst->modifier = make_snd_modifier_ref(src->modifier, allocator);

			std::memcpy(dst->flagsBytes, src->flagsBytes, sizeof(dst->flagsBytes));
			std::transform(dst->flagsBytes, dst->flagsBytes + 5, dst->flagsBytes, map_curve);
			dst->flagsBytes[6] = 0;

			static_assert(offsetof(target::SndAliasModifiers, unknownB8) - offsetof(target::SndAliasModifiers, distMin)
				== offsetof(SndAliasModifiers, unknownB0) - offsetof(SndAliasModifiers, distMin));
			std::memcpy(&dst->distMin, &src->distMin,
				offsetof(SndAliasModifiers, unknownB0) - offsetof(SndAliasModifiers, distMin));

			dst->unknownBC = static_cast<float>(src->unknownAC);
			dst->unknownC0 = 0.0f;
			dst->unknownC4 = 1.0f;
			dst->unknownC8 = src->unknownB0;
			dst->fadeMsec = 0;
			dst->loopFadeMsec = src->loopFadeMsec;
			dst->maxDurationDsec = src->maxDurationDsec;

			std::memcpy(dst->tailBytes, src->tailBytes, sizeof(dst->tailBytes));
			const auto channel = src->tailBytes[0];
			dst->tailBytes[0] = map_ent_channel(channel);
			dst->tailBytes[1] = dst->tailBytes[0];
			dst->tailBytes[7] = map_volmod(src->tailBytes[7]);
			dst->tailBytes[16] = map_occlusion(src->tailBytes[16], channel);
			return dst;
		}

		void convert_tables(const SndBankTables& src, target::SndBankTables& dst, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::SndBankTables) == sizeof(SndBankTables));
			std::memcpy(&dst, &src, sizeof(target::SndBankTables));
			if (src.unknownB8 && src.unknownB8Count)
			{
				auto* entries = allocator.allocate_array<target::SndBankEntryE8>(src.unknownB8Count);
				for (auto i = 0u; i < src.unknownB8Count; i++)
				{
					std::memcpy(&entries[i], &src.unknownB8[i], sizeof(target::SndBankEntryE8));
				}
				dst.unknownB8 = entries;
			}
		}

		target::SndBank* convert_bank(const SndBank* src, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::SndAliasList) == sizeof(SndAliasList));
			static_assert(sizeof(target::SndAlias) == sizeof(SndAlias));
			static_assert(sizeof(target::SndBankUnknown138) == sizeof(SndBankUnknown138));
			static_assert(sizeof(target::SndBankUnknown148) == sizeof(SndBankUnknown148));
			static_assert(sizeof(target::SndBankStreamInfo) == sizeof(SndBankStreamInfo));

			auto* dst = allocator.allocate<target::SndBank>();
			dst->name.value = src->name.value;
			dst->unknown8 = fnv64_unmasked(src->unknown8);
			dst->unknown10 = fnv64_unmasked(src->unknown10);
			dst->unknown18 = fnv64_unmasked(src->unknown18);
			dst->aliasCount = src->aliasCount;
			dst->unknown24 = src->unknown24;

			if (src->alias && src->aliasCount)
			{
				dst->alias = allocator.allocate_array<target::SndAliasList>(src->aliasCount);
				for (auto i = 0u; i < src->aliasCount; i++)
				{
					std::memcpy(&dst->alias[i], &src->alias[i], sizeof(target::SndAliasList));
					const auto& src_list = src->alias[i];
					if (src_list.head && src_list.count)
					{
						auto* aliases = allocator.allocate_array<target::SndAlias>(src_list.count);
						for (auto j = 0u; j < src_list.count; j++)
						{
							std::memcpy(&aliases[j], &src_list.head[j], sizeof(target::SndAlias));
							aliases[j].modifiers = convert_modifiers(src_list.head[j].modifiers, allocator);
							aliases[j].asset = make_snd_asset_ref(src_list.head[j].asset, allocator);
						}
						dst->alias[i].head = aliases;
					}
				}
			}

			dst->aliasIndex = src->aliasIndex;
			convert_tables(src->tables, dst->tables, allocator);

			dst->unknown128Count = src->unknown138Count;
			dst->unknown124 = src->unknown134;
			dst->unknown128 = reinterpret_cast<target::SndBankUnknown138*>(src->unknown138);
			dst->unknown138Count = src->unknown148Count;
			dst->unknown134 = src->unknown144;
			dst->unknown138 = reinterpret_cast<target::SndBankUnknown148*>(src->unknown148);
			dst->assetCount = src->assetCount;
			dst->unknown144 = src->unknown154;

			if (src->assets && src->assetCount)
			{
				dst->assets = allocator.allocate_array<target::SndAsset*>(src->assetCount);
				for (auto i = 0u; i < src->assetCount; i++)
				{
					dst->assets[i] = make_snd_asset_ref(src->assets[i], allocator);
				}
			}

			dst->unknown150 = src->unknown160;
			dst->streamInfo = reinterpret_cast<target::SndBankStreamInfo*>(src->streamInfo);
			std::memcpy(dst->unknown160, src->unknown170, sizeof(dst->unknown160));
			return dst;
		}

		void dump_loaded_sounds(const SndBank* bank)
		{
			std::set<SndAsset*> sounds;
			for (auto i = 0u; bank->alias && i < bank->aliasCount; i++)
			{
				const auto& list = bank->alias[i];
				for (auto j = 0; list.head && j < static_cast<int>(list.count); j++)
				{
					if (const auto sound = list.head[j].asset; sound && !(sound->name.value >> 63))
					{
						sounds.insert(sound);
					}
				}
			}

			for (const auto sound : sounds)
			{
				sound::dump(sound);
			}
		}

		void add_reverb_preset_rows(const target::SndBank* bank)
		{
			std::set<std::uint64_t> presets;
			for (auto i = 0u; i < bank->aliasCount; i++)
			{
				const auto& list = bank->alias[i];
				for (auto j = 0; list.head && j < static_cast<int>(list.count); j++)
				{
					if (const auto modifiers = list.head[j].modifiers; modifiers && modifiers->reverbPreset)
					{
						presets.insert(modifiers->reverbPreset->name.value);
					}
				}
			}

			for (const auto preset : presets)
			{
				add_csv_row(target::type_to_string(target::ASSET_TYPE_REVERBPRESET), "," + target::xhash_name({preset & 0x7FFFFFFFFFFFFFFFull}));
			}
		}
	}

	void dump(SndAsset* asset)
	{
		static_assert(sizeof(target::SndAsset) == sizeof(SndAsset));
		target::SndAsset converted{};
		std::memcpy(&converted, asset, sizeof(target::SndAsset));
		const auto name = target::asset_name_string(converted.name);
		if (asset->loadType == SND_LOAD_TYPE_STREAMED)
		{
			converted.loadType = target::SND_LOAD_TYPE_STREAMED;
			streamed_data::dump_entry(asset->streamKey, name);
		}
		else if (asset->data.size && !(asset->data.flags & 0x80000000))
		{
			streamed_data::dump_entry(asset->data.size | (static_cast<std::uint64_t>(asset->data.flags) << 32), name);
		}

		if (converted.format == IW9_SND_FORMAT_OPUS)
		{
			converted.format = JUP_SND_FORMAT_OPUS;
		}
		else if (converted.format != 2 && converted.format != 3 && converted.format != 5)
		{
			ZONETOOL_WARNING("sndasset \"%s\": unsupported JUP format %u",
				target::asset_name_string(converted.name).data(), converted.format);
		}

		target::snd_asset::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_SNDASSET), target::asset_name_string(converted.name));
	}

	void dump(SndBank* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert_bank(asset, allocator);
		target::sound_bank::dump(converted);
		add_reverb_preset_rows(converted);
		dump_loaded_sounds(asset);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_SOUND_BANK), target::asset_name_string(converted->name));
	}

	void dump(SndBankTransient* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = static_cast<target::SndBankTransient*>(convert_bank(asset, allocator));
		target::sound_bank_transient::dump(converted);
		add_reverb_preset_rows(converted);
		dump_loaded_sounds(asset);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_SOUND_BANK_TRANSIENT), target::asset_name_string(converted->name));
	}
}
