#pragma once

namespace zonetool::s2::converter::h1::soundtables
{
	std::string convert_reverb_preset(const std::string& name);
	void dump(zonetool::s2::StringTable* asset);
}
