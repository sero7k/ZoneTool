#include <std_include.hpp>

#include "../include.hpp"
#include "impactfx.hpp"
#include "material.hpp"

namespace zonetool::jup::converter::t10::impactfx
{
	namespace target = zonetool::t10;

	void dump(const ImpactTypeToImpactFxTable* asset)
	{
		const auto* stock = material::stock_impact_table(); // TODO: T10 has only 10 of the JUP tables
		if (!stock)
		{
			ZONETOOL_WARNING("impacttypetoimpactfxtable \"%s\": no stock T10 table", xhash_name(asset->name).data());
			return;
		}

		auto converted = *stock;
		converted.name.value = asset->name.value;
		target::impact_type_to_impact_fx_table::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE),
			target::get_asset_name(target::ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE, &converted));
	}

	void dump(const SurfaceFxTable* asset)
	{
		const auto* stock = material::stock_surface_fx(); // TODO: T10 has none of the JUP effects
		if (!stock)
		{
			ZONETOOL_WARNING("surfacefx \"%s\": no stock T10 table", xhash_name(asset->name).data());
			return;
		}

		auto converted = *stock;
		converted.name.value = asset->name.value;
		target::surface_fx::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_SURFACE_FX), target::get_asset_name(target::ASSET_TYPE_SURFACE_FX, &converted));
	}
}
