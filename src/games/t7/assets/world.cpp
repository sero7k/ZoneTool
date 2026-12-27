#include <std_include.hpp>
#include "world.hpp"

namespace zonetool::t7
{
	namespace
	{
		void read_volume_sets(auto& reader, ComWorldVolumeSet*& field, const std::uint32_t count)
		{
			if (const auto sets = reader.read_array(field, 7, count))
			{
				for (auto i = 0u; i < count; i++)
				{
					auto& set = sets[i];
					reader.read_string(set.name);
					reader.read_array(set.bounds, 3, set.boundsCount);
					reader.read_array(set.bounds2, 3, set.bounds2Count);
					reader.read_array(set.indices, 3, set.indexCount);
				}
			}
		}

		void read_stream_buffer(auto& reader, StreamWrappedBuffer& buffer)
		{
			reader.read_string(buffer.name);
			if (buffer.mode == 1)
			{
				reader.push_stream(XFILE_BLOCK_STREAMER);
				reader.read_array(buffer.data, 0xFFFF, buffer.dataSize);
				reader.pop_stream();
			}

			if (buffer.mode == 0)
			{
				reader.push_stream(XFILE_BLOCK_PHYSICAL);
				reader.read_array(buffer.data, 0x7FFF, buffer.dataSize);
				reader.pop_stream();
			}
		}

		void read_stream_buffer_ptr(auto& reader, StreamWrappedBuffer*& field)
		{
			if (const auto buffer = reader.read_single(field, 7))
			{
				read_stream_buffer(reader, *buffer);
			}
		}

		void read_shadow_tree(auto& reader, GfxStreamedShadowTreeBuffer*& field)
		{
			const auto tree = reader.read_single(field, 15);
			if (!tree)
			{
				return;
			}

			reader.read_array(tree->mipByteOffsets, 3, tree->mipCount);
			reader.read_array(tree->mipElementCounts, 3, tree->mipCount);
			read_stream_buffer(reader, tree->elements);

			if (const auto fallback = reader.read_single(tree->fallback, 15))
			{
				if (fallback->elements)
				{
					reader.push_stream(XFILE_BLOCK_PHYSICAL);
					reader.read_array(fallback->elements, 0xFF, fallback->elementStrideBytes * fallback->elementCount);
					reader.pop_stream();
				}
			}
		}

		void read_exposure_probes(auto& reader, GfxExposureProbe*& field, const std::uint32_t count)
		{
			const auto probes = reader.read_array(field, 7, count);
			if (!probes)
			{
				return;
			}

			for (auto i = 0u; i < count; i++)
			{
				auto& probe = probes[i];
				reader.read_stream(probe.pData, 1, 0xC, probe.dX * probe.dY * probe.dZ);
				if (const auto blends = reader.read_array(probe.blends, 7, probe.numBlends))
				{
					for (auto b = 0u; b < probe.numBlends; b++)
					{
						reader.read_array(blends[b].faces, 3, blends[b].numFaces);
					}
				}
			}
		}

		void read_sun_volume(auto& reader, GfxSunVolume& volume)
		{
			for (auto& sst : volume.multiResSST)
			{
				read_shadow_tree(reader, sst.shadowTree);
			}

			for (auto& tree : volume.sstMinMaxs)
			{
				reader.read_array(tree.sstMaxCPU, 1, tree.sstMinMaxCount);
				reader.read_asset(ASSET_TYPE_IMAGE, tree.sstMaxGPU);
			}

			reader.read_array(volume.lights, 1, volume.lightCount);

			for (auto& probes : volume.reflectionProbes)
			{
				reader.read_asset(ASSET_TYPE_IMAGE, probes.probeImages);
				reader.read_stream(probes.configs, 15, 0x148, probes.localReflectionProbeCount + 1);
				reader.read_stream(probes.blends, 15, 0x25C, probes.probeBlendsCount);
				read_stream_buffer_ptr(reader, probes.pixelData);
			}

			for (auto& textures : volume.probeVolumes)
			{
				reader.read_asset(ASSET_TYPE_IMAGE, textures.X);
				reader.read_asset(ASSET_TYPE_IMAGE, textures.Y);
				reader.read_asset(ASSET_TYPE_IMAGE, textures.Z);
				read_stream_buffer_ptr(reader, textures.pixelData);
			}

			for (auto& skybox : volume.skyboxes)
			{
				reader.read_asset(ASSET_TYPE_XMODEL, skybox.model);
				if (const auto image = reader.read_single(skybox.image, 7))
				{
					reader.read_asset(ASSET_TYPE_IMAGE, image->image);
					read_stream_buffer(reader, image->pixelData);
				}
			}

			for (auto& grid : volume.exposureGrid)
			{
				read_exposure_probes(reader, grid.pEprobe, grid.nProbe);
			}
		}

		void read_cell(auto& reader, GfxCell& cell)
		{
			if (const auto trees = reader.read_array(cell.aabbTree, 7, cell.aabbTreeCount))
			{
				for (auto i = 0; i < cell.aabbTreeCount; i++)
				{
					reader.read_array(trees[i].smodelIndexes, 1, trees[i].smodelIndexCount);
				}
			}

			if (const auto portals = reader.read_array(cell.portals, 7, cell.portalCount))
			{
				for (auto i = 0; i < cell.portalCount; i++)
				{
					if (const auto target = reader.read_single(portals[i].cell, 7))
					{
						read_cell(reader, *target);
					}

					reader.read_array(portals[i].vertices, 3, portals[i].vertexCount);
				}
			}
		}

		void read_vis_array(auto& reader, GfxVisArray& array)
		{
			reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
			reader.read_array(array.visData, 0x7F, array.visDataCount);
			reader.pop_stream();
		}

		void read_umbra_tomes(auto& reader, GfxUmbraTome*& field, const std::uint32_t count)
		{
			if (const auto tomes = reader.read_array(field, 7, count))
			{
				for (auto i = 0u; i < count; i++)
				{
					reader.read_array(tomes[i].tome, 15, tomes[i].tomeSize);
					reader.read_array(tomes[i].parameterVolumes, 3, tomes[i].numParameterVolumes);
				}
			}
		}

		void read_interactive_wave_water(auto& reader, GfxInteractiveWaveWaterData& entry)
		{
			reader.read_stream(entry.unknown20, 3, 0x28, entry.unknown20Count);
			if (const auto entries = reader.read_array(entry.unknown30, 7, entry.unknown30Count))
			{
				for (auto i = 0u; i < entry.unknown30Count; i++)
				{
					reader.read_array(entries[i].data, 3, entries[i].count);
				}
			}

			if (const auto entries = reader.read_array(entry.unknown40, 7, entry.unknown40Count))
			{
				for (auto i = 0u; i < entry.unknown40Count; i++)
				{
					reader.read_array(entries[i].entry.data, 3, entries[i].entry.count);
					reader.read_string(entries[i].name);
				}
			}

			reader.read_asset(ASSET_TYPE_MATERIAL, entry.material);
			reader.read_string(entry.name);
		}

		void read_node_tree_children(auto& reader, PathNodeTree& node)
		{
			if (node.axis < 0)
			{
				reader.read_array(node.u.s.nodes, 1, node.u.s.nodeCount);
				return;
			}

			for (auto& child : node.u.child)
			{
				if (const auto tree = reader.read_single(child, 7))
				{
					read_node_tree_children(reader, *tree);
				}
			}
		}
		void read_brush_sides(auto& reader, cbrushside_t*& field, const std::uint32_t count)
		{
			if (const auto sides = reader.read_array(field, 7, count))
			{
				for (auto i = 0u; i < count; i++)
				{
					reader.read_single(sides[i].plane, 3);
				}
			}
		}

		void read_brush(auto& reader, cbrush_t& brush)
		{
			read_brush_sides(reader, brush.sides, 1);
			reader.read_single(brush.verts, 3);
		}

		void read_clip_info(auto& reader, ClipInfo& info)
		{
			reader.read_array(info.planes, 3, info.planeCount);

			if (const auto materials = reader.read_array(info.materials, 7, info.numMaterials))
			{
				for (auto i = 0u; i < info.numMaterials; i++)
				{
					reader.read_string(materials[i].name);
				}
			}

			read_brush_sides(reader, info.brushsides, info.numBrushSides);

			if (const auto nodes = reader.read_array(info.leafbrushNodes, 7, info.leafbrushNodesCount))
			{
				for (auto i = 0u; i < info.leafbrushNodesCount; i++)
				{
					if (nodes[i].leafBrushCount > 0)
					{
						reader.read_array(nodes[i].data.leaf.brushes, 1, nodes[i].leafBrushCount);
					}
				}
			}

			reader.read_array(info.leafbrushes, 1, info.numLeafBrushes);
			reader.read_array(info.brushVerts, 3, info.numBrushVerts);
			reader.read_array(info.uinds, 3, info.nuinds);

			if (const auto brushes = reader.read_array(info.brushes, 0x7F, info.numBrushes))
			{
				for (auto i = 0u; i < info.numBrushes; i++)
				{
					read_brush(reader, brushes[i]);
				}
			}

			reader.read_array(info.brushBounds, 0x7F, info.numBrushes);
			reader.read_array(info.brushContents, 3, info.numBrushes);
		}

		void read_clip_info_pointer(auto& reader, ClipInfo*& field)
		{
			if (const auto info = reader.read_aliased_array(field, 7, 1))
			{
				read_clip_info(reader, *info);
			}
		}

		void read_dyn_ent_defs(auto& reader, DynEntityDef*& field, const std::uint16_t count)
		{
			const auto defs = reader.read_array(field, 7, count);
			if (!defs)
			{
				return;
			}

			for (auto i = 0u; i < count; i++)
			{
				auto& def = defs[i];
				reader.read_asset(ASSET_TYPE_XMODEL, def.xModel);
				reader.read_asset(ASSET_TYPE_XMODEL, def.destroyedxModel);
				reader.read_asset(ASSET_TYPE_FX, def.destroyFx);
				reader.read_asset(ASSET_TYPE_FX, def.rattleFx);
				for (auto& fx : def.splashUpFx)
				{
					reader.read_asset(ASSET_TYPE_FX, fx);
				}

				reader.read_asset(ASSET_TYPE_PHYSPRESET, def.physPreset);
				reader.read_script_string(def.targetname);
				reader.read_script_string(def.target);
			}
		}

	}

	void comworld::read(auto& reader, ComWorld* asset)
	{
		reader.read_string(asset->name);
		reader.read_array(asset->primaryLights, 15, asset->primaryLightCount);

		if (const auto exploders = reader.read_array(asset->lightExploders, 7, asset->lightExploderCount))
		{
			for (auto i = 0u; i < asset->lightExploderCount; i++)
			{
				reader.read_array(exploders[i].triggerData, 3, exploders[i].triggerCount);
			}
		}

		reader.read_array(asset->sunVolumeProbeCount, 3, asset->sunVolumeCount);
		reader.read_array(asset->probeGuids, 3, asset->probeCount);

		if (const auto exploders = reader.read_array(asset->probeExploders, 7, asset->probeExploderCount))
		{
			for (auto i = 0u; i < asset->probeExploderCount; i++)
			{
				reader.read_array(exploders[i].triggerData, 3, exploders[i].triggerCount);
			}
		}

		read_volume_sets(reader, asset->volumeSets, asset->volumeSetCount);
		read_volume_sets(reader, asset->volumeSets2, asset->volumeSet2Count);

		if (const auto gates = reader.read_array(asset->umbraGates, 7, asset->umbraGateCount))
		{
			for (auto i = 0u; i < asset->umbraGateCount; i++)
			{
				reader.read_string(gates[i].name);
			}
		}
	}

	void gameworld::read(auto& reader, GameWorld* asset)
	{
		reader.read_string(asset->name);

		auto& path = asset->path;
		const auto node_count = path.nodeCount + 128;
		if (const auto nodes = reader.read_array(path.nodes, 7, node_count))
		{
			for (auto i = 0u; i < node_count; i++)
			{
				auto& constant = nodes[i].constant;
				reader.read_script_strings(&constant.targetname, 5);
				reader.read_stream(constant.links, 3, 0x10, constant.linkCount);
			}
		}

		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_array(path.basenodes, 15, node_count);
		reader.pop_stream();

		reader.read_array(path.pathVis, 0, path.visBytes);
		reader.read_array(path.smoothCache, 0, path.smoothBytes);

		if (const auto trees = reader.read_array(path.nodeTrees, 7, path.nodeTreeCount))
		{
			for (auto i = 0u; i < path.nodeTreeCount; i++)
			{
				read_node_tree_children(reader, trees[i]);
			}
		}
	}

	void sanim::read(auto& reader, SAnim* asset)
	{
		reader.read_string(asset->name);
		if (const auto data = reader.read_single(asset->uncompressed, 7))
		{
			read_stream_buffer(reader, data->stream);
		}

		if (const auto data = reader.read_single(asset->compressed, 7))
		{
			reader.read_stream(data->parts, 3, 0xC, data->partCount);
			reader.read_array(data->rotationTimes, 1, data->rotationKeyCount);
			reader.read_array(data->translationTimes, 1, data->translationKeyCount);
			reader.read_stream(data->rotationKeys, 3, 0x30, data->rotationKeyCount);
			reader.read_stream(data->translationKeys, 3, 0x24, data->translationKeyCount);
			reader.read_stream(data->pivots, 15, 0x10, asset->partCount);
		}

		if (const auto entries = reader.read_array(asset->shots, 3, asset->shotCount))
		{
			for (auto i = 0u; i < asset->shotCount; i++)
			{
				reader.read_script_string(entries[i].name);
			}
		}

		if (const auto entries = reader.read_array(asset->events, 3, asset->eventCount))
		{
			for (auto i = 0u; i < asset->eventCount; i++)
			{
				reader.read_script_strings(entries[i].unknown10, 3);
			}
		}

		reader.read_script_string(asset->unknown60);
	}

	void gfxworld::read(auto& reader, GfxWorld* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->baseName);
		reader.read_array(asset->streamInfo.aabbTrees, 15, asset->streamInfo.aabbTreeCount);
		reader.read_array(asset->streamInfo.leafRefs, 3, asset->streamInfo.leafRefCount);
		reader.read_array(asset->coronas, 3, asset->coronaCount);

		if (const auto volumes = reader.read_array(asset->sunVolumes, 15, asset->sunVolumeCount))
		{
			for (auto i = 0u; i < asset->sunVolumeCount; i++)
			{
				read_sun_volume(reader, volumes[i]);
			}
		}

		reader.read_array(asset->sunVolumePlanes, 3, asset->sunVolumePlanesCount);

		if (const auto volumes = reader.read_array(asset->outdoorVolumes, 15, asset->outdoorVolumeCount))
		{
			for (auto i = 0u; i < asset->outdoorVolumeCount; i++)
			{
				for (auto& state : volumes[i].state)
				{
					read_shadow_tree(reader, state.outdoorTree);
				}
			}
		}

		reader.read_array(asset->outdoorVolumePlanes, 3, asset->outdoorVolumePlanesCount);
		reader.read_array(asset->exposureVolumes, 3, asset->exposureVolumeCount);
		reader.read_array(asset->exposureVolumePlanes, 3, asset->exposureVolumePlaneCount);
		reader.read_array(asset->worldFogVolumes, 15, asset->worldFogVolumeCount);
		reader.read_array(asset->worldFogVolumePlanes, 3, asset->worldFogVolumePlaneCount);
		reader.read_array(asset->worldFogModifierVolumes, 3, asset->worldFogModifierVolumeCount);
		reader.read_array(asset->worldFogModifierVolumePlanes, 3, asset->worldFogModifierVolumePlaneCount);
		reader.read_array(asset->lutVolumes, 3, asset->lutVolumeCount);
		reader.read_array(asset->lutVolumePlanes, 3, asset->lutVolumePlaneCount);

		if (const auto volumes = reader.read_array(asset->weatherGrimeVolumes, 7, asset->weatherGrimeVolumeCount))
		{
			for (auto i = 0u; i < asset->weatherGrimeVolumeCount; i++)
			{
				auto& volume = volumes[i];
				for (auto* image : {&volume.weatherGlossMap, &volume.weatherColorMap, &volume.weatherNormalMap,
					&volume.weatherGlossMap2, &volume.weatherColorMap2, &volume.weatherNormalMap2})
				{
					reader.read_asset(ASSET_TYPE_IMAGE, *image);
				}
			}
		}

		reader.read_array(asset->weatherGrimeVolumePlanes, 3, asset->weatherGrimeVolumePlaneCount);
		reader.read_array(asset->genericVolumes, 3, asset->genericVolumeCount);
		reader.read_array(asset->genericVolumePlanes, 3, asset->genericVolumePlaneCount);
		reader.read_stream(asset->unknown1F0, 3, 0x30, asset->unknown1F0Count);
		reader.read_array(asset->unknown200, 3, asset->unknown200Count);
		reader.read_array(asset->attenuationVolumes, 15, asset->attenuationVolumeCount);

		auto& planes = asset->dpvsPlanes;
		reader.read_array(planes.planes, 3, asset->planeCount);
		reader.read_array(planes.nodes, 3, asset->nodeCount);
		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_stream(planes.sceneEntCellBits, 3, 0xA00, planes.cellCount);
		reader.pop_stream();

		if (const auto cells = reader.read_array(asset->cells, 7, planes.cellCount))
		{
			for (auto i = 0; i < planes.cellCount; i++)
			{
				read_cell(reader, cells[i]);
			}
		}

		auto& draw = asset->draw;
		reader.read_asset(ASSET_TYPE_IMAGE, draw.cookieArray);
		reader.read_array(draw.vd0.data, 0x7F, draw.vertexDataSize0);
		reader.read_array(draw.vd1.data, 0x7F, draw.vertexDataSize1);
		reader.read_array(draw.indices, 1, draw.indexCount);

		reader.read_array(asset->models, 15, asset->modelCount);

		if (const auto memory = reader.read_array(asset->materialMemory, 7, asset->materialMemoryCount))
		{
			for (auto i = 0; i < asset->materialMemoryCount; i++)
			{
				reader.read_asset(ASSET_TYPE_MATERIAL, memory[i].material);
			}
		}

		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_array(asset->cellCasterBits, 3, ((planes.cellCount + 31) >> 5) * planes.cellCount);
		reader.pop_stream();

		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_array(asset->sceneDynModel, 3, asset->dpvsDyn.dynEntClientCount[0]);
		reader.pop_stream();

		auto& dpvs = asset->dpvs;
		for (auto& array : dpvs.smodelVisData)
		{
			read_vis_array(reader, array);
		}

		for (auto& array : dpvs.surfaceVisData)
		{
			read_vis_array(reader, array);
		}

		for (auto& array : dpvs.volDecalVisData)
		{
			read_vis_array(reader, array);
		}

		read_vis_array(reader, dpvs.smodelVisDataCameraSaved);
		read_vis_array(reader, dpvs.surfaceVisDataCameraSaved);
		reader.read_array(dpvs.sortedSurfIndex, 1, dpvs.staticSurfaceCount);
		reader.read_array(dpvs.umbraIdToSmodelIndex, 1, dpvs.smodelCount);
		reader.read_array(dpvs.semiStaticModelList, 1, dpvs.semiStaticModelCount);
		reader.read_array(dpvs.fullyStaticModelList, 1, dpvs.fullyStaticModelCount);

		if (const auto surfaces = reader.read_array(dpvs.surfaces, 15, asset->surfaceCount))
		{
			for (auto i = 0; i < asset->surfaceCount; i++)
			{
				reader.read_asset(ASSET_TYPE_MATERIAL, surfaces[i].material);
			}
		}

		if (const auto insts = reader.read_array(dpvs.smodelDrawInsts, 7, dpvs.smodelCount))
		{
			for (auto i = 0u; i < dpvs.smodelCount; i++)
			{
				reader.read_asset(ASSET_TYPE_XMODEL, insts[i].model);
				reader.read_script_string(insts[i].targetname);
				reader.read_array(insts[i].posedBones, 3, insts[i].numPosedBones);
			}
		}

		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_array(dpvs.surfaceMaterials, 3, dpvs.staticSurfaceCount);
		reader.pop_stream();

		read_vis_array(reader, dpvs.surfaceCastsSunShadow);
		read_vis_array(reader, dpvs.surfaceCastsShadow);
		read_vis_array(reader, dpvs.smodelCastsShadow);

		for (auto& dynamic : asset->dpvsDyn.dynEntVisData)
		{
			for (auto& array : dynamic.visArray)
			{
				read_vis_array(reader, array);
			}
		}

		for (auto& array : asset->dpvsDyn.umbraDynEntVisData.visArray)
		{
			read_vis_array(reader, array);
		}

		for (auto* material : {&asset->coronaMaterial, &asset->ropeMaterial, &asset->lutMaterial, &asset->lutMaterialALT})
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, *material);
		}

		reader.read_array(asset->occluders, 3, asset->numOccluders);
		read_umbra_tomes(reader, asset->umbraTomes, asset->umbraNumTomes);
		read_umbra_tomes(reader, asset->umbraTomes2, asset->umbraNumTomes2);
		reader.read_asset_array(ASSET_TYPE_SANIM, asset->siegeAnims, asset->numSiegeAnims);

		if (const auto entries = reader.read_array(asset->siegeAnimsAutoPlay, 3, asset->numSiegeAnimsAutoPlay))
		{
			for (auto i = 0u; i < asset->numSiegeAnimsAutoPlay; i++)
			{
				reader.read_script_string(entries[i].shotName);
			}
		}

		reader.read_array(asset->lensPackData, 3, asset->lensPackCount);
		reader.read_array(asset->litFogVolumes, 15, asset->litFogVolumeCount);
		reader.read_stream(asset->unknown5C0, 3, 0x10, asset->unknown5C0Count);

		if (const auto decals = reader.read_array(asset->volumeDecals, 7, asset->volumeDecalCount))
		{
			for (auto i = 0u; i < asset->volumeDecalCount; i++)
			{
				reader.read_asset(ASSET_TYPE_MATERIAL, decals[i].material);
				reader.read_script_string(decals[i].targetName);
			}
		}

		reader.read_asset(ASSET_TYPE_IMAGE, asset->volumeDecalRevealTexture);

		auto& water = asset->water;
		if (const auto waters = reader.read_array(water.interactiveWaveWaters, 7, water.interactiveWaveWaterCount))
		{
			for (auto i = 0; i < water.interactiveWaveWaterCount; i++)
			{
				read_interactive_wave_water(reader, waters[i].unknown0);
				if (const auto names = reader.read_array(waters[i].unknown90, 7, waters[i].unknown90Count))
				{
					for (auto n = 0u; n < waters[i].unknown90Count; n++)
					{
						reader.read_string(names[n].name);
					}
				}
			}
		}

		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_array(water.gridMem, 0, water.gridMemSize);
		reader.pop_stream();

		reader.read_stream(asset->unknown1618, 3, 0x40, asset->unknown1618Count);
		reader.read_stream(asset->unknown1628, 3, 0x90, asset->unknown1628Count);
		reader.read_stream(asset->unknown1638, 3, 0x90, asset->unknown1638Count);
		reader.read_stream(asset->unknown1B48, 3, 0x180, asset->unknown1B48Count);
		reader.read_array(asset->bloomVolumes, 3, asset->bloomVolumeCount);
		reader.read_array(asset->fallbackBloomVolumes, 3, asset->fallbackBloomVolumeCount);
		reader.read_stream(asset->unknown1B88, 3, 0x40, asset->unknown1B88Count);
		reader.read_stream(asset->unknown1B98, 3, 0x90, asset->unknown1B98Count);
		reader.read_stream(asset->unknown1BA8, 3, 0x90, asset->unknown1BA8Count);
		reader.read_stream(asset->unknown1FF8, 3, 0x150, asset->unknown1FF8Count);
		reader.read_stream(asset->unknown2008, 3, 0x2B0, asset->unknown2008Count);
		reader.read_stream(asset->unknown2018, 3, 0x2B0, asset->unknown2018Count);
		reader.read_stream(asset->unknown2028, 3, 0xA4, asset->unknown2028Count);
		reader.read_stream(asset->unknown2038, 3, 0xA4, asset->unknown2038Count);
	}

	void clipmap::read(auto& reader, clipMap_t* asset)
	{
		reader.read_string(asset->name);
		read_clip_info(reader, asset->info);

		reader.push_stream(XFILE_BLOCK_TEMP);
		read_clip_info_pointer(reader, asset->pInfo);
		reader.pop_stream();

		if (const auto models = reader.read_array(asset->staticModelList, 7, asset->numStaticModels))
		{
			for (auto i = 0u; i < asset->numStaticModels; i++)
			{
				reader.read_asset(ASSET_TYPE_XMODEL, models[i].xmodel);
				reader.read_array(models[i].boneMtxs, 3, models[i].numBoneMtxs);
				reader.read_script_string(models[i].targetname);
			}
		}

		if (const auto nodes = reader.read_array(asset->nodes, 7, asset->numNodes))
		{
			for (auto i = 0u; i < asset->numNodes; i++)
			{
				reader.read_single(nodes[i].plane, 3);
			}
		}

		reader.read_array(asset->leafs, 3, asset->numLeafs);

		reader.push_stream(XFILE_BLOCK_MEMMAPPED);
		reader.read_array(asset->verts, 3, asset->vertCount);
		reader.pop_stream();

		reader.push_stream(XFILE_BLOCK_MEMMAPPED);
		reader.read_stream(asset->triIndices, 3, 0xC, asset->triCount);
		reader.pop_stream();

		reader.push_stream(XFILE_BLOCK_MEMMAPPED);
		reader.read_array(asset->triEdgeIsWalkable, 0, ((asset->triCount * 3 + 31) >> 3) & ~3u);
		reader.pop_stream();

		reader.push_stream(XFILE_BLOCK_MEMMAPPED);
		reader.read_array(asset->partitions, 3, asset->partitionCount);
		reader.pop_stream();

		reader.push_stream(XFILE_BLOCK_MEMMAPPED);
		reader.read_array(asset->aabbTrees, 15, asset->aabbTreeCount);
		reader.pop_stream();

		if (const auto models = reader.read_array(asset->cmodels, 7, asset->numSubModels))
		{
			for (auto i = 0u; i < asset->numSubModels; i++)
			{
				reader.push_stream(XFILE_BLOCK_TEMP);
				read_clip_info_pointer(reader, models[i].info);
				reader.pop_stream();
			}
		}

		reader.push_stream(XFILE_BLOCK_MEMMAPPED);
		reader.read_array(asset->visibility, 0, asset->numClusters * asset->clusterBytes);
		reader.pop_stream();

		reader.read_asset(ASSET_TYPE_MAP_ENTS, asset->mapEnts);

		if (const auto brush = reader.read_single(asset->box_brush, 15))
		{
			read_brush(reader, *brush);
		}

		reader.push_stream(XFILE_BLOCK_TEMP);
		read_clip_info_pointer(reader, asset->box_model.info);
		reader.pop_stream();

		read_dyn_ent_defs(reader, asset->dynEntDefList[0], asset->dynEntCount[0]);
		read_dyn_ent_defs(reader, asset->dynEntDefList[1], asset->dynEntCount[1]);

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

		if (const auto constraints = reader.read_array(asset->constraints, 7, asset->num_constraints))
		{
			for (auto i = 0; i < asset->num_constraints; i++)
			{
				auto& constraint = constraints[i];
				reader.read_script_string(constraint.targetname);
				reader.read_script_string(constraint.target_ent1);
				reader.read_script_string(constraint.target_bone1);
				reader.read_script_string(constraint.target_ent2);
				reader.read_script_string(constraint.target_bone2);
				reader.read_asset(ASSET_TYPE_MATERIAL, constraint.material);
			}
		}

		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_array(asset->ropes, 3, asset->max_ropes);
		reader.pop_stream();

		reader.read_script_strings(asset->miscModelTargetnameGroups, 32);
	}
}

namespace zonetool::t7
{
	template void comworld::read(zone_reader&, ComWorld*);
	template void comworld::read(zone_script_writer&, ComWorld*);
	template void gameworld::read(zone_reader&, GameWorld*);
	template void gameworld::read(zone_script_writer&, GameWorld*);
	template void sanim::read(zone_reader&, SAnim*);
	template void sanim::read(zone_script_writer&, SAnim*);
	template void gfxworld::read(zone_reader&, GfxWorld*);
	template void gfxworld::read(zone_script_writer&, GfxWorld*);
	template void clipmap::read(zone_reader&, clipMap_t*);
	template void clipmap::read(zone_script_writer&, clipMap_t*);
}
