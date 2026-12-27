#include <std_include.hpp>

#include "../include.hpp"
#include "collisiontile.hpp"

namespace zonetool::jup::converter::t10::collisiontile
{
	namespace
	{
		namespace target = zonetool::t10;

		unsigned int asset_cost(const VtmSurfaceMapsEntry& entry)
		{
			auto cost = 0u;
			if (entry.physicsAsset)
			{
				cost += entry.physicsAsset->havokDataSize;
			}

			if (entry.detailCollision)
			{
				cost += entry.detailCollision->physicsLODDataSize;
			}

			return cost;
		}

		target::CollisionTileModels* convert_models(const VtmSurfaceMapsList* list, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::StaticModelCollisionCompressedInstance) == sizeof(VtmSurfaceMapsEntryUnknown30));

			if (!list || !list->entryCount)
			{
				return nullptr;
			}

			const auto converted_list = allocator.allocate<target::StaticModelCollisionCompressedModelList>();
			converted_list->numModels = list->entryCount;
			converted_list->models = allocator.allocate_array<target::StaticModelCollisionCompressedModel>(list->entryCount);

			auto asset_cost_total = 0u;
			for (auto i = 0u; list->entries && i < list->entryCount; i++)
			{
				const auto& entry = list->entries[i];
				auto& converted = converted_list->models[i];
				converted.name = entry.name;
				converted.physicsAsset = entry.physicsAsset ? name_reference<target::PhysicsAsset>(entry.physicsAsset->name.value, allocator) : nullptr;
				converted.detailCollision = entry.detailCollision ? name_reference<target::XModelDetailCollision>(entry.detailCollision->name.value, allocator) : nullptr;
				converted.shapeTags[0] = entry.shapeTags[0];
				converted.shapeTags[1] = entry.shapeTags[1];
				converted.numInstances = entry.unknown30Count;
				converted.instances = allocator.allocate_array<target::StaticModelCollisionCompressedInstance>(entry.unknown30Count);
				std::memcpy(converted.instances, entry.unknown30, sizeof(target::StaticModelCollisionCompressedInstance) * entry.unknown30Count);
				converted_list->numInstances += entry.unknown30Count;
				asset_cost_total += asset_cost(entry);
			}

			const auto result = allocator.allocate<target::CollisionTileModels>();
			result->listCount = 1;
			result->lists = converted_list;
			result->numModels = converted_list->numModels;
			result->numInstances = converted_list->numInstances;
			result->structureMemoryCost = static_cast<unsigned int>(sizeof(target::CollisionTileModels) + sizeof(target::StaticModelCollisionCompressedModelList)
				+ sizeof(target::StaticModelCollisionCompressedModel) * converted_list->numModels
				+ sizeof(target::StaticModelCollisionCompressedInstance) * converted_list->numInstances);
			result->assetCost = asset_cost_total; // TODO: survey (pa + detail collision sizes)
			return result;
		}

		char* copy_blob(const unsigned char* data, const unsigned int size, utils::memory::allocator& allocator)
		{
			if (!data || !size)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<char>(size);
			std::memcpy(result, data, size);
			return result;
		}
	}

	void dump(VtmSurfaceMapsData* asset)
	{
		utils::memory::allocator allocator;
		const auto tile = allocator.allocate<target::CollisionTile>();
		tile->name.value = asset->name.value;
		tile->models = convert_models(asset->list, allocator);
		std::memcpy(tile->unknown10, asset->unknown38, sizeof(tile->unknown10));
		tile->unknown20 = asset->unknown28;
		tile->unknown28 = copy_blob(asset->unknown50, asset->unknown50Size, allocator);
		tile->unknown28Size = tile->unknown28 ? asset->unknown50Size : 0;
		tile->unknown38 = copy_blob(asset->unknown68, asset->unknown68Size, allocator);
		tile->unknown38Size = tile->unknown38 ? asset->unknown68Size : 0;
		tile->index = asset->index;
		tile->unknown4C = asset->unknownC;
		std::memcpy(tile->origin, asset->origin, sizeof(tile->origin));
		tile->worldCollisionShapeIdx = asset->worldCollisionShapeIdx;
		tile->gridId[0] = asset->gridId[0];
		tile->gridId[1] = asset->gridId[1];

		target::collision_tile::dump(tile);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_COLLISION_TILE), target::get_asset_name(target::ASSET_TYPE_COLLISION_TILE, tile));
	}
}
