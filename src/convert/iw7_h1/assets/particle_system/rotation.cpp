#include <std_include.hpp>

#include "../../include.hpp"
#include "rotation.hpp"

namespace zonetool::iw7::converter::h1::particle_system
{
	namespace
	{
		namespace target = zonetool::h1;

		using vector3 = std::array<float, 3>;

		vector3 rotate_axis(const float4& quat, const int axis)
		{
			const auto& q = quat.v;
			const auto next = (axis + 1) % 3;
			const auto last = (axis + 2) % 3;
			vector3 result{};
			result[axis] = 1.0f - 2.0f * (q[next] * q[next] + q[last] * q[last]);
			result[next] = 2.0f * (q[axis] * q[next] + q[3] * q[last]);
			result[last] = 2.0f * (q[axis] * q[last] - q[3] * q[next]);
			return result;
		}

		float dot(const vector3& a, const vector3& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		vector3 sprite_angles(const float4& quat)
		{
			const auto forward = rotate_axis(quat, 2);
			const auto left = rotate_axis(quat, 0);
			const auto length = std::hypot(forward[0], forward[1]);
			const auto pitch = std::atan2(-forward[2], length);
			const auto yaw = length > 0.001f ? std::atan2(forward[1], forward[0]) : 0.0f;

			const vector3 flat_left{-std::sin(yaw), std::cos(yaw), 0.0f};
			const vector3 flat_up{std::sin(pitch) * std::cos(yaw), std::sin(pitch) * std::sin(yaw), std::cos(pitch)};
			return {pitch, yaw, std::atan2(dot(left, flat_up), dot(left, flat_left))};
		}
	}

	void set_spawn_angles(const emitter_source& source, target::FxElemDef* elem)
	{
		const auto oriented = elem->elemType == target::FX_ELEM_TYPE_SPRITE_ORIENTED;
		if (oriented)
		{
			const auto module = source.find(PARTICLE_MODULE_INIT_ORIENTED_SPRITE, &ParticleModuleTypeDef::initOrientedSprite);
			const auto angles = sprite_angles(module ? module->m_orientationQuat : float4{{0.0f, 0.0f, 0.0f, 1.0f}});
			for (auto i = 0; i < 3; i++)
			{
				elem->spawnAngles[i].base = angles[i];
			}
		}

		const auto rotation = source.find(PARTICLE_MODULE_INIT_ROTATION_3D, &ParticleModuleTypeDef::initRotation3D);
		if (!rotation)
		{
			return;
		}

		for (auto i = 0; i < 3; i++)
		{
			const auto axis = oriented ? (i + 2) % 3 : i;
			elem->spawnAngles[i].base += rotation->m_rotationAngleMin.v[axis];
			elem->spawnAngles[i].amplitude = rotation->m_rotationAngleMax.v[axis] - rotation->m_rotationAngleMin.v[axis];
			elem->angularVelocity[i].base = rotation->m_rotationRateMin.v[axis] / 1000.0f;
			elem->angularVelocity[i].amplitude = (rotation->m_rotationRateMax.v[axis] - rotation->m_rotationRateMin.v[axis]) / 1000.0f;
		}
	}
}
