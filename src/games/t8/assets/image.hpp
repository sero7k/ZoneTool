#pragma once
#include "../t8.hpp"

#pragma warning( push )
#pragma warning( disable : 4459 )
#include <DirectXTex.h>
#pragma warning( pop )

namespace zonetool::t8
{
	class image
	{
	public:
		static void read(zone_reader& reader, GfxImage* asset);
		static void dump(GfxImage* asset);
	};

	std::string read_image_pixels(const GfxImage* asset);
	std::optional<DirectX::ScratchImage> load_image(const GfxImage* asset);

	class texture_combo
	{
	public:
		static void read(zone_reader& reader, TextureCombo* asset);
	};
}
