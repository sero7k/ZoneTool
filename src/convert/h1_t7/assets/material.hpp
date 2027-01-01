#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::material
{
	enum class world_list
	{
		hidden,
		opaque,
		decal,
		forward,
		trans,
		water,
	};

	world_list get_world_list(const Material* asset);
	std::uint8_t get_decal_sort(const Material* asset);
	std::string dump(const Material* asset); // on a model, name of the written material
	std::string dump_skinned(const Material* asset);
	std::string dump_world(const Material* asset);
	void dump_compass(const std::string& name, const std::string& hud_image, const std::string& full_image);
}
