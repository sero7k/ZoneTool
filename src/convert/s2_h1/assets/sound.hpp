#pragma once

namespace zonetool::s2::converter::h1::sound
{
	bool dump_used(const std::string& name);
	const snd_alias_t* find_alias(const std::string& name);
}
