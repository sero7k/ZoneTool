#include <std_include.hpp>
#include "netconststrings.hpp"

namespace zonetool::t10::converter::sat::netconststrings
{
	namespace
	{
		std::optional<target::NetConstStringType> convert_type(const NetConstStringType type)
		{
			switch (type)
			{
			case NETCONSTSTRINGTYPE_CUR:
			case NETCONSTSTRINGTYPE_SBC:
				return {};
			case NETCONSTSTRINGTYPE_XCA: return target::NETCONSTSTRINGTYPE_XCA;
			case NETCONSTSTRINGTYPE_TRE: return target::NETCONSTSTRINGTYPE_TRE;
			case NETCONSTSTRINGTYPE_MOV: return target::NETCONSTSTRINGTYPE_MOV;
			case NETCONSTSTRINGTYPE_SEV: return target::NETCONSTSTRINGTYPE_SEV;
			case NETCONSTSTRINGTYPE_ROP: return target::NETCONSTSTRINGTYPE_ROP;
			case NETCONSTSTRINGTYPE_ECA: return target::NETCONSTSTRINGTYPE_ECA;
			case NETCONSTSTRINGTYPE_CNV: return target::NETCONSTSTRINGTYPE_CNV;
			case NETCONSTSTRINGTYPE_CHA: return target::NETCONSTSTRINGTYPE_CHA;
			case NETCONSTSTRINGTYPE_WMA: return target::NETCONSTSTRINGTYPE_WMA;
			case NETCONSTSTRINGTYPE_GBP: return target::NETCONSTSTRINGTYPE_GBP;
			case NETCONSTSTRINGTYPE_SPR: return target::NETCONSTSTRINGTYPE_SPR;
			case NETCONSTSTRINGTYPE_SKW: return target::NETCONSTSTRINGTYPE_SKW;
			case NETCONSTSTRINGTYPE_PLA: return target::NETCONSTSTRINGTYPE_PLA;
			case NETCONSTSTRINGTYPE_PAR: return target::NETCONSTSTRINGTYPE_PAR;
			case NETCONSTSTRINGTYPE_VSS: return target::NETCONSTSTRINGTYPE_VSS;
			case NETCONSTSTRINGTYPE_GWT: return target::NETCONSTSTRINGTYPE_GWT;
			case NETCONSTSTRINGTYPE_CSC: return target::NETCONSTSTRINGTYPE_CSC;
			case NETCONSTSTRINGTYPE_ASC: return target::NETCONSTSTRINGTYPE_ASC;
			case NETCONSTSTRINGTYPE_GPR: return target::NETCONSTSTRINGTYPE_GPR;
			case NETCONSTSTRINGTYPE_CMP: return target::NETCONSTSTRINGTYPE_CMP;
			case NETCONSTSTRINGTYPE_AID: return target::NETCONSTSTRINGTYPE_AID;
			case NETCONSTSTRINGTYPE_MFX: return target::NETCONSTSTRINGTYPE_MFX;
			case NETCONSTSTRINGTYPE_LUE: return target::NETCONSTSTRINGTYPE_LUE;
			case NETCONSTSTRINGTYPE_CON: return target::NETCONSTSTRINGTYPE_CON;
			case NETCONSTSTRINGTYPE_ISK: return target::NETCONSTSTRINGTYPE_ISK;
			case NETCONSTSTRINGTYPE_SBE: return target::NETCONSTSTRINGTYPE_SBE;
			case NETCONSTSTRINGTYPE_SBS: return target::NETCONSTSTRINGTYPE_SBS;
			case NETCONSTSTRINGTYPE_SBK: return target::NETCONSTSTRINGTYPE_SBK;
			case NETCONSTSTRINGTYPE_SBH: return target::NETCONSTSTRINGTYPE_SBH;
			case NETCONSTSTRINGTYPE_SBWC: return target::NETCONSTSTRINGTYPE_SBWC;
			case NETCONSTSTRINGTYPE_HBS: return target::NETCONSTSTRINGTYPE_HBS;
			case NETCONSTSTRINGTYPE_HWC: return target::NETCONSTSTRINGTYPE_HWC;
			case NETCONSTSTRINGTYPE_UNKNOWN77: return target::NETCONSTSTRINGTYPE_UNKNOWN82;
			case NETCONSTSTRINGTYPE_UNKNOWN78: return target::NETCONSTSTRINGTYPE_UNKNOWN83;
			case NETCONSTSTRINGTYPE_UNKNOWN79: return target::NETCONSTSTRINGTYPE_UNKNOWN84;
			case NETCONSTSTRINGTYPE_UNKNOWN80: return target::NETCONSTSTRINGTYPE_UNKNOWN85;
			case NETCONSTSTRINGTYPE_UNKNOWN81: return target::NETCONSTSTRINGTYPE_UNKNOWN86;
			case NETCONSTSTRINGTYPE_UNKNOWN82: return target::NETCONSTSTRINGTYPE_UNKNOWN87;
			case NETCONSTSTRINGTYPE_UNKNOWN83: return target::NETCONSTSTRINGTYPE_UNKNOWN88;
			case NETCONSTSTRINGTYPE_UNKNOWN84: return target::NETCONSTSTRINGTYPE_UNKNOWN89;
			case NETCONSTSTRINGTYPE_UNKNOWN85: return target::NETCONSTSTRINGTYPE_UNKNOWN90;
			case NETCONSTSTRINGTYPE_UNKNOWN86: return target::NETCONSTSTRINGTYPE_UNKNOWN92;
			default:
				return static_cast<target::NetConstStringType>(type);
			}
		}

		bool names_unconverted_assets(const NetConstStringType type)
		{
			return type == NETCONSTSTRINGTYPE_CHA || type == NETCONSTSTRINGTYPE_AITYPE;
		}

		std::string model_table_name(const std::string& name)
		{
			return name.starts_with("hash_") ? "#x4" + name.substr(5) : name; // hash literal (sub_29ECE90)
		}

		std::unordered_set<std::uint64_t> networked_composites()
		{
			std::unordered_set<std::uint64_t> names;
			db_enum_assets(ASSET_TYPE_NET_CONST_STRINGS, [&](void* header)
			{
				const auto* table = static_cast<const NetConstStrings*>(header);
				if (table->stringType != NETCONSTSTRINGTYPE_XCOMPOSITEMODEL || table->listType)
				{
					return;
				}

				for (auto i = 0u; i < table->entryCount; i++)
				{
					names.emplace(xhash_from_name(table->stringList[i]).value);
				}
			});

			return names;
		}

		void add_composite_models(const NetConstStrings& source, target::NetConstStrings& result, utils::memory::allocator& allocator)
		{
			std::vector<const char*> names(source.stringList, source.stringList + source.entryCount);
			std::unordered_set<std::uint64_t> hashes;
			for (const auto* name : names)
			{
				hashes.emplace(xhash_from_name(name).value);
			}

			const auto composites = networked_composites();
			db_enum_assets(ASSET_TYPE_XCOMPOSITEMODEL, [&](void* header)
			{
				const auto* composite = static_cast<const XCompositeModelDef*>(header);
				if (!composites.contains(composite->name.value & 0x7FFFFFFFFFFFFFFF))
				{
					return;
				}

				for (auto i = 0u; composite->submodels && i < composite->numSubmodels; i++)
				{
					if (!composite->submodels[i].model)
					{
						continue;
					}

					const auto name = get_asset_name(ASSET_TYPE_XMODEL, composite->submodels[i].model);
					if (hashes.emplace(xhash_from_name(name).value).second)
					{
						names.emplace_back(allocator.duplicate_string(model_table_name(name)));
					}
				}
			});

			std::ranges::sort(names, {}, [](const char* name)
			{
				return std::string_view(name);
			});

			result.entryCount = static_cast<unsigned int>(names.size());
			result.stringList = allocator.allocate_array<const char*>(names.size());
			std::ranges::copy(names, result.stringList);
		}

		void dump_sat_only_tables()
		{
			static const std::pair<std::uint64_t, target::NetConstStringType> tables[]
			{
				{0x47FE4B7AD73E6CDD, target::NETCONSTSTRINGTYPE_UNKNOWN61},
				{0x0CC0A7DFA4F3F4B7, target::NETCONSTSTRINGTYPE_UNKNOWN62},
				{0x18CB14015C87BF41, target::NETCONSTSTRINGTYPE_UNKNOWN67},
				{0x21BF118800745D68, target::NETCONSTSTRINGTYPE_UNKNOWN71},
				{0x5C7D6DC593F68C44, target::NETCONSTSTRINGTYPE_UNKNOWN72},
				{0x5BD1C80B625678C7, target::NETCONSTSTRINGTYPE_UNKNOWN78},
				{0x6DB36CCB77C8334F, target::NETCONSTSTRINGTYPE_UNKNOWN81},
				{0x7F0E5B834AA231B7, target::NETCONSTSTRINGTYPE_UNKNOWN91},
				{0x7D20DCEC07319501, target::NETCONSTSTRINGTYPE_UNKNOWN93},
			};

			for (const auto& [name, type] : tables)
			{
				target::NetConstStrings result{};
				result.name.value = name;
				result.stringType = type;
				result.sourceType = target::NETCONSTSTRINGSOURCE_MAP;
				result.listType = type == target::NETCONSTSTRINGTYPE_UNKNOWN78 || type == target::NETCONSTSTRINGTYPE_UNKNOWN93;
				dump_target<target::net_const_strings>(target::ASSET_TYPE_NET_CONST_STRINGS, &result);
			}
		}
	}

	void dump(NetConstStrings* asset)
	{
		if (asset->stringType == NETCONSTSTRINGTYPE_XMODEL && asset->sourceType == NETCONSTSTRINGSOURCE_MAP)
		{
			dump_sat_only_tables();
		}

		const auto type = convert_type(asset->stringType);
		if (!type)
		{
			if (asset->entryCount)
			{
				ZONETOOL_WARNING("%s has no SAT string type, %u strings are lost", get_asset_name(ASSET_TYPE_NET_CONST_STRINGS, asset).data(), asset->entryCount);
			}

			return;
		}

		utils::memory::allocator allocator;
		target::NetConstStrings result{};
		copy_field(result, *asset);
		result.stringType = *type;

		if (asset->entryCount && names_unconverted_assets(asset->stringType))
		{
			ZONETOOL_WARNING("%s names %u characters or AI types that are not converted, the table is empty", get_asset_name(ASSET_TYPE_NET_CONST_STRINGS, asset).data(), asset->entryCount);
			result.entryCount = 0;
			result.unknown18 = 0;
			result.stringList = nullptr;
		}

		if (asset->stringType == NETCONSTSTRINGTYPE_XMODEL && asset->sourceType == NETCONSTSTRINGSOURCE_MAP && !asset->listType)
		{
			add_composite_models(*asset, result, allocator);
		}

		if (!asset->listType && (*type == target::NETCONSTSTRINGTYPE_SEV || *type == target::NETCONSTSTRINGTYPE_CNV))
		{
			result.listType = 1;
			result.hashList = convert_array<std::uint64_t>(asset->stringList, asset->entryCount, allocator,
				[](const char* string, std::uint64_t& hash)
			{
				hash = target::xhash_from_name(string).value;
			});
		}

		dump_target<target::net_const_strings>(target::ASSET_TYPE_NET_CONST_STRINGS, &result);
	}
}
