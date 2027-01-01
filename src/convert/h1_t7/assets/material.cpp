#include <std_include.hpp>
#include "material.hpp"

namespace zonetool::h1::converter::t7::material
{
	world_list get_world_list(const Material*)
	{
		return world_list::opaque;
	}

	std::string dump(const Material*)
	{
		return {};
	}

	std::uint8_t get_decal_sort(const Material*)
	{
		return 0;
	}

	std::string dump_skinned(const Material*)
	{
		return {};
	}

	std::string dump_world(const Material*)
	{
		return {};
	}

	void dump_compass(const std::string&, const std::string&, const std::string&)
	{
	}
}
