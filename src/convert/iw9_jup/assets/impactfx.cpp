#include <std_include.hpp>

#include "../include.hpp"
#include "impactfx.hpp"

#include <game.hpp>
#include <io/game_files.hpp>

namespace zonetool::jup
{
	const game& definition();
}

namespace zonetool::iw9::converter::jup::impactfx
{
	namespace
	{
		namespace target = zonetool::jup;
	}

	void dump(ImpactTypeToImpactFxTable* asset)
	{
		auto previous_files = game_files::exchange(target::definition().open_files(jup_folder()));
		const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

		constexpr auto registry_zone = "ingame";
		const auto path = game_files::find_zone(registry_zone);
		if (!path)
		{
			ZONETOOL_ERROR("impacttypetoimpactfxtable \"%s\": JUP zone \"%s\" is missing", xhash_name(asset->name).data(), registry_zone);
			return;
		}

		const auto database = db_create();
		db_scope scope(*database);
		const auto zone = target::load_zone(*path);
		if (!zone)
		{
			return;
		}

		const auto registry = std::ranges::find_if(zone->assets, [](const auto& entry)
		{
			return !entry.referenced && entry.type == target::ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE;
		});
		if (registry == zone->assets.end())
		{
			ZONETOOL_ERROR("impacttypetoimpactfxtable \"%s\": JUP zone \"%s\" has no impact types", xhash_name(asset->name).data(), registry_zone);
			return;
		}

		auto converted = *static_cast<const target::ImpactTypeToImpactFxTable*>(registry->header);
		converted.name.value = asset->name.value;
		target::impact_type_to_impact_fx_table::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE),
			target::get_asset_name(target::ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE, &converted));
	}
}
