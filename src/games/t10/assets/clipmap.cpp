#include <std_include.hpp>
#include "clipmap.hpp"

namespace zonetool::t10
{
	namespace
	{
		template <typename Walk>
		void walk_clip_map(Walk walk, clipMap_t& asset) // sub_28CC260
		{
			walk.asset(ASSET_TYPE_MAP_ENTS, asset.mapEnts);

			const auto record_count = asset.unknown21A4 + asset.unknown21A5;
			if (const auto records = walk.array(asset.unknown10, record_count, 7)) // sub_28AAEC0
			{
				for (auto i = 0; i < record_count; i++)
				{
					auto& record = records[i];
					if (const auto entries = walk.keyed(record.entries, record.entryCount, 7))
					{
						for (auto j = 0u; j < record.entryCount; j++)
						{
							walk_bytes(walk, entries[j].data, 0x10 * entries[j].count, 3);
						}
					}

					walk.asset(ASSET_TYPE_MATERIAL, record.material);
					walk.asset(ASSET_TYPE_MATERIAL, record.unknown50);
					walk.asset(ASSET_TYPE_TIMELAPSESKY, record.timeLapseSky);
					walk.asset(ASSET_TYPE_LIGHTSTATE, record.lightState);
				}
			}

			walk.array(asset.havokWorldShapeData, asset.havokWorldShapeDataSize, 15);
			walk_bytes(walk, asset.unknown20, 0x10 * asset.unknown2198, 7);
			auto& bytes = reinterpret_cast<std::uint8_t*&>(asset.unknown28);
			walk.keyed(bytes, 0x2018, 3);

			if (const auto records = walk.array(asset.unknown40, asset.unknown48, 7))
			{
				for (auto i = 0u; i < asset.unknown48; i++)
				{
					walk_bytes(walk, records[i].unknown10, 0x10 * records[i].count, 7);
					walk.array(records[i].unknown18, records[i].count, 3);
				}
			}

			walk.keyed_string(asset.unknown30);
			walk.keyed_string(asset.mapName);
			walk.asset(ASSET_TYPE_WEATHERMAP, asset.weatherMap);
			walk_asset_array(walk, ASSET_TYPE_LIGHTSTATE, asset.lightStates, asset.lightStateCount);
			walk.asset(ASSET_TYPE_SNDACOUSTICS, asset.acoustics);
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
		if (this->asset_ && this->asset_->mapName)
		{
			this->asset_->mapName = mem->duplicate_string(renamed_text_name(this->asset_->mapName));
		}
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
