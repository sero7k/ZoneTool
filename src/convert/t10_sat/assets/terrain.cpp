#include <std_include.hpp>
#include "terrain.hpp"
#include "data_blob.hpp"

namespace zonetool::t10::converter::sat::terrain
{
	namespace
	{
		target::DataBlob* merge_pair(const VtmDataBlobPair& pair, utils::memory::allocator& allocator)
		{
			const std::array<DataBlob*, 2> blobs{pair.unknown0, pair.unknown8};
			return data_blob::merge(blobs, {}, allocator);
		}
	}

	void dump(VtmData* asset)
	{
		utils::memory::allocator allocator;
		target::VtmData result{};
		copy_field(result.name, asset->name);
		copy_field(result.unknown8, asset->unknown8);
		result.unknown38 = asset->unknown38 ? 1 : 0;
		result.tileCount = asset->tileCount;
		result.tiles = convert_array<target::VtmDataTile>(asset->tiles, asset->tileCount, allocator, [&](const VtmDataTile& source, target::VtmDataTile& tile)
		{
			copy_field(tile.unknown0, source.unknown0);
			tile.pairCount = source.pairCount;
			copy_field(tile.unknown14, source.unknown14);

			std::unordered_map<const DataBlob*, target::DataBlob*> blobs;
			tile.pairs = convert_array<target::VtmDataBlobPair>(source.pairs, source.pairCount, allocator, [&](const VtmDataBlobPair& pair, target::VtmDataBlobPair& converted)
			{
				if (!pair.unknown0 || !pair.unknown8)
				{
					return;
				}

				auto& blob = blobs[pair.unknown0];
				if (!blob)
				{
					blob = merge_pair(pair, allocator);
				}
				converted.unknown0 = blob;
			});
		});
		dump_target<target::vtm_data>(target::ASSET_TYPE_VTMDATA, &result);
	}

	void dump(VHMData* asset)
	{
		utils::memory::allocator allocator;
		target::VHMData result{};
		copy_field(result.name, asset->name);
		copy_field(result.unknown8, asset->unknown8);
		result.tileCount = asset->tileCount;

		std::unordered_map<const DataBlob*, target::DataBlob*> blobs;
		const auto get_blob = [&](const DataBlob* source)
		{
			auto& blob = blobs[source];
			if (!blob)
			{
				blob = convert_array<target::DataBlob>(source, 1, allocator, data_blob::convert);
			}
			return blob;
		};

		result.tiles = convert_array<target::VHMTile>(asset->tiles, asset->tileCount, allocator, [&](const VHMTile& source, target::VHMTile& tile)
		{
			copy_field(tile.unknown0, source.unknown0);
			tile.blobCount = source.blobCount;
			copy_field(tile.unknown14, source.unknown14);
			tile.blobs = convert_array<target::DataBlob*>(source.blobs, source.blobCount, allocator, [&](const DataBlob* blob, target::DataBlob*& converted)
			{
				converted = get_blob(blob);
			});
			tile.unknown20 = get_blob(source.unknown20);
			tile.unknown28 = source.unknown28;
			tile.unknown30 = source.unknown30;
		});
		dump_target<target::vhm_data>(target::ASSET_TYPE_VHMDATA, &result);
	}
}
