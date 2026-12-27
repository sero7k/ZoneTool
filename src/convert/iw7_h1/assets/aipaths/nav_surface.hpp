#pragma once
#include "../collision_geometry.hpp"

namespace zonetool::iw7::converter::h1::aipaths
{
	using clipmap::vec3;

	struct nav_edge
	{
		vec3 vertex;
		int neighbor; // -1 on a border
	};

	struct nav_area
	{
		std::vector<nav_edge> edges;
		vec3 center;
		float size;
		float winding;
		int island;
	};

	struct surface_point
	{
		vec3 position;
		int area; // -1 off the surface
	};

	class nav_surface
	{
	public:
		explicit nav_surface(const NavMeshData& navmesh);

		const std::vector<nav_area>& areas() const;
		bool contains(int area, float x, float y) const;
		float get_height(int area, float x, float y) const;
		surface_point find_point(const vec3& position) const;
		bool can_walk(const surface_point& from, const surface_point& to) const;

	private:
		void add_layer(const std::uint8_t* layer);
		void find_islands();
		int find_exit(const nav_area& area, const vec3& from, const vec3& to) const;

		std::vector<nav_area> areas_;
	};
}
