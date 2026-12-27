#include <std_include.hpp>
#include "sound_misc.hpp"

namespace zonetool::t10::converter::sat::sound_misc
{
	namespace
	{
		void convert_table_entry(const SndTableEntry& source, target::SndTableEntry& result)
		{
			result.zone.value = source.zone.value;
			copy_field(result.unknown8, source.unknown8);
			copy_field(result.unknown30, source.unknown28);
			for (auto i = 0u; i < std::size(source.ambients); i++)
			{
				result.ambients[i] = reference<target::SndAmbient>(source.ambients[i]);
			}

			result.reverb = reference<target::SndReverb>(source.reverb);
			result.occlusion = reference<target::SndOcclusion>(source.occlusion);
			result.filter = reference<target::SndFilter>(source.filter);
			result.breathState = reference<target::SndBreathState>(source.breathState);
			result.fullOcclusion = reinterpret_cast<target::SndFullOcclusion*>(source.fullOcclusion);
			result.zoneWeather = reinterpret_cast<target::SndZoneWeather*>(source.zoneWeather);
		}

		std::uint64_t find_default_zone()
		{
			const SndTable* smallest = nullptr;
			db_enum_assets(ASSET_TYPE_SNDTABLE, [&](void* header)
			{
				const auto* table = static_cast<const SndTable*>(header);
				if (table->entryCount && (!smallest || table->entryCount < smallest->entryCount))
				{
					smallest = table;
				}
			});

			return smallest ? smallest->entries->zone.value : 0;
		}

		void build_linear_curve(target::KeyedCurve& result, const std::initializer_list<float> values, utils::memory::allocator& allocator)
		{
			constexpr auto value_size = static_cast<std::uint32_t>(sizeof(float[2]));
			const auto count = values.size() / 2;
			result.keys = allocator.allocate_array<target::KeyedCurveKey>(6);
			result.keyCount = 6;
			if (!count)
			{
				return;
			}

			auto& key = result.keys[0];
			key.unknown0 = allocator.allocate_array<std::uint64_t>(count);
			key.unknown0Count = static_cast<unsigned char>(count);
			key.unknown10Size = static_cast<unsigned int>(values.size() * sizeof(float));
			key.unknown10 = reinterpret_cast<char*>(allocator.allocate_array<float>(values.size()));
			std::memcpy(key.unknown10, values.begin(), key.unknown10Size);
			for (std::size_t i = 0; i < count; i++)
			{
				key.unknown0[i] = i * value_size | 1ull << 32;
			}
		}

		void convert_acoustics_entry(const SndAcousticsEntry& source, target::SndAcousticsEntry& result, utils::memory::allocator& allocator)
		{
			result.zone.value = find_default_zone();
			copy_field(result.loadDefs, source.loadDefs);
			copy_field(result.loadDef, source.loadDef);
			result.data = source.data;
			result.dataSize = source.dataSize;
			result.probeCount = source.probeCount;
			result.probes = convert_array<target::SndAcousticsProbe>(source.probes, source.probeCount, allocator, [](const SndAcousticsProbe& from, target::SndAcousticsProbe& to)
			{
				copy_field(to.origin, from.origin);
			});

			if (source.dataSize >= sizeof(result.dataMagic) + sizeof(result.dataHash))
			{
				std::memcpy(&result.dataMagic, source.data, sizeof(result.dataMagic));
				std::memcpy(&result.dataHash, source.data + sizeof(result.dataMagic), sizeof(result.dataHash));
			}

			result.unknown8C = 0xFFFF;
		}
	}

	void dump(SndTable* asset)
	{
		utils::memory::allocator allocator;
		target::SndTable result{};
		result.name.value = asset->name.value;
		result.entries = convert_array<target::SndTableEntry>(asset->entries, asset->entryCount, allocator, convert_table_entry);
		result.entryCount = asset->entryCount;
		dump_target<target::snd_table>(target::ASSET_TYPE_SNDTABLE, &result);
	}

	void dump(SndReverb* asset)
	{
		target::SndReverb result{};
		result.name.value = asset->name.value;
		result.preset.value = asset->preset.value;
		copy_field(result.unknown10, asset->unknown10);

		const float defaults[] = {1.0f, 1.1f, 0.5f, 0.2f};
		std::memcpy(result.unknown30, defaults, sizeof(defaults));
		std::memcpy(&result.unknown30[4], asset->unknown1C, sizeof(asset->unknown1C));
		result.unknown30[9] = 1.0f;
		dump_target<target::snd_reverb>(target::ASSET_TYPE_SNDREVERB, &result);
	}

	void dump(SndAmbient* asset)
	{
		dump_target<target::snd_ambient>(target::ASSET_TYPE_SNDAMBIENT, same_layout<target::SndAmbient>(asset));
	}

	void dump(SndAmbientElement* asset)
	{
		target::SndAmbientElement result{};
		result.name.value = asset->name.value;
		std::memcpy(result.unknown8, asset->unknown8, sizeof(asset->unknown8));
		dump_target<target::snd_ambient_element>(target::ASSET_TYPE_SNDAMBIENTELEMENT, &result);
	}

	void dump(SndBreathState* asset)
	{
		utils::memory::allocator allocator;
		target::SndBreathState result{};
		result.name.value = asset->name.value;
		result.entries = convert_array<target::SndBreathStateEntry>(asset->entries, asset->entryCount, allocator, [](const SndBreathStateEntry& from, target::SndBreathStateEntry& to)
		{
			std::memcpy(to.unknown0, from.unknown0, sizeof(from.unknown0));
		});
		result.entryCount = asset->entryCount;
		dump_target<target::snd_breath_state>(target::ASSET_TYPE_SNDBREATHSTATE, &result);
	}

	void dump(SndReverbPreset* asset)
	{
		dump_target<target::reverb_preset>(target::ASSET_TYPE_REVERBPRESET, same_layout<target::SndReverbPreset>(asset));
	}

	void dump(SndAcoustics* asset)
	{
		utils::memory::allocator allocator;
		target::SndAcoustics result{};
		result.name.value = asset->name.value;
		result.entries = convert_array<target::SndAcousticsEntry>(asset->entries, asset->entryCount, allocator, [&](const SndAcousticsEntry& from, target::SndAcousticsEntry& to)
		{
			convert_acoustics_entry(from, to, allocator);
		});
		result.entryCount = asset->entryCount;
		result.parent = reference<target::SndAcoustics>(asset->parent);

		copy_field(result.curves[0], asset->curve0);
		copy_field(result.curves[1], asset->curve1);
		copy_field(result.curves[2], asset->curve2);
		build_linear_curve(result.curves[3], {}, allocator);
		copy_field(result.unknown60[0], asset->curve0);
		build_linear_curve(result.unknown60[1], {0.0f, 1.0f, 1.0f, 0.5f}, allocator);

		const float gains[] = {asset->unknown20[1], asset->unknown20[2], -10.0f, -10.0f, 4.0f, 0.5f, -60.0f};
		copy_field(result.unknown84, gains);
		const unsigned int limits[] = {asset->unknown3C[1], asset->unknown3C[2], asset->unknown3C[5]};
		copy_field(result.unknownA0, limits);
		const float distances[] = {asset->unknown58[0], asset->unknown58[1], asset->unknown58[3], 0.2f, 60.0f, 0.0f, 30.0f, 10.0f, 2.0f, 1.0f, 125.0f, 0.0f, 1.0f, 0.0f};
		copy_field(result.unknownAC, distances);
		const unsigned char flags[] = {8, 0, 0x14, 0x20, 0, 0, 0, 1, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1};
		std::memcpy(result.unknownE4, flags, sizeof(flags));
		dump_target<target::snd_acoustics>(target::ASSET_TYPE_SNDACOUSTICS, &result);
	}
}
