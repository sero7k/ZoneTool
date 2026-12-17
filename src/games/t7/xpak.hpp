#pragma once

namespace zonetool::t7::xpak
{
	std::vector<std::uint8_t> read(std::uint64_t key, std::size_t size);
	void clear();

	std::uint64_t make_key(std::string_view data);
	void write(const std::filesystem::path& path, const std::vector<std::uint64_t>& keys, const std::function<std::string(std::uint64_t)>& read_entry);
}
