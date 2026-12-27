#include <std_include.hpp>

#include "../include.hpp"
#include "lightdef.hpp"

#include <iw7/assets/gfxlightdef.hpp>

namespace zonetool::iw8::converter::iw7::lightdef
{
	void dump(GfxLightDef* asset)
	{
		zonetool::iw7::GfxLightDef light{};
		light.name = asset->name;
		light.iesProfile = asset->iesProfile;
		light.unk0 = asset->firstPixel;
		light.unk1 = asset->iesProfile ? 256 : 0; // profile width in pixels
		light.coordOffset = asset->coordOffset;
		light.coordScale = asset->coordScale;
		light.unk2 = asset->coordScale; // omni lights
		zonetool::iw7::gfx_light_def::dump(&light);
		add_csv_row("lightdef", asset->name);
	}
}
