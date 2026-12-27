#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class ddl
	{
	public:
		static void read(zone_reader& reader, DDLFile* asset);
	};
}
