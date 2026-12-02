#include <std_include.hpp>

#include "../include.hpp"
#include "lightdef.hpp"

namespace zonetool::iw9::converter::jup::lightdef
{
	void dump(GfxLightDef* asset)
	{
		zonetool::jup::GfxLightDef converted{};
		converted.name.value = asset->name.value;
		if (asset->iesProfile)
		{
			ZONETOOL_WARNING("lightdef \"%s\": IES profile \"%s\" is not converted", xhash_name(asset->name).data(), asset->iesProfile); // TODO: GfxWorld IES table to IESPROFILE
		}

		zonetool::jup::light_def::dump(&converted);
		add_csv_row(zonetool::jup::type_to_string(zonetool::jup::ASSET_TYPE_LIGHT_DEF), zonetool::jup::get_asset_name(zonetool::jup::ASSET_TYPE_LIGHT_DEF, &converted));
	}
}
