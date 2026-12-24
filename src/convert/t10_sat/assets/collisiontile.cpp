#include <std_include.hpp>
#include "collisiontile.hpp"

#include "havok.hpp"

namespace zonetool::t10::converter::sat::collisiontile
{
	namespace
	{
		char* convert_shape(const char* data, const unsigned int size, unsigned int& target_size, utils::memory::allocator& allocator)
		{
			if (!data || !size)
			{
				return nullptr;
			}

			const auto converted = havok::convert_tagfile(data, size, allocator);
			target_size = static_cast<unsigned int>(converted.size);
			return converted.data;
		}
	}

	void dump(CollisionTile* asset)
	{
		if (asset->unknown30 || asset->unknown40 || asset->unknown70 || asset->unknown80)
		{
			ZONETOOL_WARNING("collisiontile \"%016llX\": runtime data is not converted", asset->name.value);
		}

		utils::memory::allocator allocator;
		target::CollisionTile converted{};
		copy_field(converted.name, asset->name);
		converted.models = same_layout<target::CollisionTileModels>(asset->models);
		copy_field(converted.unknown10, asset->unknown10);
		converted.unknown20 = asset->unknown20;
		converted.unknown28 = convert_shape(asset->unknown28, asset->unknown28Size, converted.unknown28Size, allocator);
		converted.unknown30 = convert_shape(asset->unknown38, asset->unknown38Size, converted.unknown30Size, allocator);
		converted.index = asset->index;
		converted.unknown3C = asset->unknown4C;
		copy_field(converted.origin, asset->origin);
		converted.worldCollisionShapeIdx = asset->worldCollisionShapeIdx;
		copy_field(converted.gridId, asset->gridId);
		dump_target<target::collision_tile>(target::ASSET_TYPE_COLLISION_TILE, &converted);
	}
}
