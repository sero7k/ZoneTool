#pragma once

namespace zonetool::t9::converter::t7::material
{
	enum class world_list
	{
		hidden,
		opaque,
		decal,
		forward,
		trans,
	};

	void set_bo3_folder(const std::filesystem::path& folder);
	world_list get_world_list(const Material* asset);
	std::string dump(const Material* asset);
	std::string dump_world(const Material* asset);
}
