#include <std_include.hpp>

#include "../include.hpp"
#include "physics.hpp"

namespace zonetool::iw9::converter::jup::physics
{
	namespace
	{
		namespace target = zonetool::jup;

		target::PhysicsAsset* convert(PhysicsAsset* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::PhysicsAsset>();
			result->name.value = asset->name.value;
			result->havokData = asset->havokData;
			result->havokDataSize = asset->havokDataSize;
			result->unknown14 = asset->havokDataSize;
			result->useCategory = static_cast<target::PhysicsAssetUseCategory>(asset->useCategory);
			result->numRigidBodies = asset->numRigidBodies;
			result->numConstraints = asset->numConstraints;
			result->simulationCategories = reinterpret_cast<target::PhysicsAssetSimulationCategory*>(asset->simulationCategories);
			result->bodyContents = asset->bodyContents;
			result->numSFXEventAssets = asset->numSFXEventAssets;
			result->numVFXEventAssets = asset->numVFXEventAssets;
			result->numSFXEventAssets2 = asset->numSFXEventAssets2;
			result->numVFXEventAssets2 = asset->numVFXEventAssets2;
			result->sfxEventAssets = reinterpret_cast<target::PhysicsSFXEventAsset**>(asset->sfxEventAssets);
			result->vfxEventAssets = reinterpret_cast<target::PhysicsVFXEventAsset**>(asset->vfxEventAssets);
			result->sfxEventAssets2 = reinterpret_cast<target::PhysicsSFXEventAsset**>(asset->sfxEventAssets2);
			result->vfxEventAssets2 = reinterpret_cast<target::PhysicsVFXEventAsset**>(asset->vfxEventAssets2);
			result->effectCount = asset->effectCount;
			result->effects = reinterpret_cast<target::PhysicsAssetEffect*>(asset->effects);
			std::memcpy(result->unknown70, asset->unknown68, sizeof(result->unknown70));
			result->unknown7C = asset->unknown74;
			std::memcpy(result->unknown7D, asset->unknown75, sizeof(result->unknown7D));
			return result;
		}

		target::PhysicsFXShape* convert(PhysicsFXShape* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::PhysicsFXShape>();
			result->name.value = asset->name.value;
			result->havokDataSize = asset->havokDataSize;
			result->unknownC = asset->unknownC;
			result->havokData = asset->havokData;
			std::memcpy(result->unknown18, asset->unknown18, sizeof(result->unknown18));
			std::memcpy(result->unknown30, asset->unknown18 + sizeof(result->unknown18), sizeof(result->unknown30));
			std::memcpy(result->unknown48, asset->unknown40, sizeof(result->unknown48));
			return result;
		}

		target::PhysicsSFXEventUnknown18* convert_entries(const PhysicsSFXEventUnknown18* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::PhysicsSFXEventUnknown18>();
			result->unknown0 = source->unknown0;
			result->entryCount = source->entryCount;
			result->unknownC = source->unknownC;
			if (source->entries && source->entryCount > 0)
			{
				result->entries = allocator.allocate_array<target::PhysicsSFXEventEntry48>(source->entryCount);
				for (auto i = 0; i < source->entryCount; i++)
				{
					std::memcpy(result->entries[i].unknown8, source->entries[i].unknown0 + 8, sizeof(result->entries[i].unknown8)); // TODO: IW9 0x0 hash dropped
				}
			}
			return result;
		}

		target::PhysicsSFXEventAsset* convert(PhysicsSFXEventAsset* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::PhysicsSFXEventAsset>();
			result->name.value = asset->name.value;
			if (asset->data)
			{
				result->data = allocator.allocate<target::PhysicsSFXEventData>();
				result->data->unknown0 = convert_entries(asset->data->unknown0, allocator);
				result->data->unknown8 = reinterpret_cast<target::PhysicsSFXEventUnknown10*>(asset->data->unknown8);
			}
			return result;
		}

		template <typename Asset, typename T>
		void dump_converted(T* converted, const target::XAssetType type)
		{
			Asset::dump(converted);
			add_csv_row(target::type_to_string(type), target::get_asset_name(type, converted));
		}
	}

	void dump(PhysicsAsset* asset)
	{
		utils::memory::allocator allocator;
		dump_converted<target::physics_asset>(convert(asset, allocator), target::ASSET_TYPE_PHYSICSASSET);
	}

	void dump(PhysicsFXShape* asset)
	{
		utils::memory::allocator allocator;
		dump_converted<target::physics_fx_shape>(convert(asset, allocator), target::ASSET_TYPE_PHYSICS_FX_SHAPE);
	}

	void dump(PhysicsSFXEventAsset* asset)
	{
		utils::memory::allocator allocator;
		dump_converted<target::physics_sfx_event>(convert(asset, allocator), target::ASSET_TYPE_PHYSICS_SFX_EVENT_ASSET);
	}
}
