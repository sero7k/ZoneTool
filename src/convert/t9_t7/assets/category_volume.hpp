#pragma once

namespace zonetool::t9::converter::t7::category_volume
{
	inline float get_weight(const GfxWorldCategoryVolume& volume, const unsigned int category, const std::array<float, 3>& point) // 0x7FF6E453AEA0
	{
		auto inside = 1.0f;
		for (auto i = 0; i < 6; i++)
		{
			const auto* plane = volume.planes[i];
			const auto distance = plane[0] * point[0] + plane[1] * point[1] + plane[2] * point[2] + plane[3];
			inside *= std::clamp(distance * volume.falloffs[i], 0.0f, 1.0f);
		}

		return std::min(inside * inside * (3.0f - 2.0f * inside) * volume.weights[category], 1.0f);
	}
}
