#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::siege_props
{
	struct sway
	{
		std::string name;
		XModel model;
		std::vector<ScrString_t> bone_names;
		std::vector<DObjAnimMat> base_mats;
		std::vector<XBoneInfo> bone_info;
		std::vector<unsigned char> parents;
		std::vector<std::remove_pointer_t<decltype(XModel::tagAngles)>> angles;
		std::vector<float> positions;
		std::string anim;
		float scale;
	};

	struct placed_sway
	{
		const GfxStaticModelDrawInst* inst;
		const sway* prop;
	};

	const std::vector<placed_sway>& find(const map_source& source); // static models that BO3 moves with a baked animation
	bool is_animated(const map_source& source, const GfxStaticModelDrawInst& inst);
	std::vector<std::string> anims(const map_source& source);
	void clear();
}
