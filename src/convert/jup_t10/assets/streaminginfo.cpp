#include <std_include.hpp>

#include "../include.hpp"
#include "streaminginfo.hpp"

namespace zonetool::jup::converter::t10::streaminginfo
{
	namespace
	{
		namespace target = zonetool::t10;

		std::uint16_t convert_image_flags(const std::uint8_t flags)
		{
			std::uint16_t result{};
			for (auto level = 0; level < 8; level++)
			{
				if (flags & (1 << level))
				{
					result |= static_cast<std::uint16_t>((level == 7 ? 3 : 2) << (level * 2)); // TODO: hint (stock T10 flag pattern)
				}
			}
			return result;
		}

		void convert_flag_set(const AlwaysloadedFlagSet& set, target::AlwaysloadedFlagSet& converted, const std::string& name,
			utils::memory::allocator& allocator)
		{
			const auto image_total = set.imageCount + set.unknown2C;
			converted.imageCount = set.imageCount;
			converted.unknown24 = set.unknown2C;
			converted.unknown20 = 1;
			if (set.images && image_total)
			{
				converted.images = allocator.allocate_array<target::GfxImage*>(image_total);
				for (auto i = 0u; i < image_total; i++)
				{
					if (set.images[i])
					{
						converted.images[i] = name_reference<target::GfxImage>(set.images[i]->name.value, allocator);
					}
				}
			}

			if (set.imageFlags && set.imageCount)
			{
				const auto source = reinterpret_cast<const std::uint8_t*>(set.imageFlags);
				const auto words = (16 * set.imageCount + 31) >> 5;
				converted.imageFlags = allocator.allocate_array<unsigned int>(words);
				const auto flags = reinterpret_cast<std::uint16_t*>(converted.imageFlags);
				for (auto i = 0u; i < set.imageCount; i++)
				{
					flags[i] = convert_image_flags(source[i]);
				}
			}

			std::vector<target::AlwaysloadedTypedAssets> typed;
			if (set.modelSurfs && set.modelSurfCount)
			{
				auto& entry = typed.emplace_back();
				entry.type = target::ASSET_TYPE_XMODEL_SURFS;
				entry.count = set.modelSurfCount;
				entry.assets = allocator.allocate_array<void*>(set.modelSurfCount);
				for (auto i = 0u; i < set.modelSurfCount; i++)
				{
					if (set.modelSurfs[i])
					{
						entry.assets[i] = name_reference<target::XModelSurfs>(set.modelSurfs[i]->name.value, allocator);
					}
				}
			}

			for (auto i = 0u; set.typedAssets && i < set.typedAssetCount; i++)
			{
				ZONETOOL_WARNING("streaminginfo \"%s\": %u alwaysloaded %s assets are not converted", name.data(), set.typedAssets[i].count,
					zonetool::jup::type_to_string(set.typedAssets[i].type));
			}

			converted.typedAssetCount = static_cast<unsigned int>(typed.size());
			if (!typed.empty())
			{
				converted.typedAssets = allocator.allocate_array<target::AlwaysloadedTypedAssets>(typed.size());
				std::memcpy(converted.typedAssets, typed.data(), typed.size() * sizeof(target::AlwaysloadedTypedAssets));
			}
		}

		target::TransientInfo* convert_transient_info(const TransientInfo* info, const std::string& name, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::TransientInfo>();
			result->unknownDC = 64; // TODO: hint (mp_t10_sm_blitz, one transient file)
			if (!info)
			{
				return result;
			}

			result->transientFileCount = info->transientFileCount;
			if (info->transientFiles && info->transientFileCount)
			{
				result->transientFiles = allocator.allocate_array<target::TransientFileReference>(info->transientFileCount);
				for (auto i = 0u; i < info->transientFileCount; i++)
				{
					result->transientFiles[i].name = info->transientFiles[i].name ? allocator.duplicate_string(info->transientFiles[i].name) : nullptr;
					std::memcpy(result->transientFiles[i].unknown8, &info->transientFiles[i].nameHash, sizeof(XHash));
				}
			}

			if (info->transientSets.count || info->forcedStubAssetCount || info->transientAssetCount || info->transientWorldGridTileMapCount
				|| info->transientCosts.transientCostCount)
			{
				ZONETOOL_WARNING("streaminginfo \"%s\": transient sets, costs, stub assets and world grid tiles are not converted", name.data());
			}

			return result;
		}
	}

	void dump(StreamingInfo* asset)
	{
		utils::memory::allocator allocator;
		const auto name = xhash_name(asset->name);
		const auto result = allocator.allocate<target::StreamingInfo>();
		result->name.value = asset->name.value;
		for (auto i = 0u; i < std::size(result->alwaysloadedFlagSets); i++)
		{
			convert_flag_set(asset->alwaysloadedFlagSets[i], result->alwaysloadedFlagSets[i], name, allocator);
		}

		result->transientInfo = convert_transient_info(asset->transientInfo, name, allocator);
		target::streaming_info::dump(result);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_STREAMING_INFO), target::get_asset_name(target::ASSET_TYPE_STREAMING_INFO, result));
	}
}
