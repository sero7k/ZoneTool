#pragma once
#include "t7.hpp"

namespace zonetool::t7::world_cut
{
	struct view
	{
		float eye[3];
		float yaw;
		float pitch;
		float fov;
		float keep_radius;
		float min_size;
	};

	view parse_view(const std::string& text);
	void cut(GfxWorld* world, const std::vector<view>& cameras, utils::memory::allocator& allocator);
	void write_mesh(const GfxWorld* world, const std::filesystem::path& folder);
	void rename_level(const XAsset& asset, const char* name, const char* base_name);
}
