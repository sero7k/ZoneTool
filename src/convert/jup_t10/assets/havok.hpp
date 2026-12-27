#pragma once

#include <formats/havok_tagfile.hpp>

namespace zonetool::jup::converter::t10::havok
{
	const ::havok::tagfile::file& source_compendium();
	std::string convert_tagfile(std::string_view data, std::string_view owner);
}
