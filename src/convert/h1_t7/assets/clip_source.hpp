#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::clip_source
{
	constexpr std::uint32_t player_contents = CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_PLAYERCLIP;

	struct plane
	{
		geometry::vec3 normal;
		float distance;
	};

	std::vector<plane> read_brush_planes(const ClipInfo& info, std::uint32_t brush); // -x, -y, -z, +x, +y, +z, sides
	std::vector<geometry::vec3> find_corners(const std::vector<plane>& planes);
	geometry::triangle read_triangle(const PatchesCollisionData& patches, const CollisionPartition& partition, std::uint32_t index); // in the winding of BO3

	class solid_query
	{
	public:
		explicit solid_query(const clipMap_t* clip_map);

		std::optional<float> trace(const geometry::vec3& start, const geometry::vec3& end) const; // fraction of the way

	private:
		struct cell
		{
			std::vector<std::uint32_t> solids;
			std::vector<std::uint32_t> triangles;
		};

		std::vector<std::vector<plane>> solids_;
		std::vector<geometry::triangle> triangles_;
		std::map<std::pair<int, int>, cell> cells_; // columns
	};
}
