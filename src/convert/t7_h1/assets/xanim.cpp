#include <std_include.hpp>
#include "xanim.hpp"

namespace zonetool::t7::converter::h1::xanim
{
	std::string use(const XAnimParts* asset)
	{
		return asset && asset->name ? asset->name : "";
	}
}
