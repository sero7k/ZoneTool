#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	void read_gfx_buffer(zone_reader& reader, GfxBuffer& buffer);

	class fx
	{
	public:
		static void read(zone_reader& reader, FxEffectDef* asset);
	};

	class light_description
	{
	public:
		static void read(zone_reader& reader, LightDescription* asset);
	};

	class klf
	{
	public:
		static void read(zone_reader& reader, Klf* asset);
	};

	class fx_library_volume
	{
	public:
		static void read(zone_reader& reader, FxLibraryVolume* asset);
	};
}
