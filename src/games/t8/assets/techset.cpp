#include <std_include.hpp>
#include "techset.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void techset::read(zone_reader& reader, MaterialTechniqueSet* asset)
	{
		check_pointers(reader, asset, offsetof(MaterialTechniqueSet, techniques), {});
		for (auto& field : asset->techniques)
		{
			const auto technique = reader.read_array(field, 7);
			if (!technique)
			{
				continue;
			}

			check_layout(reader, *technique, {&technique->hashes});
			reader.read_array(technique->hashes, 7, technique->hashCount);
		}
	}
}
