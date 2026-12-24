#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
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
}
