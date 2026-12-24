#include <std_include.hpp>
#include "../include.hpp"
#include "xmodel.hpp"

#include <h1/assets/xmodel.hpp>

namespace zonetool::iw5::converter::h1
{
	namespace xmodel
	{
		namespace
		{
			zonetool::h1::CSurfaceFlags surf_flags_conversion_table[31]
			{
				zonetool::h1::SURF_FLAG_DEFAULT,
				zonetool::h1::SURF_FLAG_BARK,
				zonetool::h1::SURF_FLAG_BRICK,
				zonetool::h1::SURF_FLAG_CARPET,
				zonetool::h1::SURF_FLAG_CLOTH,
				zonetool::h1::SURF_FLAG_CONCRETE,
				zonetool::h1::SURF_FLAG_DIRT,
				zonetool::h1::SURF_FLAG_FLESH,
				zonetool::h1::SURF_FLAG_FOLIAGE_DEBRIS,
				zonetool::h1::SURF_FLAG_GLASS,
				zonetool::h1::SURF_FLAG_GRASS,
				zonetool::h1::SURF_FLAG_GRAVEL,
				zonetool::h1::SURF_FLAG_ICE,
				zonetool::h1::SURF_FLAG_METAL_SOLID,
				zonetool::h1::SURF_FLAG_MUD,
				zonetool::h1::SURF_FLAG_PAPER,
				zonetool::h1::SURF_FLAG_PLASTER,
				zonetool::h1::SURF_FLAG_ROCK,
				zonetool::h1::SURF_FLAG_SAND,
				zonetool::h1::SURF_FLAG_SNOW,
				zonetool::h1::SURF_FLAG_WATER_WAIST,
				zonetool::h1::SURF_FLAG_WOOD_SOLID,
				zonetool::h1::SURF_FLAG_ASPHALT,
				zonetool::h1::SURF_FLAG_CERAMIC,
				zonetool::h1::SURF_FLAG_PLASTIC_SOLID,
				zonetool::h1::SURF_FLAG_RUBBER,
				zonetool::h1::SURF_FLAG_CUSHION,
				zonetool::h1::SURF_FLAG_FRUIT,
				zonetool::h1::SURF_FLAG_PAINTEDMETAL,
				zonetool::h1::SURF_FLAG_RIOTSHIELD,
				zonetool::h1::SURF_FLAG_SLUSH,
			};

			int convert_surf_flags(int flags)
			{
				int h1_flags = surf_flags_conversion_table[flags >> 20];
				auto convert = [&](zonetool::iw5::CSurfaceFlags a, zonetool::h1::CSurfaceFlags b)
				{
					h1_flags |= ((flags & a) == a) ? b : 0;
				};
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_OPAQUEGLASS, zonetool::h1::CSurfaceFlags::SURF_FLAG_DEFAULT);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_CLIPMISSILE, zonetool::h1::CSurfaceFlags::SURF_FLAG_CLIPMISSILE);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_AI_NOSIGHT, zonetool::h1::CSurfaceFlags::SURF_FLAG_AI_NOSIGHT);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_CLIPSHOT, zonetool::h1::CSurfaceFlags::SURF_FLAG_CLIPSHOT);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_PLAYERCLIP, zonetool::h1::CSurfaceFlags::SURF_FLAG_PLAYERCLIP);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_MONSTERCLIP, zonetool::h1::CSurfaceFlags::SURF_FLAG_MONSTERCLIP);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_AICLIPALLOWDEATH, zonetool::h1::CSurfaceFlags::SURF_FLAG_AICLIPALLOWDEATH);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_VEHICLECLIP, zonetool::h1::CSurfaceFlags::SURF_FLAG_VEHICLECLIP);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_ITEMCLIP, zonetool::h1::CSurfaceFlags::SURF_FLAG_ITEMCLIP);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_NODROP, zonetool::h1::CSurfaceFlags::SURF_FLAG_NODROP);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_NONSOLID, zonetool::h1::CSurfaceFlags::SURF_FLAG_NONSOLID);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_DETAIL, zonetool::h1::CSurfaceFlags::SURF_FLAG_DETAIL);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_STRUCTURAL, zonetool::h1::CSurfaceFlags::SURF_FLAG_STRUCTURAL);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_PORTAL, zonetool::h1::CSurfaceFlags::SURF_FLAG_PORTAL);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_CANSHOOTCLIP, zonetool::h1::CSurfaceFlags::SURF_FLAG_CANSHOOTCLIP);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_ORIGIN, zonetool::h1::CSurfaceFlags::SURF_FLAG_ORIGIN);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_SKY, zonetool::h1::CSurfaceFlags::SURF_FLAG_SKY);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_NOCASTSHADOW, zonetool::h1::CSurfaceFlags::SURF_FLAG_NOCASTSHADOW);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_PHYSICSGEOM, zonetool::h1::CSurfaceFlags::SURF_FLAG_PHYSICSGEOM);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_LIGHTPORTAL, zonetool::h1::CSurfaceFlags::SURF_FLAG_LIGHTPORTAL);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_OUTDOORBOUNDS, zonetool::h1::CSurfaceFlags::SURF_FLAG_OUTDOORBOUNDS);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_SLICK, zonetool::h1::CSurfaceFlags::SURF_FLAG_SLICK);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_NOIMPACT, zonetool::h1::CSurfaceFlags::SURF_FLAG_NOIMPACT);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_NOMARKS, zonetool::h1::CSurfaceFlags::SURF_FLAG_NOMARKS);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_NOPENETRATE, zonetool::h1::CSurfaceFlags::SURF_FLAG_NOPENETRATE);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_LADDER, zonetool::h1::CSurfaceFlags::SURF_FLAG_LADDER);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_NODAMAGE, zonetool::h1::CSurfaceFlags::SURF_FLAG_NODAMAGE);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_MANTLEON, zonetool::h1::CSurfaceFlags::SURF_FLAG_MANTLEON);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_MANTLEOVER, zonetool::h1::CSurfaceFlags::SURF_FLAG_MANTLEOVER);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_STAIRS, zonetool::h1::CSurfaceFlags::SURF_FLAG_STAIRS);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_SOFT, zonetool::h1::CSurfaceFlags::SURF_FLAG_SOFT);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_NOSTEPS, zonetool::h1::CSurfaceFlags::SURF_FLAG_NOSTEPS);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_NODRAW, zonetool::h1::CSurfaceFlags::SURF_FLAG_NODRAW);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_NOLIGHTMAP, zonetool::h1::CSurfaceFlags::SURF_FLAG_NOLIGHTMAP);
				convert(zonetool::iw5::CSurfaceFlags::SURF_FLAG_NODLIGHT, zonetool::h1::CSurfaceFlags::SURF_FLAG_NODLIGHT);
				return h1_flags;
			}
		}

		zonetool::h1::XModel* GenerateH1Model(XModel* asset, utils::memory::allocator& mem)
		{
			// allocate H1 XModel structure
			auto* h1_asset = mem.allocate<zonetool::h1::XModel>();

			h1_asset->name = asset->name.get();
			h1_asset->numBones = asset->numBones;
			h1_asset->numRootBones = asset->numRootBones;
			h1_asset->numsurfs = asset->numsurfs;
			h1_asset->numReactiveMotionParts = 0;
			h1_asset->lodRampType = 0;
			h1_asset->scale = asset->scale;
			memcpy(&h1_asset->noScalePartBits, &asset->noScalePartBits, sizeof(asset->noScalePartBits));

			h1_asset->boneNames = mem.allocate_array<zonetool::h1::scr_string_t>(asset->numBones);
			for (auto i = 0; i < asset->numBones; i++)
			{
				std::string bone_name = SL_ConvertToString(asset->boneNames[i]);
				if (bone_name == "tag_rail")
				{
					bone_name = "tag_sight_off";
				}
				h1_asset->boneNames[i] = SL_GetString(bone_name.c_str());
			}

			REINTERPRET_CAST_SAFE_TO_FROM(h1_asset->parentList, asset->parentList);
			REINTERPRET_CAST_SAFE_TO_FROM(h1_asset->tagAngles, asset->quats);
			REINTERPRET_CAST_SAFE_TO_FROM(h1_asset->tagPositions, asset->trans);
			REINTERPRET_CAST_SAFE_TO_FROM(h1_asset->partClassification, asset->partClassification);
			REINTERPRET_CAST_SAFE_TO_FROM(h1_asset->baseMat, asset->baseMat);
			h1_asset->reactiveMotionParts = nullptr;
			h1_asset->reactiveMotionTweaks = nullptr;

			h1_asset->materialHandles = mem.allocate_array<zonetool::h1::Material*>(asset->numsurfs);
			for (auto i = 0; i < asset->numsurfs; i++)
			{
				if (asset->materialHandles[i])
				{
					h1_asset->materialHandles[i] = mem.allocate<zonetool::h1::Material>();
					h1_asset->materialHandles[i]->name = mem.duplicate_string(asset->materialHandles[i]->info.name.get());
				}
			}

			for (auto i = 0; i < 6; i++)
			{
				h1_asset->lodInfo[i].dist = 1000000.0f;
			}

			// level of detail data
			for (auto i = 0; i < asset->numLods; i++)
			{
				h1_asset->lodInfo[i].dist = asset->lodInfo[i].dist;
				h1_asset->lodInfo[i].numsurfs = asset->lodInfo[i].numsurfs;
				h1_asset->lodInfo[i].surfIndex = asset->lodInfo[i].surfIndex;
				h1_asset->lodInfo[i].modelSurfs = mem.allocate<zonetool::h1::XModelSurfs>();
				h1_asset->lodInfo[i].modelSurfs->name = mem.duplicate_string(asset->lodInfo[i].modelSurfs->name.get());
				memcpy(&h1_asset->lodInfo[i].partBits, &asset->lodInfo[i].partBits, sizeof(asset->lodInfo[i].partBits));
			}

			//h1_asset->maxLoadedLod = asset->maxLoadedLod;
			h1_asset->numLods = asset->numLods;
			h1_asset->collLod = asset->collLod;
			h1_asset->numCompositeModels = 0;
			h1_asset->flags = asset->flags;

			h1_asset->numCollSurfs = static_cast<decltype(h1_asset->numCollSurfs)>(asset->numCollSurfs);
			h1_asset->collSurfs = mem.allocate_array<zonetool::h1::XModelCollSurf_s>(asset->numCollSurfs);
			for (auto i = 0; i < asset->numCollSurfs; i++)
			{
				memcpy(&h1_asset->collSurfs[i].bounds, &asset->collSurfs[i].bounds, sizeof(float[2][3]));

				h1_asset->collSurfs[i].boneIdx = asset->collSurfs[i].boneIdx;
				h1_asset->collSurfs[i].contents = asset->collSurfs[i].contents;
				h1_asset->collSurfs[i].surfFlags = convert_surf_flags(asset->collSurfs[i].surfFlags);
			}

			h1_asset->contents = asset->contents;

			REINTERPRET_CAST_SAFE_TO_FROM(h1_asset->boneInfo, asset->boneInfo);

			h1_asset->radius = asset->radius;
			memcpy(&h1_asset->bounds, &asset->bounds, sizeof(asset->bounds));
			h1_asset->memUsage = asset->memUsage;

			if (asset->physPreset)
			{
				h1_asset->physPreset = mem.allocate<zonetool::h1::PhysPreset>();
				h1_asset->physPreset->name = mem.duplicate_string(asset->physPreset->name.get());
			}

			if (asset->physCollmap)
			{
				h1_asset->physCollmap = mem.allocate<zonetool::h1::PhysCollmap>();
				h1_asset->physCollmap->name = mem.duplicate_string(asset->physCollmap->name.get());
			}

			h1_asset->invHighMipRadius = mem.allocate_array<unsigned short>(asset->numsurfs);
			for (unsigned char i = 0; i < asset->numsurfs; i++)
			{
				h1_asset->invHighMipRadius[i] = static_cast<unsigned short>(std::clamp(65536.0f / std::max(asset->radius, 1.0f), 1.0f, 65535.0f)); // sub_1402CB0F0
			}

			h1_asset->quantization = 0.0f; //1.0f;

			return h1_asset;
		}

		zonetool::h1::XModel* convert(XModel* asset, utils::memory::allocator& allocator)
		{
			// generate h1 model
			return GenerateH1Model(asset, allocator);
		}

		void dump(XModel* asset)
		{
			utils::memory::allocator allocator;
			const auto converted_asset = convert(asset, allocator);
			zonetool::h1::xmodel::dump(converted_asset);
		}
	}
}
