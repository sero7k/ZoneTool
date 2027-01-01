#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::hdr_cube
{
	using geometry::vec3;

	class cube
	{
	public:
		cube(std::size_t size, std::size_t level_count);

		vec3& at(std::size_t level, std::size_t face, std::size_t x, std::size_t y);
		const vec3& at(std::size_t level, std::size_t face, std::size_t x, std::size_t y) const;
		vec3 sample(const vec3& direction, float level) const;
		std::size_t size() const;
		std::size_t level_count() const;

	private:
		std::size_t size_;
		std::vector<std::vector<vec3>> levels_; // the faces of a level one after the other

		vec3 sample_level(const vec3& direction, std::size_t level) const;
	};

	vec3 get_direction(std::size_t face, float s, float t); // not normalized, s and t from -1 to 1
	std::optional<cube> load(const GfxImage* asset);
	std::string compress(const std::vector<vec3>& texels, std::size_t width, std::size_t height); // BC6H
}
