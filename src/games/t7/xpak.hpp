#pragma once

namespace zonetool::t7::xpak
{
	std::vector<std::uint8_t> read(std::uint64_t key, std::size_t size, bool allow_short = false);
	void add_folder(const std::filesystem::path& folder);
	void clear();
}
