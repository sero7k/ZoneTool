#pragma once

namespace zonetool::t9::converter::t7::material
{
	void set_bo3_folder(const std::filesystem::path& folder);
	std::string dump(const Material* asset);
}
