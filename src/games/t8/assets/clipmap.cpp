#include <std_include.hpp>
#include "clipmap.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_brush_sides(zone_reader& reader, cbrushside_t*& field, const std::uint32_t count)
		{
			const auto sides = reader.read_array(field, 7, count);
			for (auto i = 0u; sides && i < count; i++)
			{
				check_layout(reader, sides[i], {&sides[i].plane});
				reader.read_single(sides[i].plane, 3);
			}
		}

		void read_brush(zone_reader& reader, cbrush_t& brush)
		{
			check_layout(reader, brush, {&brush.sides, &brush.verts});
			read_brush_sides(reader, brush.sides, 1);
			reader.read_single(brush.verts, 3);
		}

		void read_clip_info(zone_reader& reader, ClipInfo& info)
		{
			check_layout(reader, info, {&info.planes, &info.materials, &info.brushsides, &info.leafbrushNodes, &info.leafbrushes,
				&info.brushVerts, &info.uinds, &info.brushes, &info.brushBounds, &info.brushContents});
			reader.read_array(info.planes, 3, info.planeCount);

			const auto materials = reader.read_array(info.materials, 7, info.numMaterials);
			for (auto i = 0u; materials && i < info.numMaterials; i++)
			{
				check_layout(reader, materials[i], {&materials[i].name});
				reader.read_string(materials[i].name);
			}

			read_brush_sides(reader, info.brushsides, info.numBrushSides);

			const auto nodes = reader.read_array(info.leafbrushNodes, 7, info.leafbrushNodesCount);
			for (auto i = 0u; nodes && i < info.leafbrushNodesCount; i++)
			{
				const auto is_leaf = nodes[i].leafBrushCount > 0;
				check_layout(reader, nodes[i], {is_leaf ? &nodes[i].data.leaf.brushes : nullptr});
				if (is_leaf)
				{
					reader.read_array(nodes[i].data.leaf.brushes, 1, nodes[i].leafBrushCount);
				}
			}

			reader.read_array(info.leafbrushes, 1, info.numLeafBrushes);
			reader.read_array(info.brushVerts, 3, info.numBrushVerts);
			reader.read_array(info.uinds, 3, info.nuinds);

			const auto brushes = reader.read_array(info.brushes, 0x7F, info.numBrushes);
			for (auto i = 0u; brushes && i < info.numBrushes; i++)
			{
				read_brush(reader, brushes[i]);
			}

			reader.read_array(info.brushBounds, 0x7F, info.numBrushes);
			reader.read_array(info.brushContents, 3, info.numBrushes);
		}

		void read_clip_info_pointer(zone_reader& reader, ClipInfo*& field)
		{
			reader.push_stream(XFILE_BLOCK_TEMP);
			if (const auto info = reader.read_aliased_array(field, 7, 1))
			{
				read_clip_info(reader, *info);
			}
			reader.pop_stream();
		}

		void read_dyn_ent_defs(zone_reader& reader, DynEntityDef*& field, const std::uint16_t count)
		{
			const auto defs = reader.read_array(field, 7, count);
			for (auto i = 0u; defs && i < count; i++)
			{
				auto& def = defs[i];
				check_layout(reader, def, {&def.xModel, &def.destroyedxModel, &def.destroyFx, &def.rattleFx, &def.splashUpFx[0],
					&def.splashUpFx[1], &def.splashUpFx[2], &def.physPreset});
				reader.read_asset(ASSET_TYPE_XMODEL, def.xModel);
				reader.read_asset(ASSET_TYPE_XMODEL, def.destroyedxModel);
				reader.read_asset(ASSET_TYPE_FX, def.destroyFx);
				reader.read_asset(ASSET_TYPE_FX, def.rattleFx);
				for (auto& effect : def.splashUpFx)
				{
					reader.read_asset(ASSET_TYPE_FX, effect);
				}

				reader.read_asset(ASSET_TYPE_PHYSPRESET, def.physPreset);
			}
		}

		void read_static_models(zone_reader& reader, clipMap_t* asset)
		{
			const auto models = reader.read_array(asset->staticModelList, 7, asset->numStaticModels);
			for (auto i = 0u; models && i < asset->numStaticModels; i++)
			{
				check_layout(reader, models[i], {&models[i].xmodel, &models[i].boneMtxs});
				reader.read_asset(ASSET_TYPE_XMODEL, models[i].xmodel);
				reader.read_array(models[i].boneMtxs, 3, models[i].numBoneMtxs);
			}
		}

		void read_collision_mesh(zone_reader& reader, clipMap_t* asset)
		{
			reader.push_stream(XFILE_BLOCK_MEMMAPPED);
			reader.read_array(asset->verts, 3, asset->vertCount);
			reader.read_stream(asset->triIndices, 3, 0xC, asset->triCount);
			reader.read_array(asset->triEdgeIsWalkable, 0, ((asset->triCount * 3 + 31) >> 3) & ~3u);
			reader.read_array(asset->partitions, 3, asset->partitionCount);
			reader.read_array(asset->aabbTrees, 15, asset->aabbTreeCount);
			reader.pop_stream();
		}

		void read_dyn_ent_runtime(zone_reader& reader, clipMap_t* asset)
		{
			reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
			reader.read_array(asset->dynEntPoseList[0], 3, asset->dynEntCount[0]);
			reader.read_array(asset->dynEntPoseList[1], 3, asset->dynEntCount[1]);
			reader.read_array(asset->dynEntClientList[0], 3, asset->dynEntCount[0]);
			reader.read_array(asset->dynEntClientList[1], 3, asset->dynEntCount[1]);
			reader.read_array(asset->dynEntServerList[0], 3, asset->dynEntCount[2]);
			reader.read_array(asset->dynEntServerList[1], 3, asset->dynEntCount[3]);
			for (auto i = 0; i < 4; i++)
			{
				reader.read_array(asset->dynEntCollList[i], 3, asset->dynEntCount[i]);
			}
			reader.pop_stream();
		}
	}

	void clip_map::read(zone_reader& reader, clipMap_t* asset)
	{
		read_clip_info(reader, asset->info);

		const auto tail = offsetof(clipMap_t, pInfo);
		check_pointers(reader, &asset->pInfo, sizeof(*asset) - tail, {&asset->pInfo, &asset->staticModelList, &asset->nodes, &asset->leafs,
			&asset->verts, &asset->triIndices, &asset->triEdgeIsWalkable, &asset->partitions, &asset->aabbTrees, &asset->cmodels,
			&asset->visibility, &asset->box_brush, &asset->box_model.info, &asset->dynEntDefList[0], &asset->dynEntDefList[1],
			&asset->dynEntPoseList[0], &asset->dynEntPoseList[1], &asset->dynEntClientList[0], &asset->dynEntClientList[1],
			&asset->dynEntServerList[0], &asset->dynEntServerList[1], &asset->dynEntCollList[0], &asset->dynEntCollList[1],
			&asset->dynEntCollList[2], &asset->dynEntCollList[3], &asset->constraints, &asset->ropes});

		read_clip_info_pointer(reader, asset->pInfo);
		read_static_models(reader, asset);

		const auto nodes = reader.read_array(asset->nodes, 7, asset->numNodes);
		for (auto i = 0u; nodes && i < asset->numNodes; i++)
		{
			check_layout(reader, nodes[i], {&nodes[i].plane});
			reader.read_single(nodes[i].plane, 3);
		}

		reader.read_array(asset->leafs, 3, asset->numLeafs);
		read_collision_mesh(reader, asset);

		const auto models = reader.read_array(asset->cmodels, 7, asset->numSubModels);
		for (auto i = 0u; models && i < asset->numSubModels; i++)
		{
			check_layout(reader, models[i], {&models[i].info});
			read_clip_info_pointer(reader, models[i].info);
		}

		reader.push_stream(XFILE_BLOCK_MEMMAPPED);
		reader.read_array(asset->visibility, 0, asset->numClusters * asset->clusterBytes);
		reader.pop_stream();

		if (const auto brush = reader.read_single(asset->box_brush, 15))
		{
			read_brush(reader, *brush);
		}

		read_clip_info_pointer(reader, asset->box_model.info);
		read_dyn_ent_defs(reader, asset->dynEntDefList[0], asset->dynEntCount[0]);
		read_dyn_ent_defs(reader, asset->dynEntDefList[1], asset->dynEntCount[1]);
		read_dyn_ent_runtime(reader, asset);

		const auto constraints = reader.read_array(asset->constraints, 7, asset->num_constraints);
		for (auto i = 0; constraints && i < asset->num_constraints; i++)
		{
			check_layout(reader, constraints[i], {&constraints[i].material});
			reader.read_asset(ASSET_TYPE_MATERIAL, constraints[i].material);
		}

		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_array(asset->ropes, 3, asset->max_ropes);
		reader.pop_stream();
	}
}
