#include <std_include.hpp>
#include "sound_misc.hpp"

namespace zonetool::t10
{
	template <typename Walk>
	void world_event_data::walk(Walk walk, WorldEventData& asset)
	{
		walk.array(asset.entities, asset.entityCount, 3);
		if (const auto events = walk.array(asset.events, asset.eventCount, 7))
		{
			for (auto i = 0u; i < asset.eventCount; i++)
			{
				walk.script_string(events[i].name);
				walk.array(events[i].triggers, events[i].triggerCount, 1);
			}
		}
	}

	template class walked_asset<world_event_data, WorldEventData, ASSET_TYPE_WORLD_EVENT_DATA>;

	template <typename Walk>
	void snd_filter::walk(Walk walk, SndFilter& asset)
	{
		walk.array(asset.entries, asset.entryCount, 3);
	}

	template class walked_asset<snd_filter, SndFilter, ASSET_TYPE_SNDFILTER>;

	template <typename Walk>
	void snd_adsr::walk(Walk, SndAdsr&)
	{
	}

	template class walked_asset<snd_adsr, SndAdsr, ASSET_TYPE_SNDADSR>;

	template <typename Walk>
	void snd_breath_state::walk(Walk walk, SndBreathState& asset)
	{
		walk.array(asset.entries, asset.entryCount, 7);
	}

	template class walked_asset<snd_breath_state, SndBreathState, ASSET_TYPE_SNDBREATHSTATE>;

	template <typename Walk>
	void snd_reverb::walk(Walk, SndReverb&)
	{
	}

	template class walked_asset<snd_reverb, SndReverb, ASSET_TYPE_SNDREVERB>;

	template <typename Walk>
	void snd_occlusion::walk(Walk walk, SndOcclusion& asset)
	{
		walk.array(asset.entries, asset.entryCount, 3);
	}

	template class walked_asset<snd_occlusion, SndOcclusion, ASSET_TYPE_SNDOCCLUSION>;

	template <typename Walk>
	void snd_adsr_zone::walk(Walk walk, SndAdsrZone& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				for (auto& adsr : entries[i].adsr)
				{
					walk.asset(ASSET_TYPE_SNDADSR, adsr);
				}
				walk.keyed_string(entries[i].unknown30);
			}
		}
	}

	template class walked_asset<snd_adsr_zone, SndAdsrZone, ASSET_TYPE_SNDADSRZONE>;

	template <typename Walk>
	void snd_ambient_element::walk(Walk, SndAmbientElement&)
	{
	}

	template class walked_asset<snd_ambient_element, SndAmbientElement, ASSET_TYPE_SNDAMBIENTELEMENT>;

	template <typename Walk>
	void snd_ambient::walk(Walk walk, SndAmbient& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				walk.asset(ASSET_TYPE_SNDAMBIENTELEMENT, entries[i].element);
			}
		}
	}

	template class walked_asset<snd_ambient, SndAmbient, ASSET_TYPE_SNDAMBIENT>;

	template <typename Walk>
	void snd_occlusion_setting::walk(Walk, SndOcclusionSetting&)
	{
	}

	template class walked_asset<snd_occlusion_setting, SndOcclusionSetting, ASSET_TYPE_SNDOCCLUSIONSETTING>;

	template <typename Walk>
	void footstep_sfx_override::walk(Walk walk, FootstepSfxOverride& asset)
	{
		for (auto& set : asset.sets)
		{
			if (const auto value = walk.array(set, 1, 7))
			{
				for (auto& entry : value->entries)
				{
					walk.array(entry, 1, 7);
				}
			}
		}
	}

	template class walked_asset<footstep_sfx_override, FootstepSfxOverride, ASSET_TYPE_FOOTSTEPSFXOVERRIDE>;

	template <typename Walk>
	void vision_set::walk(Walk walk, VisionSet& asset)
	{
		walk.array(asset.data, asset.dataSize + 1, 0);
	}

	template class walked_asset<vision_set, VisionSet, ASSET_TYPE_VISIONSET>;

	template <typename Walk>
	void weather_wind::walk(Walk, WeatherWind&)
	{
	}

	template class walked_asset<weather_wind, WeatherWind, ASSET_TYPE_WEATHERWIND>;

	template <typename Walk>
	void weather::walk(Walk walk, WeatherDef& asset) // sub_28BF230
	{
		walk_keyed_curve(walk, asset.curve);
		walk.asset(ASSET_TYPE_WEATHERWIND, asset.wind);
		walk.asset(ASSET_TYPE_VFX, asset.vfx0);
		walk.asset(ASSET_TYPE_VFX, asset.vfx1);
		walk.asset(ASSET_TYPE_VOLUMETRICHEIGHTMAP, asset.heightmap);
		walk.asset(ASSET_TYPE_WEATHERSOUNDTHRESHOLDS, asset.soundThresholds);
	}

	template class walked_asset<weather, WeatherDef, ASSET_TYPE_WEATHER>;

	namespace
	{
		template <typename Walk>
		void walk_weather_state_grid(Walk& walk, WeatherStateGrid& grid) // sub_28BFB70
		{
			const auto count = grid.numCells;
			walk.array(grid.unknown18, count, 3);
			walk.array(grid.unknown20, count, 0);
			walk.array(grid.unknown28, count, 3);
			walk.push_stream(XFILE_BLOCK_UNKNOWN_13);
			walk.keyed(grid.unknown30, grid.numUnknown30, 3);
			walk.pop_stream();
			walk.push_stream(XFILE_BLOCK_UNKNOWN_13);
			walk.keyed(grid.unknown38, grid.numUnknown38, 3);
			walk.pop_stream();
			walk.array(grid.unknown40, count, 3);
			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(grid.unknown50, grid.numUnknown50, 3);
			walk.pop_stream();
			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(grid.unknown58, count, 3);
			walk.pop_stream();
			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(grid.unknown60, count, 3);
			walk.pop_stream();
			walk.push_stream(XFILE_BLOCK_UNKNOWN_13);
			walk.keyed(grid.unknown68, grid.unknown68Size, 3);
			walk.pop_stream();

			if (const auto weathers = walk.keyed(grid.weathers, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.asset(ASSET_TYPE_WEATHER, weathers[i]);
				}
			}

			if (const auto blob = walk.array(grid.blob, 1, 7)) // sub_28A8CD0
			{
				walk.keyed(blob->data, blob->dataSize, 63);
				walk.keyed(blob->unknown8, blob->numUnknown8, 3);
			}

			walk.keyed(grid.unknown88, count, 3);
			if (const auto fields = walk.keyed(grid.vectorFields, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.asset(ASSET_TYPE_VECTORFIELD, fields[i]);
				}
			}

			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(grid.unknown98, grid.numUnknown50, 3);
			walk.pop_stream();
			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(grid.unknownA0, count, 1);
			walk.pop_stream();
		}
	}

	template <typename Walk>
	void weather_state::walk(Walk walk, WeatherStateDef& asset) // sub_28C08E0
	{
		walk.keyed(asset.unknown10, asset.numUnknown10, 7);
		if (const auto entries = walk.keyed(asset.entries, asset.numEntries, 3))
		{
			for (auto i = 0u; i < asset.numEntries; i++)
			{
				walk.script_string(entries[i].name);
			}
		}

		walk_keyed_curve(walk, asset.curve);
		walk_weather_state_grid(walk, asset.grid);

		if (const auto layers = walk.keyed(asset.layers, asset.numLayers, 7))
		{
			for (auto i = 0u; i < asset.numLayers; i++)
			{
				walk.keyed(layers[i].unknown10, layers[i].numUnknown10, 7);
			}
		}

		walk.keyed(asset.unknown110, asset.numUnknown110, 7);
		walk.keyed(asset.unknown118, asset.numUnknown110, 0);
	}

	template class walked_asset<weather_state, WeatherStateDef, ASSET_TYPE_WEATHERSTATE>;

	template <typename Walk>
	void weather_map::walk(Walk walk, WeatherMapDef& asset) // sub_28C0200
	{
		for (auto& mapping : asset.surfaceTypeMappings)
		{
			walk.asset(ASSET_TYPE_WEATHERSURFACETYPEMAPPING, mapping);
		}

		if (const auto states = walk.array(asset.states, asset.numStates, 7))
		{
			for (auto i = 0u; i < asset.numStates; i++)
			{
				walk.asset(ASSET_TYPE_WEATHERSTATE, states[i]);
			}
		}

		walk.array(asset.unknown50, asset.numStates, 3);
		walk.asset(ASSET_TYPE_WEATHERENVIRONMENTSFXPACKAGE, asset.environmentSfxPackage);
		walk.asset(ASSET_TYPE_WEATHERDISTANTSFXPACKAGE, asset.distantSfxPackage);
		for (auto& table : asset.impactSfxTables)
		{
			walk.asset(ASSET_TYPE_WEATHERIMPACTSFXTABLE, table);
		}
	}

	template class walked_asset<weather_map, WeatherMapDef, ASSET_TYPE_WEATHERMAP>;

	template <typename Walk>
	void snd_acoustics::walk(Walk walk, SndAcoustics& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				auto& entry = entries[i];
				walk.array(entry.data, entry.dataSize, 0);
				walk.array(entry.probes, entry.probeCount, 15);

				walk_load_def_set(walk, entry.loadDefs);
				walk_resident_load_def(walk, entry.loadDef);
			}
		}

		walk.asset(ASSET_TYPE_SNDACOUSTICS, asset.parent); // sub_28A1D60
		walk_keyed_curve(walk, asset.curve0);
		walk_keyed_curve(walk, asset.curve1);
		walk_keyed_curve(walk, asset.curve2);
	}

	template class walked_asset<snd_acoustics, SndAcoustics, ASSET_TYPE_SNDACOUSTICS>;

	template <typename Walk>
	void weather_surface_type_mapping::walk(Walk walk, WeatherSurfaceTypeMapping& asset)
	{
		walk_keyed_curve(walk, asset.curve);
	}

	template class walked_asset<weather_surface_type_mapping, WeatherSurfaceTypeMapping, ASSET_TYPE_WEATHERSURFACETYPEMAPPING>;

	template <typename Walk>
	void snd_futz::walk(Walk walk, SndFutz& asset)
	{
		walk.asset(ASSET_TYPE_SOUNDSPEAKERMAP, asset.speakerMap); // sub_28A7DE0
	}

	template <typename Walk>
	void sound_cone::walk(Walk, SoundCone&)
	{
	}

	template class walked_asset<snd_futz, SndFutz, ASSET_TYPE_SNDFUTZ>;
	template class walked_asset<sound_cone, SoundCone, ASSET_TYPE_SOUNDCONE>;

	template <typename Walk>
	void weather_environment_sfx_package::walk(Walk walk, WeatherEnvironmentSfxPackage& asset)
	{
		walk.asset(ASSET_TYPE_WEATHERSOUNDTHRESHOLDS, asset.thresholds); // sub_28C07A0
	}

	template <typename Walk>
	void weather_sound_thresholds::walk(Walk, WeatherSoundThresholds&)
	{
	}

	template class walked_asset<weather_environment_sfx_package, WeatherEnvironmentSfxPackage, ASSET_TYPE_WEATHERENVIRONMENTSFXPACKAGE>;
	template class walked_asset<weather_sound_thresholds, WeatherSoundThresholds, ASSET_TYPE_WEATHERSOUNDTHRESHOLDS>;
}
