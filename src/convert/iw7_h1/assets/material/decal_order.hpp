#pragma once

#include "../map_data/vector3.hpp"

namespace zonetool::iw7::converter::h1::material::decal_order
{
	struct draw_order
	{
		unsigned char sort_key;
		bool unlit;
		bool plain;
		int prepass;
		bool no_depth_write;
		unsigned int shader_crc;

		auto operator<=>(const draw_order&) const = default;
	};

	struct triangle
	{
		std::array<map_data::vector3, 3> points;
		map_data::vector3 normal;
		map_data::box bounds;
	};

	struct decal_surface
	{
		std::size_t material;
		map_data::box bounds;
		std::vector<triangle> triangles;
	};

	struct decal_material
	{
		const Material* asset;
		draw_order order;
		std::set<std::size_t> below;
		int sort_key;
		int highest_key;
		bool is_free;
	};

	void build(const GfxWorld* world);
	void clear();
	std::optional<std::uint8_t> find_sort_key(const std::string& material);
	bool is_free(const Material* material);
}
