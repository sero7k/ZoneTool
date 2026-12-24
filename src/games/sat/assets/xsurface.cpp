#include <std_include.hpp>
#include "xsurface.hpp"
#include "../xpak.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_shared(Walk walk, XSurfaceShared*& field)
		{
			if (const auto shared = walk.shared_array(field, 1, 7))
			{
				walk.shared_array(shared->data.residentData, (shared->resident.flags & XSURFACE_SHARED_DATA_RESIDENT) ? shared->resident.size : 0, 15);
				if constexpr (std::is_same_v<Walk, content_walk>)
				{
					set_unique_content(&shared->data);
				}
			}
		}

		template <typename Walk>
		void walk_subdiv_level(Walk walk, XSurfaceSubdivLevelData& level)
		{
			walk.push_stream(XFILE_BLOCK_UNKNOWN_14);
			walk.array(level.facePoints, level.facePointBufferSize / sizeof(unsigned int), 3);
			walk.pop_stream();

			walk.push_stream(XFILE_BLOCK_UNKNOWN_14);
			walk.array(level.edgePoints, 2 * level.edgePointCount, 3);
			walk.pop_stream();

			walk.push_stream(XFILE_BLOCK_UNKNOWN_14);
			walk.array(level.vertexPoints, level.vertexPointBufferSize / sizeof(unsigned int), 3);
			walk.pop_stream();

			walk.push_stream(XFILE_BLOCK_UNKNOWN_14);
			walk.array(level.normals, level.normalBufferSize / sizeof(unsigned int), 3);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_surface(Walk walk, XSurface& surface)
		{
			walk_shared(walk, surface.shared);
			walk_shared(walk, surface.sharedLmap);
			walk.shared_array(surface.rigidVertLists, surface.rigidVertListCount, 1);
			if (const auto levels = walk.array(surface.subdivLevels, surface.subdivLevelCount, 7))
			{
				for (auto i = 0u; i < surface.subdivLevelCount; i++)
				{
					walk_subdiv_level(walk, levels[i]);
				}
			}
			walk.shared_array(surface.childBounds, surface.rigidVertListCount, 3);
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
			walk_shared(walk, asset.sharedLmap);
		}

		void add_shared_build_entry(const XSurfaceShared* shared)
		{
			if (shared && !(shared->resident.flags & XSURFACE_SHARED_DATA_RESIDENT))
			{
				xpak::add_build_entry(shared->streamKey);
			}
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
		walk_xmodel_surfs(content_walk{}, *dest);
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

		add_shared_build_entry(asset->shared);
		add_shared_build_entry(asset->sharedLmap);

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
