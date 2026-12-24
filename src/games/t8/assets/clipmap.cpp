#include <std_include.hpp>
#include "clipmap.hpp"
#include "physics.hpp"
#include "tables.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		template <typename T>
		void read_memmapped_array(zone_reader& reader, T*& field, const std::size_t alignment, const std::size_t count)
		{
			reader.push_stream(XFILE_BLOCK_MEMMAPPED);
			reader.read_array(field, alignment, count);
			reader.pop_stream();
		}

		template <typename T>
		void read_runtime_array(zone_reader& reader, T*& field, const std::size_t alignment, const std::size_t count)
		{
			reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
			reader.read_array(field, alignment, count);
			reader.pop_stream();
		}

		void read_models(zone_reader& reader, ClipMapModel**& field, const std::uint32_t count)
		{
			const auto models = reader.read_array(field, 7, count);
			for (auto i = 0u; models && i < count; i++)
			{
				if (const auto model = reader.read_array(models[i], 7))
				{
					read_clip_map_model(reader, *model);
				}
			}
		}

		void read_static_models(zone_reader& reader, ClipMap* asset)
		{
			const auto models = reader.read_array(asset->staticModelList, 7, asset->numStaticModels);
			for (auto i = 0u; models && i < asset->numStaticModels; i++)
			{
				check_layout(reader, models[i], {&models[i].xmodel});
				reader.read_asset(ASSET_TYPE_XMODEL, models[i].xmodel);
			}
		}

		void read_brush(zone_reader& reader, cbrush_t& brush)
		{
			reader.read_array(brush.planes, 3);
			reader.read_array(brush.verts, 3);
		}

		void read_dyn_ent_defs(zone_reader& reader, DynEntityDef*& field, const std::uint16_t count)
		{
			const auto defs = reader.read_array(field, 7, count);
			for (auto i = 0u; defs && i < count; i++)
			{
				auto& def = defs[i];
				reader.read_asset(ASSET_TYPE_XMODEL, def.xModel);
				reader.read_asset(ASSET_TYPE_XMODEL, def.destroyedxModel);
				reader.read_asset(ASSET_TYPE_FX, def.destroyFx);
				reader.read_asset(ASSET_TYPE_FX, def.rattleFx);
				for (auto& effect : def.effects)
				{
					reader.read_asset(ASSET_TYPE_FX, effect.effect);
				}

				for (auto& effect : def.splashUpFx)
				{
					reader.read_asset(ASSET_TYPE_FX, effect);
				}

				reader.read_asset(ASSET_TYPE_FX, def.unknown118);
				reader.read_asset(ASSET_TYPE_PHYSPRESET, def.physPreset);
				read_script_bundle_object(reader, def.bundle);
			}
		}

		void read_dyn_ent_runtime(zone_reader& reader, ClipMap* asset)
		{
			for (auto i = 0; i < 2; i++)
			{
				read_runtime_array(reader, asset->dynEntPoseList[i], 7, asset->dynEntCount[i]);
			}

			for (auto i = 0; i < 2; i++)
			{
				read_runtime_array(reader, asset->dynEntClientList[i], 7, asset->dynEntCount[i]);
			}

			for (auto i = 0; i < 2; i++)
			{
				read_runtime_array(reader, asset->dynEntServerList[i], 7, asset->dynEntCount[i + 2]);
			}

			for (auto i = 0; i < 4; i++)
			{
				read_runtime_array(reader, asset->dynEntCollList[i], 3, asset->dynEntCount[i]);
			}
		}

		void read_terrains(zone_reader& reader, ClipMap* asset)
		{
			const auto terrains = reader.read_array(asset->terrains, 7, asset->terrainCount);
			for (auto i = 0u; terrains && i < asset->terrainCount; i++)
			{
				auto& terrain = terrains[i];
				const auto parts = reader.read_array(terrain.parts, 7, terrain.partCount);
				for (auto j = 0u; parts && j < terrain.partCount; j++)
				{
					read_memmapped_array(reader, parts[j].values, 1, parts[j].bitCount);
					read_memmapped_array(reader, parts[j].bits, 0, (parts[j].bitCount + 7u) >> 3);
					read_memmapped_array(reader, parts[j].data, 0, parts[j].dataSize);
				}

				const auto materials = reader.read_array(terrain.materials, 7, terrain.materialCount);
				for (auto j = 0u; materials && j < terrain.materialCount; j++)
				{
					reader.read_array(materials[j], 7);
				}
			}
		}

		void read_clip_info(zone_reader& reader, ClipInfo& info)
		{
			reader.read_array(info.planes, 3, info.planeCount);

			const auto nodes = reader.read_array(info.leafbrushNodes, 7, info.leafbrushNodesCount);
			for (auto i = 0u; nodes && i < info.leafbrushNodesCount; i++)
			{
				if (nodes[i].leafBrushCount > 0)
				{
					reader.read_array(nodes[i].data.brushes, 3, nodes[i].leafBrushCount);
				}
			}

			reader.read_array(info.leafbrushes, 3, info.numLeafBrushes);
			read_memmapped_array(reader, info.brushVerts, 3, info.numBrushVerts);
			read_memmapped_array(reader, info.uinds, 3, info.nuinds);

			const auto brushes = reader.read_array(info.brushes, 15, info.numBrushes + 1);
			for (auto i = 0u; brushes && i <= info.numBrushes; i++)
			{
				read_brush(reader, brushes[i]);
			}

			reader.read_array(info.materials, 3, info.materialCount);
		}
	}

	void read_clip_map_model(zone_reader& reader, ClipMapModel& model)
	{
		reader.read_array(model.bones, 7);
		reader.read_array(model.states, 7);
		reader.read_asset_array(ASSET_TYPE_XMODEL, model.models, model.modelCount);
		reader.read_array(model.modelValues, 1, model.modelCount);
		reader.read_array(model.values, 3, model.valueCount);
		reader.read_array(model.data.values1, 15, model.dataCount1);
		reader.read_array(model.data.values2, 3, model.dataCount1 + model.dataCount2);
		reader.read_array(model.data.values3, 3, model.dataCount3);
		reader.read_array(model.indices, 1, model.indexCount + 1);
	}

	void clip_map::read(zone_reader& reader, ClipMap* asset)
	{
		if (const auto block = reader.read_array(asset->collisionData, 7))
		{
			read_memmapped_array(reader, block->data, 0, block->size);
		}

		read_static_models(reader, asset);
		read_models(reader, asset->models1, asset->models1Count);
		read_models(reader, asset->models2, asset->models2Count);
		read_memmapped_array(reader, asset->nodes, 3, asset->numNodes);
		read_memmapped_array(reader, asset->leafs, 7, asset->numLeafs);
		read_memmapped_array(reader, asset->verts, 3, asset->vertCount);
		read_memmapped_array(reader, asset->triIndices, 3, asset->triCount);
		reader.read_array(asset->unknown98, 3, asset->unknown90Count);

		const auto blocks = reader.read_array(asset->dataBlocks, 7, asset->dataBlockCount);
		for (auto i = 0u; blocks && i < asset->dataBlockCount; i++)
		{
			read_memmapped_array(reader, blocks[i].data, 0, blocks[i].size);
		}

		reader.read_array(asset->cmodels, 7, asset->numSubModels);
		if (const auto brush = reader.read_array(asset->box_brush, 15))
		{
			read_brush(reader, *brush);
		}

		reader.read_array(asset->unknown130, 3, asset->unknown12CCount);
		reader.read_array(asset->unknown140, 1, asset->unknown138Count);
		read_dyn_ent_defs(reader, asset->dynEntDefList[0], asset->dynEntCount[0]);
		read_dyn_ent_defs(reader, asset->dynEntDefList[1], asset->dynEntCount[1]);
		read_dyn_ent_runtime(reader, asset);

		const auto constraints = reader.read_array(asset->constraints, 7, asset->num_constraints);
		for (auto i = 0u; constraints && i < asset->num_constraints; i++)
		{
			read_phys_constraint(reader, constraints[i]);
		}

		read_runtime_array(reader, asset->ropes, 7, asset->max_ropes);
		read_terrains(reader, asset);
		read_clip_info(reader, asset->info);
	}
}
