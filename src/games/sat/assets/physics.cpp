#include <std_include.hpp>
#include "physics.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_physics_sfx_event(Walk walk, PhysicsSFXEventAsset& asset)
		{
			if (const auto data = walk.array(asset.data, 1, 7))
			{
				if (const auto unknown = walk.array(data->unknown0, 1, 7))
				{
					if (const auto entries = walk.array(unknown->entries, unknown->entryCount, 7))
					{
						for (auto i = 0; i < unknown->entryCount; i++)
						{
							walk.asset(ASSET_TYPE_MATERIALSFXTABLE, entries[i].materialSfxTable);
						}
					}
				}
				if (const auto unknown = walk.array(data->unknown8, 1, 7))
				{
					walk.array(unknown->entries, unknown->entryCount, 7);
				}
			}
		}

		template <typename Walk, typename Entry>
		void walk_named_entries(Walk walk, Entry*& entries, const int count)
		{
			if (const auto list = walk.array(entries, count, 7))
			{
				for (auto i = 0; i < count; i++)
				{
					walk.string(list[i].name);
				}
			}
		}

		template <typename Walk>
		void walk_physics_vfx_event(Walk walk, PhysicsVFXEventAsset& asset)
		{
			if (const auto data = walk.array(asset.data, 1, 7))
			{
				if (const auto unknown = walk.array(data->unknown0, 1, 7))
				{
					if (const auto entries = walk.array(unknown->entries, unknown->entryCount, 7))
					{
						for (auto i = 0; i < unknown->entryCount; i++)
						{
							walk.asset(ASSET_TYPE_VFX, entries[i].effect.particleSystemDef);
						}
					}
				}
				if (const auto unknown = walk.array(data->unknown8, 1, 7))
				{
					walk_named_entries(walk, unknown->entries, unknown->entryCount);
				}
			}
		}
	}

	void physics_vfx_event::read(zone_reader& reader, PhysicsVFXEventAsset* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_physics_vfx_event(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void physics_vfx_event::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_physics_vfx_event(content_walk{}, *dest);
		walk_physics_vfx_event(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void physics_vfx_event::dump(PhysicsVFXEventAsset* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("physicsvfxeventasset\\"s + asset_file_name(xhash_name(asset->name)) + ".physicsvfxeventassetb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_physics_vfx_event(dump_walk{dump}, *asset);
		dump.close();
	}

	PhysicsVFXEventAsset* physics_vfx_event::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("physicsvfxeventasset\\"s + asset_file_name(name) + ".physicsvfxeventassetb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing physicsvfxeventasset \"%s\"...", name.data());

		auto* asset = read.read_single<PhysicsVFXEventAsset>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_physics_vfx_event(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void physics_vfx_event::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<PhysicsVFXEventAsset>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	std::string physics_vfx_event::name()
	{
		return this->name_;
	}

	std::int32_t physics_vfx_event::type()
	{
		return ASSET_TYPE_PHYSICS_VFX_EVENT_ASSET;
	}

	namespace
	{
		template <typename Walk>
		void walk_ragdoll_asset(Walk walk, RagdollAsset& asset)
		{
			walk.array(asset.unknown60, asset.unknown60Count, 3);
			walk.array(asset.unknown70, asset.unknown70Count, 3);
			walk.asset(ASSET_TYPE_PHYSICSASSET, asset.unknown78);
			walk.asset(ASSET_TYPE_PHYSICSASSET, asset.unknown80);
			walk.array(asset.unknown90, asset.unknown90Count, 7);
		}

		template <typename Walk>
		void walk_physics_asset(Walk walk, PhysicsAsset& asset)
		{
			walk.array(asset.havokData, asset.havokDataSize, 15);
			walk.array(asset.unknown10, asset.unknown10Count, 7);
			walk.array(asset.simulationCategories, asset.numRigidBodies, 0);
			walk.array(asset.bodyContents, asset.numRigidBodies, 3);
			walk_asset_array(walk, ASSET_TYPE_PHYSICS_SFX_EVENT_ASSET, asset.sfxEventAssets, asset.numSFXEventAssets);
			walk_asset_array(walk, ASSET_TYPE_PHYSICS_VFX_EVENT_ASSET, asset.vfxEventAssets, asset.numVFXEventAssets);
			walk_asset_array(walk, ASSET_TYPE_PHYSICS_SFX_EVENT_ASSET, asset.sfxEventAssets2, asset.numSFXEventAssets2);
			walk_asset_array(walk, ASSET_TYPE_PHYSICS_VFX_EVENT_ASSET, asset.vfxEventAssets2, asset.numVFXEventAssets2);
			if (const auto effects = walk.array(asset.effects, asset.effectCount, 7))
			{
				for (auto i = 0u; i < asset.effectCount; i++)
				{
					if (const auto list = walk.array(effects[i].effects, effects[i].effectCount, 7))
					{
						for (auto j = 0; j < effects[i].effectCount; j++)
						{
							walk.asset(ASSET_TYPE_VFX, list[j].particleSystemDef);
						}
					}
					walk.asset(ASSET_TYPE_VFX, effects[i].effect10.particleSystemDef);
					walk.asset(ASSET_TYPE_VFX, effects[i].effect18.particleSystemDef);
				}
			}

			if (const auto shapes = walk.array(asset.shapeData, 1, 7))
			{
				walk.array(shapes->unknown10, shapes->unknown10Count * 0x20, 31);
				walk.array(shapes->unknown18, shapes->unknown10Count, 3);
				walk.array(shapes->unknown20, shapes->unknown20Count, 3);
				walk.array(shapes->unknown28, shapes->unknown28Count, 3);
			}
		}

		template <typename Walk>
		void walk_physics_fx_shape(Walk walk, PhysicsFXShape& asset)
		{
			walk.array(asset.havokData, asset.havokDataSize, 15);
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.materialSfxTable);
		}
	}

	template <typename Walk>
	void physics_fx_pipeline::walk(Walk, PhysicsFXPipeline&)
	{
	}

	void physics_sfx_event::read(zone_reader& reader, PhysicsSFXEventAsset* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_physics_sfx_event(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void physics_sfx_event::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_physics_sfx_event(content_walk{}, *dest);
		walk_physics_sfx_event(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void physics_sfx_event::dump(PhysicsSFXEventAsset* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("physicssfxeventasset\\"s + asset_file_name(xhash_name(asset->name)) + ".physicssfxeventassetb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_physics_sfx_event(dump_walk{dump}, *asset);
		dump.close();
	}

	PhysicsSFXEventAsset* physics_sfx_event::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("physicssfxeventasset\\"s + asset_file_name(name) + ".physicssfxeventassetb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing physicssfxeventasset \"%s\"...", name.data());

		auto* asset = read.read_single<PhysicsSFXEventAsset>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_physics_sfx_event(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void physics_sfx_event::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<PhysicsSFXEventAsset>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void physics_sfx_event::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_physics_sfx_event(depend_walk{zone}, *this->asset_);
		}
	}

	std::string physics_sfx_event::name()
	{
		return this->name_;
	}

	std::int32_t physics_sfx_event::type()
	{
		return ASSET_TYPE_PHYSICS_SFX_EVENT_ASSET;
	}

	void physics_asset::read(zone_reader& reader, PhysicsAsset* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_physics_asset(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void physics_asset::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_physics_asset(content_walk{}, *dest);
		walk_physics_asset(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void physics_asset::dump(PhysicsAsset* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("physicsasset\\"s + asset_file_name(xhash_name(asset->name)) + ".physicsassetb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_physics_asset(dump_walk{dump}, *asset);
		dump.close();
	}

	PhysicsAsset* physics_asset::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("physicsasset\\"s + asset_file_name(name) + ".physicsassetb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing physicsasset \"%s\"...", name.data());

		auto* asset = read.read_single<PhysicsAsset>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_physics_asset(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void physics_asset::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<PhysicsAsset>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void physics_asset::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_physics_asset(depend_walk{zone}, *this->asset_);
		}
	}

	std::string physics_asset::name()
	{
		return this->name_;
	}

	std::int32_t physics_asset::type()
	{
		return ASSET_TYPE_PHYSICSASSET;
	}

	void ragdoll_asset::read(zone_reader& reader, RagdollAsset* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_ragdoll_asset(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void ragdoll_asset::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_ragdoll_asset(content_walk{}, *dest);
		walk_ragdoll_asset(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void ragdoll_asset::dump(RagdollAsset* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("ragdollasset\\"s + asset_file_name(xhash_name(asset->name)) + ".ragdollassetb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_ragdoll_asset(dump_walk{dump}, *asset);
		dump.close();
	}

	RagdollAsset* ragdoll_asset::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("ragdollasset\\"s + asset_file_name(name) + ".ragdollassetb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing ragdollasset \"%s\"...", name.data());

		auto* asset = read.read_single<RagdollAsset>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_ragdoll_asset(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void ragdoll_asset::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<RagdollAsset>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void ragdoll_asset::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_ragdoll_asset(depend_walk{zone}, *this->asset_);
		}
	}

	std::string ragdoll_asset::name()
	{
		return this->name_;
	}

	std::int32_t ragdoll_asset::type()
	{
		return ASSET_TYPE_RAGDOLLASSET;
	}

	void physics_fx_shape::read(zone_reader& reader, PhysicsFXShape* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_physics_fx_shape(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void physics_fx_shape::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_physics_fx_shape(content_walk{}, *dest);
		walk_physics_fx_shape(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void physics_fx_shape::dump(PhysicsFXShape* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("physicsfxshape\\"s + asset_file_name(xhash_name(asset->name)) + ".physicsfxshapeb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_physics_fx_shape(dump_walk{dump}, *asset);
		dump.close();
	}

	PhysicsFXShape* physics_fx_shape::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("physicsfxshape\\"s + asset_file_name(name) + ".physicsfxshapeb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing physicsfxshape \"%s\"...", name.data());

		auto* asset = read.read_single<PhysicsFXShape>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_physics_fx_shape(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void physics_fx_shape::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<PhysicsFXShape>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void physics_fx_shape::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_physics_fx_shape(depend_walk{zone}, *this->asset_);
		}
	}

	std::string physics_fx_shape::name()
	{
		return this->name_;
	}

	std::int32_t physics_fx_shape::type()
	{
		return ASSET_TYPE_PHYSICS_FX_SHAPE;
	}

	template <typename Walk>
	void script_brush_model::walk(Walk walk, ScriptBrushModelDef& asset)
	{
		walk.asset(ASSET_TYPE_PHYSICSASSET, asset.physicsAsset);

		auto& table = asset.entityTable;
		walk.array(table.items, table.itemCount, 3);
		walk.array(table.keys, table.keyCount, 7);
		walk.array(table.guids, table.guidCount, 3);
		walk.array(table.vectors, table.vectorCount, 3);
		walk.array(table.stringPool, table.stringPoolSize, 0);
	}

	template class walked_asset<physics_fx_pipeline, PhysicsFXPipeline, ASSET_TYPE_PHYSICS_FX_PIPELINE>;
	template class walked_asset<script_brush_model, ScriptBrushModelDef, ASSET_TYPE_SCRIPTBRUSHMODEL>;
}
