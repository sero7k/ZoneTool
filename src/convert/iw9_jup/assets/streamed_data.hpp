#pragma once

namespace zonetool::iw9::converter::jup::streamed_data
{
	std::optional<std::string> read(std::uint64_t key);
	void dump(std::uint64_t key, std::string_view data);
	bool dump_entry(std::uint64_t key, const std::string& owner);
}
