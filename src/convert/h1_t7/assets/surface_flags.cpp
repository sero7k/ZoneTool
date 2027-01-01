#include <std_include.hpp>
#include "surface_flags.hpp"

namespace zonetool::h1::converter::t7::surface_flags
{
	namespace
	{
		enum t7_surface_type : std::uint8_t
		{
			type_default,
			type_bark,
			type_brick,
			type_carpet,
			type_cloth,
			type_concrete,
			type_dirt,
			type_flesh,
			type_foliage,
			type_glass,
			type_grass,
			type_gravel,
			type_ice,
			type_metal,
			type_mud,
			type_paper,
			type_plaster,
			type_rock,
			type_sand,
			type_snow,
			type_water,
			type_wood,
			type_asphalt,
			type_ceramic,
			type_plastic,
			type_rubber,
			type_cushion,
			type_fruit,
			type_painted_metal,
			type_player,
			type_tall_grass,
			type_riot_shield,
			type_metal_thin,
			type_metal_hollow,
			type_metal_catwalk,
			type_metal_car,
			type_glass_car,
			type_glass_bulletproof,
			type_water_shallow,
			type_body_armor,
		};

		constexpr std::array surface_types
		{
			type_default,
			type_bark,
			type_brick,
			type_carpet,
			type_cloth,
			type_concrete,
			type_dirt,
			type_flesh,
			type_foliage,
			type_glass,
			type_grass,
			type_gravel,
			type_ice,
			type_metal,
			type_metal_catwalk,
			type_mud,
			type_paper,
			type_plaster,
			type_rock,
			type_sand,
			type_snow,
			type_water,
			type_wood,
			type_asphalt,
			type_ceramic,
			type_plastic,
			type_rubber,
			type_fruit,
			type_painted_metal,
			type_riot_shield,
			type_mud, // slush
			type_asphalt, // wet
			type_asphalt, // debris
			type_concrete, // wet
			type_concrete, // debris
			type_foliage, // vegetation
			type_foliage, // leaves
			type_tall_grass,
			type_metal_hollow,
			type_metal_car,
			type_metal_thin,
			type_metal, // wet
			type_metal, // debris
			type_plastic, // hollow
			type_plastic, // tarp
			type_rock, // wet
			type_rock, // debris
			type_water_shallow,
			type_water, // knee
			type_wood, // hollow
			type_wood, // wet
			type_wood, // debris
			type_cushion,
		};

		static_assert(surface_types.size() == SURF_TYPE_CUSHION + 1);

		constexpr std::uint32_t shared_flags = SURF_FLAG_NODAMAGE | SURF_FLAG_SLICK | SURF_FLAG_SKY | SURF_FLAG_NOIMPACT | SURF_FLAG_NOMARKS | SURF_FLAG_NODRAW
			| SURF_FLAG_NOPENETRATE | SURF_FLAG_NOSTEPS | SURF_FLAG_NONSOLID | SURF_FLAG_NOCASTSHADOW | SURF_FLAG_PORTAL;
		constexpr std::uint32_t shared_contents = 0x1 | 0x2 | 0x10 | 0x20 | 0x40 | 0x80 | 0x200 | 0x400 | 0x800 | 0x1000 | 0x2000 | 0x10000 | 0x20000 | 0x1000000 | 0x80000000;

		constexpr auto t7_ladder = 1u << 27;
		constexpr auto t7_mantle_on = 2u << 27;
		constexpr auto t7_mantle_over = 3u << 27;
	}

	std::uint32_t get_surface_type(const std::uint32_t h1_type)
	{
		return h1_type < surface_types.size() ? surface_types[h1_type] : type_default;
	}

	std::uint32_t convert_flags(const std::uint32_t h1_flags)
	{
		auto flags = (h1_flags & shared_flags) | get_surface_type(h1_flags >> 20 & 0x3F) << 20;
		if (h1_flags & SURF_FLAG_LADDER)
		{
			flags |= t7_ladder;
		}
		else if (h1_flags & SURF_FLAG_MANTLEON)
		{
			flags |= t7_mantle_on;
		}
		else if (h1_flags & SURF_FLAG_MANTLEOVER)
		{
			flags |= t7_mantle_over;
		}

		return flags;
	}

	std::uint32_t convert_contents(const std::uint32_t h1_contents)
	{
		return h1_contents & shared_contents;
	}
}
