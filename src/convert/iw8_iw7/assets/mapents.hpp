#pragma once

namespace zonetool::iw8::converter::iw7::mapents
{
	const char* get_alias_name(const SndAliasLookup& lookup, const SndAliasList* list);
	void convert_triggers(const MapTriggers& source, zonetool::iw7::MapTriggers& converted, utils::memory::allocator& allocator);
	unsigned int get_dynent_count();
	void dump(MapEnts* asset);
}
