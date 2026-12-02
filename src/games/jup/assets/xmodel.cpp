#include <std_include.hpp>
#include "xmodel.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_skeleton(Walk& walk, XModelSkeleton*& field)
		{
			const auto skeleton = walk.array(field, 1, 7);
			if (!skeleton)
			{
				return;
			}

			const auto bone_count = skeleton->numBones + skeleton->numClientBones;
			const auto child_count = bone_count - skeleton->numRootBones;

			walk.array(skeleton->unknown8, skeleton->numUnknown8, 1);
			walk.array(skeleton->unknown10, skeleton->numUnknown8, 3);
			walk.array(skeleton->unknown18, skeleton->numUnknown8, 3);
			walk.array(skeleton->unknown20, skeleton->numUnknown8, 3);
			walk.asset(ASSET_TYPE_XANIM_PROCEDURALBONES, skeleton->proceduralBones);
			walk.asset(ASSET_TYPE_XANIM_DYNAMICBONES, skeleton->dynamicBones);
			walk.array(skeleton->aimAssistBones, skeleton->numAimAssistBones, 3);
			walk.array(skeleton->unknown40, skeleton->numUnknown40, 3);
			walk.array(skeleton->parentList, child_count, 1);
			walk.array(skeleton->quats, 4 * child_count, 1);
			walk.array(skeleton->trans, 3 * child_count, 3);
			walk.array(skeleton->partClassification, skeleton->numBones, 0);
			walk.array(skeleton->baseMat, bone_count, 15);
			walk.array(skeleton->boneNames, bone_count, 3);
			walk.array(skeleton->boneInfo, bone_count, 3);
		}

		template <typename Walk>
		void walk_physics(Walk& walk, XModelPhysics*& field)
		{
			const auto physics = walk.array(field, 1, 7);
			if (!physics)
			{
				return;
			}

			if (physics->physicsUseCategory == 4)
			{
				walk.asset(ASSET_TYPE_RAGDOLLASSET, physics->ragdollAsset);
			}
			else
			{
				walk.asset(ASSET_TYPE_PHYSICSASSET, physics->physicsAsset);
			}

			walk.asset(ASSET_TYPE_PHYSICS_FX_SHAPE, physics->physicsFXShape);
			walk.asset(ASSET_TYPE_XMODEL_DETAIL_COLLISION, physics->detailCollision);
			walk.asset(ASSET_TYPE_PHYSICSBONEGRAPH, physics->physicsBoneGraph);
			walk_asset_array(walk, ASSET_TYPE_CLOTH_ASSET, physics->clothAssets, physics->numClothAssets);
			walk.array(physics->unknown30, 0x60, 3);
		}

		template <typename Walk>
		void walk_reactive_motion(Walk& walk, ReactiveMotionModelInfo*& field)
		{
			if (const auto info = walk.array(field, 1, 15))
			{
				walk.push_stream(XFILE_BLOCK_VIRTUAL);
				walk.array(info->modelPartTweaks, info->numParts, 15);
				walk.pop_stream();
				walk.push_stream(XFILE_BLOCK_VIRTUAL);
				walk.array(info->modelParts, info->numParts, 15);
				walk.pop_stream();
			}
		}

		template <typename Walk>
		void walk_lods(Walk& walk, XModel& asset)
		{
			if (const auto lods = walk.array(asset.lodInfo, asset.numLods, 7))
			{
				for (auto i = 0; i < asset.numLods; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL_SURFS, lods[i].modelSurfs);
				}
			}
		}

		template <typename Walk>
		void walk_blend_shapes(Walk& walk, XModelBlendShapeInfo*& field)
		{
			if (const auto info = walk.array(field, 1, 7))
			{
				walk.array(info->weightNames, info->numberOfWeights, 3);
				walk.array(info->weightMaps, info->numberOfWeightMaps, 3);
			}
		}

		template <typename Walk>
		void walk_mdao_volumes(Walk& walk, XModel& asset)
		{
			if (const auto volumes = walk.array(asset.mdaoVolumes, asset.mdaoVolumeCount, 7))
			{
				for (auto i = 0; i < asset.mdaoVolumeCount; i++)
				{
					walk.asset(ASSET_TYPE_IMAGE, volumes[i].volumeData);
				}
			}
		}

		template <typename Walk>
		void walk_decal_volumes(Walk& walk, XModelDecalVolumesInfo*& field)
		{
			const auto info = walk.array(field, 1, 7);
			if (!info)
			{
				return;
			}

			if (const auto volumes = walk.array(info->decalVolumes, info->numDecalVolumes, 7))
			{
				for (auto i = 0u; i < info->numDecalVolumes; i++)
				{
					walk.asset(ASSET_TYPE_MATERIAL, volumes[i].material);
					walk.asset(ASSET_TYPE_DECAL_VOLUME_MASK, volumes[i].blendMapOverride);
				}
			}
		}

		template <typename Walk>
		void walk_blend_map(Walk& walk, XModelBlendMapInfo*& field)
		{
			const auto info = walk.array(field, 1, 7);
			if (!info)
			{
				return;
			}

			walk.array(info->unknown8, info->numVerts, 3);

			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			walk.array(info->blendMapData, info->numVerts, 3);
			walk.keep_temp(info->blendMapData, info->numVerts);
			walk.pop_stream();

			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			walk.array(info->blendMapTriData, info->numTris * info->numVerts, 3);
			walk.keep_temp(info->blendMapTriData, info->numTris * info->numVerts);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_xmodel(Walk walk, XModel& asset)
		{
			walk.array(asset.noScalePartBits, 8, 3);
			walk.asset(ASSET_TYPE_SCRIPTABLE, asset.scriptableMoverDef);
			walk_skeleton(walk, asset.skeleton);
			walk_physics(walk, asset.physics);
			walk_reactive_motion(walk, asset.reactiveMotionInfo);
			walk_asset_array(walk, ASSET_TYPE_MATERIAL, asset.materialHandles, asset.numsurfs);
			walk_lods(walk, asset);
			walk.array(asset.unknownA0, asset.numUnknownA0, 3);
			walk.array(asset.himipRadiusInvSq, asset.numsurfs, 3);
			walk_blend_shapes(walk, asset.blendShapeInfo);
			walk_mdao_volumes(walk, asset);
			walk_decal_volumes(walk, asset.decalVolumesInfo);
			walk.asset(ASSET_TYPE_MATERIALANIMATION, asset.materialAnimation);
			walk.array(asset.unknownD8, 0x58, 3);
			walk_blend_map(walk, asset.blendMapInfo);
		}
	}

	void xmodel::read(zone_reader& reader, XModel* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		reader.read_string(asset->name);
		walk_xmodel(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void xmodel::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		dest->name = buf->write_str(this->name());
		walk_xmodel(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void xmodel::dump(XModel* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("xmodel\\"s + asset_file_name(asset->name) + ".xmodelb"))
		{
			return;
		}

		dump.dump_single(asset);
		dump.dump_string(asset->name);
		walk_xmodel(dump_walk{dump}, *asset);
		dump.close();
	}

	XModel* xmodel::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("xmodel\\"s + asset_file_name(name) + ".xmodelb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing xmodel \"%s\"...", name.data());

		auto* asset = read.read_single<XModel>();
		asset->name = read.read_string();
		walk_xmodel(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void xmodel::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<XModel>();
			this->asset_->hash = xhash_reference(name.substr(1));
			this->asset_->name = mem->duplicate_string(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void xmodel::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_xmodel(depend_walk{zone}, *this->asset_);
		}
	}

	std::string xmodel::name()
	{
		return this->name_;
	}

	std::int32_t xmodel::type()
	{
		return ASSET_TYPE_XMODEL;
	}
}
