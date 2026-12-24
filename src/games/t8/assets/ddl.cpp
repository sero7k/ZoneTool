#include <std_include.hpp>
#include "ddl.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_ddl_file_unknown10_unknown20(zone_reader& reader, DDLFileUnknown10Unknown20& value)
		{
			reader.read_array(value.unknown18, 7, value.unknown18Count);
			reader.read_array(value.unknown20, 7, value.unknown20Count);
			reader.read_array(value.unknown30, 7, value.unknown30Count);
		}

		void read_ddl_file_unknown10(zone_reader& reader, DDLFileUnknown10& value)
		{
			const auto unknown20 = reader.read_array(value.unknown20, 7, value.unknown20Count);
			for (auto i = 0ull; unknown20 && i < value.unknown20Count; i++)
			{
				read_ddl_file_unknown10_unknown20(reader, unknown20[i]);
			}

			const auto unknown28 = reader.read_array(value.unknown28, 7, value.unknown28Count);
			for (auto i = 0ull; unknown28 && i < value.unknown28Count; i++)
			{
				reader.read_array(unknown28[i].unknown10, 7, unknown28[i].unknown10Count);
				reader.read_array(unknown28[i].unknown20, 7, unknown28[i].unknown20Count);
			}

			if (const auto unknown30 = reader.read_array(value.unknown30, 7))
			{
				read_ddl_file_unknown10(reader, *unknown30);
			}
		}
	}

	void ddl::read(zone_reader& reader, DDLFile* asset)
	{
		if (const auto unknown10 = reader.read_array(asset->unknown10, 7))
		{
			read_ddl_file_unknown10(reader, *unknown10);
		}
	}
}
