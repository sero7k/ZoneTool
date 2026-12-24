#include <std_include.hpp>
#include "xmodel.hpp"
#include "xmodel_cast.hpp"
#include "xanim.hpp"

#include <utils/flags.hpp>

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_deformer(Walk& walk, XModelDeformer*& field)
		{
			const auto deformer = walk.shared_array(field, 1, 7);
			if (!deformer)
			{
				return;
			}

			if (const auto groups = walk.array(deformer->groups, deformer->groupCount, 7))
			{
				for (auto i = 0u; i < deformer->groupCount; i++)
				{
					auto& group = groups[i];
					if (const auto layers = walk.array(group.layers, group.layerCount, 7))
					{
						for (auto j = 0u; j < group.layerCount; j++)
						{
							if (const auto weights = walk.array(layers[j].weights, 1, 7))
							{
								const auto count = weights->count;
								const auto rows = (weights->unknown0 + 3) & ~3;
								walk.shared_array(weights->unknown8, count, 1);
								walk.shared_array(weights->unknown10, count, 3);
								walk.shared_array(weights->unknown18, (count + 3) & 0xFFFC, 15);
								walk.shared_array(weights->unknown20, (count + 3) & 0xFFFC, 15);
								walk.shared_array(weights->unknown28, rows * count, 0);
								walk.shared_array(weights->unknown30, (weights->unknown0 + 4) & ~3, 15);
							}

							if (const auto matrix = walk.array(layers[j].matrix, 1, 7))
							{
								const auto rows = (matrix->unknown0 + 3) & 0xFFFC;
								walk.shared_array(matrix->unknown8, rows * matrix->count, 1);
								walk.shared_array(matrix->unknown10, rows, 15);
							}

							if (const auto indices = walk.array(layers[j].indices, 1, 7))
							{
								walk.shared_array(indices->unknown8, indices->count, 3);
								walk.shared_array(indices->unknown10, indices->unknown2 * indices->count, 0);
								walk.shared_array(indices->unknown18, indices->count, 1);
							}
						}
					}
				}
			}

			walk.array(deformer->unknown10, deformer->unknown10Count, 3);
			walk.array(deformer->unknown18, deformer->unknown10Count, 3);
			walk.array(deformer->unknown20, deformer->unknown20Count, 1);
		}

		template <typename Walk>
		void walk_skeleton(Walk& walk, XModelSkeleton*& field)
		{
			const auto skeleton = walk.shared_array(field, 1, 7);
			if (!skeleton)
			{
				return;
			}

			const auto bone_count = skeleton->numBones + skeleton->numClientBones;
			const auto child_count = bone_count - skeleton->numRootBones;

			walk.shared_array(skeleton->unknown10, skeleton->numUnknown10, 1);
			walk.shared_array(skeleton->unknown18, skeleton->numUnknown10, 3);
			walk.shared_array(skeleton->unknown20, skeleton->numUnknown10, 3);
			walk.shared_array(skeleton->unknown28, skeleton->numUnknown10, 7);
			walk.asset(ASSET_TYPE_XANIM_PROCEDURALBONES, skeleton->proceduralBones);
			walk.asset(ASSET_TYPE_XANIM_DYNAMICBONES, skeleton->dynamicBones);
			walk.shared_array(skeleton->aimAssistBones, skeleton->numAimAssistBones, 7);
			walk.shared_array(skeleton->unknown48, skeleton->numUnknown48, 7);
			walk.shared_array(skeleton->parentList, child_count, 1);
			walk.shared_array(skeleton->quats, 4 * child_count, 1);
			walk.shared_array(skeleton->trans, 3 * child_count, 3);
			walk.shared_array(skeleton->partClassification, skeleton->numBones, 0);
			walk.shared_array(skeleton->baseMat, bone_count, 3);
			walk.shared_array(skeleton->boneNames, bone_count, 7);
			walk.shared_array(skeleton->boneInfo, bone_count, 3);
			walk_deformer(walk, skeleton->deformer);
			walk_xanim_unknown78(walk, skeleton->unknown90);
		}

		template <typename Walk>
		void walk_physics(Walk& walk, XModelPhysics*& field)
		{
			const auto physics = walk.shared_array(field, 1, 7);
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
			if (const auto cloths = walk.shared_array(physics->clothAssets, physics->numClothAssets, 7))
			{
				for (auto i = 0u; i < physics->numClothAssets; i++)
				{
					walk.asset(ASSET_TYPE_CLOTH_ASSET, cloths[i]);
				}
			}
			walk.shared_array(physics->unknown30, 0xA8, 3);
		}

		template <typename Walk>
		void walk_reactive_motion(Walk& walk, ReactiveMotionModelInfo*& field)
		{
			const auto info = walk.shared_array(field, 1, 7);
			if (!info)
			{
				return;
			}

			walk.push_stream(XFILE_BLOCK_UNKNOWN_13);
			walk.shared_array(info->modelPartTweaks, info->numParts, 15);
			walk.pop_stream();
			walk.push_stream(XFILE_BLOCK_UNKNOWN_13);
			walk.shared_array(info->unknown8, info->numParts, 3);
			walk.pop_stream();
			walk.push_stream(XFILE_BLOCK_UNKNOWN_13);
			walk.shared_array(info->unknown10, (info->unknown31 + 1) * info->numParts + 9, 3);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_materials(Walk& walk, XModel& asset)
		{
			if (const auto materials = walk.shared_array(asset.materialHandles, asset.numsurfs, 7))
			{
				for (auto i = 0u; i < asset.numsurfs; i++)
				{
					walk.asset(ASSET_TYPE_MATERIAL, materials[i]);
				}
			}
		}

		template <typename Walk>
		void walk_lods(Walk& walk, XModel& asset)
		{
			if (const auto lods = walk.shared_array(asset.lodInfo, asset.numLods, 7))
			{
				for (auto i = 0u; i < asset.numLods; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL_SURFS, lods[i].modelSurfs);
				}
			}
		}

		template <typename Walk>
		void walk_mdao_volumes(Walk& walk, XModel& asset)
		{
			if (const auto volumes = walk.shared_array(asset.mdaoVolumes, asset.mdaoVolumeCount, 7))
			{
				for (auto i = 0u; i < asset.mdaoVolumeCount; i++)
				{
					walk_data_blob(walk, volumes[i].data);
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
			const auto info = walk.shared_array(field, 1, 7);
			if (!info)
			{
				return;
			}

			walk.shared_array(info->unknown8, info->numVerts, 3);

			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			walk.shared_array(info->blendMapData, info->numVerts, 3);
			walk.keep_temp(info->blendMapData, info->numVerts);
			walk.pop_stream();

			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			if constexpr (std::is_same_v<Walk, content_walk>)
			{
				walk.shared_array(info->blendMapTriData, info->numTris * info->numVerts, 3);
			}
			else
			{
				walk.array(info->blendMapTriData, info->numTris * info->numVerts, 3);
			}
			walk.keep_temp(info->blendMapTriData, info->numTris * info->numVerts);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_ml_deformers(Walk& walk, XModelMLDeformers*& field)
		{
			const auto deformers = walk.array(field, 1, 7);
			if (!deformers)
			{
				return;
			}

			walk_asset_array(walk, ASSET_TYPE_MLDEFORMERBINDING, deformers->bindings, deformers->bindingCount);
		}

		template <typename Walk>
		void walk_xmodel(Walk walk, XModel& asset)
		{
			walk.string(asset.name);
			walk.shared_array(asset.noScalePartBits, 0x20, 3);
			walk.asset(ASSET_TYPE_SCRIPTABLE, asset.scriptableMoverDef);
			walk_skeleton(walk, asset.skeleton);
			walk_physics(walk, asset.physics);
			walk.asset(ASSET_TYPE_CHARCOLLBOUNDS, asset.charCollBounds);
			walk_reactive_motion(walk, asset.reactiveMotionInfo);
			walk_materials(walk, asset);
			walk_lods(walk, asset);
			walk.shared_array(asset.himipRadiusInvSq, asset.numsurfs, 3);
			walk_mdao_volumes(walk, asset);
			walk_decal_volumes(walk, asset.decalVolumesInfo);
			walk.asset(ASSET_TYPE_MATERIALANIMATION, asset.materialAnimation);
			walk.array(asset.unknownC0, 0xB0, 7);
			walk_blend_map(walk, asset.blendMapInfo);
			walk_ml_deformers(walk, asset.mlDeformers);
		}
	}

	void xmodel::read(zone_reader& reader, XModel* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_xmodel(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void xmodel::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_xmodel(content_walk{}, *dest);
		walk_xmodel(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void xmodel::dump(XModel* asset)
	{
		if (utils::flags::has_flag("castdump"))
		{
			dump_xmodel_cast(asset);
		}

		assetmanager::dumper dump;
		if (!dump.open("xmodel\\"s + asset_file_name(asset->name) + ".xmodelb"))
		{
			return;
		}

		dump.dump_single(asset);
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
