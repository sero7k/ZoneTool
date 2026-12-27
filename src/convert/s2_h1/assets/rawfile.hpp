#pragma once

namespace zonetool::s2::converter::h1::rawfile
{
	std::optional<std::string> convert_dvar_name(std::string_view name);
	void dump(zonetool::s2::RawFile* asset);
}
