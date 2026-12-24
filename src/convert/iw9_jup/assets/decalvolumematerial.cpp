#include <std_include.hpp>

#include "../include.hpp"
#include "decalvolumematerial.hpp"

namespace zonetool::iw9::converter::jup::decalvolumematerial
{
	namespace
	{
		namespace target = zonetool::jup;

		std::uint32_t pack_srgb(const vec3_t& color)
		{
			std::uint32_t packed = 0;
			for (auto i = 0; i < 3; i++)
			{
				const auto linear = std::clamp(color[i], 0.0f, 1.0f);
				const auto srgb = linear <= 0.0031308f ? linear * 12.92f : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
				packed |= static_cast<std::uint32_t>(std::lround(srgb * 255.0f)) << (8 * i);
			}
			return packed;
		}
	}

	void dump(GfxDecalVolumeMaterial* asset)
	{
		static_assert(sizeof(target::GfxDecalVolumeMaterial) == sizeof(GfxDecalVolumeMaterial));

		target::GfxDecalVolumeMaterial converted;
		std::memcpy(&converted, asset, sizeof(converted));
		converted.packedColorTint = pack_srgb(asset->colorTint);
		converted.unknown64 = 0;
		converted.unknown68 = 0;

		target::decal_volume_material::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_DECAL_VOLUME_MATERIAL), target::get_asset_name(target::ASSET_TYPE_DECAL_VOLUME_MATERIAL, &converted));
	}
}
