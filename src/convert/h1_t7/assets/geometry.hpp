#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::geometry
{
	using vec3 = std::array<float, 3>;
	using triangle = std::array<vec3, 3>;

	struct box
	{
		vec3 min{FLT_MAX, FLT_MAX, FLT_MAX};
		vec3 max{-FLT_MAX, -FLT_MAX, -FLT_MAX};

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

	inline vec3 to_vec3(const float* v)
	{
		return {v[0], v[1], v[2]};
	}

	inline box to_box(const Bounds& bounds)
	{
		box result;
		for (auto axis = 0; axis < 3; axis++)
		{
			result.min[axis] = bounds.midPoint[axis] - bounds.halfSize[axis];
			result.max[axis] = bounds.midPoint[axis] + bounds.halfSize[axis];
		}

		return result;
	}

	inline vec3 subtract(const vec3& a, const vec3& b)
	{
		return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
	}

	inline vec3 scale(const vec3& v, const float factor)
	{
		return {v[0] * factor, v[1] * factor, v[2] * factor};
	}

	inline vec3 cross(const vec3& a, const vec3& b)
	{
		return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
	}

	inline float dot(const vec3& a, const vec3& b)
	{
		return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
	}

	inline float length(const vec3& v)
	{
		return std::sqrt(dot(v, v));
	}

	inline float triangle_area(const vec3& a, const vec3& b, const vec3& c)
	{
		return 0.5f * length(cross(subtract(b, a), subtract(c, a)));
	}

	inline float uv_area(const std::array<float, 2>& a, const std::array<float, 2>& b, const std::array<float, 2>& c)
	{
		return 0.5f * std::abs((b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1]));
	}

	inline std::uint32_t convert_normal(const PackedUnitVec& normal)
	{
		return normal.packed & 0x3FFFFFFF;
	}

	inline std::uint32_t convert_tangent(const PackedUnitVec& tangent, const float binormal_sign)
	{
		return (tangent.packed & 0x3FFFFFFF) | (binormal_sign > 0.0f ? 0xC0000000 : 0u);
	}

	template <typename T>
	T* copy_array(const std::vector<T>& values, utils::memory::allocator& allocator)
	{
		if (values.empty())
		{
			return nullptr;
		}

		auto* result = allocator.allocate_array<T>(values.size());
		std::ranges::copy(values, result);
		return result;
	}
}
