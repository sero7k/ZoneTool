#include <std_include.hpp>
#include "impacts.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void surface_sound_def::read(zone_reader& reader, SurfaceSoundDef* asset)
	{
		check_layout(reader, *asset, {});
	}

	void entity_sound_impacts::read(zone_reader& reader, EntitySoundImpacts* asset)
	{
		check_layout(reader, *asset, {});
	}

	void impact_sounds_table::read(zone_reader& reader, ImpactSoundsTable* asset)
	{
		check_layout(reader, *asset, {&asset->surfaceSoundDef, &asset->entitySoundImpacts[0], &asset->entitySoundImpacts[1],
			&asset->entitySoundImpacts[2], &asset->entitySoundImpacts[3]});
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->surfaceSoundDef);
		for (auto& impacts : asset->entitySoundImpacts)
		{
			reader.read_asset(ASSET_TYPE_ENTITYSOUNDIMPACTS, impacts);
		}
	}

	void surface_fx_table::read(zone_reader& reader, SurfaceFxTable* asset)
	{
		check_pointers(reader, asset, offsetof(SurfaceFxTable, effects), {});
		for (auto& effect : asset->effects)
		{
			reader.read_asset(ASSET_TYPE_FX, effect);
		}
	}

	void entity_fx_impacts::read(zone_reader& reader, EntityFxImpacts* asset)
	{
		check_pointers(reader, asset, offsetof(EntityFxImpacts, groups), {});
		for (auto& group : asset->groups)
		{
			for (auto& effect : group.effects)
			{
				reader.read_asset(ASSET_TYPE_FX, effect);
			}
		}
	}

	void fx_impact_table::read(zone_reader& reader, FxImpactTable* asset)
	{
		check_layout(reader, *asset, {&asset->surfaceFxTable, &asset->entityFxImpacts});
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->surfaceFxTable);
		reader.read_asset(ASSET_TYPE_ENTITYFXIMPACTS, asset->entityFxImpacts);
	}
}
