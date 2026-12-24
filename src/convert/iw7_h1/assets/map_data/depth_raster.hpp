#pragma once

#include "alpha_mask.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	using raster_plane = std::array<double, 3>;

	struct raster_vertex // inside the view x and y are 0 to w
	{
		double x;
		double y;
		double w;
		double s;
		double t;
		double alpha;
	};

	struct mask_planes // all divided by w
	{
		raster_plane inverse_w;
		raster_plane s;
		raster_plane t;
		raster_plane alpha;
	};

	class depth_raster
	{
	public:
		depth_raster(std::uint32_t size, double near_plane, double far_plane);

		void draw(const std::array<raster_vertex, 3>& triangle, std::uint32_t cull, const alpha_mask* mask);
		std::vector<float> resolve() const;

	private:
		std::uint32_t size_;
		double near_plane_;
		double far_plane_;
		std::vector<float> depth_;
		std::vector<std::array<double, 2>> spans_;

		void trace_edge(raster_vertex from, raster_vertex to);
		std::pair<std::uint32_t, std::uint32_t> trace_polygon(std::span<raster_vertex> polygon);
		double get_lod(const mask_planes& planes, const alpha_mask& mask, double u, double v) const;
	};
}
