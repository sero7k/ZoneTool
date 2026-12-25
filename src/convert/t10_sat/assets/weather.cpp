#include <std_include.hpp>
#include "weather.hpp"

namespace zonetool::t10::converter::sat::weather
{
	namespace
	{
		void convert_grid(const WeatherStateGrid& source, target::WeatherStateGrid& result, utils::memory::allocator& allocator)
		{
			const auto count = source.numCells;
			copy_field(result.unknown0, source.unknown0);
			result.numCells = count;
			result.numUnknown60 = source.numUnknown50;
			result.numUnknown40 = source.numUnknown30;
			result.numUnknown48 = source.numUnknown38;
			result.unknown78Size = source.unknown68Size;
			copy_field(result.unknown14, source.unknown14);
			result.unknown18 = allocator.allocate_array<char[0x10]>(count);
			result.unknown20 = source.unknown18;
			result.unknown28 = source.unknown20;
			result.unknown30 = allocator.allocate_array<unsigned int>(count);
			result.unknown38 = source.unknown28;
			result.unknown40 = source.unknown30;
			result.unknown48 = source.unknown38;
			result.unknown50 = allocator.allocate_array<unsigned char>(count);
			std::memset(result.unknown50, 0xFF, count);
			result.unknown60 = source.unknown50;
			result.unknown68 = source.unknown58;
			result.unknown70 = source.unknown60;
			result.unknown78 = source.unknown68;
			result.weathers = reference<target::WeatherDef>(source.weathers);
			result.blob = same_layout<target::WeatherStateGridBlob>(source.blob);
			result.unknown98 = source.unknown88;
			result.vectorFields = reference<target::VectorField>(source.vectorFields);
			result.unknownA8 = source.unknown98;
			result.unknownB0 = source.unknownA0;
		}
	}

	void dump(WeatherDef* asset)
	{
		target::WeatherDef result{};
		copy_field(result.name, asset->name);
		copy_field(result.unknown8, asset->unknown8);
		copy_field(result.curve, asset->curve);
		result.wind = reference<target::WeatherWind>(asset->wind);
		copy_field(result.unknown70, asset->unknown70);
		result.vfx0 = reference<target::ParticleSystemDef>(asset->vfx0);
		result.vfx1 = reference<target::ParticleSystemDef>(asset->vfx1);
		result.heightmap = reference<target::VolumetricHeightmap>(asset->heightmap);
		copy_field(result.unknown90, asset->unknown90);
		result.soundThresholds = reference<target::WeatherSoundThresholds>(asset->soundThresholds);
		copy_field(result.unknownA0, asset->unknownA0);
		dump_target<target::weather>(target::ASSET_TYPE_WEATHER, &result);
	}

	void dump(WeatherStateDef* asset)
	{
		utils::memory::allocator allocator;
		target::WeatherStateDef result{};
		copy_field(result.name, asset->name);
		result.numUnknown10 = asset->numUnknown10;
		result.unknown10 = asset->unknown10;
		result.numEntries = asset->numEntries;
		result.entries = same_layout<target::WeatherStateEntry>(asset->entries);
		std::memcpy(result.unknown28, asset->unknown28, sizeof(asset->unknown28));
		result.numUnknown158 = asset->numUnknown110;
		std::memcpy(result.unknown2E, asset->unknown2D, sizeof(asset->unknown2D));
		result.cycleDuration = asset->cycleDuration;
		result.unknown3C = asset->unknown38;
		result.unknown40 = asset->unknown3C;
		copy_field(result.curve, asset->curve);
		copy_field(result.unknown58, asset->unknown50);
		convert_grid(asset->grid, result.grid, allocator);
		result.numLayers = asset->numLayers;
		result.layers = same_layout<target::WeatherStateLayer>(asset->layers);
		result.unknown158 = asset->unknown110;
		result.unknown160 = asset->unknown118;
		result.unknown174[0] = -2.45f;
		result.unknown174[1] = 0.25f;
		result.unknown174[2] = 1.0f;
		dump_target<target::weather_state>(target::ASSET_TYPE_WEATHERSTATE, &result);
	}

	void dump(WeatherMapDef* asset)
	{
		utils::memory::allocator allocator;
		target::WeatherMapDef result{};
		copy_field(result.name, asset->name);
		result.unknown8 = 1;
		result.numStates = asset->numStates;
		result.unknown10 = 0x40;
		result.unknown14 = asset->unknownC;
		result.states = reference<target::WeatherStateDef>(asset->states);
		result.unknown28 = asset->unknown50;
		result.environmentSfxPackage = reference<target::WeatherEnvironmentSfxPackage>(asset->environmentSfxPackage);
		copy_field(result.distantSfxPackage, asset->distantSfxPackage);
		copy_field(result.impactSfxTables, asset->impactSfxTables);
		result.settings = name_reference<target::WeatherSettings>(0x2D234F2372084A4C, allocator);
		copy_field(result.unknown68, asset->unknown88);
		copy_field(result.unknown98, asset->unknownA0);
		dump_target<target::weather_map>(target::ASSET_TYPE_WEATHERMAP, &result);
	}
}
