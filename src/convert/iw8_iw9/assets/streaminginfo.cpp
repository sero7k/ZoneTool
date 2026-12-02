#include <std_include.hpp>

#include "../include.hpp"
#include "streaminginfo.hpp"

namespace zonetool::iw8::converter::iw9::streaminginfo
{
	namespace
	{
		namespace target = zonetool::iw9;

		void convert_flag_set(const StreamingInfo* asset, target::AlwaysloadedFlagSet& set, utils::memory::allocator& allocator)
		{
			const auto& source = asset->alwaysloadedFlagSet;
			set.modelSurfCount = source.modelSurfCount;
			set.modelSurfs = source.modelSurfCount ? allocator.allocate_array<target::XModelSurfs*>(source.modelSurfCount) : nullptr;
			for (auto i = 0u; i < source.modelSurfCount; i++)
			{
				if (source.modelSurfs[i])
				{
					set.modelSurfs[i] = allocator.allocate<target::XModelSurfs>();
					set.modelSurfs[i]->name = target::xhash_named(source.modelSurfs[i]->name);
				}
			}

			if (source.globalFlags.imageCount || source.modelCount)
			{
				ZONETOOL_WARNING("streaminginfo \"%s\": %u always loaded images and %u per model flag sets are dropped, the IW9 image flag bits are not mapped",
					asset->name, source.globalFlags.imageCount, source.modelCount);
			}
		}

		target::TransientFileReference* convert_files(const TransientInfo& source, const char* map, utils::memory::allocator& allocator)
		{
			if (!source.transientFileCount)
			{
				return nullptr;
			}

			const auto files = allocator.allocate_array<target::TransientFileReference>(source.transientFileCount);
			for (auto i = 0u; i < source.transientFileCount; i++)
			{
				const auto name = source.transientFiles[i].name ? source.transientFiles[i].name : map;
				files[i].name = allocator.duplicate_string(name);
				files[i].nameHash = target::xhash_named(name);
			}

			return files;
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

		template <typename T, typename S>
		T* convert_references(const S* source, const unsigned int count, unsigned int& converted_count, utils::memory::allocator& allocator)
		{
			converted_count = 0;
			if (!count)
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
				reference.name = source[i].name;
				reference.type = static_cast<char>(type);
				if constexpr (requires { reference.mpParentIndex; })
				{
					reference.mpParentIndex = source[i].mpParentIndex;
				}
			}

			return references;
		}

		target::TransientInfo* convert_transient_info(const StreamingInfo* asset, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::TransientSets) == sizeof(TransientSets));
			static_assert(sizeof(target::TransientCosts) == sizeof(TransientCosts));

			if (!asset->transientInfo)
			{
				return nullptr;
			}

			const auto& source = *asset->transientInfo;
			const auto info = allocator.allocate<target::TransientInfo>();
			std::memcpy(&info->transientSets, &source.transientSets, sizeof(TransientSets));
			std::memcpy(&info->transientCosts, &source.transientCosts, sizeof(TransientCosts));

			info->forcedStubAssets = convert_references<target::ForcedStubAssetReference>(source.forcedStubAssets, source.forcedStubAssetCount,
				info->forcedStubAssetCount, allocator);
			info->transientAssets = convert_references<target::TransientAssetReference>(source.transientAssets, source.transientAssetCount,
				info->transientAssetCount, allocator);

			const auto map = map_name(asset->name);
			info->transientFiles = convert_files(source, map.data(), allocator);
			info->transientFileCount = source.transientFileCount;

			info->transientSkipLoading.array = source.transientSkipLoading.array;
			info->transientSkipLoading.wordCount = source.transientSkipLoading.wordCount;
			info->transientSkipLoading.bitCount = source.transientSkipLoading.bitCount;

			const auto dropped_stubs = source.forcedStubAssetCount - info->forcedStubAssetCount;
			const auto dropped_assets = source.transientAssetCount - info->transientAssetCount;
			if (dropped_stubs || dropped_assets)
			{
				ZONETOOL_WARNING("streaminginfo \"%s\": %u forced stub and %u transient asset references have no IW9 type and are dropped", asset->name,
					dropped_stubs, dropped_assets);
			}

			if (source.transientWorldGridTileMapCount || source.transientWorldGridSpatial || source.transientWorldGridBoundsCount)
			{
				ZONETOOL_WARNING("streaminginfo \"%s\": %u world grid tile maps and the world grid tree are dropped, the IW9 tile map layout is not mapped",
					asset->name, source.transientWorldGridTileMapCount);
			}

			return info;
		}
	}

	zonetool::iw9::StreamingInfo* convert(StreamingInfo* asset, utils::memory::allocator& allocator)
	{
		const auto converted = allocator.allocate<target::StreamingInfo>();
		converted->name = target::xhash_named(map_name(asset->name));
		convert_flag_set(asset, converted->alwaysloadedFlagSet, allocator);
		converted->transientInfo = convert_transient_info(asset, allocator);
		return converted;
	}

	void dump(StreamingInfo* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		zonetool::iw9::streaming_info::dump(converted);
		add_csv_row("streaminginfo", map_name(asset->name));
	}
}
