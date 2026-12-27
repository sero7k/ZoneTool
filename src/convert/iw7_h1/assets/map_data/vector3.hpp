#pragma once

namespace zonetool::iw7::converter::h1::map_data
{
	struct vector3
	{
		float x{};
		float y{};
		float z{};
	};

	inline float& get_axis(vector3& value, const std::uint32_t axis)
	{
		return axis == 0 ? value.x : axis == 1 ? value.y : value.z;
	}

	inline float get_axis(const vector3& value, const std::uint32_t axis)
	{
		return axis == 0 ? value.x : axis == 1 ? value.y : value.z;
	}

	inline vector3 to_vector(const float* value)
	{
		return {value[0], value[1], value[2]};
	}

	inline vector3 operator+(const vector3& a, const vector3& b)
	{
		return {a.x + b.x, a.y + b.y, a.z + b.z};
	}

	inline vector3 operator-(const vector3& a, const vector3& b)
	{
		return {a.x - b.x, a.y - b.y, a.z - b.z};
	}

	inline vector3 operator*(const vector3& a, const float scale)
	{
		return {a.x * scale, a.y * scale, a.z * scale};
	}

	inline vector3 operator*(const vector3& a, const vector3& b)
	{
		return {a.x * b.x, a.y * b.y, a.z * b.z};
	}

	inline vector3 abs(const vector3& value)
	{
		return {std::abs(value.x), std::abs(value.y), std::abs(value.z)};
	}

	inline vector3 min(const vector3& a, const vector3& b)
	{
		return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)};
	}

	inline vector3 max(const vector3& a, const vector3& b)
	{
		return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)};
	}

	inline float dot(const vector3& a, const vector3& b)
	{
		return a.x * b.x + a.y * b.y + a.z * b.z;
	}

	inline vector3 cross(const vector3& a, const vector3& b)
	{
		return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
	}

	inline float length(const vector3& value)
	{
		return std::sqrt(dot(value, value));
	}

	inline vector3 normalize(const vector3& value)
	{
		const auto size = length(value);
		return size > 0.0f ? value * (1.0f / size) : vector3{};
	}

	struct box
	{
		vector3 mins{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
		vector3 maxs{std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest()};

		void add(const vector3& point)
		{
			this->mins = min(this->mins, point);
			this->maxs = max(this->maxs, point);
		}

		void add(const box& other)
		{
			this->mins = min(this->mins, other.mins);
			this->maxs = max(this->maxs, other.maxs);
		}

		bool is_empty() const
		{
			return this->mins.x > this->maxs.x || this->mins.y > this->maxs.y || this->mins.z > this->maxs.z;
		}

		vector3 center() const
		{
			return (this->mins + this->maxs) * 0.5f;
		}

		vector3 half_size() const
		{
			return (this->maxs - this->mins) * 0.5f;
		}
	};

	inline bool overlaps(const box& a, const box& b)
	{
		return a.mins.x <= b.maxs.x && a.maxs.x >= b.mins.x && a.mins.y <= b.maxs.y && a.maxs.y >= b.mins.y && a.mins.z <= b.maxs.z && a.maxs.z >= b.mins.z;
	}

	inline float get_distance_to(const box& bounds, const vector3& point)
	{
		return length(max(max(bounds.mins - point, point - bounds.maxs), {}));
	}

	inline box intersect(const box& a, const box& b)
	{
		return {max(a.mins, b.mins), min(a.maxs, b.maxs)};
	}
}
