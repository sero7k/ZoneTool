#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::mapents
{
	void convert_scriptables(const MapEntsScriptables& source, target::MapEntsScriptables& result, utils::memory::allocator& allocator);
	void convert_unknown_4a0(const MapEntsUnknown4A0& source, target::MapEntsUnknown4A0& result, utils::memory::allocator& allocator);

	void dump(MapEnts* asset);
	void dump(MapEntsTrZone* asset);
}
