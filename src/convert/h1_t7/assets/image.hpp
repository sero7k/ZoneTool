#pragma once
#include "../include.hpp"

#include <DirectXTex.h>

namespace zonetool::h1::converter::t7::image
{
	std::string dump(const GfxImage* asset); // name of the written image
	std::optional<DirectX::ScratchImage> load(const GfxImage* asset); // top level as RGBA8
}
