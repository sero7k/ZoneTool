#include <std_include.hpp>
#include "materialsfxtable.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void material_sfx_table::walk(Walk, MaterialSfxTable&)
	{
	}

	template <typename Walk>
	void foliage_sfx_table::walk(Walk walk, FoliageSfxTable& asset)
	{
		for (auto& table : asset.tables)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, table);
		}
	}

	template <typename Walk>
	void footstep_sfx_table::walk(Walk walk, FootstepSfxTable& asset)
	{
		for (auto& field : asset.entries)
		{
			if (const auto entry = walk.array(field, 1, 7))
			{
				for (auto& set_field : entry->sets)
				{
					if (const auto set = walk.array(set_field, 1, 7))
					{
						for (auto& table : set->tables)
						{
							walk.asset(ASSET_TYPE_MATERIALSFXTABLE, table);
						}
					}
				}
			}
		}
	}

	template <typename Walk>
	void hand_plant_sfx_table::walk(Walk walk, HandPlantSfxTable& asset)
	{
		for (auto& table : asset.tables)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, table);
		}
	}

	template <typename Walk>
	void ai_impact_vfx_table::walk(Walk walk, AIImpactVfxTable& asset)
	{
		for (auto& effect : asset.effects)
		{
			walk.asset(ASSET_TYPE_VFX, effect);
		}

		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0u; i < asset.numEntries; i++)
			{
				for (auto& effect : entries[i].effects)
				{
					walk.asset(ASSET_TYPE_VFX, effect);
				}
			}
		}
	}

	template <typename Walk>
	void xanim_node::walk(Walk walk, XAnimNode& asset)
	{
		if (const auto lists = walk.array(asset.lists, asset.numLists, 7))
		{
			for (auto i = 0u; i < asset.numLists; i++)
			{
				if (const auto effects = walk.array(lists[i].effects, lists[i].numEffects, 7))
				{
					for (auto j = 0u; j < lists[i].numEffects; j++)
					{
						walk.asset(ASSET_TYPE_VFX, effects[j].unknown10);
						walk.asset(ASSET_TYPE_VFX, effects[j].unknown18);
					}
				}
			}
		}
		walk.array(asset.unknown10, asset.numUnknown10, 3);
	}

	template class walked_asset<material_sfx_table, MaterialSfxTable, ASSET_TYPE_MATERIALSFXTABLE>;
	template class walked_asset<foliage_sfx_table, FoliageSfxTable, ASSET_TYPE_FOLIAGESFXTABLE>;
	template class walked_asset<footstep_sfx_table, FootstepSfxTable, ASSET_TYPE_FOOTSTEPSFXTABLE>;
	template class walked_asset<hand_plant_sfx_table, HandPlantSfxTable, ASSET_TYPE_HANDPLANTSFXTABLE>;
	template class walked_asset<ai_impact_vfx_table, AIImpactVfxTable, ASSET_TYPE_AIIMPACTVFXTABLE>;
	template class walked_asset<xanim_node, XAnimNode, ASSET_TYPE_XANIMNODE>;
}
