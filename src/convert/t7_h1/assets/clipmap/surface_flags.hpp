#pragma once

#include "../../include.hpp"

#include <iw7_h1/assets/collision_geometry.hpp>

namespace zonetool::t7::converter::h1::clipmap
{
	using zonetool::iw7::converter::h1::clipmap::collision_material;

	struct dropped_parms
	{
		std::map<std::uint32_t, std::size_t> contents;
		std::map<std::uint32_t, std::size_t> surface_types;
	};

	std::uint32_t convert_surface_flags(std::uint32_t t7_flags);
	std::uint32_t convert_contents(std::uint32_t t7_contents);
	void report_dropped_parms();

	class material_table
	{
	public:
		std::uint16_t get(const collision_material& material);
		std::uint16_t get(std::uint32_t t7_contents, std::uint32_t t7_flags);
		std::uint16_t get_shot(std::uint32_t contents, std::uint32_t t7_flags); // static models stop shots only
		const std::vector<collision_material>& materials() const;

	private:
		std::vector<collision_material> materials_;
		std::map<collision_material, std::uint16_t> lookup_;
	};
}
