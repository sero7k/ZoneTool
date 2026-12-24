#include <std_include.hpp>
#include "pool_limits.hpp"

#include <utils/io.hpp>
#include <utils/string.hpp>

namespace zonetool::t7::converter::h1::pool_limits
{
	namespace
	{
		constexpr pool pools[] // g_poolSize (0x10B3C80) of the running client
		{
			{"physpreset", 512},
			{"phys_collmap", 1024},
			{"xanim", 20000},
			{"xmodel", 4352},
			{"material", 28672},
			{"techset", 2750},
			{"image", 46528},
			{"sound", 32000},
			{"loaded_sound", 32000},
			{"fx", 4096},
			{"rawfile", 1024},
			{"netconststrings", 128},
			{"clut", 32},
		};

		std::map<std::string, unsigned int> count_assets(const std::string& zone_name)
		{
			std::string csv;
			std::map<std::string, unsigned int> counts;
			if (!utils::io::read_file(filesystem::get_dump_path() + zone_name + ".csv", &csv))
			{
				ZONETOOL_WARNING("the asset pools of \"%s\" are not checked, it has no csv", zone_name.data());
				return counts;
			}

			for (const auto& line : utils::string::split(csv, '\n'))
			{
				const auto separator = line.find(',');
				const auto is_own = separator != std::string::npos && separator + 1 < line.size() && line[separator + 1] != ',';
				counts[line.substr(0, separator)] += is_own ? 1u : 0u;
			}

			return counts;
		}
	}

	void check(const std::string& zone_name)
	{
		auto counts = count_assets(zone_name);
		std::string report;
		std::string exceeded;
		for (const auto& [type, size] : pools)
		{
			const auto count = counts[std::string(type)];
			const auto text = std::format(" {} {} of {}", type, count, size);
			if (count)
			{
				report += text;
			}

			if (count > size)
			{
				exceeded += text;
			}
		}

		ZONETOOL_INFO("asset pools without the common zones:%s", report.data());
		if (!exceeded.empty())
		{
			ZONETOOL_FATAL("\"%s\" does not fit the H1 asset pools:%s", zone_name.data(), exceeded.data());
		}
	}
}
