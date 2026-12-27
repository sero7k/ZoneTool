#pragma once

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace gfximage
		{
			struct image_pixels
			{
				std::vector<std::uint8_t> data;
				std::uint32_t width = 0;
				std::uint32_t height = 0;
				std::uint32_t depth = 1;
				std::uint32_t faces = 1;
				std::uint32_t levels = 1;
				DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
			};

			GfxImage* register_image(GfxImage* image);
			GfxImage* find_image(const std::string& name);
			void clear_registry();

			bool image_dumped(const std::string& name);

			bool get_pixels(const GfxImage* image, image_pixels& out);
			void add_stream_keys(const Material* material, std::vector<std::uint64_t>& keys);

			void dump(GfxImage* asset);
			void dump_used(const std::string& name);
			void flush_dumps();
		}
	}
}
