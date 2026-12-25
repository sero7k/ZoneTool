#pragma once

#include <formats/havok_tagfile.hpp>

namespace zonetool::t10::converter::sat::havok
{
	const std::vector<::havok::tagfile::type_info>& shape_list_types();
	const std::vector<::havok::tagfile::type_info>& relative_types();
}
