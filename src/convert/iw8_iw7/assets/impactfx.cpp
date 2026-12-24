#include <std_include.hpp>

#include "../include.hpp"
#include "impactfx.hpp"
#include "techset_catalog.hpp"

#include <iw7/assets/impactfx.hpp>

namespace zonetool::iw8::converter::iw7::impactfx
{
	namespace
	{
		namespace target = zonetool::iw7;

		void dump_stock_table(const std::string& map)
		{
			const auto stock = techset_catalog::open_zone("mp_geneva"); // TODO: table that stock IW7 maps share, convert natively
			const auto table = std::ranges::find_if(stock.zone->assets, [](const auto& asset)
			{
				return asset.type == target::ASSET_TYPE_IMPACT_FX && !asset.referenced;
			});
			if (table == stock.zone->assets.end())
			{
				throw std::runtime_error("the stock zone has no impact table");
			}

			auto converted = *static_cast<target::FxImpactTable*>(table->header);
			converted.name = map.data();
			target::impact_fx::dump(&converted);
			add_csv_row("impactfx", map);
		}
	}

	void dump_map_table(const std::string& map)
	{
		try
		{
			dump_stock_table(map);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("Map \"%s\" has no bullet impact effects: %s", map.data(), e.what());
		}
	}
}
