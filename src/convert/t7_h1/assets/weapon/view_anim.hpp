#pragma once

#include "../../include.hpp"

#include <formats/cast/bone_rig.hpp>

namespace zonetool::t7::converter::h1::view_anim
{
	using hip_pose = bone_rig::transform; // tag_torso of the first ADS frame

	enum class hands
	{
		both,
		right,
		left,
	};

	hip_pose find_hip(const XAnimParts* ads_up);
	int length(const XAnimParts* asset); // ms

	std::string use_arms(const XAnimParts* asset, const hip_pose& hip, hands shown);
	std::string use_ads(const XAnimParts* asset, const hip_pose& hip);
	std::string use_additive(const XAnimParts* asset);

	const std::vector<std::string>& sounds(const std::string& name); // played by the notetracks of an H1 anim
	void finish();
}
