#include <std_include.hpp>
#include "streaminginfo.hpp"

namespace zonetool::t10::converter::sat::streaminginfo
{
	namespace
	{
		std::optional<target::XAssetType> convert_type(const XAssetType type)
		{
			const auto result = target::type_to_int(type_to_string(type));
			return result < 0 ? std::nullopt : std::optional(static_cast<target::XAssetType>(result));
		}

		std::string get_region(const std::string_view file)
		{
			const auto end = file.ends_with("_tr") ? file.rfind('_', file.size() - 4) : std::string_view::npos; // drops "_<lod>_tr"
			return std::string(file.substr(0, end));
		}

		std::string get_file_name(const TransientInfo& info, const unsigned int file)
		{
			const auto* name = info.transientFiles && file < info.transientFileCount ? info.transientFiles[file].name : nullptr;
			return name ? name : "";
		}

		std::string find_region(const TransientInfo& info, const TransientWorldGridTileMap& map)
		{
			for (const auto file : map.files)
			{
				if (file)
				{
					return get_region(get_file_name(info, file));
				}
			}
			return {};
		}

		std::uint64_t hash_region(const std::string& region)
		{
			const auto name = region.substr(0, region.rfind('_')); // drops the placement hash
			auto value = 0xCBF29CE484222325ull;
			for (const auto c : name)
			{
				value = (value ^ static_cast<unsigned char>(c)) * 0x100000001B3ull;
			}
			return value;
		}

		void convert_flag_set(const AlwaysloadedFlagSet& source, target::AlwaysloadedFlagSet& result, const std::string& name, utils::memory::allocator& allocator)
		{
			result.images = reference<target::GfxImage>(source.images);
			result.imageFlags = source.imageFlags;
			result.typedAssets = convert_array<target::AlwaysloadedTypedAssets>(source.typedAssets, source.typedAssetCount, allocator,
				[&](const AlwaysloadedTypedAssets& from, target::AlwaysloadedTypedAssets& to)
			{
				const auto type = convert_type(from.type);
				if (!type)
				{
					ZONETOOL_WARNING("streaminginfo \"%s\": %u alwaysloaded %s assets have no SAT type", name.data(), from.count, type_to_string(from.type));
					return;
				}

				to.type = *type;
				to.count = from.count;
				to.assets = from.assets;
			});
			result.imageCount = source.imageCount;
			result.typedAssetCount = source.typedAssetCount;
			result.unknown20 = source.unknown20;
			result.unknown24 = source.unknown24;
		}

		target::TransientAssetReference* convert_asset_references(const TransientAssetReference* source, const unsigned int count, const std::string& name,
			utils::memory::allocator& allocator)
		{
			return convert_array<target::TransientAssetReference>(source, count, allocator, [&](const TransientAssetReference& from, target::TransientAssetReference& to)
			{
				copy_field(to, from);
				const auto type = convert_type(from.type);
				if (!type)
				{
					ZONETOOL_WARNING("streaminginfo \"%s\": a transient %s reference has no SAT type", name.data(), type_to_string(from.type));
				}
				to.type = type.value_or(target::ASSET_TYPE_RAWFILE);
			});
		}

		void convert_transient_files(const TransientInfo& source, target::TransientInfo& result, utils::memory::allocator& allocator)
		{
			result.transientFileCount = source.transientFileCount;
			result.transientFiles = convert_array<target::TransientFileReference>(source.transientFiles, source.transientFileCount, allocator,
				[](const TransientFileReference& from, target::TransientFileReference& to)
			{
				TransientFileKey key{};
				copy_field(key, from.unknown8);
				to.name = from.name;
				to.nameHash = from.name ? target::xhash(from.name).value : 0;
				to.unknown20 = key.unknown10;
			});
		}

		target::TransientWorldGridTileMap* convert_tile_maps(const TransientInfo& info, const TransientWorldGridTileMap* source, const unsigned int count,
			utils::memory::allocator& allocator)
		{
			return convert_array<target::TransientWorldGridTileMap>(source, count, allocator,
				[&](const TransientWorldGridTileMap& from, target::TransientWorldGridTileMap& to)
			{
				to.entries = same_layout<target::TransientWorldGridTileMapEntry>(from.entries);
				to.nameHash = hash_region(find_region(info, from));
				copy_field(to.bounds, from.bounds);
				copy_field(to.extent, from.extent);
				to.parentRegion = from.parentRegion;
				copy_field(to.files, from.files);
				to.unknown48 = from.unknown40;
				to.lodCount = from.lodCount;
				to.entryCount = from.entryCount;
			});
		}

		void convert_transient_costs(const TransientCosts& source, target::TransientCosts& result)
		{
			for (auto i = 0u; i < std::size(source.streamContents); i++)
			{
				result.streamContents[i].contentCounts = source.streamContents[i].contentCounts;
				result.streamContents[i].contents = same_layout<target::StreamingItemContents>(source.streamContents[i].contents);
			}
			result.streamingCosts = same_layout<target::StreamingItemCost>(source.streamingCosts);
			result.residentPageSizes = source.residentPageSizes;
			result.tempPageSizes = source.tempPageSizes;
			result.streamingItemCount = source.streamingItemCount;
			result.transientCostCount = source.transientCostCount;
		}

		target::TransientInfo* convert_transient_info(const TransientInfo* info, const std::string& name, utils::memory::allocator& allocator)
		{
			return convert_array<target::TransientInfo>(info, 1, allocator, [&](const TransientInfo& from, target::TransientInfo& to)
			{
				to.transientSets.count = from.transientSets.count;
				to.transientSets.names = from.transientSets.names;
				to.transientSets.masks = from.transientSets.masks;
				convert_transient_costs(from.transientCosts, to.transientCosts);
				copy_field(to.unknown68, from.unknown68);
				to.forcedStubAssets = convert_asset_references(from.forcedStubAssets, from.forcedStubAssetCount, name, allocator);
				convert_transient_files(from, to, allocator);
				to.unknown90 = same_layout<target::TransientUnknown90>(from.unknown90);
				to.transientAssets = convert_asset_references(from.transientAssets, from.transientAssetCount, name, allocator);
				to.transientWorldGridTileMaps = convert_tile_maps(from, from.transientWorldGridTileMaps, from.transientWorldGridTileMapCount, allocator);
				to.unknownA8 = convert_tile_maps(from, from.unknownA8, from.unknownA8Count, allocator);
				to.transientWorldGridSpatial = same_layout<target::SpatialPartition_Tree>(from.transientWorldGridSpatial);
				to.unknownB8 = from.unknownB8;
				to.forcedStubAssetCount = from.forcedStubAssetCount;
				to.transientAssetCount = from.transientAssetCount;
				to.transientWorldGridTileMapCount = from.transientWorldGridTileMapCount;
				to.unknownCC = from.unknownCC;
				to.unknownD0 = from.unknownD0;
				to.unknown90Count = from.unknown90Count;
				to.unknownA8Count = from.unknownA8Count;
				to.unknownDC = from.unknownDC;
			});
		}
	}

	std::optional<Bounds> find_region_bounds(const unsigned int file_index)
	{
		std::optional<Bounds> result;
		db_enum_assets(ASSET_TYPE_STREAMING_INFO, [&](void* header)
		{
			const auto* info = static_cast<const StreamingInfo*>(header)->transientInfo;
			const auto region = info ? get_region(get_file_name(*info, file_index)) : "";
			for (auto i = 0u; !region.empty() && info->transientWorldGridTileMaps && i < info->transientWorldGridTileMapCount; i++)
			{
				const auto& map = info->transientWorldGridTileMaps[i];
				if (find_region(*info, map) == region)
				{
					result = map.bounds;
				}
			}
		});
		return result;
	}

	void dump(StreamingInfo* asset)
	{
		utils::memory::allocator allocator;
		const auto name = xhash_name(asset->name);

		target::StreamingInfo converted{};
		converted.name.value = asset->name.value;
		for (auto i = 0u; i < std::size(converted.alwaysloadedFlagSets); i++)
		{
			convert_flag_set(asset->alwaysloadedFlagSets[i], converted.alwaysloadedFlagSets[i], name, allocator);
		}
		converted.transientInfo = convert_transient_info(asset->transientInfo, name, allocator);
		converted.unknown88 = same_layout<target::StreamingInfoUnknown88>(asset->unknown88);

		dump_target<target::streaming_info>(target::ASSET_TYPE_STREAMING_INFO, &converted);
	}
}
