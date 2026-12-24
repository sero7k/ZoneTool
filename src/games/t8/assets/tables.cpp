#include <std_include.hpp>
#include "tables.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_script_bundle_object(zone_reader& reader, ScriptBundleObject& object)
		{
			check_layout(reader, object, {&object.keyValues, &object.lists});
			reader.read_array(object.keyValues, 7, object.keyValueCount);

			const auto lists = reader.read_array(object.lists, 7, object.listCount);
			for (auto i = 0ull; lists && i < object.listCount; i++)
			{
				check_layout(reader, lists[i], {&lists[i].objects});
				const auto objects = reader.read_array(lists[i].objects, 7, lists[i].objectCount);
				for (auto j = 0ull; objects && j < lists[i].objectCount; j++)
				{
					read_script_bundle_object(reader, objects[j]);
				}
			}
		}
	}

	void string_table::read(zone_reader& reader, StringTable* asset)
	{
		check_layout(reader, *asset, {&asset->values, &asset->cellIndices, &asset->cellOrder, &asset->hashes});

		const auto cell_count = asset->columnCount * asset->rowCount;
		const auto values = reader.read_array(asset->values, 7, cell_count);
		for (auto i = 0; values && i < cell_count; i++)
		{
			const auto is_string = values[i].type < 2 || values[i].type > 8;
			check_layout(reader, values[i], {is_string ? &values[i].string : nullptr});
			if (is_string)
			{
				reader.read_string(values[i].string);
			}
		}

		reader.read_array(asset->cellIndices, 3, cell_count);
		reader.read_array(asset->cellOrder, 1, cell_count);
		reader.read_array(asset->hashes, 7, asset->hashCount);
	}

	void structured_table::read(zone_reader& reader, StructuredTable* asset)
	{
		check_layout(reader, *asset, {&asset->cells, &asset->cellIndices, &asset->properties, &asset->propertyIndices});

		const auto cell_count = asset->entryCount * asset->propertyCount;
		const auto cells = reader.read_array(asset->cells, 7, cell_count);
		for (auto i = 0; cells && i < cell_count; i++)
		{
			check_layout(reader, cells[i], {cells[i].type != 2 ? &cells[i].string : nullptr});
			if (cells[i].type != 2)
			{
				reader.read_string(cells[i].string);
			}
		}

		reader.read_array(asset->cellIndices, 3, cell_count);

		const auto properties = reader.read_array(asset->properties, 7, asset->propertyCount);
		for (auto i = 0; properties && i < asset->propertyCount; i++)
		{
			check_layout(reader, properties[i], {&properties[i].name});
			reader.read_string(properties[i].name);
		}

		reader.read_array(asset->propertyIndices, 3, asset->propertyCount);
	}

	void key_value_pairs::read(zone_reader& reader, KeyValuePairs* asset)
	{
		check_layout(reader, *asset, {&asset->keyValuePairs});
		const auto pairs = reader.read_array(asset->keyValuePairs, 7, asset->numVariables);
		for (auto i = 0; pairs && i < asset->numVariables; i++)
		{
			check_layout(reader, pairs[i], {&pairs[i].value});
			reader.read_string(pairs[i].value);
		}
	}

	void key_value_pairs::dump(KeyValuePairs* asset)
	{
		std::string text = "key,value\n";
		for (auto i = 0; asset->keyValuePairs && i < asset->numVariables; i++)
		{
			const auto& pair = asset->keyValuePairs[i];
			text += std::format("{},{}\n", xhash_name({.value = pair.key}), pair.value ? pair.value : "");
		}

		filesystem::file file(std::format("keyvaluepairs/{}.csv", xhash_name(asset->name)));
		file.open("wb");
		file.write(text);
		file.close();
	}

	void bg_cache::read(zone_reader& reader, BGCache* asset)
	{
		check_layout(reader, *asset, {&asset->infos});
		const auto infos = reader.read_array(asset->infos, 7, asset->infoCount);
		for (auto i = 0u; infos && i < asset->infoCount; i++)
		{
			check_layout(reader, infos[i], {});
		}
	}

	void script_bundle::read(zone_reader& reader, ScriptBundle* asset)
	{
		check_layout(reader, *asset, {&asset->object.keyValues, &asset->object.lists});
		read_script_bundle_object(reader, asset->object);
	}
}
