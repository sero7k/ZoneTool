#include <std_include.hpp>
#include "xmodel.hpp"

namespace zonetool::t7::converter::h1::xmodel
{
	std::string use(const XModel* asset)
	{
		return asset && asset->name ? asset->name : "";
	}

	void finish()
	{
	}
}
