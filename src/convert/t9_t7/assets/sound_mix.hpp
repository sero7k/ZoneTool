#pragma once

namespace zonetool::t9::converter::t7::sound_mix
{
	std::uint32_t hash_name(std::string_view name);
	std::vector<const void*> find_source_assets(XAssetType type);
	using alias_contexts = std::array<zonetool::t7::SndAliasContext, 4>;
	std::optional<alias_contexts> convert_contexts(const SndAliasContext* source);
	void set_parameters(zonetool::t7::SndAlias& alias, const SndAliasInfo* info, bool looping);
	void add_rooms(zonetool::t7::SndBank& bank, const std::vector<const SndRoom*>& rooms, const std::set<std::string>& room_names,
		const std::set<std::string>& alias_names, utils::memory::allocator& allocator);
}
