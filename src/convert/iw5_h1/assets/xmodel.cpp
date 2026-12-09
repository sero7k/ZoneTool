#include <std_include.hpp>

#include "../include.hpp"
#include "xmodel.hpp"
#include "xsurface.hpp"
#include "material.hpp"

#include <h1/assets/xmodel.hpp>

namespace zonetool::iw5::converter::h1
{
	namespace xmodel
	{
		std::string material_name(const char* name)
		{
			std::string result = name;
			if (const auto slash = result.find('/'); slash != std::string::npos)
			{
				result = result.substr(slash + 1);
			}

			return "m3/" + result;
		}

		zonetool::h1::XModel* convert(zonetool::iw5::XModel* asset, utils::memory::allocator& allocator)
		{
			const auto new_asset = allocator.allocate<zonetool::h1::XModel>();

			new_asset->name = asset->name.get();
			new_asset->numBones = asset->numBones;
			new_asset->numRootBones = asset->numRootBones;
			new_asset->numsurfs = asset->numsurfs;
			new_asset->scale = asset->scale;
			std::memcpy(new_asset->noScalePartBits, asset->noScalePartBits, sizeof(asset->noScalePartBits));

			new_asset->boneNames = allocator.allocate_array<zonetool::h1::scr_string_t>(asset->numBones);
			for (auto i = 0; i < asset->numBones; i++)
			{
				new_asset->boneNames[i] = static_cast<zonetool::h1::scr_string_t>(asset->boneNames.get()[i]);
			}

			static_assert(sizeof(short[4]) == sizeof(zonetool::h1::XModelAngle));
			static_assert(sizeof(float[3]) == sizeof(zonetool::h1::XModelTagPos));
			static_assert(sizeof(zonetool::iw5::DObjAnimMat) == sizeof(zonetool::h1::DObjAnimMat));
			static_assert(sizeof(zonetool::iw5::XBoneInfo) == sizeof(zonetool::h1::XBoneInfo));
			new_asset->parentList = asset->parentList.get();
			new_asset->tagAngles = reinterpret_cast<zonetool::h1::XModelAngle*>(asset->quats.get());
			new_asset->tagPositions = reinterpret_cast<zonetool::h1::XModelTagPos*>(asset->trans.get());
			new_asset->partClassification = asset->partClassification.get();
			new_asset->baseMat = reinterpret_cast<zonetool::h1::DObjAnimMat*>(asset->baseMat.get());

			new_asset->materialHandles = allocator.allocate_array<zonetool::h1::Material*>(asset->numsurfs);
			for (auto i = 0; i < asset->numsurfs; i++)
			{
				const auto material = asset->materialHandles.get()[i].get();
				new_asset->materialHandles[i] = allocator.allocate<zonetool::h1::Material>();
				new_asset->materialHandles[i]->name = allocator.duplicate_string(
					material ? material_name(material->info.name.get()) : "m3/default");
			}

			for (auto i = 0; i < asset->numLods; i++)
			{
				const auto& lod = asset->lodInfo[i];
				auto& new_lod = new_asset->lodInfo[i];
				new_lod.dist = lod.dist;
				new_lod.numsurfs = lod.numsurfs;
				new_lod.surfIndex = lod.surfIndex;
				std::memcpy(new_lod.partBits, lod.partBits, sizeof(lod.partBits));
				new_lod.modelSurfs = allocator.allocate<zonetool::h1::XModelSurfs>();
				new_lod.modelSurfs->name = lod.modelSurfs->name.get();
			}

			new_asset->numLods = asset->numLods;
			new_asset->collLod = asset->collLod;
			new_asset->flags = asset->flags;

			new_asset->numCollSurfs = static_cast<unsigned short>(asset->numCollSurfs);
			new_asset->collSurfs = allocator.allocate_array<zonetool::h1::XModelCollSurf_s>(asset->numCollSurfs);
			for (auto i = 0; i < asset->numCollSurfs; i++)
			{
				const auto& surface = asset->collSurfs.get()[i];
				std::memcpy(&new_asset->collSurfs[i].bounds, &surface.bounds, sizeof(surface.bounds));
				new_asset->collSurfs[i].boneIdx = surface.boneIdx;
				new_asset->collSurfs[i].contents = surface.contents;
				new_asset->collSurfs[i].surfFlags = surface.surfFlags;
			}

			new_asset->contents = asset->contents;
			new_asset->boneInfo = allocator.allocate_array<zonetool::h1::XBoneInfo>(asset->numBones);
			std::memcpy(new_asset->boneInfo, asset->boneInfo.get(), sizeof(zonetool::h1::XBoneInfo) * asset->numBones);
			new_asset->radius = asset->radius;
			std::memcpy(&new_asset->bounds, &asset->bounds, sizeof(asset->bounds));
			new_asset->memUsage = asset->memUsage;

			new_asset->invHighMipRadius = allocator.allocate_array<unsigned short>(asset->numsurfs);
			for (auto i = 0; i < asset->numsurfs; i++)
			{
				new_asset->invHighMipRadius[i] = asset->invHighMipRadius ? asset->invHighMipRadius.get()[i] : 0xFFFF;
			}

			if (asset->physPreset)
			{
				new_asset->physPreset = allocator.allocate<zonetool::h1::PhysPreset>();
				new_asset->physPreset->name = asset->physPreset->name.get();
			}

			return new_asset;
		}

		void dump(zonetool::iw5::XModel* asset)
		{
			utils::memory::allocator allocator;
			zonetool::h1::xmodel::dump(convert(asset, allocator));

			for (auto i = 0; i < asset->numLods; i++)
			{
				if (const auto surfaces = asset->lodInfo[i].modelSurfs.get())
				{
					xsurface::dump(surfaces);
				}
			}

			for (auto i = 0; i < asset->numsurfs; i++)
			{
				if (const auto material = asset->materialHandles.get()[i].get())
				{
					material::dump(material);
				}
			}
		}
	}
}
