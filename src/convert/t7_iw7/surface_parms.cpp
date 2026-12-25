#include <std_include.hpp>
#include "include.hpp"
#include "surface_parms.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::surface_parms
	{
		namespace
		{
			constexpr std::uint32_t bo3_type_shift = 20;
			constexpr std::uint32_t iw7_type_shift = 19;

			constexpr std::uint8_t iw7_surface_types[40] =
			{
				0,
				1,
				2,
				3,
				4,
				5,
				6,
				7,
				8,
				9,
				10,
				11,
				12,
				13,
				15,
				16,
				17,
				18,
				19,
				20,
				21,
				22,
				23,
				24,
				25,
				26,
				35,
				27,
				28,
				7,
				41,
				29,
				43,
				43,
				14,
				43,
				40,
				39,
				50,
				47,
			};

			constexpr std::uint32_t shared_surface_flags = 0x1 | 0x2 | 0x4 | 0x10 | 0x20 | 0x80 | 0x100 | 0x2000
				| 0x4000 | 0x40000 | 0x80000000;
			constexpr std::uint32_t known_surface_flags = shared_surface_flags | 0x800 | 0x1000 | 0x10000 | 0x20000
				| 0x80000 | 0x04000000 | 0x03F00000 | 0x38000000;

			constexpr std::uint32_t shared_contents = 0x1 | 0x2 | 0x10 | 0x20 | 0x40 | 0x80 | 0x200 | 0x400 | 0x800
				| 0x1000 | 0x2000 | 0x10000 | 0x20000 | 0x01000000 | 0x80000000;
			constexpr std::uint32_t bo3_playervehicleclip = 0x40000;
			constexpr std::uint32_t bo3_view_scan = 0x20000000; // only in the mask of 0x141C33330
			constexpr std::uint32_t known_contents = shared_contents | bo3_playervehicleclip | 0x80000 | 0x400000
				| 0x08000000 | 0x10000000 | bo3_view_scan;

			constexpr std::uint32_t crc_default = 0x1AB7BC33;
			constexpr std::uint32_t crc_wood = 0x0AD71E4E;
			constexpr std::uint32_t crc_brick = 0xD8B39111;
			constexpr std::uint32_t crc_carpet = 0x04E51705;
			constexpr std::uint32_t crc_cloth = 0xCD123193;
			constexpr std::uint32_t crc_dirt = 0x47EEC5DE;
			constexpr std::uint32_t crc_flesh = 0x4724ADF2;
			constexpr std::uint32_t crc_foliage = 0x63A1FDAD;
			constexpr std::uint32_t crc_glass = 0xF728E572;
			constexpr std::uint32_t crc_rock = 0x0103BCE1;
			constexpr std::uint32_t crc_ice = 0x820231A4;
			constexpr std::uint32_t crc_metal = 0xCBF7A6C4;
			constexpr std::uint32_t crc_mud = 0xAE2DE6F5;
			constexpr std::uint32_t crc_paper = 0xA1F93A3B;
			constexpr std::uint32_t crc_plaster = 0x8D07D363;
			constexpr std::uint32_t crc_sand = 0x96309552;
			constexpr std::uint32_t crc_water = 0x00C9A2F0;
			constexpr std::uint32_t crc_asphalt = 0x46FAE51C;
			constexpr std::uint32_t crc_ceramic = 0xF49C81BF;
			constexpr std::uint32_t crc_plastic = 0x4B02BC9D;
			constexpr std::uint32_t crc_rubber = 0xFFD772CD;
			constexpr std::uint32_t crc_fruit = 0x4FE888BA;
			constexpr std::uint32_t crc_painted_metal = 0xE8F3FA9A;
			constexpr std::uint32_t crc_cushion = 0x98C096F9;

			constexpr std::uint32_t material_crcs[64] =
			{
				crc_default, crc_wood, crc_brick, crc_carpet, crc_cloth, crc_default, crc_dirt, crc_flesh,
				crc_foliage, crc_glass, crc_default, crc_rock, crc_ice, crc_metal, crc_metal, crc_mud,
				crc_paper, crc_plaster, crc_rock, crc_sand, crc_default, crc_water, crc_wood, crc_asphalt,
				crc_ceramic, crc_plastic, crc_rubber, crc_fruit, crc_painted_metal, crc_default, crc_default, crc_asphalt,
				crc_carpet, crc_carpet, crc_default, crc_cushion, crc_default, crc_foliage, crc_glass, crc_glass,
				crc_glass, crc_default, crc_ice, crc_metal, crc_default, crc_default, crc_default, crc_default,
				crc_default, crc_default, crc_water, crc_water, crc_wood, crc_default, crc_default, crc_default,
				crc_default, crc_default, crc_default, crc_default, crc_default, crc_default, crc_default, crc_default,
			};
		}

		std::uint32_t surface_flags(const std::uint32_t bo3, stats& stats)
		{
			const auto type = (bo3 >> bo3_type_shift) & 0x3F;
			auto flags = bo3 & shared_surface_flags;
			if (type < std::size(iw7_surface_types))
			{
				flags |= static_cast<std::uint32_t>(iw7_surface_types[type]) << iw7_type_shift;
			}
			else
			{
				stats.unknown_types[type]++;
			}

			switch ((bo3 >> 27) & 7)
			{
			case 1:
				flags |= 0x8;
				break;
			case 2:
				flags |= 0x02000000;
				break;
			case 3:
				flags |= 0x04000000;
				break;
			case 4:
			case 5:
				stats.climb++;
				break;
			default:
				break;
			}

			stats.unknown_surface_bits |= bo3 & ~known_surface_flags;
			return flags;
		}

		std::uint32_t contents(const std::uint32_t bo3, stats& stats)
		{
			auto out = bo3 & shared_contents;
			if (bo3 & bo3_playervehicleclip)
			{
				out |= 0x200;
			}
			stats.unknown_contents_bits |= bo3 & ~known_contents;
			return out;
		}

		std::uint32_t shot_contents(const std::uint32_t iw7_contents)
		{
			auto out = iw7_contents & (0x2 | 0x20 | 0x80 | 0x1000 | 0x2000);
			if (iw7_contents & 0x1)
			{
				out |= 0x80 | 0x1000 | 0x2000;
			}
			if (iw7_contents & 0x10)
			{
				out |= 0x80 | 0x2000;
			}
			return out;
		}

		std::uint32_t material_crc(const std::uint32_t iw7_flags)
		{
			return material_crcs[(iw7_flags >> iw7_type_shift) & 0x3F];
		}

		void report(const stats& stats, const char* who)
		{
			for (const auto& [type, count] : stats.unknown_types)
			{
				ZONETOOL_WARNING("%s: %u surfaces use BO3 surface type %u, which is not in BO3's table", who, count, type);
			}
			if (stats.unknown_surface_bits)
			{
				ZONETOOL_WARNING("%s: BO3 surface flags 0x%08X are not in BO3's table and were dropped", who, stats.unknown_surface_bits);
			}
			if (stats.unknown_contents_bits)
			{
				ZONETOOL_WARNING("%s: BO3 contents 0x%08X are not in BO3's table and were dropped", who, stats.unknown_contents_bits);
			}
			if (stats.climb)
			{
				ZONETOOL_WARNING("%s: %u surfaces are BO3 climb surfaces, which IW7 has no parm for", who, stats.climb);
			}
		}
	}
}
