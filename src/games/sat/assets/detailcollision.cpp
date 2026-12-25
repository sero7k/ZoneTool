#include <std_include.hpp>
#include "detailcollision.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_xmodel_detail_collision(Walk walk, XModelDetailCollision& asset)
		{
			walk.array(asset.physicsLODData, asset.physicsLODDataSize, 15);
			walk.heap_array(asset.physicsLODDataNames, asset.physicsLODDataNameCount, 7);
		}
	}

	void xmodel_detail_collision::read(zone_reader& reader, XModelDetailCollision* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_xmodel_detail_collision(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void xmodel_detail_collision::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_xmodel_detail_collision(content_walk{}, *dest);
		walk_xmodel_detail_collision(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void xmodel_detail_collision::dump(XModelDetailCollision* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("xmodeldetailcollision\\"s + asset_file_name(xhash_name(asset->name)) + ".detailcollisionb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_xmodel_detail_collision(dump_walk{dump}, *asset);
		dump.close();
	}

	XModelDetailCollision* xmodel_detail_collision::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("xmodeldetailcollision\\"s + asset_file_name(name) + ".detailcollisionb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing xmodeldetailcollision \"%s\"...", name.data());

		auto* asset = read.read_single<XModelDetailCollision>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_xmodel_detail_collision(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void xmodel_detail_collision::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<XModelDetailCollision>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void xmodel_detail_collision::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_xmodel_detail_collision(depend_walk{zone}, *this->asset_);
		}
	}

	std::string xmodel_detail_collision::name()
	{
		return this->name_;
	}

	std::int32_t xmodel_detail_collision::type()
	{
		return ASSET_TYPE_XMODEL_DETAIL_COLLISION;
	}
}
