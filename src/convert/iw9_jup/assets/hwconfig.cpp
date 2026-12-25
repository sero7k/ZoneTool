#include <std_include.hpp>

#include "../include.hpp"
#include "hwconfig.hpp"

namespace zonetool::iw9::converter::jup::hwconfig
{
	namespace
	{
		namespace target = zonetool::jup;

		target::HwConfigValue* convert_values(const HwConfigVarData& source, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate_array<target::HwConfigValue>(source.valueStringCount);
			for (auto i = 0u; i < source.valueStringCount; i++)
			{
				const auto& value = source.valueStrings[i];
				const auto string = allocator.allocate<target::HwConfigValueString>();
				std::memcpy(string->unknown0, value.unknown0, sizeof(string->unknown0));
				string->hasUnknown10 = value.unknown10 != nullptr;
				string->hasUnknown18 = value.unknown18 != nullptr;
				string->hasUnknown20 = value.unknown20 != nullptr;
				string->unknown10 = value.unknown10;
				string->unknown18 = value.unknown18;
				string->unknown20 = value.unknown20;
				result[i].type = target::HW_CONFIG_VALUE_STRING;
				result[i].string = string;
			}

			return result;
		}

		target::HwConfigVarData* convert_data(const HwConfigVarData* source, const unsigned int count, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::HwConfigValueName) == sizeof(HwConfigValueName));

			const auto result = allocator.allocate_array<target::HwConfigVarData>(count);
			for (auto i = 0u; i < count; i++)
			{
				result[i].valueCount = source[i].valueStringCount;
				result[i].values = convert_values(source[i], allocator);
				result[i].valueNameCount = source[i].valueNameCount;
				result[i].valueNames = reinterpret_cast<target::HwConfigValueName*>(source[i].valueNames);
			}

			return result;
		}

		target::HwConfigNode* convert_nodes(const HwConfigNode* source, const unsigned int count, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::HwConfigNode) == sizeof(HwConfigNode));
			static_assert(sizeof(target::HwConfigNodeString) == sizeof(HwConfigNodeString));

			const auto result = allocator.allocate_array<target::HwConfigNode>(count);
			std::memcpy(result, source, sizeof(HwConfigNode) * count);
			for (auto i = 0u; i < count; i++)
			{
				result[i].data = convert_data(source[i].data, source[i].dataCount, allocator);
				result[i].children = convert_nodes(source[i].children, source[i].childCount, allocator);
			}

			return result;
		}

		target::HwConfigGroup* convert_groups(const HwConfigGroup* source, const unsigned int count, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate_array<target::HwConfigGroup>(count);
			for (auto i = 0u; i < count; i++)
			{
				result[i].name = source[i].name;
				result[i].varCount = source[i].varCount;
				result[i].vars = allocator.allocate_array<target::HwConfigVar>(source[i].varCount);
				for (auto j = 0u; j < source[i].varCount; j++)
				{
					result[i].vars[j].unknown0 = source[i].vars[j].unknown0;
					result[i].vars[j].dataCount = source[i].vars[j].dataCount;
					result[i].vars[j].data = convert_data(source[i].vars[j].data, source[i].vars[j].dataCount, allocator);
				}
			}

			return result;
		}
	}

	void dump(HwConfig* asset)
	{
		static_assert(sizeof(target::HwConfig) == sizeof(HwConfig));

		utils::memory::allocator allocator;
		target::HwConfig converted;
		std::memcpy(&converted, asset, sizeof(converted));

		constexpr std::uint32_t jup_version = 4;
		std::memcpy(&converted.unknown8, &jup_version, sizeof(jup_version));
		converted.groups = convert_groups(asset->groups, asset->groupCount, allocator);
		converted.nodes = convert_nodes(asset->nodes, asset->nodeCount, allocator);

		target::hw_config::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_HWCONFIG), target::get_asset_name(target::ASSET_TYPE_HWCONFIG, &converted));
	}
}
