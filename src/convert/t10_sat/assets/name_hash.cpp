#include <std_include.hpp>
#include "name_hash.hpp"

namespace zonetool::t10::converter::sat::name_hash
{
	std::uint64_t compute(const char* name)
	{
		if (!name)
		{
			return 0;
		}

		auto hash = 0xCBF29CE484222325ull;
		for (const auto c : utils::string::to_lower(name))
		{
			hash = (hash ^ static_cast<unsigned char>(c)) * 0x100000001B3ull;
		}
		return hash;
	}
}
