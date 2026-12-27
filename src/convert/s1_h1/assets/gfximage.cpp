#include <std_include.hpp>
#include "../include.hpp"
#include "gfximage.hpp"

#include <utils/io.hpp>
#include <utils/string.hpp>
#include <formats/compression.hpp>
#include <io/game_files.hpp>

#pragma warning( push )
#pragma warning( disable : 4459 )
#include <DirectXTex.h>
#pragma warning( pop )

#include <zlib.h>

namespace zonetool::s1
{
	namespace converter::h1
	{
		namespace gfximage
		{
			namespace
			{
				std::string clean_name(const std::string& name)
				{
					auto new_name = name;

					for (auto i = 0u; i < name.size(); i++)
					{
						switch (new_name[i])
						{
						case '*':
							new_name[i] = '_';
							break;
						}
					}

					return new_name;
				}
			}

			std::array<std::optional<std::string>, 4> read_stream_pixels(GfxImage* image)
			{
				std::array<std::optional<std::string>, 4> pixels;
				for (auto i = 0u; i < 4; i++)
				{
					const auto stream_file = &get_image_stream_files(image)[i];
					if (stream_file->offset == 0 || stream_file->offsetEnd == 0)
					{
						continue;
					}

					const auto imagefile_path = utils::string::va("imagefile%d.pak", stream_file->fileIndex);
					std::string buffer;
					const auto size = stream_file->offsetEnd - stream_file->offset;
					buffer.resize(size);
					if (!game_files::read(game_files::get().path(imagefile_path), stream_file->offset, size, buffer.data()))
					{
						continue;
					}

					try
					{
						pixels[i] = compression::lz4::decompress_lz4_block(buffer);
					}
					catch (...)
					{
						ZONETOOL_ERROR("Failed to dump streamed image \"%s\"", image->name);
					}
				}

				return pixels;
			}

			bool dump_resident_image(GfxImage* image, const std::array<std::optional<std::string>, 4>& pixels)
			{
				auto top = -1;
				auto stream_count = 0;
				for (auto i = 0; i < 4; i++)
				{
					if (pixels[i].has_value())
					{
						top = i;
						stream_count++;
					}
				}

				if (top < 0 || (image->mapType != MAPTYPE_2D && stream_count > 1))
				{
					return false;
				}

				std::string pixel_data;
				for (auto i = top; i >= 0; i--)
				{
					if (pixels[i].has_value())
					{
						pixel_data += pixels[i].value();
					}
				}

				const auto& top_stream = image->streams[top];
				if (pixel_data.size() != static_cast<std::size_t>(top_stream.levelCountAndSize.pixelSize))
				{
					ZONETOOL_WARNING("Streamed image \"%s\" has %zu bytes, expected %d, keeping it streamed", image->name, pixel_data.size(), top_stream.levelCountAndSize.pixelSize);
					return false;
				}

				auto resident = *image;
				resident.streamed = 0;
				resident.width = top_stream.width;
				resident.height = top_stream.height;
				resident.levelCount = static_cast<unsigned char>(top_stream.levelCountAndSize.levelCount);
				resident.dataLen1 = static_cast<unsigned int>(pixel_data.size());
				resident.dataLen2 = resident.dataLen1;
				resident.pixelData = reinterpret_cast<unsigned char*>(pixel_data.data());
				std::memset(resident.streams, 0, sizeof(resident.streams));

				assetmanager::dumper write;
				if (!write.open("images\\"s + clean_name(image->name) + ".h1Image"s))
				{
					return true;
				}

				write.dump_single(&resident);
				write.dump_string(resident.name);
				write.dump_array(resident.pixelData, resident.dataLen1);
				write.close();
				return true;
			}

			void dump_streamed_image(GfxImage* image)
			{
				auto pixels = read_stream_pixels(image);
				if ((image->streamed & IMAGE_STREAMED_UNKNOWN2) && dump_resident_image(image, pixels))
				{
					return;
				}

				for (auto i = 0u; i < 4; i++)
				{
					if (!pixels[i].has_value())
					{
						continue;
					}

					try
					{
						auto& pixel_data = pixels[i].value();
						const auto name = clean_name(image->name);

						const auto dump_pixels = true;
						if (dump_pixels)
						{
							std::string parent_path = filesystem::get_dump_path() + "streamed_images\\";
							std::string raw_path = utils::string::va("%s%s_stream%i.pixels", parent_path.data(), name.data(), i);
							utils::io::write_file(raw_path, pixel_data, false);
						}

						const auto dump_dds = false;
						if (dump_dds)
						{
							DirectX::Image img = {};

							img.width = image->streams[i].width;
							img.height = image->streams[i].height;
							img.pixels = reinterpret_cast<uint8_t*>(pixel_data.data());
							img.format = DXGI_FORMAT(image->imageFormat);

							size_t row_pitch{};
							size_t slice_pitch{};

							DirectX::ComputePitch(img.format, img.width, img.height, row_pitch, slice_pitch);

							img.rowPitch = row_pitch;
							img.slicePitch = slice_pitch;

							const auto parent_path = filesystem::get_dump_path() + "streamed_images\\";
							const std::string spath = utils::string::va("%s\\%s_stream%i.dds", parent_path.data(),
								name.data(), i);
							const std::wstring wpath(spath.begin(), spath.end());
							if (!std::filesystem::exists(parent_path))
							{
								std::filesystem::create_directories(parent_path);
							}

							auto result = DirectX::SaveToDDSFile(img, DirectX::DDS_FLAGS_NONE, wpath.data());
							if (FAILED(result))
							{
								ZONETOOL_WARNING("Failed to dump image \"%s.dds\"", image->name);
							}
						}
					}
					catch (...)
					{
						ZONETOOL_ERROR("Failed to dump streamed image \"%s\"", image->name);
					}
				}

				{
					const auto path = "streamed_images\\"s + clean_name(image->name) + ".h1Image"s;
					assetmanager::dumper write;
					if (!write.open(path))
					{
						return;
					}

					write.dump_single(image);
					write.dump_string(image->name);
					write.close();
				}
			}

			zonetool::h1::GfxImage* convert(GfxImage* asset, utils::memory::allocator& allocator)
			{
				return nullptr;
			}

			void dump(GfxImage* asset)
			{
				if (asset->streamed)
				{
					dump_streamed_image(asset);
					return;
				}

				auto path = "images\\"s + clean_name(asset->name) + ".h1Image"s;
				assetmanager::dumper write;
				if (!write.open(path))
				{
					return;
				}

				if (asset->semantic == 11)
				{
					ZONETOOL_WARNING("GfxImage (%s) was not dumped succesfully!", asset->name);
					write.close();
					return;
				}

				write.dump_single(asset);
				write.dump_string(asset->name);

				if (asset->pixelData)
				{
					write.dump_array(asset->pixelData, asset->dataLen1);
				}

				write.close();
			}
		}
	}
}
