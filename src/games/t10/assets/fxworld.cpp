#include <std_include.hpp>
#include "fxworld.hpp"

namespace zonetool::t10
{
	namespace
	{
		template <typename Walk>
		void walk_glass_globals(Walk& walk, FxGlassGlobals& globals) // sub_286F890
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

			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(globals.distances, globals.defCount, 3);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_glass_system(Walk& walk, FxGlassSystem& system) // sub_286FBD0
		{
			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(system.unknown10, system.pieceLimit * 0x20, 3);
			walk.array(system.unknown18, system.pieceLimit * 0x20, 3);
			walk.array(system.unknown20, system.pieceLimit * 0x30, 7);
			walk.array(system.unknown28, system.geoDataLimit, 1);
			walk.pop_stream();

			if (const auto defs = walk.array(system.pieceDefs, system.pieceDefCount, 7)) // sub_286FA60
			{
				for (auto i = 0u; i < system.pieceDefCount; i++)
				{
					auto& def = defs[i];
					if (const auto entries = walk.array(def.entries, def.entryCount, 7))
					{
						for (auto j = 0u; j < def.entryCount; j++)
						{
							walk.array(entries[j].unknown0, entries[j].unknown0Count * 0x18, 3);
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

		template <typename Walk>
		void walk_fx_world(Walk walk, FxWorld& asset)
		{
			walk_glass_globals(walk, asset.glassGlob);
			walk_glass_system(walk, asset.glassSys);
			for (auto& zone : asset.transientZones)
			{
				walk.asset(ASSET_TYPE_FXWORLD_TRANSIENT_ZONE, zone);
			}
		}

		template <typename Walk>
		void walk_fx_world_transient_zone(Walk walk, FxWorldTransientZone& asset)
		{
			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(asset.unknown8, 1, 7);
			walk.pop_stream();
			walk_glass_system(walk, asset.glassSys);
		}

		template <typename Walk>
		void walk_water_system(Walk walk, WaterSystem& asset) // sub_28B5320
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
			walk.array(world.waterTiles, world.cellCount, 15); // sub_2877900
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

		template <typename Walk>
		void walk_water_vis(Walk walk, WaterVis& asset) // sub_28B5650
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

		template <typename Walk>
		void walk_map_voxelized_state_format(Walk walk, MapVoxelizedStateFormat& asset)
		{
			if (asset.unknown10Type == 1) // sub_2884E30
			{
				walk.keyed(asset.unknown10, 0x10, 3);
			}
			else if (asset.unknown10Type == 2)
			{
				walk.keyed(asset.unknown10, 0x14, 3);
			}

			if (asset.unknown20Type == 1) // sub_2884FC0
			{
				walk.keyed(asset.unknown20, 0x48, 3);
			}
			else if (asset.unknown20Type == 2)
			{
				if (const auto data = walk.keyed(asset.footstepTables, 1, 7)) // sub_2885110
				{
					walk.asset(ASSET_TYPE_FOOTSTEPSURFACETABLE, data->unknown0);
					walk.asset(ASSET_TYPE_FOOTSTEPSURFACETABLE, data->unknown8);
				}
			}

			walk.keyed(asset.unknown28, 0x18, 3);
		}

		template <typename Walk>
		void walk_scriptable_variant(Walk walk, ScriptableVariant& asset)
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

			walk.array(asset.unknown38, asset.unknown38Count, 7);
			walk.array(asset.unknown40, asset.unknown38Count, 7);

			walk.array(asset.modelHashes, asset.modelCount, 7);
			walk_asset_array(walk, ASSET_TYPE_XMODEL, asset.models, asset.modelCount);
		}
	}

	void fx_world::read(zone_reader& reader, FxWorld* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_fx_world(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void fx_world::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_fx_world(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void fx_world::dump(FxWorld* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("fxworld\\"s + asset_file_name(xhash_name(asset->name)) + ".fxworldb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_fx_world(dump_walk{dump}, *asset);
		dump.close();
	}

	FxWorld* fx_world::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("fxworld\\"s + asset_file_name(name) + ".fxworldb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing fxworld \"%s\"...", name.data());

		auto* asset = read.read_single<FxWorld>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_fx_world(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void fx_world::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<FxWorld>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void fx_world::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_fx_world(depend_walk{zone}, *this->asset_);
		}
	}

	std::string fx_world::name()
	{
		return this->name_;
	}

	std::int32_t fx_world::type()
	{
		return ASSET_TYPE_FXWORLD;
	}

	void fx_world_transient_zone::read(zone_reader& reader, FxWorldTransientZone* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_fx_world_transient_zone(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void fx_world_transient_zone::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_fx_world_transient_zone(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void fx_world_transient_zone::dump(FxWorldTransientZone* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("fxworldtransientzone\\"s + asset_file_name(xhash_name(asset->name)) + ".fxworldtransientzoneb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_fx_world_transient_zone(dump_walk{dump}, *asset);
		dump.close();
	}

	FxWorldTransientZone* fx_world_transient_zone::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("fxworldtransientzone\\"s + asset_file_name(name) + ".fxworldtransientzoneb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing fxworldtransientzone \"%s\"...", name.data());

		auto* asset = read.read_single<FxWorldTransientZone>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_fx_world_transient_zone(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void fx_world_transient_zone::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<FxWorldTransientZone>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void fx_world_transient_zone::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_fx_world_transient_zone(depend_walk{zone}, *this->asset_);
		}
	}

	std::string fx_world_transient_zone::name()
	{
		return this->name_;
	}

	std::int32_t fx_world_transient_zone::type()
	{
		return ASSET_TYPE_FXWORLD_TRANSIENT_ZONE;
	}

	void water_system::read(zone_reader& reader, WaterSystem* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_water_system(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void water_system::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_water_system(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void water_system::dump(WaterSystem* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("watersystem\\"s + asset_file_name(xhash_name(asset->name)) + ".watersystemb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_water_system(dump_walk{dump}, *asset);
		dump.close();
	}

	WaterSystem* water_system::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("watersystem\\"s + asset_file_name(name) + ".watersystemb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing watersystem \"%s\"...", name.data());

		auto* asset = read.read_single<WaterSystem>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_water_system(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void water_system::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<WaterSystem>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void water_system::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_water_system(depend_walk{zone}, *this->asset_);
		}
	}

	std::string water_system::name()
	{
		return this->name_;
	}

	std::int32_t water_system::type()
	{
		return ASSET_TYPE_WATERSYSTEM;
	}

	void water_vis::read(zone_reader& reader, WaterVis* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_water_vis(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void water_vis::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_water_vis(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void water_vis::dump(WaterVis* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("watervis\\"s + asset_file_name(xhash_name(asset->name)) + ".watervisb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_water_vis(dump_walk{dump}, *asset);
		dump.close();
	}

	WaterVis* water_vis::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("watervis\\"s + asset_file_name(name) + ".watervisb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing watervis \"%s\"...", name.data());

		auto* asset = read.read_single<WaterVis>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_water_vis(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void water_vis::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<WaterVis>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void water_vis::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_water_vis(depend_walk{zone}, *this->asset_);
		}
	}

	std::string water_vis::name()
	{
		return this->name_;
	}

	std::int32_t water_vis::type()
	{
		return ASSET_TYPE_WATERVIS;
	}

	void scriptable_variant::read(zone_reader& reader, ScriptableVariant* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_scriptable_variant(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void scriptable_variant::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_scriptable_variant(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void scriptable_variant::dump(ScriptableVariant* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("scriptablevariant\\"s + asset_file_name(xhash_name(asset->name)) + ".scriptablevariantb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_scriptable_variant(dump_walk{dump}, *asset);
		dump.close();
	}

	ScriptableVariant* scriptable_variant::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("scriptablevariant\\"s + asset_file_name(name) + ".scriptablevariantb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing scriptablevariant \"%s\"...", name.data());

		auto* asset = read.read_single<ScriptableVariant>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_scriptable_variant(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void scriptable_variant::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<ScriptableVariant>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void scriptable_variant::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_scriptable_variant(depend_walk{zone}, *this->asset_);
		}
	}

	std::string scriptable_variant::name()
	{
		return this->name_;
	}

	std::int32_t scriptable_variant::type()
	{
		return ASSET_TYPE_SCRIPTABLEVARIANT;
	}

	void map_voxelized_state_format::read(zone_reader& reader, MapVoxelizedStateFormat* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_map_voxelized_state_format(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void map_voxelized_state_format::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_map_voxelized_state_format(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void map_voxelized_state_format::dump(MapVoxelizedStateFormat* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("mapvoxelizedstateformat\\"s + asset_file_name(xhash_name(asset->name)) + ".mapvoxelizedstateformatb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_map_voxelized_state_format(dump_walk{dump}, *asset);
		dump.close();
	}

	MapVoxelizedStateFormat* map_voxelized_state_format::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("mapvoxelizedstateformat\\"s + asset_file_name(name) + ".mapvoxelizedstateformatb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing mapvoxelizedstateformat \"%s\"...", name.data());

		auto* asset = read.read_single<MapVoxelizedStateFormat>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_map_voxelized_state_format(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void map_voxelized_state_format::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<MapVoxelizedStateFormat>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void map_voxelized_state_format::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_map_voxelized_state_format(depend_walk{zone}, *this->asset_);
		}
	}

	std::string map_voxelized_state_format::name()
	{
		return this->name_;
	}

	std::int32_t map_voxelized_state_format::type()
	{
		return ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT;
	}
}
