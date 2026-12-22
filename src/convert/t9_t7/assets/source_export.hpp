#pragma once

namespace zonetool::t9::converter::t7::source_export
{
	struct source_vertex
	{
		float position[3];
		float normal[3];
		float uv[2];
		std::uint32_t color;
	};

	struct source_surface
	{
		const Material* material;
		std::vector<source_vertex> vertices;
		std::vector<std::uint32_t> indices;
	};

	struct source_box
	{
		float mins[2];
		float maxs[2];

		bool overlaps(const float* other_mins, const float* other_maxs) const
		{
			return other_mins[0] < this->maxs[0] && other_maxs[0] > this->mins[0] && other_mins[1] < this->maxs[1] && other_maxs[1] > this->mins[1];
		}
	};

	bool enabled();
	void dump(const Districts* districts, const ClipMap* clip_map, const TerrainGfx* terrain, const std::string& map_name);
}
