#pragma once

#include <formats/cast/bone_rig.hpp>

namespace zonetool::iw7::converter::h1::xanim_tracks
{
	struct bone_track
	{
		std::string name;
		std::vector<std::pair<std::uint32_t, cast::quat_t>> rotation;
		std::vector<std::pair<std::uint32_t, cast::vec3_t>> translation;
	};

	std::vector<bone_track> decode(const XAnimParts* parts);
	std::unordered_map<std::string, bone_rig::bone_keys> to_keys(const std::vector<bone_track>& tracks);
	void encode(zonetool::h1::XAnimParts* parts, const std::vector<bone_track>& tracks, utils::memory::allocator& allocator);
}
