#pragma once
#include "../include.hpp"

#include <DirectXTex.h>

namespace zonetool::h1::converter::t7::image
{
	std::uint32_t hash_name(std::string_view name);
	zonetool::t7::GfxImage* convert(const std::string& name, const DirectX::ScratchImage& picture, zonetool::t7::GfxImageSemantic semantic, utils::memory::allocator& allocator);
	std::string dump(const GfxImage* asset); // name of the written image, empty without one
	std::optional<std::string> read_levels(const GfxImage* asset); // as MWR stores them
	std::optional<DirectX::ScratchImage> load(const GfxImage* asset, DXGI_FORMAT format); // top level, not compressed
	std::optional<float> get_mean_light(const GfxImage* asset); // luminance of the squared colors
}
