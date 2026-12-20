#pragma once

namespace zonetool::t9::converter::t7::clipmap
{
	using vec3 = std::array<float, 3>;
	using dvec3 = std::array<double, 3>;

	struct hull_plane
	{
		dvec3 normal;
		double distance;
	};

	struct collision_triangle
	{
		std::array<vec3, 3> verts;
		std::uint16_t material;
	};

	struct box
	{
		vec3 min{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
		vec3 max{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};

		void include(const vec3& point)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				this->min[axis] = std::min(this->min[axis], point[axis]);
				this->max[axis] = std::max(this->max[axis], point[axis]);
			}
		}

		void include(const box& other)
		{
			this->include(other.min);
			this->include(other.max);
		}

		bool empty() const
		{
			return this->min[0] > this->max[0];
		}
	};

	struct collision_output
	{
		std::vector<zonetool::t7::CollisionAabbTree> aabb_trees;
		std::vector<zonetool::t7::CollisionPartition> partitions;
		std::vector<vec3> verts;
		std::vector<std::uint32_t> tri_indices;
		std::vector<std::uint32_t> unique_indices;
		std::vector<std::array<vec3, 3>> tri_verts;
		std::map<vec3, std::uint32_t> vert_lookup;
	};

	void dump(const ClipMap* asset, const std::string& map_name);
}
