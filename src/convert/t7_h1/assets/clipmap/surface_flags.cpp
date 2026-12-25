#include <std_include.hpp>
#include "surface_flags.hpp"

#include <t7_iw7/surface_parms.hpp>

namespace zonetool::t7::converter::h1::clipmap
{
	namespace
	{
		constexpr std::array surface_types
		{
			target::SURF_TYPE_DEFAULT,
			target::SURF_TYPE_BARK,
			target::SURF_TYPE_BRICK,
			target::SURF_TYPE_CARPET,
			target::SURF_TYPE_CLOTH,
			target::SURF_TYPE_CONCRETE,
			target::SURF_TYPE_DIRT,
			target::SURF_TYPE_FLESH,
			target::SURF_TYPE_FOLIAGE_DEBRIS,
			target::SURF_TYPE_GLASS,
			target::SURF_TYPE_GRASS,
			target::SURF_TYPE_GRAVEL,
			target::SURF_TYPE_ICE,
			target::SURF_TYPE_METAL_SOLID,
			target::SURF_TYPE_MUD,
			target::SURF_TYPE_PAPER,
			target::SURF_TYPE_PLASTER,
			target::SURF_TYPE_ROCK,
			target::SURF_TYPE_SAND,
			target::SURF_TYPE_SNOW,
			target::SURF_TYPE_WATER_WAIST,
			target::SURF_TYPE_WOOD_SOLID,
			target::SURF_TYPE_ASPHALT,
			target::SURF_TYPE_CERAMIC,
			target::SURF_TYPE_PLASTIC_SOLID,
			target::SURF_TYPE_RUBBER,
			target::SURF_TYPE_CUSHION,
			target::SURF_TYPE_FRUIT,
			target::SURF_TYPE_PAINTEDMETAL,
			target::SURF_TYPE_FLESH, // player
			target::SURF_TYPE_GRASS_TALL,
			target::SURF_TYPE_RIOTSHIELD,
			target::SURF_TYPE_METAL_THIN,
			target::SURF_TYPE_METAL_HOLLOW,
			target::SURF_TYPE_METAL_GRATE,
			target::SURF_TYPE_METAL_VEHICLE,
			target::SURF_TYPE_GLASS, // glasscar
			target::SURF_TYPE_GLASS, // glassbulletproof
			target::SURF_TYPE_WATER_ANKLE,
			target::SURF_TYPE_METAL_SOLID, // bodyarmor
		};

		constexpr std::uint32_t shared_surface_flags = target::SURF_FLAG_NODAMAGE | target::SURF_FLAG_SLICK | target::SURF_FLAG_SKY
			| target::SURF_FLAG_NOIMPACT | target::SURF_FLAG_NOMARKS | target::SURF_FLAG_NODRAW | target::SURF_FLAG_NOPENETRATE
			| target::SURF_FLAG_NOSTEPS | target::SURF_FLAG_NONSOLID | target::SURF_FLAG_NOCASTSHADOW | target::SURF_FLAG_PORTAL;

		dropped_parms dropped;
	}

	std::uint32_t convert_surface_flags(const std::uint32_t t7_flags)
	{
		auto flags = t7_flags & shared_surface_flags;
		const auto type = (t7_flags >> 20) & 0x3F;
		if (type < surface_types.size())
		{
			flags |= static_cast<std::uint32_t>(surface_types[type]) << 20;
		}
		else
		{
			dropped.surface_types[type]++;
		}

		switch ((t7_flags >> 27) & 7)
		{
		case 1:
			flags |= target::SURF_FLAG_LADDER;
			break;
		case 2:
			flags |= target::SURF_FLAG_MANTLEON;
			break;
		case 3:
			flags |= target::SURF_FLAG_MANTLEOVER;
			break;
		default:
			break;
		}

		return flags;
	}

	std::uint32_t convert_contents(const std::uint32_t t7_contents)
	{
		iw7::surface_parms::stats stats{};
		const auto contents = iw7::surface_parms::contents(t7_contents, stats); // the bits are the same in H1
		if (stats.unknown_contents_bits || (t7_contents && !contents))
		{
			dropped.contents[t7_contents]++;
		}

		return contents;
	}

	void report_dropped_parms()
	{
		for (const auto& [contents, count] : dropped.contents)
		{
			ZONETOOL_WARNING("clipmap: BO3 contents 0x%08X become 0x%08X, read %zu times", contents, convert_contents(contents), count);
		}

		for (const auto& [type, count] : dropped.surface_types)
		{
			ZONETOOL_WARNING("clipmap: BO3 surface type %u becomes the default type, read %zu times", type, count);
		}

		dropped = {};
	}

	std::uint16_t material_table::get(const collision_material& material)
	{
		const auto [itr, inserted] = this->lookup_.try_emplace(material, static_cast<std::uint16_t>(this->materials_.size()));
		if (inserted)
		{
			this->materials_.push_back(material);
		}

		return itr->second;
	}

	std::uint16_t material_table::get(const std::uint32_t t7_contents, const std::uint32_t t7_flags)
	{
		return this->get(collision_material{static_cast<int>(convert_contents(t7_contents)), static_cast<int>(convert_surface_flags(t7_flags))});
	}

	std::uint16_t material_table::get_shot(const std::uint32_t contents, const std::uint32_t t7_flags)
	{
		return this->get(collision_material{static_cast<int>(iw7::surface_parms::shot_contents(contents)),
			static_cast<int>(convert_surface_flags(t7_flags))});
	}

	const std::vector<collision_material>& material_table::materials() const
	{
		return this->materials_;
	}
}
