#pragma once

namespace zonetool::jup::xpak
{
	std::optional<std::string> read(std::uint64_t key);

	void add_build_entry(std::uint64_t key);
	void write_build_entries(const std::string& zone_name);
}
