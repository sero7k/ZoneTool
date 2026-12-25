#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::gfximage
{
	std::optional<target::GfxPixelFormat> convert_format(unsigned char format);

	void dump(GfxImage* asset);
}
