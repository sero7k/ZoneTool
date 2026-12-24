#include <std_include.hpp>
#include "impact.hpp"
#include "parts.hpp"
#include "../clipmap/surface_flags.hpp"

#include <h1/assets/impactfx.hpp>
#include <t7_iw7/map_common.hpp>

namespace zonetool::t7::converter::h1::weapon::impact
{
	namespace
	{
		constexpr auto row_count = 19;
		constexpr std::pair<int, const char*> tables[] // rows of the impact types 1, 2, 3 and 5 (0x1400B4030)
		{
			{0, "bullet_small_enter"},
			{1, "bullet_small_exit"},
			{2, "bullet_large_enter"},
			{3, "bullet_large_exit"},
			{5, "shotgun_enter"},
			{6, "shotgun_exit"},
			{9, "bullet_xlarge_enter"},
			{10, "bullet_large_exit"},
		};

		constexpr std::pair<target::materialSurfType_t, target::materialSurfType_t> same_surfaces[] // types that BO3 does not have
		{
			{target::SURF_TYPE_ASPHALT_WET, target::SURF_TYPE_ASPHALT},
			{target::SURF_TYPE_ASPHALT_DEBRIS, target::SURF_TYPE_ASPHALT},
			{target::SURF_TYPE_CONCRETE_WET, target::SURF_TYPE_CONCRETE},
			{target::SURF_TYPE_CONCRETE_DEBRIS, target::SURF_TYPE_CONCRETE},
			{target::SURF_TYPE_FOLIAGE_VEGETATION, target::SURF_TYPE_FOLIAGE_DEBRIS},
			{target::SURF_TYPE_FOLIAGE_LEAVES, target::SURF_TYPE_FOLIAGE_DEBRIS},
			{target::SURF_TYPE_SLUSH, target::SURF_TYPE_SNOW},
			{target::SURF_TYPE_METAL_WET, target::SURF_TYPE_METAL_SOLID},
			{target::SURF_TYPE_METAL_DEBRIS, target::SURF_TYPE_METAL_SOLID},
			{target::SURF_TYPE_PLASTIC_HOLLOW, target::SURF_TYPE_PLASTIC_SOLID},
			{target::SURF_TYPE_PLASTIC_TARP, target::SURF_TYPE_PLASTIC_SOLID},
			{target::SURF_TYPE_ROCK_WET, target::SURF_TYPE_ROCK},
			{target::SURF_TYPE_ROCK_DEBRIS, target::SURF_TYPE_ROCK},
			{target::SURF_TYPE_WATER_KNEE, target::SURF_TYPE_WATER_WAIST},
			{target::SURF_TYPE_WOOD_HOLLOW, target::SURF_TYPE_WOOD_SOLID},
			{target::SURF_TYPE_WOOD_WET, target::SURF_TYPE_WOOD_SOLID},
			{target::SURF_TYPE_WOOD_DEBRIS, target::SURF_TYPE_WOOD_SOLID},
		};

		int find_surface(const int surface)
		{
			return static_cast<int>(clipmap::convert_surface_flags(static_cast<std::uint32_t>(surface) << 20) >> 20) & 0x3F;
		}

		void convert_row(const SurfaceFxTable* source, target::FxImpactEntry& row, utils::memory::allocator& allocator)
		{
			for (auto i = static_cast<int>(std::size(source->fx)) - 1; i >= 0; i--) // the first of a type wins
			{
				if (source->fx[i])
				{
					row.nonflesh[find_surface(i)] = convert_effect(source->fx[i], allocator);
				}
			}

			for (const auto& [surface, same] : same_surfaces)
			{
				row.nonflesh[surface] = row.nonflesh[same];
			}
		}

		void convert_blood(const target::FxImpactEntry& stock, target::FxImpactEntry& row, utils::memory::allocator& allocator)
		{
			for (auto i = 0u; i < std::size(stock.flesh); i++)
			{
				if (stock.flesh[i] && stock.flesh[i]->name && *stock.flesh[i]->name)
				{
					const std::string name = stock.flesh[i]->name;
					row.flesh[i] = make_reference<target::FxEffectDef>("fx", name.starts_with(',') ? name.substr(1) : name, allocator);
				}
			}
		}
	}

	void dump()
	{
		utils::memory::allocator allocator;
		target::FxImpactTable table{"bo3", allocator.allocate_array<target::FxImpactEntry>(row_count)};
		const auto* stock = target::db_find_x_asset_header_safe(target::ASSET_TYPE_IMPACT_FX, "").impactFx;
		for (const auto& [row, name] : tables)
		{
			const auto* source = iw7::find_asset<ImpactFx>(ASSET_TYPE_IMPACT_FX, name);
			const auto* surfaces = source ? source->surfaceFxTable : nullptr;
			surfaces = surfaces && surfaces->name[0] == ',' ? iw7::find_asset<SurfaceFxTable>(ASSET_TYPE_SURFACEFX_TABLE, surfaces->name + 1) : surfaces;
			if (!surfaces)
			{
				ZONETOOL_WARNING("Impact table \"%s\" is not loaded", name);
				return;
			}

			convert_row(surfaces, table.table[row], allocator);
			if (stock && stock->table)
			{
				convert_blood(stock->table[row], table.table[row], allocator);
			}
		}

		if (!stock)
		{
			ZONETOOL_WARNING("The impact table of H1 is not loaded, the BO3 table has no blood");
		}

		target::impact_fx::dump(&table);
		add_csv_row("impactfx", table.name);
	}
}
