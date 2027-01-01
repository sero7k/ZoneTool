#pragma once

namespace zonetool::t9::converter::t7::category_volume
{
	struct volume
	{
		unsigned int kind; // 0 cones, 1 spheres, 2 boxes, 3 outer boxes, a lower kind goes over a higher one (0x7FF6E453BA82)
		const GfxWorldVolumeHeader* source;
	};

	inline volume find(const GfxWorldCellData& cells, const std::uint16_t reference)
	{
		const auto index = static_cast<unsigned int>(reference >> 2);
		switch (const auto kind = reference & 3u)
		{
		case 0:
			return {kind, cells.coneVolumes && index < cells.values2Count ? &cells.coneVolumes[index] : nullptr};
		case 1:
			return {kind, cells.sphereVolumes && index < cells.values3Count ? &cells.sphereVolumes[index] : nullptr};
		case 2:
			return {kind, cells.boxVolumes && index < cells.values4Count ? &cells.boxVolumes[index] : nullptr};
		default:
			return {kind, cells.outerVolumes && index < cells.values5Count ? &cells.outerVolumes[index] : nullptr};
		}
	}

	inline float get_share(const GfxWorldConeVolume& volume, const std::array<float, 3>& point)
	{
		const float offset[3]{volume.origin[0] - point[0], volume.origin[1] - point[1], volume.origin[2] - point[2]};
		const auto squared = offset[0] * offset[0] + offset[1] * offset[1] + offset[2] * offset[2];
		if (squared > volume.radiusSquared || squared <= 0.0f)
		{
			return 0.0f;
		}

		const auto distance = std::sqrt(squared);
		const auto cosine = (offset[0] * volume.axis[0] + offset[1] * volume.axis[1] + offset[2] * volume.axis[2]) / distance;
		return std::clamp(distance * volume.distanceScale + volume.distanceOffset, 0.0f, 1.0f)
			* std::clamp(std::clamp(cosine, 0.0f, 1.0f) * volume.angleScale + volume.angleOffset, 0.0f, 1.0f);
	}

	inline float get_share(const GfxWorldSphereVolume& volume, const std::array<float, 3>& point)
	{
		const auto distance = std::hypot(volume.origin[0] - point[0], volume.origin[1] - point[1], volume.origin[2] - point[2]);
		return distance * distance > volume.radiusSquared ? 0.0f : std::clamp(distance * volume.distanceScale + volume.distanceOffset, 0.0f, 1.0f);
	}

	inline float get_share(const GfxWorldCategoryVolume& volume, const std::array<float, 3>& point) // 0x7FF6E453AEA0
	{
		auto inside = 1.0f;
		for (auto i = 0; i < 6; i++)
		{
			const auto* plane = volume.planes[i];
			const auto distance = plane[0] * point[0] + plane[1] * point[1] + plane[2] * point[2] + plane[3];
			inside *= std::clamp(distance * volume.falloffs[i], 0.0f, 1.0f);
		}

		return inside;
	}

	inline float get_weight(const volume& volume, const unsigned int category, const std::array<float, 3>& point)
	{
		const auto share = volume.kind == 0 ? get_share(static_cast<const GfxWorldConeVolume&>(*volume.source), point)
			: volume.kind == 1 ? get_share(static_cast<const GfxWorldSphereVolume&>(*volume.source), point) : get_share(static_cast<const GfxWorldCategoryVolume&>(*volume.source), point);
		const auto by_view = volume.kind == 0 && volume.source->flags & GFX_WORLD_VOLUME_BY_VIEW;
		const auto smooth = by_view ? share * share * (0.5f - 0.25f * share) : share * share * (3.0f - 2.0f * share); // mean over all views
		return std::min(smooth * volume.source->weights[category], 1.0f);
	}
}
