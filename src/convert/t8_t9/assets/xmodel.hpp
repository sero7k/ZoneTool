#pragma once
#include "material.hpp"

namespace zonetool::t8::converter::t9::xmodel
{
	zonetool::t9::XModel* convert(const XModel* source, converted_assets& assets);
}
