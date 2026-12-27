#pragma once

namespace zonetool::iw9::converter::jup::pathdata
{
	bool is_ttlos(const RawFile* asset);
	void dump_ttlos(const RawFile* asset);
	void dump(PathData* asset);
	void dump(AIMarkup* asset);
}
