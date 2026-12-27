#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::xanim
{
	using quaternion = std::array<float, 4>;
	using vector = std::array<float, 3>;

	struct rotation_key
	{
		float frame;
		quaternion value;
	};

	struct translation_key
	{
		float frame;
		vector value;
	};

	struct bone_track
	{
		std::vector<rotation_key> rotation;
		std::vector<translation_key> translation;
	};

	std::vector<bone_track> read_tracks(const XAnim* asset); // translations are offsets from the rest pose
	bool has_root_motion(const XAnim* asset);
	std::string get_bone_name(scr_string_t name);
	bool dump(const XAnim* asset, bool loops = true);
	void dump_body(const XAnim* asset);
}
