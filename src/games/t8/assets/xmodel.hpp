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
	};

	class group_lod_model
	{
	public:
		static void read(zone_reader& reader, GroupLodModel* asset);
	};
}
