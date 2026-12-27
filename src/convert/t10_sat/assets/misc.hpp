#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::misc
{
	void dump(KeyValuePairs* asset);
	void dump(RawFile* asset);
	void dump(MaterialSfxTable* asset);
	void dump(Movie* asset);
	void dump(HwConfig* asset);
	void dump(ScriptBundle* asset);
	void dump(GfxDecalVolumeMask* asset);
}
