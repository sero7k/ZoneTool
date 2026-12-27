#pragma once

namespace zonetool::iw7::converter::h1::clipmap
{
	using vec3 = std::array<float, 3>;

	template <typename T>
	std::array<T, 3> operator-(const std::array<T, 3>& a, const std::array<T, 3>& b)
	{
		return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
	}

	template <typename T>
	std::array<T, 3> cross(const std::array<T, 3>& a, const std::array<T, 3>& b)
	{
		return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
	}

	template <typename T>
	T dot(const std::array<T, 3>& a, const std::array<T, 3>& b)
	{
		return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
	}

	template <typename T>
	T length(const std::array<T, 3>& a)
	{
		return std::sqrt(dot(a, a));
	}

	inline vec3 scale_point(const vec3& point, const float scale)
	{
		return {point[0] * scale, point[1] * scale, point[2] * scale};
	}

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

		void expand(const float distance)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				this->min[axis] -= distance;
				this->max[axis] += distance;
			}
		}

		bool empty() const
		{
			return this->min[0] > this->max[0];
		}

		vec3 center() const
		{
			return {(this->min[0] + this->max[0]) * 0.5f, (this->min[1] + this->max[1]) * 0.5f, (this->min[2] + this->max[2]) * 0.5f};
		}

		int longest_axis() const
		{
			const auto size = this->max - this->min;
			return static_cast<int>(std::ranges::max_element(size) - size.begin());
		}
	};

	struct placement
	{
		std::array<vec3, 3> axis{{{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
		vec3 origin{};

		vec3 apply(const vec3& point) const
		{
			auto result = this->origin;
			for (auto row = 0; row < 3; row++)
			{
				for (auto column = 0; column < 3; column++)
				{
					result[column] += point[row] * this->axis[row][column];
				}
			}

			return result;
		}
	};

	struct collision_triangle
	{
		std::array<vec3, 3> verts;
		std::uint16_t material;
	};

	struct collision_material
	{
		int contents;
		int surface_flags;

		auto operator<=>(const collision_material&) const = default;
	};

	struct collision_output
	{
		std::vector<zonetool::h1::CollisionAabbTree> aabb_trees;
		std::vector<zonetool::h1::CollisionPartition> partitions;
		std::vector<vec3> verts;
		std::vector<std::uint16_t> tri_indices;
		std::vector<std::array<vec3, 3>> tri_verts;
		std::map<vec3, std::uint32_t> vert_lookup;
	};

	struct collision_roots
	{
		unsigned int first{};
		unsigned int count{};
		int contents{};
		box bounds;
	};

	struct collision_set
	{
		collision_output output;
		collision_roots world;
		std::vector<collision_roots> models;
	};

	inline box triangle_bounds(const collision_triangle& triangle)
	{
		box bounds;
		for (const auto& vert : triangle.verts)
		{
			bounds.include(vert);
		}

		return bounds;
	}

	template <typename B>
	void set_bounds(B& bounds, const box& source)
	{
		for (auto axis = 0; axis < 3; axis++)
		{
			bounds.midPoint[axis] = (source.min[axis] + source.max[axis]) * 0.5f;
			bounds.halfSize[axis] = (source.max[axis] - source.min[axis]) * 0.5f;
		}
	}

	template <typename T>
	T* copy_vector(const std::vector<T>& values, utils::memory::allocator& allocator)
	{
		auto* result = allocator.allocate_array<T>(values.size());
		std::copy(values.begin(), values.end(), result);
		return result;
	}
}
