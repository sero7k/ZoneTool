#pragma once

namespace zonetool::t7::converter::h1::material
{
	void add_decal_layer(const Material* asset);
	bool dump(const Material* asset, const std::string& name, bool model);
	void finish();
}
