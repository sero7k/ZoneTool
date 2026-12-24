#include <std_include.hpp>
#include "lighting.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_lighting_unknown18_unknown_ea0_unknown70_unknown58(zone_reader& reader, LightingUnknown18UnknownEA0Unknown70Unknown58& value)
		{
			reader.read_array(value.unknown18, 1, value.unknown18Count);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown20);
		}

		void read_lighting_unknown18_unknown_ea0_unknown70(zone_reader& reader, LightingUnknown18UnknownEA0Unknown70& value)
		{
			reader.read_asset(ASSET_TYPE_STREAMKEY, value.unknown0);
			reader.read_array(value.unknown8, 3, value.unknown8Count);
			reader.read_array(value.unknown10, 3, value.unknown8Count);
			if (const auto unknown58 = reader.read_array(value.unknown58, 7))
			{
				read_lighting_unknown18_unknown_ea0_unknown70_unknown58(reader, *unknown58);
			}
			if (const auto unknown60 = reader.read_array(value.unknown60, 15))
			{
				read_gfx_buffer(reader, *unknown60);
			}
			if (const auto unknown68 = reader.read_array(value.unknown68, 7))
			{
				read_lighting_unknown18_unknown_ea0_unknown70_unknown58(reader, *unknown68);
			}
		}

		void read_lighting_unknown18_unknown10_e0_unknown20(zone_reader& reader, LightingUnknown18Unknown10E0Unknown20& value)
		{
			reader.read_array(value.unknown8, 0, value.unknown8Count);
			reader.read_array(value.unknown18, 3, value.unknown18Count);
			reader.read_array(value.unknown28, 3, value.unknown28Count);
		}

		void read_lighting_unknown18_unknown1240_unknown18(zone_reader& reader, LightingUnknown18Unknown1240Unknown18& value)
		{
			reader.push_stream(value.streaming ? XFILE_BLOCK_STREAMER : XFILE_BLOCK_PHYSICAL);
			reader.read_array(value.unknown40, value.streaming ? 0xFFFF : 0x7FFF, value.unknown40Count);
			reader.pop_stream();
		}

		void read_lighting_unknown18_unknown1240(zone_reader& reader, LightingUnknown18Unknown1240& value)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown0);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown8);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown10);
			if (const auto unknown18 = reader.read_array(value.unknown18, 7))
			{
				read_lighting_unknown18_unknown1240_unknown18(reader, *unknown18);
			}
			reader.read_array(value.unknown28, 1, value.unknown28Count);
		}

		void read_lighting_unknown18_unknown1308(zone_reader& reader, LightingUnknown18Unknown1308& value)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, value.unknown0);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown18);
			reader.read_asset(ASSET_TYPE_KLF, value.unknown20);
		}

		void read_lighting_unknown18_unknown13_a8(zone_reader& reader, LightingUnknown18Unknown13A8& value)
		{
			const auto unknown8 = reader.read_array(value.unknown8, 7, value.unknown8Count);
			for (auto i = 0ull; unknown8 && i < value.unknown8Count; i++)
			{
				reader.read_array(unknown8[i].unknown38, 1, unknown8[i].unknown38Count * unknown8[i].unknown2E * unknown8[i].unknown2C);

				const auto unknown40 = reader.read_array(unknown8[i].unknown40, 7, unknown8[i].unknown40Count);
				for (auto j = 0ull; unknown40 && j < unknown8[i].unknown40Count; j++)
				{
					reader.read_array(unknown40[j].unknown40, 3, unknown40[j].unknown40Count);
				}
			}

			reader.read_array(value.unknown30, 3, value.unknown30Count * value.unknown30Count);
			reader.read_array(value.unknown38, 3, value.unknown38Count);
		}

		void read_lighting_unknown18(zone_reader& reader, LightingUnknown18& value)
		{
			for (auto& entry : value.unknownEA0)
			{
				if (const auto unknown70 = reader.read_array(entry.unknown70, 15))
				{
					read_lighting_unknown18_unknown_ea0_unknown70(reader, *unknown70);
				}
			}
			reader.read_array(value.unknown10A8, 1, value.unknown10A8Count);
			for (auto& entry : value.unknown10E0)
			{
				reader.read_array(entry.unknown10, 15, entry.unknown10Count + 1);
				reader.read_array(entry.unknown18, 15, entry.unknown18Count);
				read_lighting_unknown18_unknown10_e0_unknown20(reader, entry.unknown20);
				reader.read_asset_array(ASSET_TYPE_IMAGE, entry.unknown8, entry.unknown8Count);
			}
			for (auto& entry : value.unknown1240)
			{
				read_lighting_unknown18_unknown1240(reader, entry);
			}
			for (auto& entry : value.unknown1308)
			{
				read_lighting_unknown18_unknown1308(reader, entry);
			}
			for (auto& entry : value.unknown13A8)
			{
				read_lighting_unknown18_unknown13_a8(reader, entry);
			}
			read_lighting_unknown18_unknown10_e0_unknown20(reader, value.unknown10B0);
		}

		void read_lighting_unknown30(zone_reader& reader, LightingUnknown30& value)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown0);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown8);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown10);
		}

		void read_lighting_unknown_f8(zone_reader& reader, LightingUnknownF8& value)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown50);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown58);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown60);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown68);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown70);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown78);
		}

		void read_lighting_unknown178(zone_reader& reader, LightingUnknown178& value)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown0);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown8);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown10);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown18);
		}
	}

	void lighting::read(zone_reader& reader, Lighting* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 15, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			read_lighting_unknown18(reader, unknown18[i]);
		}

		reader.read_array(asset->unknown28, 3, asset->unknown28Count);
		for (auto& entry : asset->unknown30)
		{
			read_lighting_unknown30(reader, entry);
		}

		const auto unknown98 = reader.read_array(asset->unknown98, 15, asset->unknown98Count);
		for (auto i = 0ull; unknown98 && i < asset->unknown98Count; i++)
		{
			for (auto& entry : unknown98[i].unknown10)
			{
				if (const auto unknown60 = reader.read_array(entry.unknown60, 15))
				{
					read_lighting_unknown18_unknown_ea0_unknown70(reader, *unknown60);
				}
			}
		}

		reader.read_array(asset->unknownA8, 3, asset->unknownA8Count);
		reader.read_array(asset->unknownB8, 3, asset->unknownB8Count);
		reader.read_array(asset->unknownC8, 3, asset->unknownC8Count);
		reader.read_array(asset->unknownD8, 15, asset->unknownD8Count);
		reader.read_array(asset->unknownE8, 3, asset->unknownE8Count);

		const auto unknown_f8 = reader.read_array(asset->unknownF8, 7, asset->unknownF8Count);
		for (auto i = 0ull; unknown_f8 && i < asset->unknownF8Count; i++)
		{
			read_lighting_unknown_f8(reader, unknown_f8[i]);
		}

		reader.read_array(asset->unknown108, 3, asset->unknown108Count);

		const auto unknown118 = reader.read_array(asset->unknown118, 7, asset->unknown118Count);
		for (auto i = 0ull; unknown118 && i < asset->unknown118Count; i++)
		{
			reader.read_array(unknown118[i].unknown30, 3, unknown118[i].unknown30Count);
		}

		reader.read_array(asset->unknown128, 3, asset->unknown128Count);
		reader.read_array(asset->unknown138, 15, asset->unknown138Count);
		reader.read_array(asset->unknown160, 15, asset->unknown160Count);
		reader.read_array(asset->unknown170, 3, asset->unknown170Count);
		read_lighting_unknown178(reader, asset->unknown178);
	}
}
