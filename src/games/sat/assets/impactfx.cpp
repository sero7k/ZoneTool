#include <std_include.hpp>
#include "impactfx.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk, std::size_t Count>
		void walk_effects(Walk walk, FxCombinedDef (&effects)[Count])
		{
			for (auto& effect : effects)
			{
				walk.asset(ASSET_TYPE_VFX, effect.particleSystemDef);
			}
		}

		template <typename Walk>
		void walk_impact_fx_table_entries(Walk& walk, ImpactFxTableEntry* entries, const std::size_t count)
		{
			for (auto i = 0u; i < count; i++)
			{
				for (auto& fx : entries[i].unknown0)
				{
					walk.asset(ASSET_TYPE_VFX, fx);
				}

				for (auto& fx : entries[i].unknown10)
				{
					walk.asset(ASSET_TYPE_VFX, fx);
				}
			}
		}

		template <typename Walk>
		void walk_surface_fx(Walk walk, SurfaceFxTable& asset)
		{
			if (const auto entries = walk.array(asset.table, asset.numTableEntry, 7))
			{
				for (auto i = 0; i < asset.numTableEntry; i++)
				{
					walk.asset(ASSET_TYPE_VFX, entries[i].baseEffect.particleSystemDef);
					walk_effects(walk, entries[i].surfaceEffect);
				}
			}

			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(asset.mapPoolBuffer, asset.mapPoolBufferSize, 7);
			walk.pop_stream();
		}
	}

	void surface_fx::read(zone_reader& reader, SurfaceFxTable* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_surface_fx(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void surface_fx::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_surface_fx(content_walk{}, *dest);
		walk_surface_fx(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void surface_fx::dump(SurfaceFxTable* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("surfacefx\\"s + xhash_name(asset->name) + ".surfacefxb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_surface_fx(dump_walk{dump}, *asset);
		dump.close();
	}

	SurfaceFxTable* surface_fx::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("surfacefx\\"s + name + ".surfacefxb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing surfacefx \"%s\"...", name.data());

		auto* asset = read.read_single<SurfaceFxTable>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_surface_fx(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void surface_fx::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<SurfaceFxTable>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void surface_fx::load_depending(zone_base* zone)
	{
		if (this->referenced())
		{
			return;
		}

		walk_surface_fx(depend_walk{zone}, *this->asset_);
	}

	std::string surface_fx::name()
	{
		return this->name_;
	}

	std::int32_t surface_fx::type()
	{
		return ASSET_TYPE_SURFACE_FX;
	}

	template <typename Walk>
	void impact_fx_table::walk(Walk walk, ImpactFxTable& asset)
	{
		walk_impact_fx_table_entries(walk, asset.unknown10, std::size(asset.unknown10));
		if (const auto entries = walk.array(asset.unknown810, 27, 7))
		{
			walk_impact_fx_table_entries(walk, entries, 27);
		}

		for (auto& entries : asset.unknown818)
		{
			walk_impact_fx_table_entries(walk, entries, std::size(entries));
		}
	}

	template <typename Walk>
	void impact_type_to_impact_fx_table::walk(Walk walk, ImpactTypeToImpactFxTable& asset)
	{
		if (const auto names = walk.array(asset.impactTypeNames, asset.count, 7))
		{
			for (auto i = 0u; i < asset.count; i++)
			{
				walk.string(names[i]);
			}
		}

		walk.array(asset.impactTypes, asset.count, 3);
		walk_asset_array(walk, ASSET_TYPE_IMPACTFXTABLE, asset.tables, asset.count);

		walk.push_stream(XFILE_BLOCK_RUNTIME);
		walk.array(asset.unknown20, asset.unknown20Size, 7);
		walk.pop_stream();
	}

	template class walked_asset<impact_fx_table, ImpactFxTable, ASSET_TYPE_IMPACTFXTABLE>;
	template class walked_asset<impact_type_to_impact_fx_table, ImpactTypeToImpactFxTable, ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE>;
}
