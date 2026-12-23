#include <std_include.hpp>
#include "fxworld.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_glass_globals(Walk& walk, FxGlassGlobals& globals)
		{
			if (const auto defs = walk.array(globals.defs, globals.defCount, 7))
			{
				for (auto i = 0u; i < globals.defCount; i++)
				{
					auto& def = defs[i];
					walk.asset(ASSET_TYPE_PHYSICSASSET, def.physicsAsset);
					walk.asset(ASSET_TYPE_MATERIAL, def.material);
					walk.asset(ASSET_TYPE_MATERIAL, def.materialShattered);
					walk.asset(ASSET_TYPE_MATERIAL, def.unknown30);
					walk.asset(ASSET_TYPE_MATERIAL, def.unknown38);
					walk.asset(ASSET_TYPE_VFX, def.pieceBreakEffect.particleSystemDef);
					walk.asset(ASSET_TYPE_VFX, def.shatterEffect.particleSystemDef);
					walk.asset(ASSET_TYPE_VFX, def.shatterSmallEffect.particleSystemDef);
					walk.asset(ASSET_TYPE_VFX, def.crackDecalEffect.particleSystemDef);
				}
			}

			walk.array(globals.glassTransientLookup, globals.glassTransientLookupCount, 1);
			walk.array(globals.unknown10, globals.unknown10Count, 1);
		}

		template <typename Walk>
		void walk_glass_system(Walk& walk, FxGlassSystem& system)
		{
			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(system.unknown10, system.pieceLimit * 0x20, 3);
			walk.array(system.unknown18, system.pieceLimit * 0x20, 3);
			walk.array(system.unknown20, system.pieceLimit * 0x30, 7);
			walk.array(system.unknown28, system.geoDataLimit, 1);
			walk.pop_stream();

			if (const auto defs = walk.array(system.pieceDefs, system.pieceDefCount, 7))
			{
				for (auto i = 0u; i < system.pieceDefCount; i++)
				{
					auto& def = defs[i];
					if (const auto entries = walk.array(def.entries, def.entryCount, 7))
					{
						for (auto j = 0u; j < def.entryCount; j++)
						{
							walk.array(entries[j].unknown0, entries[j].unknown0Count * 0x20, 3);
							walk.array(entries[j].unknown8, entries[j].unknown8Count, 1);
							walk.array(entries[j].unknown10, entries[j].unknown10Count * 0x14, 3);
						}
					}

					walk.asset(ASSET_TYPE_MATERIAL, def.material);
				}
			}

			walk.array(system.unknown38, system.pieceLimit, 0);

			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(system.unknown40, system.pieceWordCount, 3);
			walk.array(system.unknown50, (system.pieceLimit + 15) & ~15u, 15);
			walk.array(system.unknown58, (system.pieceLimit + 3) & ~3u, 15);
			walk.pop_stream();

			walk.array(system.unknown60, system.initGeoDataCount, 1);
			walk.array(system.initPieceStates, system.initPieceCount, 3);
			walk.array(system.unknown8, system.initPieceCount, 1);
		}
	}

	template <typename Walk>
	void fx_world::walk(Walk walk, FxWorld& asset)
	{
		walk_glass_globals(walk, asset.glassGlob);
		walk_glass_system(walk, asset.glassSys);
		for (auto& zone : asset.transientZones)
		{
			walk.asset(ASSET_TYPE_FXWORLD_TRANSIENT_ZONE, zone);
		}
	}

	template class walked_asset<fx_world, FxWorld, ASSET_TYPE_FXWORLD>;

	template <typename Walk>
	void fx_world_transient_zone::walk(Walk walk, FxWorldTransientZone& asset)
	{
		walk.push_stream(XFILE_BLOCK_RUNTIME);
		walk.array(asset.unknown8, 1, 7);
		walk.pop_stream();
		walk_glass_system(walk, asset.glassSys);
	}

	template class walked_asset<fx_world_transient_zone, FxWorldTransientZone, ASSET_TYPE_FXWORLD_TRANSIENT_ZONE>;

	template <typename Walk>
	void water_system::walk(Walk walk, WaterSystem& asset)
	{
		walk.asset(ASSET_TYPE_MATERIAL, asset.material);
		walk.asset(ASSET_TYPE_IMAGE, asset.image);

		auto& world = asset.world;
		if (const auto tiles = walk.array(world.tiles, world.tileCount, 7))
		{
			for (auto i = 0u; i < world.tileCount; i++)
			{
				walk.array(tiles[i].unknown28, tiles[i].unknown28Count, 1);
				walk.array(tiles[i].unknown30, tiles[i].unknown28Count, 7);
				walk_asset_array(walk, ASSET_TYPE_IMAGE, tiles[i].images, tiles[i].imageCount);
			}
		}

		walk.array(world.unknown50, world.cellCount * 0x30, 3);
		walk_asset_array(walk, ASSET_TYPE_IMAGE, world.unknown58, world.unknown58Count);
		walk_asset_array(walk, ASSET_TYPE_IMAGE, world.unknown60, world.unknown60Count);

		walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
		walk.array(world.waterTiles, world.cellCount, 15);
		walk.pop_stream();

		walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
		walk.array(world.unknown78, world.unknown78Width * world.unknown78Height + 1, 3);
		walk.pop_stream();

		walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
		walk.array(world.unknown88, world.unknown88Count * 0x10, 3);
		walk.pop_stream();

		if (const auto periph = walk.array(asset.periph, 1, 7))
		{
			walk.asset(ASSET_TYPE_XMODEL, periph->model);

			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			walk.array(periph->unknown28, periph->unknown28Count * 0x10, 3);
			walk.pop_stream();

			walk.push_stream(XFILE_BLOCK_UNKNOWN_3);
			walk.array(periph->unknown30, periph->unknown30Count, 3);
			walk.pop_stream();
		}
	}

	template class walked_asset<water_system, WaterSystem, ASSET_TYPE_WATERSYSTEM>;

	template <typename Walk>
	void water_vis::walk(Walk walk, WaterVis& asset)
	{
		for (auto& image : asset.images)
		{
			walk.asset(ASSET_TYPE_IMAGE, image);
		}

		for (auto& effect : asset.effects)
		{
			walk.asset(ASSET_TYPE_VFX, effect.particleSystemDef);
		}
	}

	template class walked_asset<water_vis, WaterVis, ASSET_TYPE_WATERVIS>;

	template <typename Walk>
	void scriptable_variant::walk(Walk walk, ScriptableVariant& asset)
	{
		walk.asset(ASSET_TYPE_SCRIPTABLEVARIANT, asset.parent);

		walk.array(asset.effectHashes, asset.effectCount, 7);
		if (const auto effects = walk.array(asset.effects, asset.effectCount, 7))
		{
			for (auto i = 0u; i < asset.effectCount; i++)
			{
				walk.string(effects[i].name);
				walk.asset(ASSET_TYPE_VFX, effects[i].effect.particleSystemDef);
			}
		}

		walk.array(asset.unknown20, asset.unknown20Count, 7);
		walk.array(asset.unknown28, asset.unknown20Count, 7);

		walk.array(asset.modelHashes, asset.modelCount, 7);
		walk_asset_array(walk, ASSET_TYPE_XMODEL, asset.models, asset.modelCount);
	}

	template class walked_asset<scriptable_variant, ScriptableVariant, ASSET_TYPE_SCRIPTABLEVARIANT>;

	template <typename Walk>
	void map_voxelized_state_format::walk(Walk walk, MapVoxelizedStateFormat& asset)
	{
		if (asset.unknown10Type == 1)
		{
			walk.array(asset.unknown10, 0x10, 3);
		}
		else if (asset.unknown10Type == 2)
		{
			walk.shared_array(asset.unknown10, 0x14, 3);
		}

		if (asset.unknown20Type == 1)
		{
			walk.shared_array(asset.unknown20, 0x48, 3);
		}
		else if (asset.unknown20Type == 2)
		{
			if (const auto tables = walk.array(asset.footstepTables, 1, 7))
			{
				walk.asset(ASSET_TYPE_FOOTSTEPSURFACETABLE, tables->unknown0);
				walk.asset(ASSET_TYPE_FOOTSTEPSURFACETABLE, tables->unknown8);
				for (auto& decal : tables->decals)
				{
					walk.asset(ASSET_TYPE_FOOTSTEPDECALDESCRIPTION, decal);
				}

				walk.asset(ASSET_TYPE_BLOODTRAILDECALDESCRIPTION, tables->bloodTrailDecal);
			}
		}
		else if (asset.unknown20Type == 3)
		{
			walk.shared_array(asset.unknown20, 4, 3);
		}

		walk.shared_array(asset.unknown28, 0x18, 3);
	}

	template class walked_asset<map_voxelized_state_format, MapVoxelizedStateFormat, ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT>;
}
