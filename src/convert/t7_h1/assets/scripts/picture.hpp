#pragma once

#include "../../include.hpp"

#include <t7_iw7/assets/gfximage.hpp>

#include <DirectXTex.h>

namespace zonetool::t7::converter::h1::scripts::picture
{
	std::optional<DirectX::ScratchImage> read(const GfxImage* image); // the largest level, as it is in BO3
	bool dump_image(const std::string& name, const DirectX::ScratchImage& picture, int quarter_turns); // counterclockwise
	void dump_materials(const std::vector<std::string>& names, const std::string& image); // all wait for the stock 2D techset
}
