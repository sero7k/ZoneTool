#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class world_event_data : public walked_asset<world_event_data, WorldEventData, ASSET_TYPE_WORLD_EVENT_DATA>
	{
	public:
		static constexpr auto folder = "worldeventdata";
		static constexpr auto extension = ".worldeventdatab";

		template <typename Walk>
		static void walk(Walk walk, WorldEventData& asset);
	};

	extern template class walked_asset<world_event_data, WorldEventData, ASSET_TYPE_WORLD_EVENT_DATA>;

	class snd_filter : public walked_asset<snd_filter, SndFilter, ASSET_TYPE_SNDFILTER>
	{
	public:
		static constexpr auto folder = "sndfilter";
		static constexpr auto extension = ".sndfilterb";

		template <typename Walk>
		static void walk(Walk walk, SndFilter& asset);
	};

	extern template class walked_asset<snd_filter, SndFilter, ASSET_TYPE_SNDFILTER>;

	class snd_adsr : public walked_asset<snd_adsr, SndAdsr, ASSET_TYPE_SNDADSR>
	{
	public:
		static constexpr auto folder = "sndadsr";
		static constexpr auto extension = ".sndadsrb";

		template <typename Walk>
		static void walk(Walk walk, SndAdsr& asset);
	};

	extern template class walked_asset<snd_adsr, SndAdsr, ASSET_TYPE_SNDADSR>;

	class snd_breath_state : public walked_asset<snd_breath_state, SndBreathState, ASSET_TYPE_SNDBREATHSTATE>
	{
	public:
		static constexpr auto folder = "sndbreathstate";
		static constexpr auto extension = ".sndbreathstateb";

		template <typename Walk>
		static void walk(Walk walk, SndBreathState& asset);
	};

	extern template class walked_asset<snd_breath_state, SndBreathState, ASSET_TYPE_SNDBREATHSTATE>;

	class snd_reverb : public walked_asset<snd_reverb, SndReverb, ASSET_TYPE_SNDREVERB>
	{
	public:
		static constexpr auto folder = "sndreverb";
		static constexpr auto extension = ".sndreverbb";

		template <typename Walk>
		static void walk(Walk walk, SndReverb& asset);
	};

	extern template class walked_asset<snd_reverb, SndReverb, ASSET_TYPE_SNDREVERB>;

	class snd_occlusion : public walked_asset<snd_occlusion, SndOcclusion, ASSET_TYPE_SNDOCCLUSION>
	{
	public:
		static constexpr auto folder = "sndocclusion";
		static constexpr auto extension = ".sndocclusionb";

		template <typename Walk>
		static void walk(Walk walk, SndOcclusion& asset);
	};

	extern template class walked_asset<snd_occlusion, SndOcclusion, ASSET_TYPE_SNDOCCLUSION>;

	class snd_adsr_zone : public walked_asset<snd_adsr_zone, SndAdsrZone, ASSET_TYPE_SNDADSRZONE>
	{
	public:
		static constexpr auto folder = "sndadsrzone";
		static constexpr auto extension = ".sndadsrzoneb";

		template <typename Walk>
		static void walk(Walk walk, SndAdsrZone& asset);
	};

	extern template class walked_asset<snd_adsr_zone, SndAdsrZone, ASSET_TYPE_SNDADSRZONE>;

	class snd_ambient_element : public walked_asset<snd_ambient_element, SndAmbientElement, ASSET_TYPE_SNDAMBIENTELEMENT>
	{
	public:
		static constexpr auto folder = "sndambientelement";
		static constexpr auto extension = ".sndambientelementb";

		template <typename Walk>
		static void walk(Walk walk, SndAmbientElement& asset);
	};

	extern template class walked_asset<snd_ambient_element, SndAmbientElement, ASSET_TYPE_SNDAMBIENTELEMENT>;

	class snd_ambient : public walked_asset<snd_ambient, SndAmbient, ASSET_TYPE_SNDAMBIENT>
	{
	public:
		static constexpr auto folder = "sndambient";
		static constexpr auto extension = ".sndambientb";

		template <typename Walk>
		static void walk(Walk walk, SndAmbient& asset);
	};

	extern template class walked_asset<snd_ambient, SndAmbient, ASSET_TYPE_SNDAMBIENT>;

	class snd_occlusion_setting : public walked_asset<snd_occlusion_setting, SndOcclusionSetting, ASSET_TYPE_SNDOCCLUSIONSETTING>
	{
	public:
		static constexpr auto folder = "sndocclusionsetting";
		static constexpr auto extension = ".sndocclusionsettingb";

		template <typename Walk>
		static void walk(Walk walk, SndOcclusionSetting& asset);
	};

	extern template class walked_asset<snd_occlusion_setting, SndOcclusionSetting, ASSET_TYPE_SNDOCCLUSIONSETTING>;

	class footstep_sfx_override : public walked_asset<footstep_sfx_override, FootstepSfxOverride, ASSET_TYPE_FOOTSTEPSFXOVERRIDE>
	{
	public:
		static constexpr auto folder = "footstepsfxoverride";
		static constexpr auto extension = ".footstepsfxoverrideb";

		template <typename Walk>
		static void walk(Walk walk, FootstepSfxOverride& asset);
	};

	extern template class walked_asset<footstep_sfx_override, FootstepSfxOverride, ASSET_TYPE_FOOTSTEPSFXOVERRIDE>;

	class vision_set : public walked_asset<vision_set, VisionSet, ASSET_TYPE_VISIONSET>
	{
	public:
		static constexpr auto folder = "visionset";
		static constexpr auto extension = ".visionsetb";

		template <typename Walk>
		static void walk(Walk walk, VisionSet& asset);
	};

	extern template class walked_asset<vision_set, VisionSet, ASSET_TYPE_VISIONSET>;

	class weather_wind : public walked_asset<weather_wind, WeatherWind, ASSET_TYPE_WEATHERWIND>
	{
	public:
		static constexpr auto folder = "weatherwind";
		static constexpr auto extension = ".weatherwindb";

		template <typename Walk>
		static void walk(Walk walk, WeatherWind& asset);
	};

	extern template class walked_asset<weather_wind, WeatherWind, ASSET_TYPE_WEATHERWIND>;

	class weather_settings : public walked_asset<weather_settings, WeatherSettings, ASSET_TYPE_WEATHERSETTINGS>
	{
	public:
		static constexpr auto folder = "weathersettings";
		static constexpr auto extension = ".weathersettingsb";

		template <typename Walk>
		static void walk(Walk walk, WeatherSettings& asset);
	};

	extern template class walked_asset<weather_settings, WeatherSettings, ASSET_TYPE_WEATHERSETTINGS>;

	class weather : public walked_asset<weather, WeatherDef, ASSET_TYPE_WEATHER>
	{
	public:
		static constexpr auto folder = "weather";
		static constexpr auto extension = ".weatherb";

		template <typename Walk>
		static void walk(Walk walk, WeatherDef& asset);
	};

	extern template class walked_asset<weather, WeatherDef, ASSET_TYPE_WEATHER>;

	class weather_state : public walked_asset<weather_state, WeatherStateDef, ASSET_TYPE_WEATHERSTATE>
	{
	public:
		static constexpr auto folder = "weatherstate";
		static constexpr auto extension = ".weatherstateb";

		template <typename Walk>
		static void walk(Walk walk, WeatherStateDef& asset);
	};

	extern template class walked_asset<weather_state, WeatherStateDef, ASSET_TYPE_WEATHERSTATE>;

	class weather_map : public walked_asset<weather_map, WeatherMapDef, ASSET_TYPE_WEATHERMAP>
	{
	public:
		static constexpr auto folder = "weathermap";
		static constexpr auto extension = ".weathermapb";

		template <typename Walk>
		static void walk(Walk walk, WeatherMapDef& asset);
	};

	extern template class walked_asset<weather_map, WeatherMapDef, ASSET_TYPE_WEATHERMAP>;

	class snd_acoustics : public walked_asset<snd_acoustics, SndAcoustics, ASSET_TYPE_SNDACOUSTICS>
	{
	public:
		static constexpr auto folder = "sndacoustics";
		static constexpr auto extension = ".sndacousticsb";

		template <typename Walk>
		static void walk(Walk walk, SndAcoustics& asset);
	};

	extern template class walked_asset<snd_acoustics, SndAcoustics, ASSET_TYPE_SNDACOUSTICS>;

	class weather_surface_type_mapping : public walked_asset<weather_surface_type_mapping, WeatherSurfaceTypeMapping, ASSET_TYPE_WEATHERSURFACETYPEMAPPING>
	{
	public:
		static constexpr auto folder = "weathersurfacetypemapping";
		static constexpr auto extension = ".weathersurfacetypemappingb";

		template <typename Walk>
		static void walk(Walk walk, WeatherSurfaceTypeMapping& asset);
	};

	extern template class walked_asset<weather_surface_type_mapping, WeatherSurfaceTypeMapping, ASSET_TYPE_WEATHERSURFACETYPEMAPPING>;

	class snd_futz : public walked_asset<snd_futz, SndFutz, ASSET_TYPE_SNDFUTZ>
	{
	public:
		static constexpr auto folder = "sndfutz";
		static constexpr auto extension = ".sndfutzb";

		template <typename Walk>
		static void walk(Walk walk, SndFutz& asset);
	};

	class sound_cone : public walked_asset<sound_cone, SoundCone, ASSET_TYPE_SOUNDCONE>
	{
	public:
		static constexpr auto folder = "soundcone";
		static constexpr auto extension = ".soundconeb";

		template <typename Walk>
		static void walk(Walk walk, SoundCone& asset);
	};

	extern template class walked_asset<snd_futz, SndFutz, ASSET_TYPE_SNDFUTZ>;
	extern template class walked_asset<sound_cone, SoundCone, ASSET_TYPE_SOUNDCONE>;

	class weather_environment_sfx_package : public walked_asset<weather_environment_sfx_package, WeatherEnvironmentSfxPackage, ASSET_TYPE_WEATHERENVIRONMENTSFXPACKAGE>
	{
	public:
		static constexpr auto folder = "weatherenvironmentsfxpackage";
		static constexpr auto extension = ".weatherenvironmentsfxpackageb";

		template <typename Walk>
		static void walk(Walk walk, WeatherEnvironmentSfxPackage& asset);
	};

	class weather_sound_thresholds : public walked_asset<weather_sound_thresholds, WeatherSoundThresholds, ASSET_TYPE_WEATHERSOUNDTHRESHOLDS>
	{
	public:
		static constexpr auto folder = "weathersoundthresholds";
		static constexpr auto extension = ".weathersoundthresholdsb";

		template <typename Walk>
		static void walk(Walk walk, WeatherSoundThresholds& asset);
	};

	extern template class walked_asset<weather_environment_sfx_package, WeatherEnvironmentSfxPackage, ASSET_TYPE_WEATHERENVIRONMENTSFXPACKAGE>;
	extern template class walked_asset<weather_sound_thresholds, WeatherSoundThresholds, ASSET_TYPE_WEATHERSOUNDTHRESHOLDS>;
}
