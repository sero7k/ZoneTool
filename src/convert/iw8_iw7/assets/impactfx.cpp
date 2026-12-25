#include <std_include.hpp>

#include "../include.hpp"
#include "impactfx.hpp"

#include <io/game_files.hpp>

#include <iw7/assets/impactfx.hpp>
#include <iw7/zone/loader.hpp>

namespace zonetool::iw8::converter::iw7::impactfx
{
	namespace
	{
		namespace target = zonetool::iw7;

		std::filesystem::path iw7_zone_folder;

		void dump_stock_table(const std::string& map)
		{
			auto previous_files = game_files::exchange(game_files::open_folder(iw7_zone_folder));
			const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });
			const auto assets = db_create();
			db_scope scope(*assets);
			const auto zone = target::load_zone(iw7_zone_folder / "mp_geneva.ff"); // TODO: table that stock IW7 maps share, convert natively
			const auto table = std::ranges::find_if(zone->assets, [](const auto& asset)
			{
				return asset.type == target::ASSET_TYPE_IMPACT_FX && !asset.referenced;
			});
			if (table == zone->assets.end())
			{
				throw std::runtime_error("the stock zone has no impact table");
			}

			auto converted = *static_cast<target::FxImpactTable*>(table->header);
			converted.name = map.data();
			target::impact_fx::dump(&converted);
			add_csv_row("impactfx", map);
		}
	}

	void set_iw7_folder(const std::filesystem::path& folder)
	{
		iw7_zone_folder = folder / "zone";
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
