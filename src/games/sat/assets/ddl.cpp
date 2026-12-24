#include <std_include.hpp>
#include "ddl.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_hash_table(Walk& walk, DDLHashTable& table)
		{
			walk.shared_array(table.list, table.count, 7);
		}

		template <typename Walk>
		void walk_def(Walk& walk, DDLDef* def)
		{
			walk.string(def->name);

			if (const auto structs = walk.shared_array(def->structList, def->structCount, 7))
			{
				for (auto i = 0; i < def->structCount; i++)
				{
					auto& ddl_struct = structs[i];
					walk.string(ddl_struct.name);
					if (const auto members = walk.shared_array(ddl_struct.members, ddl_struct.memberCount, 7))
					{
						for (auto j = 0; j < ddl_struct.memberCount; j++)
						{
							walk.string(members[j].name);
						}
					}
					walk_hash_table(walk, ddl_struct.hashTableUpper);
					walk_hash_table(walk, ddl_struct.hashTableLower);
				}
			}

			if (const auto enums = walk.shared_array(def->enumList, def->enumCount, 7))
			{
				for (auto i = 0; i < def->enumCount; i++)
				{
					auto& ddl_enum = enums[i];
					walk.string(ddl_enum.name);
					walk_hash_table(walk, ddl_enum.hashTable);
					if (const auto members = walk.shared_array(ddl_enum.members, ddl_enum.memberCount, 7))
					{
						for (auto j = 0; j < ddl_enum.memberCount; j++)
						{
							walk.string(members[j]);
						}
					}
				}
			}

			if (const auto next = walk.array(def->next, 1, 7))
			{
				walk_def(walk, next);
			}
		}
	}

	template <typename Walk>
	void ddl_file::walk(Walk walk, DDLFile& asset)
	{
		if (const auto def = walk.array(asset.ddlDef, 1, 7))
		{
			walk_def(walk, def);
		}
	}

	template class walked_asset<ddl_file, DDLFile, ASSET_TYPE_DDL>;
}
