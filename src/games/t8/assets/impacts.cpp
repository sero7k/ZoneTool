#include <std_include.hpp>
#include "impacts.hpp"

namespace zonetool::t8
{
	void surface_sound_def::read(zone_reader&, SurfaceSoundDef*)
	{
	}

	void entity_sound_impacts::read(zone_reader&, EntitySoundImpacts*)
	{
	}

	void impact_sounds_table::read(zone_reader& reader, ImpactSoundsTable* asset)
	{
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->surfaceSoundDef);
		for (auto& impacts : asset->entitySoundImpacts)
		{
			reader.read_asset(ASSET_TYPE_ENTITYSOUNDIMPACTS, impacts);
		}
	}

	void surface_fx_table::read(zone_reader& reader, SurfaceFxTable* asset)
	{
		for (auto& effect : asset->effects)
		{
			reader.read_asset(ASSET_TYPE_FX, effect);
		}
	}

	void entity_fx_impacts::read(zone_reader& reader, EntityFxImpacts* asset)
	{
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
		reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, asset->surfaceFxTable);
		reader.read_asset(ASSET_TYPE_ENTITYFXIMPACTS, asset->entityFxImpacts);
	}
}
