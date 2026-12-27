#include <std_include.hpp>
#include "lightstate.hpp"
#include "name_hash.hpp"

namespace zonetool::t10::converter::sat::lightstate
{
	void dump(LightState* asset)
	{
		utils::memory::allocator allocator;
		target::LightState result{};

		copy_field(result.name, asset->name);
		copy_field(result.unknown8, asset->unknown8);
		copy_field(result.sunColor, asset->sunColor);
		result.sunIntensity = asset->sunIntensity;
		result.unknown28 = asset->unknown28;
		copy_field(result.sunAngles, asset->sunAngles);
		copy_field(result.unknown38, asset->unknown38);
		result.unknown4C = asset->unknown4C;
		copy_field(result.unknown50, asset->unknown50);
		result.unknown60 = static_cast<unsigned char>(asset->unknown60);
		result.unknown64 = asset->unknown64;
		copy_field(result.unknown68, asset->unknown68);
		copy_field(result.unknown78, asset->unknown78);
		result.unknown80 = asset->unknown80;
		result.unknown84 = asset->unknown84;
		result.unknown88 = asset->unknown88;
		result.unknown8C = asset->unknown8C;
		result.image = reference<target::GfxImage>(asset->image);
		result.vfx = reference<target::ParticleSystemDef>(asset->vfx);
		copy_field(result.unknownA0, asset->unknownA0);
		result.material0 = reference<target::Material>(asset->material0);
		result.material1 = reference<target::Material>(asset->material1);
		result.image0 = reference<target::GfxImage>(asset->image0);
		result.image1 = reference<target::GfxImage>(asset->image1);

		if (asset->unknownD0 && *asset->unknownD0)
		{
			result.unknownD0 = allocator.allocate<std::uint64_t>();
			*result.unknownD0 = name_hash::compute(asset->unknownD0);
			result.unknownD0Count = 1;
		}

		if (asset->unknownD8)
		{
			ZONETOOL_WARNING("lightstate %016llX: the string \"%s\" has no known SAT field", asset->name.value, asset->unknownD8);
		}

		dump_target<target::light_state>(target::ASSET_TYPE_LIGHTSTATE, &result);
	}
}
