#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::exposure_zones
	{
		struct zone
		{
			float mins[3];
			float maxs[3];
			int level; // half EV steps, plus level_stride for each set of limits
		};

		struct map_exposure
		{
			std::vector<zone> zones;
			std::optional<int> base_level;
		};

		struct exposure_limits // sub_141CF0B70
		{
			float compensation = 1.0f;
			float low = 0.0f;
			float high = std::numeric_limits<float>::max();

			float apply(const float value) const
			{
				return std::max(std::min(value * this->compensation, this->high), this->low);
			}

			bool operator==(const exposure_limits&) const = default;
		};

		struct matrix
		{
			float m[3][3];

			explicit matrix(const vec3_t& angles)
			{
				const auto deg2rad = 0.01745329252f;
				const auto sp = std::sin(angles[0] * deg2rad), cp = std::cos(angles[0] * deg2rad);
				const auto sy = std::sin(angles[1] * deg2rad), cy = std::cos(angles[1] * deg2rad);
				const auto sr = std::sin(angles[2] * deg2rad), cr = std::cos(angles[2] * deg2rad);
				const float axis[3][3] =
				{
					{ cp * cy, cp * sy, -sp },
					{ sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, sr * cp },
					{ cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp },
				};
				for (auto i = 0; i < 3; i++)
				{
					for (auto j = 0; j < 3; j++)
					{
						m[i][j] = axis[j][i];
					}
				}
			}

			void to_local(const float point[3], const vec3_t& origin, float (&out)[3]) const
			{
				for (auto i = 0; i < 3; i++)
				{
					out[i] = 0.0f;
					for (auto j = 0; j < 3; j++)
					{
						out[i] += m[i][j] * (point[j] - origin[j]);
					}
				}
			}
		};

		struct lattice
		{
			float origin[3]{};
			int size[3]{};
			std::vector<float> values;
			std::vector<std::uint32_t> limits; // of each cell

			std::size_t index(const int x, const int y, const int z) const
			{
				return (static_cast<std::size_t>(z) * this->size[1] + y) * this->size[0] + x;
			}

			float& at(const int x, const int y, const int z)
			{
				return this->values[this->index(x, y, z)];
			}

			std::uint32_t limits_at(const int x, const int y, const int z) const
			{
				return this->limits[this->index(x, y, z)];
			}
		};

		struct key_curve // cs_logaccumfinish
		{
			float start = 0.0f;
			float power = 1.0f;
			float base = 1.0f;
			float gain = 0.0f;

			float at(const float metered) const
			{
				return 2.2f * std::log2(this->base + this->gain * std::pow(std::max(metered - this->start, 0.0f), this->power));
			}
		};

		struct span
		{
			float low = std::numeric_limits<float>::max();
			float high = std::numeric_limits<float>::lowest();
		};

		const map_exposure& build(const GfxWorld* world);
		const map_exposure& current();
		void clear();
		float ev_at(const GfxWorld* world, const float point[3]);

		std::string vision_name(const std::string& map, int level);
		std::string vision_keys(int level);
	}
}
