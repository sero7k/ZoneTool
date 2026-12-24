#include <std_include.hpp>
#include "misc.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_flowgraph_unknown10_unknown28_unknown28(zone_reader& reader, FlowgraphUnknown10Unknown28Unknown28& value)
		{
			reader.read_string(value.unknown0);
			reader.read_string(value.unknown8);
		}

		void read_flowgraph_unknown10(zone_reader& reader, FlowgraphUnknown10& value)
		{
			const auto unknown28 = reader.read_array(value.unknown28, 7, value.unknown28Count);
			for (auto i = 0ull; unknown28 && i < value.unknown28Count; i++)
			{
				if (unknown28[i].type == 3)
				{
					reader.read_string(unknown28[i].value.unknown0);
				}
				else if (unknown28[i].type == 6)
				{
					read_flowgraph_unknown10_unknown28_unknown28(reader, unknown28[i].value);
				}
			}

			reader.read_array(value.unknown38, 7, value.unknown38Count);
		}

		void read_playlistglobalsettings_unknown18(zone_reader& reader, PlaylistglobalsettingsUnknown18& value)
		{
			reader.read_string(value.unknown18);

			const auto unknown30 = reader.read_array(value.unknown30, 7, value.unknown30Count);
			for (auto i = 0ull; unknown30 && i < value.unknown30Count; i++)
			{
				reader.read_string(unknown30[i].unknown10);
			}

			reader.read_array(value.unknown40, 7, value.unknown40Count);
		}
	}

	void customizationtable_feimages::read(zone_reader& reader, CustomizationtableFeimages* asset)
	{
		reader.read_array(asset->unknown18, 0, asset->unknown18Count);
	}

	void drawnodes::read(zone_reader& reader, Drawnodes* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			reader.read_array(unknown18[i].unknown68, 7, unknown18[i].unknown68Count);
			reader.read_array(unknown18[i].unknown78, 7, unknown18[i].unknown78Count);
		}
	}

	void feature::read(zone_reader& reader, Feature* asset)
	{

	}

	void flowgraph::read(zone_reader& reader, Flowgraph* asset)
	{
		const auto unknown10 = reader.read_array(asset->unknown10, 7, asset->unknown10Count);
		for (auto i = 0ull; unknown10 && i < asset->unknown10Count; i++)
		{
			read_flowgraph_unknown10(reader, unknown10[i]);
		}

		reader.read_array(asset->unknown20, 3, asset->unknown20Count);
	}

	void hierarchicaltasknetwork::read(zone_reader& reader, Hierarchicaltasknetwork* asset)
	{
		const auto unknown10 = reader.read_array(asset->unknown10, 7, asset->unknown10Count);
		for (auto i = 0ull; unknown10 && i < asset->unknown10Count; i++)
		{
			reader.read_array(unknown10[i].unknown18, 3, unknown10[i].unknown18Count);
			reader.read_array(unknown10[i].unknown28, 7, unknown10[i].unknown28Count);
		}
	}

	void highlightreelstarlevels::read(zone_reader& reader, Highlightreelstarlevels* asset)
	{
		reader.read_array(asset->unknown18, 3, asset->unknown18Count);
	}

	void luafiledebug::read(zone_reader& reader, Luafiledebug* asset)
	{
		reader.read_array(asset->unknown18, 15, asset->unknown18Count + 1);
	}

	void maptableentrylevelassets::read(zone_reader& reader, Maptableentrylevelassets* asset)
	{
		reader.read_array(asset->unknown18, 3, asset->unknown18Count);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown20);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown28);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown30);
		reader.read_asset_array(ASSET_TYPE_IMAGE, asset->unknown40, asset->unknown40Count);
		read_script_bundle_object(reader, asset->unknown48);
	}

	void maptableloadingimages::read(zone_reader& reader, Maptableloadingimages* asset)
	{
		reader.read_asset_array(ASSET_TYPE_IMAGE, asset->unknown18, asset->unknown18Count);
	}

	void maptablepreviewimages::read(zone_reader& reader, Maptablepreviewimages* asset)
	{
		reader.read_asset_array(ASSET_TYPE_IMAGE, asset->unknown18, asset->unknown18Count);
	}

	void playlistglobalsettings::read(zone_reader& reader, Playlistglobalsettings* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			read_playlistglobalsettings_unknown18(reader, unknown18[i]);
		}
	}

	void scriptparsetreedbg::read(zone_reader& reader, Scriptparsetreedbg* asset)
	{
		reader.read_array(asset->unknown18, 31, asset->unknown18Count + 1);
		reader.read_array(asset->unknown20, 0, asset->unknown20Count + 1);
	}
}
