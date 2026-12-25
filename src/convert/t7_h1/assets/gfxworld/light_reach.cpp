#include <std_include.hpp>
#include "light_reach.hpp"

namespace zonetool::t7::converter::h1::gfxworld
{
	namespace
	{
		float get_squared_distance(const target::ComPrimaryLight& light, const target::Bounds& bounds)
		{
			auto result = 0.0f;
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto outside = std::abs(bounds.midPoint[axis] - light.origin[axis]) - bounds.halfSize[axis] - std::abs(light.bulbLength[axis]);
				result += outside > 0.0f ? outside * outside : 0.0f;
			}

			return result;
		}
	}

	bool reaches(const target::ComPrimaryLight& light, const target::Bounds& bounds)
	{
		if (light.type != target::GFX_LIGHT_TYPE_SPOT && light.type != target::GFX_LIGHT_TYPE_OMNI)
		{
			return false;
		}

		if (get_squared_distance(light, bounds) > light.radius * light.radius)
		{
			return false;
		}

		auto distance = 0.0f, depth = 0.0f;
		for (auto axis = 0; axis < 3; axis++)
		{
			const auto delta = bounds.midPoint[axis] - light.origin[axis];
			distance += delta * delta;
			depth -= delta * light.dir[axis]; // dir points to the light
		}

		distance = std::sqrt(distance);
		const auto radius = std::hypot(bounds.halfSize[0], bounds.halfSize[1], bounds.halfSize[2]) + std::hypot(light.bulbLength[0], light.bulbLength[1], light.bulbLength[2]);
		if (light.type == target::GFX_LIGHT_TYPE_OMNI || distance <= radius)
		{
			return true;
		}

		const auto angle = std::acos(std::clamp(depth / distance, -1.0f, 1.0f));
		return angle <= std::acos(std::clamp(light.cosHalfFovOuter, -1.0f, 1.0f)) + std::asin(radius / distance);
	}
}
