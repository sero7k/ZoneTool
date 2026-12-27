#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class customizationtable_feimages
	{
	public:
		static void read(zone_reader& reader, CustomizationtableFeimages* asset);
	};

	class drawnodes
	{
	public:
		static void read(zone_reader& reader, Drawnodes* asset);
	};

	class feature
	{
	public:
		static void read(zone_reader& reader, Feature* asset);
	};

	class flowgraph
	{
	public:
		static void read(zone_reader& reader, Flowgraph* asset);
	};

	class hierarchicaltasknetwork
	{
	public:
		static void read(zone_reader& reader, Hierarchicaltasknetwork* asset);
	};

	class highlightreelstarlevels
	{
	public:
		static void read(zone_reader& reader, Highlightreelstarlevels* asset);
	};

	class luafiledebug
	{
	public:
		static void read(zone_reader& reader, Luafiledebug* asset);
	};

	class maptableentrylevelassets
	{
	public:
		static void read(zone_reader& reader, Maptableentrylevelassets* asset);
	};

	class maptableloadingimages
	{
	public:
		static void read(zone_reader& reader, Maptableloadingimages* asset);
	};

	class maptablepreviewimages
	{
	public:
		static void read(zone_reader& reader, Maptablepreviewimages* asset);
	};

	class playlistglobalsettings
	{
	public:
		static void read(zone_reader& reader, Playlistglobalsettings* asset);
	};

	class scriptparsetreedbg
	{
	public:
		static void read(zone_reader& reader, Scriptparsetreedbg* asset);
	};
}
