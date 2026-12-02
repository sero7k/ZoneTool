#include <std_include.hpp>
#include "clipmap.hpp"
#include "mapents.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_unknown_18(Walk& walk, clipMap_t* asset)
		{
			const auto records = walk.array(asset->unknown18, asset->unknown20, 7);
			if (!records)
			{
				return;
			}

			for (auto i = 0u; i < asset->unknown20; i++)
			{
				auto& record = records[i];
				if (const auto entries = walk.array(record.entries, record.entryCount, 7))
				{
					for (auto j = 0u; j < record.entryCount; j++)
					{
						walk_bytes(walk, entries[j].data, 0x10 * entries[j].count, 3);
					}
				}

				walk.asset(ASSET_TYPE_MATERIAL, record.material);
				walk.asset(ASSET_TYPE_TIMELAPSESKY, record.unknown60);
			}
		}

		template <typename Walk>
		void walk_unknown_21f8(Walk& walk, clipMap_t* asset)
		{
			const auto records = walk.array(asset->unknown21F8, asset->unknown21F0, 7);
			if (!records)
			{
				return;
			}

			for (auto i = 0u; i < asset->unknown21F0; i++)
			{
				walk_bytes(walk, records[i].unknown10, 8 * records[i].count, 7);
				walk.array(records[i].unknown18, records[i].count, 3);
			}
		}

		template <typename Walk>
		void walk_clip_map(Walk walk, clipMap_t& asset)
		{
			walk.asset(ASSET_TYPE_MAP_ENTS, asset.mapEnts);
			walk_unknown_18(walk, &asset);
			walk_map_ents_unknown_48(walk, asset.unknown28);
			walk.array(asset.havokWorldShapeData, asset.havokWorldShapeDataSize, 15);
			walk_bytes(walk, asset.unknown21D8, 0x10 * asset.unknown21D0, 7);
			walk.array(asset.unknown21E8, 0x2018, 3);
			walk_unknown_21f8(walk, &asset);
			walk.string(asset.visionSetName);
		}
	}

	void clip_map::read(zone_reader& reader, clipMap_t* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_clip_map(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void clip_map::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_clip_map(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void clip_map::dump(clipMap_t* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("clipmap\\"s + asset_file_name(xhash_name(asset->name)) + ".clipmapb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_clip_map(dump_walk{dump}, *asset);
		dump.close();
	}

	clipMap_t* clip_map::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("clipmap\\"s + asset_file_name(name) + ".clipmapb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing clipmap \"%s\"...", name.data());

		auto* asset = read.read_single<clipMap_t>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_clip_map(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void clip_map::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<clipMap_t>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void clip_map::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_clip_map(depend_walk{zone}, *this->asset_);
		}
	}

	std::string clip_map::name()
	{
		return this->name_;
	}

	std::int32_t clip_map::type()
	{
		return ASSET_TYPE_CLIPMAP;
	}
}
