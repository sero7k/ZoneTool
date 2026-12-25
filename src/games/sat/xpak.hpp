#pragma once

namespace zonetool::sat::xpak
{
	std::optional<std::string> read(std::uint64_t key);
	std::string find_package(std::uint64_t key);

	void add_build_entry(std::uint64_t key);
	void write_build_entries(const std::string& zone_name);
}
