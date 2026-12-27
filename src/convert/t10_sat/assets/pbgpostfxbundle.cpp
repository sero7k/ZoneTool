#include <std_include.hpp>
#include "pbgpostfxbundle.hpp"

namespace zonetool::t10::converter::sat::pbgpostfxbundle
{
	void dump(PbgPostFxBundle* asset)
	{
		if (std::ranges::any_of(asset->unknown1F90, [](const char value) { return value != 0; }))
		{
			ZONETOOL_WARNING("Post fx bundle \"%s\": the shader constant tables are not converted to SAT", xhash_name(asset->name).data());
		}

		auto result = std::make_unique<target::PbgPostFxBundle>();
		copy_field(result->name, asset->name);
		copy_field(result->unknown8, asset->unknown8);
		copy_field(result->unknown14, asset->unknown10);
		copy_field(result->unknown1F44, std::array{0.1f, 1.0f, 0.4f, 0.05f, -8.0f, 0.02f});
		copy_field(result->unknown1F5C, asset->unknown1F40);
		result->unknown1FA0[0] = reference<target::GfxImage>(asset->unknown1F80);
		result->unknown1FA0[1] = reference<target::GfxImage>(asset->unknown1F88);
		copy_field(result->unknown1788C, asset->unknown17864);

		dump_target<target::pbg_postfx_bundle>(target::ASSET_TYPE_PBGPOSTFXBUNDLE, result.get());
	}
}
