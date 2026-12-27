#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::sound
{
	target::SndAliasData* convert_alias_data(const SndAliasData* source, utils::memory::allocator& allocator);

	void dump(SndBank* asset);
	void dump(SndBankTransient* asset);
	void dump(SndAsset* asset);
}
