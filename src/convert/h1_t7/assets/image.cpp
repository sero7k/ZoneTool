#include <std_include.hpp>
#include "image.hpp"

namespace zonetool::h1::converter::t7::image
{
	std::string dump(const GfxImage*)
	{
		return {};
	}

	std::optional<DirectX::ScratchImage> load(const GfxImage* asset) // TODO
	{
		ZONETOOL_WARNING("image \"%s\" is not loaded, the reader is not written yet", asset->name);
		return {};
	}
}
