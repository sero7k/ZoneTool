#pragma once

#include "../../include.hpp"

#include <formats/cast/bone_rig.hpp>
#include <t7_iw7/assets/xmodel_mesh.hpp>

namespace zonetool::t7::converter::h1::xmodel::skeleton
{
	using bone_map = zonetool::t7::converter::iw7::xmodel_mesh::bone_map;

	struct bone_extent
	{
		std::array<float, 3> mins{FLT_MAX, FLT_MAX, FLT_MAX};
		std::array<float, 3> maxs{-FLT_MAX, -FLT_MAX, -FLT_MAX};
		float radius_squared{};
	};

	enum class shown
	{
		always,
		hip,
		ads,
	};

	constexpr auto hip_bone = "tag_hip_part";
	constexpr auto ads_bone = "tag_ads_part";
	constexpr auto taken_suffix = "_attach";
	constexpr auto hidden_distance = 10000.0f; // behind the viewer

	struct placement
	{
		std::array<float, 3> position;
		std::array<float, 3> angles; // pitch, yaw, roll
	};

	bone_map map_bones(const XModel* asset);
	void make_root(const XModel* asset, target::XModel* new_asset, utils::memory::allocator& allocator); // one bone at the origin
	void convert(const XModel* asset, const bone_map& bones, target::XModel* new_asset, utils::memory::allocator& allocator);
	void make_root(target::XModel* new_asset, const std::string& bone, utils::memory::allocator& allocator);
	int find_bone(const target::XModel* asset, const std::string& name);
	bone_rig::transform attach(target::XModel* new_asset, const target::XModel* part, int parent, const placement& place, shown state, utils::memory::allocator& allocator); // where it stands
}
