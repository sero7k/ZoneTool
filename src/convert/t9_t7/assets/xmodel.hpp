#pragma once

namespace zonetool::t9::converter::t7::xmodel
{
	bool dump(const XModel* asset);
	bool dump(const XModel* asset, const std::string& output_name, const std::string& material_name);
}
