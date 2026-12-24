#include <std_include.hpp>
#include "cinematic.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_highlight_reel_info_defines_unknown18(zone_reader& reader, HighlightReelInfoDefinesUnknown18& value)
		{
			const auto unknown90 = reader.read_array(value.unknown90, 7, value.unknown90Count);
			for (auto i = 0ull; unknown90 && i < value.unknown90Count; i++)
			{
				reader.read_asset(ASSET_TYPE_CINEMATIC_SEQUENCE, unknown90[i].unknown0);
			}

			reader.read_array(value.unknownA0, 3, value.unknownA0Count);
		}

		void read_highlight_reel_info_defines_unknown20_unknown0(zone_reader& reader, HighlightReelInfoDefinesUnknown20Unknown0& value)
		{
			const auto unknown90 = reader.read_array(value.unknown90, 7, value.unknown90Count);
			for (auto i = 0ull; unknown90 && i < value.unknown90Count; i++)
			{
				reader.read_asset(ASSET_TYPE_CINEMATIC_SEQUENCE, unknown90[i].unknown0);
			}

			reader.read_array(value.unknownA0, 3, value.unknownA0Count);
		}
	}

	void cinematic_camera::read(zone_reader& reader, CinematicCamera* asset)
	{

	}

	void cinematic_sequence::read(zone_reader& reader, CinematicSequence* asset)
	{
		const auto unknown10 = reader.read_array(asset->unknown10, 7, asset->unknown10Count);
		for (auto i = 0ull; unknown10 && i < asset->unknown10Count; i++)
		{
			reader.read_asset(ASSET_TYPE_CINEMATIC_CAMERA, unknown10[i].unknown0);
		}
	}

	void highlight_reel_info_defines::read(zone_reader& reader, HighlightReelInfoDefines* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			read_highlight_reel_info_defines_unknown18(reader, unknown18[i]);
		}

		const auto unknown20 = reader.read_array(asset->unknown20, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown20 && i < asset->unknown18Count; i++)
		{
			if (const auto unknown0 = reader.read_array(unknown20[i].unknown0, 7))
			{
				read_highlight_reel_info_defines_unknown20_unknown0(reader, *unknown0);
			}
		}
	}

	void highlight_reel_value_table::read(zone_reader& reader, HighlightReelValueTable* asset)
	{
		reader.read_array(asset->unknown18, 3, asset->unknown18Count);
	}

	void spectate_camera::read(zone_reader& reader, SpectateCamera* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			const auto unknown40 = reader.read_array(unknown18[i].unknown40, 7, unknown18[i].unknown40Count);
			for (auto j = 0ull; unknown40 && j < unknown18[i].unknown40Count; j++)
			{
				reader.read_asset(ASSET_TYPE_CINEMATIC_CAMERA, unknown40[j].unknown0);
			}

			reader.read_array(unknown18[i].unknown48, 3, unknown18[i].unknown48Count);
		}
	}
}
