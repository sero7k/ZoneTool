#pragma once

namespace zonetool::h1
{
	namespace converter::iw7
	{
		namespace gfximage
		{
			struct packed_images
			{
				std::string color_specular;
				std::string normal_gloss;
				std::string alpha;
			};

			zonetool::iw7::TextureSemantic convert_semantic(unsigned char semantic);
			zonetool::iw7::GfxImage* convert(GfxImage* asset, utils::memory::allocator& allocator);
			void dump(GfxImage* asset);
			void dump_scaled_bc6h_cube(GfxImage* asset, float scale);
			bool dump_clut(Clut* asset, const std::string& name);
			std::string dump_reveal(GfxImage* asset, float sharpness);
			std::string dump_legacy_specular(GfxImage* asset, float env_map_min);
			std::string dump_packed_reveal(GfxImage* color, GfxImage* reveal, float sharpness);
			std::string dump_detail_color(GfxImage* color, GfxImage* detail, bool mask_alpha);
			std::optional<packed_images> dump_packed(GfxImage* color, GfxImage* normal, GfxImage* specular, GfxImage* occlusion = nullptr);
			void print_and_reset_stats();
		}
	}
}
