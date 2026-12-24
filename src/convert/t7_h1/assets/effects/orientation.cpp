#include <std_include.hpp>
#include "orientation.hpp"

namespace zonetool::t7::converter::h1::effects
{
	namespace
	{
		int read_signed(const unsigned int packed, const int shift, const int bits)
		{
			return static_cast<int>(packed << (32 - bits - shift)) >> (32 - bits);
		}

		axes unpack_rotation(const unsigned int packed) // 0x1414AF057
		{
			const std::array others
			{
				static_cast<float>(read_signed(packed, 0, 9)) / 255.0f,
				static_cast<float>(read_signed(packed, 9, 10)) / 511.0f,
				static_cast<float>(read_signed(packed, 19, 10)) / 511.0f,
				1.0f,
			};

			const auto length = std::sqrt(others[0] * others[0] + others[1] * others[1] + others[2] * others[2] + 1.0f);
			const auto scale = (packed & 0x80000000 ? -1.0f : 1.0f) / length;
			const auto first = packed >> 29 & 3;
			const auto x = others[first] * scale;
			const auto y = others[(first + 1) & 3] * scale;
			const auto z = others[(first + 2) & 3] * scale;
			const auto w = others[(first + 3) & 3] * scale;
			return
			{{
				{1.0f - 2.0f * (y * y + z * z), 2.0f * (x * y + z * w), 2.0f * (x * z - y * w)},
				{2.0f * (x * y - z * w), 1.0f - 2.0f * (x * x + z * z), 2.0f * (y * z + x * w)},
				{2.0f * (x * z + y * w), 2.0f * (y * z - x * w), 1.0f - 2.0f * (x * x + y * y)},
			}};
		}

		axes multiply(const axes& first, const axes& second)
		{
			axes result{};
			for (auto row = 0; row < 3; row++)
			{
				for (auto column = 0; column < 3; column++)
				{
					for (auto i = 0; i < 3; i++)
					{
						result[row][column] += first[row][i] * second[i][column];
					}
				}
			}

			return result;
		}

		bool is_fixed(const FxElemDef* elem, const int angle)
		{
			return elem->spawnAngles[angle].amplitude == 0.0f && elem->angularVelocity[angle].base == 0.0f && elem->angularVelocity[angle].amplitude == 0.0f;
		}
	}

	axes angles_to_axes(const std::array<float, 3>& angles)
	{
		const auto sp = std::sin(angles[0]), cp = std::cos(angles[0]);
		const auto sy = std::sin(angles[1]), cy = std::cos(angles[1]);
		const auto sr = std::sin(angles[2]), cr = std::cos(angles[2]);
		return
		{{
			{cp * cy, cp * sy, -sp},
			{sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, sr * cp},
			{cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp},
		}};
	}

	std::array<float, 3> axes_to_angles(const axes& rotation)
	{
		const auto pitch = -std::asin(std::clamp(rotation[0][2], -1.0f, 1.0f));
		if (std::hypot(rotation[0][0], rotation[0][1]) < 1.0e-3f) // straight up or down
		{
			return {pitch, std::atan2(-rotation[1][0], rotation[1][1]), 0.0f};
		}

		return {pitch, std::atan2(rotation[0][1], rotation[0][0]), std::atan2(rotation[1][2], rotation[2][2])};
	}

	bool rotate_spawn_angles(const FxElemDef* elem, target::FxElemDef& result)
	{
		const auto rotation = unpack_rotation(elem->rotationAxis);
		const std::array base{elem->spawnAngles[0].base, elem->spawnAngles[1].base, elem->spawnAngles[2].base};
		const auto turns_up_axis_only = rotation[2][2] > 0.9999f;
		if (turns_up_axis_only)
		{
			result.spawnAngles[1].base = base[1] + std::atan2(rotation[0][1], rotation[0][0]);
			return true;
		}

		const auto angles = axes_to_angles(multiply(angles_to_axes(base), rotation));
		for (auto i = 0; i < 3; i++)
		{
			result.spawnAngles[i].base = angles[i];
		}

		return is_fixed(elem, 0) && is_fixed(elem, 1);
	}
}
