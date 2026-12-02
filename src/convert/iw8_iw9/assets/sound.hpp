#pragma once

namespace zonetool::iw8::converter::iw9::sound
{
	std::uint64_t alias_hash(std::string_view alias);
	void require_alias(std::string_view alias);
	void dump(SndBankResident* asset);
	void finish(const std::string& zone_name);
}
