#include <std_include.hpp>
#include "xsurface.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_shared(Walk walk, XSurfaceShared*& field)
		{
			const auto shared = walk.array(field, 1, 7);
			if (shared && !(shared->flags & XSURFACE_SHARED_STREAMED))
			{
				walk.array(shared->data.residentData, shared->dataSize, 15);
			}
		}

		template <typename Walk>
		void walk_subdiv_level(Walk walk, XSurfaceSubdivLevelData& level)
		{
			walk.array(level.facePoints, level.facePointBufferSize / sizeof(unsigned int), 3);
			walk.array(level.edgePoints, 2 * level.edgePointCount, 3);
			walk.array(level.vertexPoints, level.vertexPointBufferSize / sizeof(unsigned int), 3);
			walk.array(level.normals, level.normalBufferSize / sizeof(unsigned int), 3);
		}

		template <typename Walk>
		void walk_surface(Walk walk, XSurface& surface)
		{
			walk_shared(walk, surface.shared);
			walk.array(surface.rigidVertLists, surface.rigidVertListCount, 1);
			if (const auto levels = walk.array(surface.subdivLevels, surface.subdivLevelCount, 7))
			{
				for (auto i = 0u; i < surface.subdivLevelCount; i++)
				{
					walk_subdiv_level(walk, levels[i]);
				}
			}
			walk.array(surface.childBounds, surface.rigidVertListCount, 3);
			if (const auto unknown = walk.array(surface.unknownC8, 1, 15))
			{
				walk.array(unknown->unknown0, unknown->unknown0Count, 1);
			}
		}

		template <typename Walk>
		void walk_xmodel_surfs(Walk walk, XModelSurfs& asset)
		{
			if (const auto surfaces = walk.array(asset.surfs, asset.numsurfs, 15))
			{
				for (auto i = 0u; i < asset.numsurfs; i++)
				{
					walk_surface(walk, surfaces[i]);
				}
			}
			walk_shared(walk, asset.shared);
		}
	}

	void xmodel_surfs::read(zone_reader& reader, XModelSurfs* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_xmodel_surfs(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void xmodel_surfs::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_xmodel_surfs(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void xmodel_surfs::dump(XModelSurfs* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("xsurface\\"s + xhash_name(asset->name) + ".xsurfaceb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_xmodel_surfs(dump_walk{dump}, *asset);
		dump.close();
	}

	XModelSurfs* xmodel_surfs::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("xsurface\\"s + name + ".xsurfaceb"))
		{
			return nullptr;
		}

		auto* asset = read.read_single<XModelSurfs>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_xmodel_surfs(parse_walk{read}, *asset);
		read.close();
		return asset;
	}

	void xmodel_surfs::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<XModelSurfs>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void xmodel_surfs::load_depending(zone_base*)
	{
	}

	std::string xmodel_surfs::name()
	{
		return this->name_;
	}

	std::int32_t xmodel_surfs::type()
	{
		return ASSET_TYPE_XMODEL_SURFS;
	}
}
