#include <std_include.hpp>

#include "../../include.hpp"
#include "../gfximage.hpp"
#include "lookup_tables.hpp"
#include "texture.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	namespace
	{
		void add_shared_table(const char* name, const char* image_name)
		{
			const auto* image = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, image_name));
			const auto dumped = image ? gfximage::dump_native(image) : std::nullopt;
			if (!dumped)
			{
				ZONETOOL_WARNING("Lookup image \"%s\" is missing", image_name);
				return;
			}

			register_texture(name, *dumped, SAMPLER_LINEAR);
		}

		DirectX::ScratchImage make_ies_lookup(const GfxImage* image)
		{
			if (!image || !image->pixelData)
			{
				auto white = make_texture(DXGI_FORMAT_R8_UNORM, 1, 1);
				*white.GetPixels() = 255;
				return white;
			}

			auto lookup = make_texture(static_cast<DXGI_FORMAT>(image->imageFormat), image->width, 1);
			std::memcpy(lookup.GetPixels(), image->pixelData, std::min<std::size_t>(lookup.GetPixelsSize(), image->dataLen1));
			return lookup;
		}
	}

	void write_lookup_tables(const GfxWorld* world)
	{
		add_shared_table("gtsoLut", "gtso_lut");
		add_shared_table("ggxEnvBrdf", "ggx_env_brdf_lut");
		add_shared_table("thinFilmLut", "default_thin_film_lut");
		add_map_texture("iesLookup", make_ies_lookup(world->draw.iesLookupTexture), zonetool::h1::MAPTYPE_2D, SAMPLER_LINEAR);
	}
}
