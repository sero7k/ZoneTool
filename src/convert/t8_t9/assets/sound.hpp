#pragma once
#include "../include.hpp"

namespace zonetool::t8::converter::t9::sound
{
	zonetool::t9::SndBank* convert(const SndBank* source, converted_assets& assets);
	std::optional<std::string> read(std::uint64_t id); // a sound of an asset bank file of the converted banks
	void clear();
}
