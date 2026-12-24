#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class xmodel_mesh
	{
	public:
		static void read(zone_reader& reader, XModelMesh* asset);
	};

	class xmodel
	{
	public:
		static void read(zone_reader& reader, XModel* asset);
		static void dump(XModel* asset);
	};

	std::optional<std::string> read_mesh_data(const XModelMesh* mesh);
	bool mesh_entry_fits(const XSurface* surface, const std::string& data, const XModelMeshEntry& entry);

	class group_lod_model
	{
	public:
		static void read(zone_reader& reader, GroupLodModel* asset);
	};
}
