#pragma once

#include <map>

namespace zonetool::t7
{
	namespace converter::iw7::surface_parms
	{

		constexpr std::uint64_t user_data_brush = 1ull << 48;

		constexpr std::uint32_t bo3_caulk = 0x1000;
		constexpr std::uint32_t bo3_nodraw = 0x80;

		struct stats
		{
			std::map<std::uint32_t, unsigned int> unknown_types;
			std::uint32_t unknown_surface_bits = 0;
			std::uint32_t unknown_contents_bits = 0;
			unsigned int climb = 0;
		};

		std::uint32_t surface_flags(std::uint32_t bo3, stats& stats);

		std::uint32_t contents(std::uint32_t bo3, stats& stats);

		std::uint32_t shot_contents(std::uint32_t iw7_contents);

		std::uint32_t material_crc(std::uint32_t iw7_flags);

		void report(const stats& stats, const char* who);
	}
}
