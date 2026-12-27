#include <std_include.hpp>
#include "stringtable.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_column_data(Walk& walk, StringTableColumn& column)
		{
			auto& data = column.data;
			switch (column.type)
			{
			case 2:
			case 5:
			case 6:
			case 7:
			case 8:
			case 10:
			case 11:
				walk.shared_array(data.qwords, column.uniqueCellCount, 7, column.type);
				break;
			case 3:
			case 9:
				walk.shared_array(data.dwords, column.uniqueCellCount, 3);
				break;
			case 4:
				walk.shared_array(data.bytes, column.uniqueCellCount, 0);
				break;
			default:
				if (const auto strings = walk.shared_array(data.strings, column.uniqueCellCount, 7))
				{
					for (auto i = 0; i < column.uniqueCellCount; i++)
					{
						walk.string(strings[i]);
					}
				}
				break;
			}
		}
	}

	template <typename Walk>
	void string_table::walk(Walk walk, StringTable& asset)
	{
		if (const auto columns = walk.shared_array(asset.columns, asset.columnCount, 7))
		{
			for (auto i = 0; i < asset.columnCount; i++)
			{
				auto& column = columns[i];
				walk.shared_array(column.unknown8, column.rowCount, 1);
				walk.shared_array(column.unknown10, column.rowCount, 1);
				walk.shared_array(column.unknown18, column.rowCount, 1);
				walk_column_data(walk, column);
			}
		}

		walk.shared_array(asset.unknown10, asset.unknown10Count, 7);
	}

	template class walked_asset<string_table, StringTable, ASSET_TYPE_STRINGTABLE>;
}
