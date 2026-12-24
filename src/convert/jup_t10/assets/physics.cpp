#include <std_include.hpp>

#include "../include.hpp"
#include "havok.hpp"
#include "physics.hpp"
#include "xmodel.hpp"

#include <formats/havok_tagfile.hpp>

namespace zonetool::jup::converter::t10::physics
{
	namespace
	{
		namespace target = zonetool::t10;

		template <typename T>
		T* name_reference(const std::uint64_t name, utils::memory::allocator& allocator)
		{
			auto* reference = allocator.allocate<T>();
			reference->name.value = name;
			return reference;
		}

		template <typename T, typename S>
		T** name_references(S** assets, const int count, utils::memory::allocator& allocator)
		{
			if (!assets || count <= 0)
			{
				return nullptr;
			}

			auto* references = allocator.allocate_array<T*>(count);
			for (auto i = 0; i < count; i++)
			{
				references[i] = assets[i] ? name_reference<T>(assets[i]->name.value, allocator) : nullptr;
			}

			return references;
		}

		target::FxCombinedDef convert_effect_def(const FxCombinedDef& effect, utils::memory::allocator& allocator)
		{
			target::FxCombinedDef converted{};
			if (effect.particleSystemDef)
			{
				converted.particleSystemDef = name_reference<target::ParticleSystemDef>(effect.particleSystemDef->name.value, allocator);
			}

			return converted;
		}

		template <typename T>
		void add_row(const target::XAssetType type, T* asset)
		{
			add_csv_row(target::type_to_string(type), target::get_asset_name(type, asset));
		}

		char* convert_havok_data(const char* data, const unsigned int size, unsigned int& target_size,
			const std::string& owner, utils::memory::allocator& allocator)
		{
			if (!data || !size)
			{
				target_size = 0;
				return nullptr;
			}

			const auto converted = havok::convert_tagfile(std::string_view(data, size), owner);
			target_size = static_cast<unsigned int>(converted.size());
			auto* result = allocator.allocate_array<char>(converted.size());
			std::memcpy(result, converted.data(), converted.size());
			return result;
		}

		std::unordered_map<std::uint32_t, std::string> tagfile_strings(const char* data, const unsigned int size)
		{
			std::unordered_map<std::uint32_t, std::string> strings;
			const ::havok::tagfile::file file(std::string_view(data, size), &havok::source_compendium());
			for (const auto& item : file.items())
			{
				if (item.type && (item.flags & ::havok::tagfile::item_array) && file.type(item.type).name == "char")
				{
					const auto text = file.data().substr(item.offset, item.count);
					const std::string name(text.substr(0, text.find('\0')));
					strings.try_emplace(xmodel::bone_hash_32(name), name);
				}
			}

			strings.try_emplace(xmodel::bone_hash_32("tag_origin"), "tag_origin");
			return strings;
		}
	}

	void dump(PhysicsAsset* asset)
	{
		utils::memory::allocator allocator;
		const auto name = get_asset_name(ASSET_TYPE_PHYSICSASSET, asset);

		target::PhysicsAsset converted{};
		converted.name.value = asset->name.value;
		converted.havokData = convert_havok_data(asset->havokData, asset->havokDataSize, converted.havokDataSize, name, allocator);
		std::memcpy(converted.unknown34, &converted.havokDataSize, sizeof(converted.unknown34));
		converted.numRigidBodies = asset->numRigidBodies;
		if (asset->bodyContents && asset->numRigidBodies)
		{
			converted.bodyContents = allocator.allocate_array<unsigned int>(asset->numRigidBodies);
			std::memcpy(converted.bodyContents, asset->bodyContents, sizeof(unsigned int) * asset->numRigidBodies);
		}
		if (asset->simulationCategories && asset->numRigidBodies)
		{
			converted.simulationCategories = allocator.allocate_array<unsigned char>(asset->numRigidBodies);
			for (auto i = 0; i < asset->numRigidBodies; i++)
			{
				converted.simulationCategories[i] = static_cast<unsigned char>(asset->simulationCategories[i]);
			}
		}

		converted.sfxEventAssets = name_references<target::PhysicsSFXEventAsset>(asset->sfxEventAssets, asset->numSFXEventAssets, allocator);
		converted.vfxEventAssets = name_references<target::PhysicsVFXEventAsset>(asset->vfxEventAssets, asset->numVFXEventAssets, allocator);
		converted.sfxEventAssets2 = name_references<target::PhysicsSFXEventAsset>(asset->sfxEventAssets2, asset->numSFXEventAssets2, allocator);
		converted.vfxEventAssets2 = name_references<target::PhysicsVFXEventAsset>(asset->vfxEventAssets2, asset->numVFXEventAssets2, allocator);
		converted.numSFXEventAssets = asset->numSFXEventAssets;
		converted.numVFXEventAssets = asset->numVFXEventAssets;
		converted.numSFXEventAssets2 = asset->numSFXEventAssets2;
		converted.numVFXEventAssets2 = asset->numVFXEventAssets2;
		if (asset->effects && asset->effectCount > 0)
		{
			converted.effectCount = asset->effectCount;
			converted.effects = allocator.allocate_array<target::PhysicsAssetEffect>(asset->effectCount);
			for (auto i = 0; i < asset->effectCount; i++)
			{
				const auto& effect = asset->effects[i];
				auto& target_effect = converted.effects[i];
				target_effect.effectCount = effect.effectCount;
				if (effect.effects && effect.effectCount > 0)
				{
					target_effect.effects = allocator.allocate_array<target::FxCombinedDef>(effect.effectCount);
					for (auto j = 0; j < effect.effectCount; j++)
					{
						target_effect.effects[j] = convert_effect_def(effect.effects[j], allocator);
					}
				}

				target_effect.effect10 = convert_effect_def(effect.effect10, allocator);
				target_effect.effect18 = convert_effect_def(effect.effect18, allocator);
			}
		}
		converted.useCategory = static_cast<unsigned char>(asset->useCategory);
		converted.unknown81 = asset->unknown7C;

		target::physics_asset::dump(&converted);
		add_row(target::ASSET_TYPE_PHYSICSASSET, &converted);
	}

	void dump(PhysicsFXShape* asset)
	{
		utils::memory::allocator allocator;
		const auto name = get_asset_name(ASSET_TYPE_PHYSICS_FX_SHAPE, asset);

		target::PhysicsFXShape converted{};
		converted.name.value = asset->name.value;
		converted.havokData = convert_havok_data(asset->havokData, asset->havokDataSize, converted.havokDataSize, name, allocator);
		if (asset->materialSfxTable)
		{
			converted.materialSfxTable = name_reference<target::MaterialSfxTable>(asset->materialSfxTable->name.value, allocator);
		}
		std::memcpy(converted.unknown44, asset->unknown48, sizeof(converted.unknown44));

		target::physics_fx_shape::dump(&converted);
		add_row(target::ASSET_TYPE_PHYSICS_FX_SHAPE, &converted);
	}

	void dump(XModelDetailCollision* asset)
	{
		utils::memory::allocator allocator;
		const auto name = get_asset_name(ASSET_TYPE_XMODEL_DETAIL_COLLISION, asset);

		target::XModelDetailCollision converted{};
		converted.name.value = asset->name.value;
		converted.physicsLODData = convert_havok_data(asset->physicsLODData, asset->physicsLODDataSize, converted.physicsLODDataSize, name, allocator);
		converted.physicsLODDataNameCount = asset->physicsLODDataNameCount;
		if (asset->physicsLODDataNames && asset->physicsLODDataNameCount)
		{
			const auto strings = tagfile_strings(asset->physicsLODData, asset->physicsLODDataSize);
			converted.physicsLODDataNames = allocator.allocate_array<std::uint64_t>(asset->physicsLODDataNameCount);
			for (auto i = 0u; i < asset->physicsLODDataNameCount; i++)
			{
				const auto entry = strings.find(asset->physicsLODDataNames[i]);
				if (entry == strings.end())
				{
					throw std::runtime_error(std::format("xmodeldetailcollision \"{}\" has an unknown bone hash 0x{:08X}", name, asset->physicsLODDataNames[i]));
				}

				converted.physicsLODDataNames[i] = xmodel::bone_hash_64(entry->second);
			}
		}

		target::xmodel_detail_collision::dump(&converted);
		add_row(target::ASSET_TYPE_XMODEL_DETAIL_COLLISION, &converted);
	}
}
