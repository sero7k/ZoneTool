#include <std_include.hpp>

#include "../include.hpp"
#include "xmodel.hpp"
#include "xsurface.hpp"
#include "material.hpp"

namespace zonetool::iw8::converter::iw9::xmodel
{
	namespace
	{
		namespace target = zonetool::iw9;

		unsigned int hash_bone_name(const char* name)
		{
			auto hash = 0x811C9DC5u;
			for (; *name; name++)
			{
				hash ^= static_cast<std::uint8_t>(std::tolower(static_cast<unsigned char>(*name)));
				hash *= 0x1000193u;
			}

			return hash;
		}

		template <typename T>
		T* copy_array(const T* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, count * sizeof(T));
			return result;
		}

		unsigned int* convert_bone_names(const scr_string_t* names, const std::size_t count, utils::memory::allocator& allocator)
		{
			if (!names || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<unsigned int>(count);
			for (auto i = 0u; i < count; i++)
			{
				result[i] = hash_bone_name(SL_ConvertToString(names[i]));
			}

			return result;
		}

		template <typename T, typename S>
		T* name_reference(const S* asset, utils::memory::allocator& allocator)
		{
			if (!asset)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<T>();
			result->name = material::name(asset->name);
			return result;
		}

		void convert_bones(const XModel* asset, target::XModel* result, utils::memory::allocator& allocator)
		{
			const auto bone_count = asset->numBones + asset->numClientBones;
			const auto child_count = bone_count - asset->numRootBones;

			result->numBones = asset->numBones;
			result->numRootBones = asset->numRootBones;
			result->numClientBones = asset->numClientBones;
			result->numAimAssistBones = asset->numAimAssistBones;

			result->aimAssistBones = convert_bone_names(asset->aimAssistBones, asset->numAimAssistBones, allocator);
			result->boneNames = convert_bone_names(asset->boneNames, bone_count, allocator);

			if (asset->parentList && child_count > 0)
			{
				result->parentList = allocator.allocate_array<unsigned short>(child_count);
				for (auto i = 0; i < child_count; i++)
				{
					result->parentList[i] = asset->parentList[i];
				}
			}

			if (child_count > 0)
			{
				result->quats = copy_array(asset->quats, 4 * child_count, allocator);
				result->trans = copy_array(asset->trans, 3 * child_count, allocator);
			}

			result->partClassification = copy_array(asset->partClassification, asset->numBones, allocator);
			result->baseMat = reinterpret_cast<target::DObjAnimMat*>(copy_array(asset->baseMat, bone_count, allocator));
			result->ikHingeAxis = reinterpret_cast<target::vec3_t*>(copy_array(asset->ikHingeAxis, 8, allocator));
			result->boneInfo = reinterpret_cast<target::XBoneInfo*>(copy_array(asset->boneInfo, bone_count, allocator));
		}

		void convert_lods(const XModel* asset, target::XModel* result, utils::memory::allocator& allocator)
		{
			result->numLods = asset->numLods;
			result->lodInfo = allocator.allocate_array<target::XModelLodInfo>(asset->numLods);
			for (auto i = 0; i < asset->numLods; i++)
			{
				const auto& lod = asset->lodInfo[i];
				auto& new_lod = result->lodInfo[i];
				new_lod.modelSurfs = xsurface::reference(lod.modelSurfsStaging, allocator);
				new_lod.dist = lod.dist;
				new_lod.unknown14 = lod.dist;
				new_lod.unknown18 = lod.dist; // TODO: stock value differs in half of the lods
				new_lod.numsurfs = lod.numsurfs;
				new_lod.surfIndex = lod.surfIndex;
				std::memcpy(&new_lod.partBits, &lod.partBits, sizeof(new_lod.partBits));
			}
		}

		void warn_dropped_data(const XModel* asset)
		{
			if (asset->scriptableMoverDef || asset->proceduralBones || asset->dynamicBones)
			{
				ZONETOOL_WARNING("xmodel \"%s\": scriptable mover, procedural bones and dynamic bones are not converted", asset->name);
			}

			if (asset->reactiveMotionInfo || asset->numClothAssets || asset->blendShapeInfo)
			{
				ZONETOOL_WARNING("xmodel \"%s\": reactive motion, cloth and blend shapes are not converted", asset->name);
			}

			if (asset->mdaoVolumeCount || asset->decalVolumesInfo)
			{
				ZONETOOL_WARNING("xmodel \"%s\": mdao volumes and decal volumes are not converted", asset->name);
			}
		}
	}

	target::XModel* reference(const XModel* asset, utils::memory::allocator& allocator)
	{
		if (!asset)
		{
			return nullptr;
		}

		const auto result = allocator.allocate<target::XModel>();
		result->hash = material::name(asset->name);
		result->name = asset->name;
		return result;
	}

	target::XModel* convert(const XModel* asset, utils::memory::allocator& allocator)
	{
		warn_dropped_data(asset);

		const auto result = allocator.allocate<target::XModel>();
		result->hash = material::name(asset->name);
		result->name = asset->name;
		result->numsurfs = asset->numsurfs;
		result->unknown13 = asset->collLod;
		result->unknown14 = 15;
		result->unknown19 = 7;
		result->physicsUseCategory = (asset->physicsUseCategory == 0 && asset->physicsAsset && asset->physicsAsset->containsDynamicBodies)
			? 1 : asset->physicsUseCategory;
		result->unknown1B = 1;
		constexpr auto copied_flags = target::XMODEL_FLAG_RIGID_VERT_LIST_CHILDREN
			| target::XMODEL_FLAG_LGV_NO_HISTORY
			| target::XMODEL_FLAG_LGV_SINGLE_PROBE
			| target::XMODEL_FLAG_LGV_THIN_OBJECT;
		result->flags = 0x32000000 | (asset->flags & copied_flags);
		result->contents = asset->contents ? 0x2C73B6C0 : 0;
		result->scale = asset->scale;
		result->radius = asset->radius;
		result->unknown58 = asset->radius;
		std::memcpy(&result->bounds, &asset->bounds, sizeof(result->bounds));
		result->lgvData = asset->lgvData ? asset->lgvData : 0x04008040;
		result->unknown7C = 16.0f;
		result->noScalePartBits = copy_array(asset->noScalePartBits, 8, allocator);

		convert_bones(asset, result, allocator);
		convert_lods(asset, result, allocator);

		if (asset->materialHandles)
		{
			result->materialHandles = allocator.allocate_array<target::Material*>(asset->numsurfs);
			for (auto i = 0; i < asset->numsurfs; i++)
			{
				result->materialHandles[i] = material::reference(asset->materialHandles[i], allocator);
			}
		}

		result->himipRadiusInvSq = copy_array(asset->himipRadiusInvSq, asset->numsurfs, allocator);

		if (asset->physicsUseCategory != 4)
		{
			result->physicsAsset = name_reference<target::PhysicsAsset>(asset->physicsAsset, allocator);
		}

		result->physicsFXShape = name_reference<target::PhysicsFXShape>(asset->physicsFXShape, allocator);
		result->detailCollision = name_reference<target::XModelDetailCollision>(asset->detailCollision, allocator);
		return result;
	}

	void dump(XModel* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::xmodel::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_XMODEL), converted->name);
	}
}
