#include <std_include.hpp>
#include "decalvolumematerial.hpp"

namespace zonetool::t10::converter::sat::decalvolumematerial
{
	void dump(GfxDecalVolumeMaterial* asset)
	{
		target::GfxDecalVolumeMaterial result{};
		copy_field(result.name, asset->name);
		std::ranges::copy_n(reference<target::GfxImage>(asset->channels), std::size(asset->channels), result.channels);
		copy_field(result.unknown38, asset->unknown38);
		result.flags = asset->flags;
		result.packedColorTint = asset->packedColorTint;
		result.unknown58 = asset->unknown64;
		result.unknown5C = 1.0f;
		result.alphaDissolveParms = asset->alphaDissolveParms;
		result.emissiveScale = asset->emissiveScale;
		result.unknown66 = asset->unknown6E;
		result.packedTemperatureBaseAndScale = asset->packedTemperatureBaseAndScale;
		copy_field(result.unknown6C, asset->unknown50);

		result.textureAtlasRowCount = asset->textureAtlasRowCount;
		result.textureAtlasColumnCount = asset->textureAtlasColumnCount;
		result.unknown7A = asset->unknown82;
		result.unknown7B = asset->unknown83;
		copy_field(result.unknown7C, asset->unknown84);
		dump_target<target::decal_volume_material>(target::ASSET_TYPE_DECAL_VOLUME_MATERIAL, &result);
	}
}
