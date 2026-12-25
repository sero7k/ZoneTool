#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::misc
{
	inline constexpr std::array map_packages = {"mp25", "boot", "codhq25a", "common25"};

	void dump(KeyValuePairs* asset);
	void dump(RawFile* asset);
	void dump(MaterialSfxTable* asset);
	void dump(Movie* asset);
	void dump(HwConfig* asset);
	void dump(ScriptBundle* asset);
	void dump(GfxDecalVolumeMask* asset);
}
