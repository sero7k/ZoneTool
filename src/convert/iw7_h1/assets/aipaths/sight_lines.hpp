#pragma once
#include "../collision_geometry.hpp"

namespace zonetool::iw7::converter::h1::aipaths
{
	using clipmap::box;
	using clipmap::vec3;

	struct sight_triangle
	{
		vec3 corner;
		vec3 edge1;
		vec3 edge2;
	};

	class sight_lines
	{
	public:
		sight_lines(const zonetool::h1::clipMap_t& clipmap, const box& bounds, const std::vector<sight_triangle>& blockers);

		bool is_clear(const vec3& from, const vec3& to) const;

	private:
		using cell = std::array<int, 3>;

		void add_tree(const zonetool::h1::ClipInfo& info, unsigned int index);
		void fill_cells();
		cell get_cell(const vec3& position) const;
		std::size_t get_index(const cell& position) const;
		bool is_blocked(const cell& position, const vec3& from, const vec3& direction) const;

		box bounds_;
		cell size_;
		std::vector<sight_triangle> triangles_;
		std::vector<std::uint32_t> first_items_;
		std::vector<std::uint32_t> items_;
	};
}
