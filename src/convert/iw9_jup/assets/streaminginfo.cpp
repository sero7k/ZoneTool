#include <std_include.hpp>

#include "../include.hpp"
#include "streaminginfo.hpp"

namespace zonetool::iw9::converter::jup::streaminginfo
{
	namespace
	{
		namespace target = zonetool::jup;

		target::AlwaysloadedTypedAssets* convert_typed_assets(const AlwaysloadedFlagSet& set, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::AlwaysloadedTypedAssets) == sizeof(AlwaysloadedTypedAssets));
			if (!set.typedAssets || !set.typedAssetCount)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::AlwaysloadedTypedAssets>(set.typedAssetCount);
			for (auto i = 0u; i < set.typedAssetCount; i++)
			{
				result[i].assets = set.typedAssets[i].assets;
				result[i].count = set.typedAssets[i].count;
				result[i].type = convert_type(set.typedAssets[i].type);
				if (result[i].type == target::ASSET_TYPE_COUNT)
				{
					ZONETOOL_WARNING("streaminginfo: typed asset list %s has no JUP type", type_to_string(set.typedAssets[i].type));
					result[i].count = 0;
					result[i].assets = nullptr;
				}
			}
			return result;
		}

		void convert_flag_set(const AlwaysloadedFlagSet& set, target::AlwaysloadedFlagSet& result, utils::memory::allocator& allocator)
		{
			result.images = reinterpret_cast<target::GfxImage**>(set.images);
			result.imageFlags = set.imageFlags;
			result.modelSurfs = reinterpret_cast<target::XModelSurfs**>(set.modelSurfs);
			result.typedAssets = convert_typed_assets(set, allocator);
			result.imageCount = set.imageCount;
			result.modelSurfCount = set.modelSurfCount;
			result.typedAssetCount = set.typedAssetCount;
			result.unknown2C = set.unknown2C;
		}

		template <typename T, typename S>
		T* convert_references(const S* source, const unsigned int count, unsigned int& converted_count, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(T) == sizeof(S));
			converted_count = 0;
			if (!source || !count)
			{
				return nullptr;
			}

			const auto references = allocator.allocate_array<T>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto type = convert_type(static_cast<XAssetType>(source[i].type));
				if (type == target::ASSET_TYPE_COUNT)
				{
					continue;
				}

				auto& reference = references[converted_count++];
				std::memcpy(&reference, &source[i], sizeof(T));
				reference.type = static_cast<char>(type);
			}

			if (converted_count != count)
			{
				ZONETOOL_WARNING("streaminginfo: %u of %u asset references have no JUP type and are dropped", count - converted_count, count);
			}
			return references;
		}

		target::TransientInfo* convert_transient_info(const TransientInfo* source, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::TransientSets) == sizeof(TransientSets));
			static_assert(offsetof(target::TransientInfo, unknownA0) - offsetof(target::TransientInfo, forcedStubAssets) == offsetof(TransientInfo, unknown80) - offsetof(TransientInfo, forcedStubAssets));

			if (!source)
			{
				return nullptr;
			}

			const auto info = allocator.allocate<target::TransientInfo>();
			std::memcpy(&info->transientSets, &source->transientSets, sizeof(TransientSets));

			const auto& costs = source->transientCosts;
			auto& result = info->transientCosts;
			for (auto& contents : result.streamContents)
			{
				std::memcpy(&contents, &costs.streamContents, sizeof(contents)); // TODO: stock JUP sets have equal counts
			}
			result.streamingCosts = reinterpret_cast<target::StreamingItemCost*>(costs.streamingCosts);
			result.residentPageSizes = costs.residentPageSizes;
			result.tempPageSizes = costs.tempPageSizes;
			result.streamingItemCount = costs.streamingItemCount;
			result.transientCostCount = costs.transientCostCount;

			std::memcpy(&info->forcedStubAssets, &source->forcedStubAssets, offsetof(TransientInfo, unknown94) + sizeof(source->unknown94) - offsetof(TransientInfo, forcedStubAssets));
			info->forcedStubAssets = convert_references<target::ForcedStubAssetReference>(source->forcedStubAssets, source->forcedStubAssetCount,
				info->forcedStubAssetCount, allocator);
			info->transientAssets = convert_references<target::TransientAssetReference>(source->transientAssets, source->transientAssetCount,
				info->transientAssetCount, allocator);
			return info;
		}
	}

	target::XAssetType convert_type(const XAssetType type)
	{
		const std::string_view name = type_to_string(type);
		for (auto i = 0; i < target::ASSET_TYPE_COUNT; i++)
		{
			if (name == target::type_to_string(static_cast<target::XAssetType>(i)))
			{
				return static_cast<target::XAssetType>(i);
			}
		}

		return target::ASSET_TYPE_COUNT;
	}

	void dump(StreamingInfo* asset)
	{
		utils::memory::allocator allocator;
		const auto result = allocator.allocate<target::StreamingInfo>();
		result->name.value = asset->name.value;
		for (auto& set : result->alwaysloadedFlagSets)
		{
			convert_flag_set(asset->alwaysloadedFlagSet, set, allocator); // TODO: stock JUP sets have equal counts
		}
		result->transientInfo = convert_transient_info(asset->transientInfo, allocator);
		std::memcpy(result->unknownA0, asset->unknown40, sizeof(result->unknownA0));

		target::streaming_info::dump(result);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_STREAMING_INFO), target::get_asset_name(target::ASSET_TYPE_STREAMING_INFO, result));
	}
}
