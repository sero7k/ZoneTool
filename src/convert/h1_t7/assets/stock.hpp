#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::stock
{
	struct shell // engine part of a BO3 material: vertex, depth and shadow shaders, fields without a source in MWR
	{
		const zonetool::t7::MaterialTechniqueSet* techset;
		const zonetool::t7::Material* material;
	};

	std::optional<shell> find_shell(const std::string& techset_name);
	const void* find_first(zonetool::t7::XAssetType type, const std::function<bool(const void* header)>& matches); // in the zones of the shells
	const void* find_asset(zonetool::t7::XAssetType type, const std::string& name); // no references
}
