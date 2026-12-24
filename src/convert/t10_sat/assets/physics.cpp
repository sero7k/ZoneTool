#include <std_include.hpp>
#include "physics.hpp"

#include "havok.hpp"

namespace zonetool::t10::converter::sat::physics
{
	namespace
	{
		char* convert_havok_data(const char* data, const unsigned int size, unsigned int& target_size, utils::memory::allocator& allocator)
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

	void dump(PhysicsAsset* asset)
	{
		utils::memory::allocator allocator;
		target::PhysicsAsset converted{};
		copy_field(converted.name, asset->name);
		converted.havokData = convert_havok_data(asset->havokData, asset->havokDataSize, converted.havokDataSize, allocator);
		converted.unknown10 = asset->unknown10;
		converted.simulationCategories = asset->simulationCategories;
		converted.bodyContents = asset->bodyContents;
		converted.shapeData = same_layout<target::PhysicsAssetShapeData>(asset->shapeData);
		converted.numRigidBodies = asset->numRigidBodies;
		converted.unknown10Count = asset->unknown10Count;
		converted.sfxEventAssets = reference<target::PhysicsSFXEventAsset>(asset->sfxEventAssets);
		converted.vfxEventAssets = reference<target::PhysicsVFXEventAsset>(asset->vfxEventAssets);
		converted.sfxEventAssets2 = reference<target::PhysicsSFXEventAsset>(asset->sfxEventAssets2);
		converted.vfxEventAssets2 = reference<target::PhysicsVFXEventAsset>(asset->vfxEventAssets2);
		converted.effects = same_layout<target::PhysicsAssetEffect>(asset->effects);
		converted.numSFXEventAssets = asset->numSFXEventAssets;
		converted.numVFXEventAssets = asset->numVFXEventAssets;
		converted.numSFXEventAssets2 = asset->numSFXEventAssets2;
		converted.numVFXEventAssets2 = asset->numVFXEventAssets2;
		converted.effectCount = asset->effectCount;
		converted.unknown70 = asset->unknown7C;
		converted.useCategory = asset->useCategory;
		converted.unknown75 = asset->unknown81;
		dump_target<target::physics_asset>(target::ASSET_TYPE_PHYSICSASSET, &converted);
	}

	void dump(PhysicsFXShape* asset)
	{
		utils::memory::allocator allocator;
		target::PhysicsFXShape converted{};
		copy_field(converted, *asset);
		converted.havokData = convert_havok_data(asset->havokData, asset->havokDataSize, converted.havokDataSize, allocator);
		dump_target<target::physics_fx_shape>(target::ASSET_TYPE_PHYSICS_FX_SHAPE, &converted);
	}

	void dump(XModelDetailCollision* asset)
	{
		utils::memory::allocator allocator;
		target::XModelDetailCollision converted{};
		copy_field(converted, *asset);
		converted.physicsLODData = convert_havok_data(asset->physicsLODData, asset->physicsLODDataSize, converted.physicsLODDataSize, allocator);
		dump_target<target::xmodel_detail_collision>(target::ASSET_TYPE_XMODEL_DETAIL_COLLISION, &converted);
	}
}
