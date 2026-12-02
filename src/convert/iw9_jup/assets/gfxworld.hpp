#pragma once

namespace zonetool::iw9::converter::jup::gfxworld
{
	struct packed_surface
	{
		unsigned int vert_list_offset;
		unsigned int packed_index_offset;
		unsigned int packed_index_size;
	};

	struct packed_draw_verts
	{
		std::vector<unsigned short> vert_list;
		std::vector<zonetool::jup::XSurfaceTriCluster> clusters;
		std::string stream;
		std::unordered_map<unsigned int, packed_surface> surfaces;
	};

	std::optional<packed_draw_verts> pack_draw_verts(const GfxWorld* world, unsigned int zone_index, const GfxWorldTransientZone* zone);

	void dump(GfxWorld* asset);
	void dump(GfxWorldTransientZone* asset);
}
