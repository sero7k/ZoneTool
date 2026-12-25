#pragma once

#include "xanim_tracks.hpp"

namespace zonetool::iw7::converter::h1::xanim_retarget
{
	struct arm_rigs;

	struct source_bones
	{
		const char* arms_root;
		const char* gun;
		std::string (*palm)(const char* finger, const char* side);
		bool keeps_arm_directions; // else the shoulders
	};

	std::shared_ptr<const arm_rigs> make_rigs(std::optional<bone_rig::skeleton> source, const source_bones& bones);
	std::vector<xanim_tracks::bone_track> retarget_tracks(const std::vector<xanim_tracks::bone_track>& tracks,
		const std::unordered_map<std::string, bone_rig::bone_keys>& keys, const arm_rigs& rigs, std::uint32_t last_frame);

	struct layered_anim
	{
		XAnimParts* base;
		XAnimParts* motion;
		XAnimParts* additive;
		float additive_start;
		float additive_end;
	};

	bool retarget(const XAnimParts* source, zonetool::h1::XAnimParts* parts, utils::memory::allocator& allocator);
	bool bake(const layered_anim& source, zonetool::h1::XAnimParts* parts, utils::memory::allocator& allocator);
}
