#pragma once

#include "../gfxworld.hpp"
#include "light_scene.hpp"

namespace zonetool::t7::converter::h1::world_light
{
	struct lightmap_triangle
	{
		unsigned int surface;
		unsigned int first_index;
		std::array<vector3, 3> corners;
		std::array<unsigned int, 3> welded;
		vector3 normal;
		float area;
	};

	struct lightmap_chart
	{
		std::vector<unsigned int> triangles;
		vector3 normal;
		vector3 axis_u;
		vector3 axis_v;
		std::array<float, 2> mins;
		std::array<float, 2> maxs;
		float probe_spacing;
		float texel_size;
		unsigned int width;
		unsigned int height;
		unsigned int x;
		unsigned int y;
		unsigned int page;

		bool is_single_texel() const;
		std::array<float, 2> project(const vector3& position) const;
		std::array<float, 2> get_texel(const vector3& position) const;
	};

	struct flat_triangle
	{
		std::array<std::array<float, 2>, 3> corners;
		std::array<float, 2> mins;
		std::array<float, 2> maxs;
	};

	class overlap_grid
	{
	public:
		explicit overlap_grid(float cell_size);

		bool add(const flat_triangle& triangle); // false: it overlaps another one

	private:
		float cell_size_;
		std::vector<flat_triangle> triangles_;
		std::unordered_map<std::uint64_t, std::vector<unsigned int>> cells_;
	};

	struct chart_sample
	{
		unsigned int x;
		unsigned int y;
		unsigned int triangle;
		std::array<float, 3> weights;
	};

	class lightmap_atlas
	{
	public:
		static constexpr auto width = 2048u;
		static constexpr auto max_height = 2048u;
		static constexpr auto max_pages = 4u;

		lightmap_atlas(const std::vector<gfxworld::world_surface>& surfaces, const light_scene& scene);

		unsigned int get_height() const;
		unsigned int get_page_count() const;
		const std::vector<lightmap_chart>& get_charts() const;
		const lightmap_triangle& get_triangle(unsigned int index) const;
		std::vector<chart_sample> rasterize(const lightmap_chart& chart, unsigned int resolution) const; // samples for each texel side
		void write_coordinates(std::vector<gfxworld::world_surface>& surfaces) const;

	private:
		std::vector<lightmap_triangle> triangles_;
		std::vector<std::pair<std::uint64_t, unsigned int>> edges_;
		std::vector<lightmap_chart> charts_;
		std::vector<unsigned int> chart_of_;
		unsigned int height_{};
		unsigned int page_count_{};

		void add_triangles(const std::vector<gfxworld::world_surface>& surfaces);
		void build_charts();
		void grow_chart(unsigned int seed, unsigned int index, overlap_grid* grid);
		void split_chart(unsigned int index, float cell_size);
		bool is_folded(const lightmap_chart& chart, float cell_size) const;
		flat_triangle flatten(const lightmap_chart& chart, unsigned int triangle) const;
		void measure_charts(const light_scene& scene);
		float size_charts(float scale); // needed pages
		void fit_charts();
		void assign_pages(unsigned int page_count);
		bool pack_charts(unsigned int page_count);
		unsigned int pack_page(unsigned int page); // used height, 0 if the page is too small
	};
}
