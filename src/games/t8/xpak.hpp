#pragma once

namespace zonetool::t8::xpak
{
	std::optional<std::string> read(std::uint64_t key, std::size_t size);
	std::optional<std::string> read_whole(std::uint64_t key); // an entry of unknown size
}
