#include <std_include.hpp>
#include "../include.hpp"
#include "../parallel.hpp"
#include "gfximage.hpp"

#include <t7/xpak.hpp>

#include <io/output_cache.hpp>
#include <iw7/assets/gfximage.hpp>
#include <utils/flags.hpp>

#include <DirectXTex.h>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace gfximage
		{
			namespace
			{
				std::recursive_mutex registry_mutex;
				std::deque<GfxImage> image_copies;
				std::deque<std::string> image_names;
				std::unordered_map<std::string, GfxImage*> images_by_name;
				std::unordered_set<std::string> dumped_images;
				std::unordered_map<std::string, GfxImage*> pending_dumps;

				std::string clean_name(const std::string& name)
				{
					auto new_name = name;
					for (auto& c : new_name)
					{
						if (c == '*')
						{
							c = '_';
						}
					}
					return new_name;
				}

				bool is_srgb(const DXGI_FORMAT format)
				{
					switch (format)
					{
					case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
					case DXGI_FORMAT_BC1_UNORM_SRGB:
					case DXGI_FORMAT_BC2_UNORM_SRGB:
					case DXGI_FORMAT_BC3_UNORM_SRGB:
					case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
					case DXGI_FORMAT_B8G8R8X8_UNORM_SRGB:
					case DXGI_FORMAT_BC7_UNORM_SRGB:
						return true;
					}
					return false;
				}

				DXGI_FORMAT to_unorm(const DXGI_FORMAT format) // IW7 flags gamma (IMG_DISK_FLAG_GAMMA_SRGB) instead of using sRGB formats
				{
					switch (format)
					{
					case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM;
					case DXGI_FORMAT_BC1_UNORM_SRGB: return DXGI_FORMAT_BC1_UNORM;
					case DXGI_FORMAT_BC2_UNORM_SRGB: return DXGI_FORMAT_BC2_UNORM;
					case DXGI_FORMAT_BC3_UNORM_SRGB: return DXGI_FORMAT_BC3_UNORM;
					case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: return DXGI_FORMAT_B8G8R8A8_UNORM;
					case DXGI_FORMAT_B8G8R8X8_UNORM_SRGB: return DXGI_FORMAT_B8G8R8X8_UNORM;
					case DXGI_FORMAT_BC7_UNORM_SRGB: return DXGI_FORMAT_BC7_UNORM;
					}
					return format;
				}

				struct level_pitch
				{
					std::size_t row = 0;
					std::size_t slice = 0;
				};

				level_pitch get_pitch(const DXGI_FORMAT format, const std::uint32_t width,
					const std::uint32_t height, const std::uint32_t level, const bool padded)
				{
					auto level_width = std::max(1u, width >> level);
					auto level_height = std::max(1u, height >> level);
					const auto padded_blocks = padded && DirectX::IsCompressed(format); // 8x8 blocks, mod tools zones
					if (padded_blocks)
					{
						level_width = (level_width + 31) / 32 * 32;
						level_height = (level_height + 31) / 32 * 32;
					}

					level_pitch out;
					if (FAILED(DirectX::ComputePitch(format, level_width, level_height, out.row, out.slice)))
					{
						return {};
					}

					if (padded && !padded_blocks)
					{
						out.row = (out.row + 63) / 64 * 64; // rows of 64 bytes, at least 4 of them
						out.slice = out.row * std::max(4u, level_height);
					}
					return out;
				}

				std::size_t level_bytes(const DXGI_FORMAT format, const std::uint32_t width,
					const std::uint32_t height, const std::uint32_t level, const bool padded = false)
				{
					return get_pitch(format, width, height, level, padded).slice;
				}

				std::uint32_t slice_count(const std::uint32_t depth, const bool array, const std::uint32_t level)
				{
					return array ? depth : std::max(1u, depth >> level);
				}

				std::vector<std::uint8_t> remove_padding(const std::uint8_t* src, const DXGI_FORMAT format,
					const std::uint32_t width, const std::uint32_t height, const std::uint32_t depth, const bool array,
					const std::uint32_t first, const std::uint32_t count)
				{
					std::vector<std::uint8_t> out;
					for (auto l = first; l < first + count; l++)
					{
						const auto from = get_pitch(format, width, height, l, true);
						const auto to = get_pitch(format, width, height, l, false);
						for (auto s = 0u; s < slice_count(depth, array, l); s++)
						{
							for (std::size_t row = 0; row < to.slice / to.row; row++)
							{
								out.insert(out.end(), src + row * from.row, src + row * from.row + to.row);
							}
							src += from.slice;
						}
					}
					return out;
				}

				std::size_t range_bytes(const DXGI_FORMAT format, const std::uint32_t width,
					const std::uint32_t height, const std::uint32_t depth, const bool array,
					const std::uint32_t first, const std::uint32_t count, const bool padded = false)
				{
					std::size_t total = 0;
					for (auto l = first; l < first + count; l++)
					{
						total += level_bytes(format, width, height, l, padded) * slice_count(depth, array, l);
					}
					return total;
				}

				std::uint32_t face_count(const GfxImage* asset)
				{
					return (asset->mapType == MAPTYPE_CUBE || asset->mapType == MAPTYPE_CUBE_ARRAY) ? 6 : 1;
				}

				bool is_array(const GfxImage* asset)
				{
					return asset->mapType == MAPTYPE_2D_ARRAY;
				}

				std::uint32_t mip_levels(std::uint32_t width, std::uint32_t height)
				{
					auto levels = 1u;
					while (width > 1 || height > 1)
					{
						width = std::max(1u, width >> 1);
						height = std::max(1u, height >> 1);
						levels++;
					}
					return levels;
				}

				struct streamed_part
				{
					std::uint32_t index;
					std::uint32_t levels;
					std::uint32_t bytes;
					std::uint32_t width;
					std::uint32_t height;
					std::uint64_t key;
				};

				std::vector<streamed_part> get_streamed_parts(const GfxImage* asset)
				{
					std::vector<streamed_part> parts;
					const auto count = std::min<std::uint32_t>(asset->streamedPartCount, 4);
					std::uint32_t previous_bytes = 0;
					for (auto i = 0u; i < count; i++)
					{
						const auto& part = asset->streamedParts[i];
						const std::uint32_t bytes = part.levelCountAndSize.pixelSize;
						if (part.xpakEntry.key && part.width && bytes > previous_bytes)
						{
							parts.push_back({ i, part.levelCountAndSize.levelCount, bytes - previous_bytes,
								part.width, part.height, part.xpakEntry.key });
						}
						previous_bytes = std::max(previous_bytes, bytes);
					}

					std::sort(parts.begin(), parts.end(), [](const streamed_part& a, const streamed_part& b)
					{
						return a.width > b.width;
					});
					return parts;
				}

				bool assemble_streamed(const GfxImage* asset, image_pixels& out)
				{
					const auto parts = get_streamed_parts(asset);
					if (parts.empty())
					{
						return false;
					}

					const auto format = static_cast<DXGI_FORMAT>(asset->format);
					const auto faces = face_count(asset);
					const auto array = is_array(asset);
					const auto& largest = parts.front();
					const auto width = largest.width;
					const auto height = largest.height;
					const auto depth = std::max<std::uint32_t>(1, asset->depth);

					std::vector<std::vector<std::uint8_t>> payloads;
					for (const auto& part : parts)
					{
						auto data = xpak::read(part.key, part.bytes);
						if (data.size() != part.bytes)
						{
							break;
						}
						payloads.emplace_back(std::move(data));
					}

					if (payloads.empty())
					{
						return false;
					}

					std::vector<std::uint32_t> part_levels;
					std::uint32_t total_levels = 0;
					for (auto i = 0u; i < payloads.size(); i++)
					{
						const auto below = i + 1 < parts.size() ? parts[i + 1].levels : 0u;
						const auto own = parts[i].levels > below ? parts[i].levels - below : 0u;
						part_levels.push_back(own);
						total_levels += own;
					}

					std::vector<std::size_t> face_stride(payloads.size()); // BO3 creates the texture with the image's level count: the extra smallest-part levels go
					const auto lines_up = [&](const bool padded)
					{
						auto first_level = 0u;
						for (auto i = 0u; i < payloads.size(); i++)
						{
							if (!part_levels[i] || payloads[i].size() % faces)
							{
								return false;
							}
							face_stride[i] = payloads[i].size() / faces;
							if (face_stride[i] != range_bytes(format, width, height, depth, array, first_level, part_levels[i], padded))
							{
								auto whole_levels = false;
								const auto smallest = i + 1 == parts.size();
								for (auto extra = 1u; smallest && first_level + part_levels[i] + extra <= mip_levels(width, height); extra++)
								{
									whole_levels |= range_bytes(format, width, height, depth, array, first_level, part_levels[i] + extra, padded) == face_stride[i];
								}
								if (!whole_levels)
								{
									return false;
								}
							}
							first_level += part_levels[i];
						}
						return payloads.size() != parts.size() || total_levels == asset->levelCount;
					};
					auto consistent = lines_up(false);
					const auto padded = !consistent && lines_up(true);
					consistent |= padded;

					if (!consistent)
					{
						const auto& data = payloads.front();
						if (faces != 1)
						{
							ZONETOOL_WARNING("image \"%s\": streamed parts do not line up with a %u-face mip chain "
								"of %ux%u (format %d)", asset->name, faces, width, height, format);
							return false;
						}

						auto levels = 0u;
						std::size_t covered = 0;
						while (levels < 16)
						{
							const auto next = level_bytes(format, width, height, levels) * (array ? depth : std::max(1u, depth >> levels));
							if (!next || covered + next > data.size())
							{
								break;
							}
							covered += next;
							levels++;
						}

						if (!levels)
						{
							ZONETOOL_WARNING("image \"%s\": largest streamed part holds %zu bytes, less than mip 0 of "
								"%ux%u (format %d)", asset->name, data.size(), width, height, format);
							return false;
						}

						std::string sizes;
						for (auto i = 0u; i < parts.size(); i++)
						{
							sizes += utils::string::va(" %ux%u/%u/%u", parts[i].width, parts[i].height, parts[i].levels, parts[i].bytes);
						}
						ZONETOOL_WARNING("image \"%s\": streamed parts do not line up with their mip ranges, keeping "
							"%u level(s) of the largest part (format %d, %u levels, parts%s)", asset->name, levels, format, asset->levelCount, sizes.data());
						out.data.assign(data.begin(), data.begin() + covered);
						out.levels = levels;
					}
					else
					{
						out.data.clear();
						out.data.reserve(range_bytes(format, width, height, depth, array, 0, total_levels) * faces);
						for (auto face = 0u; face < faces; face++)
						{
							auto level = 0u;
							for (auto i = 0u; i < payloads.size(); i++)
							{
								const auto face_bytes = range_bytes(format, width, height, depth, array, level, part_levels[i]);
								const auto* src = payloads[i].data() + face * face_stride[i];
								if (padded)
								{
									const auto tight = remove_padding(src, format, width, height, depth, array, level, part_levels[i]);
									out.data.insert(out.data.end(), tight.begin(), tight.end());
								}
								else
								{
									out.data.insert(out.data.end(), src, src + face_bytes);
								}
								level += part_levels[i];
							}
						}
						out.levels = total_levels;
					}

					out.width = width;
					out.height = height;
					out.depth = depth;
					out.faces = faces;
					out.format = format;
					return true;
				}

				bool assemble_loaded(const GfxImage* asset, image_pixels& out)
				{
					const auto* pixels = asset->pixels;
					const auto size = asset->totalSize;
					if (!pixels || !size)
					{
						return false;
					}

					if (asset->streaming)
					{
						ZONETOOL_WARNING("image \"%s\": no stream of it could be read", asset->name);
						return false;
					}

					const auto width = asset->width1 ? asset->width1 : asset->width;
					const auto height = asset->height1 ? asset->height1 : asset->height;
					const auto depth = std::max<std::uint32_t>(1, asset->depth);
					const auto faces = face_count(asset);
					const auto array = is_array(asset);

					const auto format = static_cast<DXGI_FORMAT>(asset->format);
					const auto count_levels = [&](const bool padded)
					{
						auto levels = 0u;
						std::size_t covered = 0;
						while (covered * faces < size && levels < 16)
						{
							covered += level_bytes(format, width, height, levels, padded) * slice_count(depth, array, levels);
							levels++;
						}
						return covered * faces == size ? levels : 0u;
					};
					auto levels = count_levels(false);
					const auto padded = !levels;
					if (padded)
					{
						levels = count_levels(true);
					}

					if (!levels)
					{
						ZONETOOL_WARNING("image \"%s\": loaded mip data is %u bytes, not a whole mip chain of %ux%u "
							"(format %d)", asset->name, size, width, height, asset->format);
						return false;
					}

					if (padded)
					{
						out.data.clear();
						for (auto face = 0u; face < faces; face++)
						{
							const auto tight = remove_padding(pixels + face * (size / faces), format, width, height, depth, array, 0, levels);
							out.data.insert(out.data.end(), tight.begin(), tight.end());
						}
					}
					else
					{
						out.data.assign(pixels, pixels + size);
					}
					out.width = width;
					out.height = height;
					out.depth = depth;
					out.faces = faces;
					out.levels = levels;
					out.format = static_cast<DXGI_FORMAT>(asset->format);
					return true;
				}

				bool assemble(const GfxImage* asset, image_pixels& out)
				{
					return assemble_streamed(asset, out) || assemble_loaded(asset, out);
				}

				zonetool::iw7::TextureSemantic convert_semantic(const GfxImage* asset)
				{
					switch (asset->semantic)
					{
					case IMG_SEMANTIC_2D: return zonetool::iw7::TS_2D;
					case IMG_SEMANTIC_DIFFUSE_MAP:
					case IMG_SEMANTIC_EFFECT_MAP:
					case IMG_SEMANTIC_CAMO_MAP:
					case IMG_SEMANTIC_EMBLEM:
						return zonetool::iw7::TS_COLOR_MAP;
					case IMG_SEMANTIC_NORMAL_MAP: return zonetool::iw7::TS_NORMAL_MAP;
					case IMG_SEMANTIC_SPECULAR_MASK:
					case IMG_SEMANTIC_SPECULAR_MAP:
					case IMG_SEMANTIC_GLOSS_MAP:
						return zonetool::iw7::TS_SPECULAR_MAP;
					case IMG_SEMANTIC_OCCLUSION_MAP: return zonetool::iw7::TS_SPECULAR_OCCLUSION_MAP;
					case IMG_SEMANTIC_REVEAL_MAP:
					case IMG_SEMANTIC_THICKNESS_MAP:
						return zonetool::iw7::TS_ALPHA_REVEAL_THICKNESS_MAP;
					}
					return zonetool::iw7::TS_FUNCTION;
				}

				zonetool::iw7::MapType convert_map_type(const GfxImage* asset, std::uint32_t* flags)
				{
					switch (asset->mapType)
					{
					case MAPTYPE_2D_ARRAY:
						*flags |= zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_ARRAY;
						return zonetool::iw7::MAPTYPE_ARRAY;
					case MAPTYPE_3D:
						*flags |= zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_3D;
						return zonetool::iw7::MAPTYPE_3D;
					case MAPTYPE_CUBE:
						*flags |= zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_CUBE;
						return zonetool::iw7::MAPTYPE_CUBE;
					case MAPTYPE_CUBE_ARRAY:
						*flags |= zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_CUBE_ARRAY;
						return zonetool::iw7::MAPTYPE_CUBE_ARRAY;
					}
					return zonetool::iw7::MAPTYPE_2D;
				}

				void write_iw7_image(const std::string& name, const GfxImage* source, image_pixels& pixels,
					const zonetool::iw7::TextureSemantic semantic)
				{
					std::uint32_t flags = 0;

					zonetool::iw7::GfxImage image{};
					image.mapType = convert_map_type(source, &flags);
					if (is_srgb(pixels.format))
					{
						flags |= zonetool::iw7::IMG_DISK_FLAG_GAMMA_SRGB;
					}
					if (pixels.levels <= 1)
					{
						flags |= zonetool::iw7::IMG_DISK_FLAG_NOMIPMAPS;
					}

					image.imageFormat = to_unorm(pixels.format);
					image.flags = flags;
					image.semantic = semantic;
					image.category = zonetool::iw7::IMG_CATEGORY_LOAD_FROM_FILE;
					image.dataLen1 = static_cast<unsigned int>(pixels.data.size());
					image.dataLen2 = image.dataLen1;
					image.width = static_cast<unsigned short>(pixels.width);
					image.height = static_cast<unsigned short>(pixels.height);
					image.depth = static_cast<unsigned short>(pixels.depth);
					image.numElements = 1;
					image.levelCount = static_cast<unsigned char>(pixels.levels);
					image.streamed = 0;
					image.pixelData = pixels.data.data();
					image.name = name.data();

					zonetool::iw7::gfx_image::dump(&image);

					std::lock_guard _(registry_mutex);
					dumped_images.insert(name);
				}

				std::string suffix_of(const std::string& name)
				{
					const auto pos = name.find_last_of('_');
					return pos == std::string::npos ? std::string{} : name.substr(pos + 1);
				}

				std::string base_of(const std::string& name)
				{
					const auto pos = name.find_last_of('_');
					return pos == std::string::npos ? std::string{} : name.substr(0, pos);
				}

				bool decompress_rgba(const image_pixels& pixels, DirectX::ScratchImage& out)
				{
					std::size_t row_pitch = 0, slice_pitch = 0;
					if (FAILED(DirectX::ComputePitch(pixels.format, pixels.width, pixels.height, row_pitch, slice_pitch)))
					{
						return false;
					}

					DirectX::Image src{};
					src.width = pixels.width;
					src.height = pixels.height;
					src.format = pixels.format;
					src.rowPitch = row_pitch;
					src.slicePitch = slice_pitch;
					src.pixels = const_cast<std::uint8_t*>(pixels.data.data());

					if (DirectX::IsCompressed(pixels.format))
					{
						return SUCCEEDED(DirectX::Decompress(src, DXGI_FORMAT_R8G8B8A8_UNORM, out));
					}
					if (to_unorm(pixels.format) == DXGI_FORMAT_R8G8B8A8_UNORM)
					{
						src.format = DXGI_FORMAT_R8G8B8A8_UNORM;
						return SUCCEEDED(out.InitializeFromImage(src));
					}
					return SUCCEEDED(DirectX::Convert(src, DXGI_FORMAT_R8G8B8A8_UNORM, DirectX::TEX_FILTER_DEFAULT,
						DirectX::TEX_THRESHOLD_DEFAULT, out));
				}

				bool pack_spec_gloss(const std::string& spec_name, const GfxImage* spec_source, // RGB = _s, A = _g: IW7's specular slot reads gloss from alpha
					const image_pixels& spec, const image_pixels& gloss)
				{
					DirectX::ScratchImage spec_rgba, gloss_rgba;
					if (!decompress_rgba(spec, spec_rgba) || !decompress_rgba(gloss, gloss_rgba))
					{
						ZONETOOL_WARNING("image \"%s\": could not decode spec/gloss pair for packing", spec_name.data());
						return false;
					}

					auto* s = spec_rgba.GetImage(0, 0, 0);
					const auto* g = gloss_rgba.GetImage(0, 0, 0);
					for (std::size_t y = 0; y < s->height; y++)
					{
						auto* srow = s->pixels + y * s->rowPitch;
						const auto gy = (g->height == s->height) ? y : (y * g->height / s->height);
						const auto* grow = g->pixels + gy * g->rowPitch;
						for (std::size_t x = 0; x < s->width; x++)
						{
							const auto gx = (g->width == s->width) ? x : (x * g->width / s->width);
							srow[x * 4 + 3] = grow[gx * 4 + 0];
						}
					}

					DirectX::ScratchImage mips;
					if (FAILED(DirectX::GenerateMipMaps(*s, DirectX::TEX_FILTER_FORCE_NON_WIC, 0, mips)))
					{
						ZONETOOL_WARNING("image \"%s\": mip generation failed for the packed spec/gloss", spec_name.data());
						return false;
					}

					image_pixels packed{};
					packed.data.assign(mips.GetPixels(), mips.GetPixels() + mips.GetPixelsSize());
					packed.width = static_cast<std::uint32_t>(s->width);
					packed.height = static_cast<std::uint32_t>(s->height);
					packed.levels = static_cast<std::uint32_t>(mips.GetMetadata().mipLevels);
					packed.format = is_srgb(spec.format) ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;

					write_iw7_image(spec_name, spec_source, packed, zonetool::iw7::TS_SPECULAR_MAP);
					ZONETOOL_INFO("packed gloss into \"%s\" alpha (%ux%u, %u levels)", spec_name.data(),
						packed.width, packed.height, packed.levels);
					return true;
				}
				void add_image_fingerprint(fingerprint& fp, const GfxImage* asset)
				{
					fp.add(asset->name ? asset->name : "")
						.add_value(asset->format)
						.add_value(asset->mapType)
						.add_value(asset->semantic)
						.add_value(asset->width)
						.add_value(asset->height)
						.add_value(asset->width1)
						.add_value(asset->height1)
						.add_value(asset->depth)
						.add_value(asset->levelCount)
						.add_value(asset->totalSize)
						.add_value(asset->streamedPartCount);

					const auto parts = get_streamed_parts(asset);
					fp.add_value(parts.size());
					for (const auto& part : parts)
					{
						fp.add_value(part.index)
							.add_value(part.levels)
							.add_value(part.bytes)
							.add_value(part.width)
							.add_value(part.height)
							.add_value(part.key);
					}

					if (parts.empty() && asset->pixels && asset->totalSize)
					{
						fp.add(std::string_view(reinterpret_cast<const char*>(asset->pixels), asset->totalSize));
					}
				}

				std::uint64_t image_cache_fingerprint(const GfxImage* asset, const GfxImage* gloss)
				{
					fingerprint fp;
					fp.add_value(cache_revision::t7_iw7_image)
						.add_value(utils::flags::has_flag("dds"))
						.add_value(gloss != nullptr);
					add_image_fingerprint(fp, asset);
					if (gloss)
					{
						add_image_fingerprint(fp, gloss);
					}
					return fp.value();
				}
			}

			GfxImage* register_image(GfxImage* image)
			{
				if (!image)
				{
					return image;
				}

				std::lock_guard _(registry_mutex);

				const auto* raw_name = image->name;
				if (!raw_name || !*raw_name)
				{
					return image;
				}

				if (*raw_name == ',')
				{
					const auto found = images_by_name.find(raw_name + 1);
					return found != images_by_name.end() ? found->second : image;
				}

				const std::string name = raw_name;
				const auto existing = images_by_name.find(name);
				if (existing != images_by_name.end())
				{
					return existing->second;
				}

				auto& copy = image_copies.emplace_back(*image);
				copy.name = image_names.emplace_back(name).data();
				if (image->streaming || (image->delayLoadPixels && image->category == IMG_CATEGORY_RENDERTARGET)) // Load_GfxImage 0x1401B1C90: streamed block 8, delayLoadPixels block 4, the rest block 6
				{
					copy.pixels = nullptr;
				}
				copy.fallbackPixels = nullptr;
				images_by_name.emplace(name, &copy);
				return &copy;
			}

			bool get_pixels(const GfxImage* image, image_pixels& out)
			{
				return image && assemble(image, out);
			}

			GfxImage* find_image(const std::string& name)
			{
				std::lock_guard _(registry_mutex);
				const auto found = images_by_name.find(name);
				return found != images_by_name.end() ? found->second : nullptr;
			}

			bool image_dumped(const std::string& name)
			{
				{
					std::lock_guard _(registry_mutex);
					if (dumped_images.contains(name))
					{
						return true;
					}
				}

				const auto base = filesystem::get_dump_path() + "images\\" + clean_name(name);
				return std::filesystem::exists(base + ".iw7Image") || std::filesystem::exists(base + ".dds");
			}

			void clear_registry()
			{
				std::lock_guard _(registry_mutex);
				images_by_name.clear();
				image_copies.clear();
				image_names.clear();
				dumped_images.clear();
				pending_dumps.clear();
			}

			void add_stream_keys(const Material* material, std::vector<std::uint64_t>& keys)
			{
				for (auto t = 0u; material->textureTable && t < material->textureCount; t++)
				{
					if (const auto* image = register_image(material->textureTable[t].image))
					{
						for (const auto& part : get_streamed_parts(image))
						{
							keys.push_back(part.key);
						}
					}
				}
			}

			void dump(GfxImage* asset)
			{
				if (!asset->name || !*asset->name || *asset->name == ',')
				{
					return;
				}

				std::lock_guard _(registry_mutex);
				pending_dumps.emplace(asset->name, asset);
			}

			void write_image(GfxImage* asset, GfxImage* gloss)
			{
				const std::string name = asset->name;
				const auto cleaned = clean_name(name);
				const auto out_path = std::filesystem::path(filesystem::get_dump_path()) / "images" / (cleaned + ".iw7Image");
				const auto fp = image_cache_fingerprint(asset, gloss);
				const bool dds_ok = !utils::flags::has_flag("dds")
					|| std::filesystem::exists(std::filesystem::path(filesystem::get_dump_path()) / "images" / (cleaned + ".dds"));
				if (dds_ok && is_dump_current(out_path, fp))
				{
					std::lock_guard _(registry_mutex);
					dumped_images.insert(name);
					return;
				}

				image_pixels pixels{};
				if (!assemble(asset, pixels))
				{
					ZONETOOL_WARNING("image \"%s\" has no pixel data (%u streamed parts, loaded mip %ux%u, %u bytes)",
						asset->name, asset->streamedPartCount, asset->width1, asset->height1, asset->totalSize);
					return;
				}

				image_pixels gloss_pixels{};
				if (gloss && assemble(gloss, gloss_pixels) && pack_spec_gloss(name, asset, pixels, gloss_pixels))
				{
					update_dump_cache(out_path, fp);
					return;
				}

				write_iw7_image(name, asset, pixels, convert_semantic(asset));
				update_dump_cache(out_path, fp);
			}

			GfxImage* find_gloss(const std::string& name)
			{
				const auto gloss = suffix_of(name) == "s" ? pending_dumps.find(base_of(name) + "_g") : pending_dumps.end();
				return gloss != pending_dumps.end() ? gloss->second : nullptr;
			}

			void dump_used(const std::string& name)
			{
				std::pair<GfxImage*, GfxImage*> image{};
				{
					std::lock_guard _(registry_mutex);
					const auto found = pending_dumps.find(name);
					if (found == pending_dumps.end() || !dumped_images.insert(name).second)
					{
						return;
					}
					image = { found->second, find_gloss(name) };
				}
				write_image(image.first, image.second);
			}

			void flush_dumps()
			{
				std::vector<std::pair<GfxImage*, GfxImage*>> images;
				{
					std::lock_guard _(registry_mutex);
					for (const auto& [name, image] : pending_dumps)
					{
						images.emplace_back(image, find_gloss(name));
					}
					pending_dumps.clear();
				}

				parallel_for(static_cast<std::uint32_t>(images.size()), [&](const std::uint32_t i, std::uint32_t)
				{
					write_image(images[i].first, images[i].second);
				});
			}
		}
	}
}
