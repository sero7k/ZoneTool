#include <std_include.hpp>
#include "clothasset.hpp"

#include "havok.hpp"

namespace zonetool::t10::converter::sat::clothasset
{
	void dump(ClothAsset* asset)
	{
		utils::memory::allocator allocator;
		target::ClothAsset result;
		copy_field(result, *asset);
		if (asset->havokData)
		{
			const auto converted = havok::convert_tagfile(asset->havokData, asset->havokDataSize, allocator);
			result.havokData = converted.data;
			result.havokDataSize = static_cast<unsigned int>(converted.size);
		}

		dump_target<target::cloth_asset>(target::ASSET_TYPE_CLOTH_ASSET, &result);
	}
}
