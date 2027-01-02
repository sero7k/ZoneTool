#include <std_include.hpp>

#include "../include.hpp"
#include "../color_space.hpp"
#include "../look.hpp"
#include "category_volume.hpp"
#include "comworld.hpp"
#include "exposure.hpp"
#include "eye_light.hpp"
#include "image.hpp"
#include "mapents.hpp"
#include "material.hpp"
#include "minimap.hpp"
#include "sun.hpp"
#include "xmodel.hpp"

#include <formats/images/image_compress.hpp>
#include <io/filesystem.hpp>
#include <io/output_cache.hpp>
#include <shared.hpp>

#include <DirectXPackedVector.h>
#include <execution>
#include <numeric>

namespace zonetool::t9::converter::t7::sun
{
	namespace
	{
		namespace target = zonetool::t7;

		using rgb = std::array<float, 3>;

		const auto reflection_probe_size = 256u;
		const auto reflection_probe_levels = 7u;
		const auto min_max_size = 512u;
		const auto min_max_levels = 9u;

		struct state_dummies
		{
			target::GfxStreamedShadowTreeBuffer* shadow_tree;
			target::GfxImage* min_max_image;
			std::uint16_t* min_max_values;
			unsigned int min_max_count;
		};

		bool is_unset_point(const LightingGridPoint& point)
		{
			return point.sh[0] == 0x3C00 && point.sh[1] == 0xBAE5 && point.sh[2] == 0 && point.sh[3] == 0x36E5 && point.color == 0x3FFFFFFF;
		}

		std::optional<rgb> get_average_ambient(const Lighting* lighting)
		{
			rgb sum{};
			auto count = 0ull;
			for (auto v = 0u; lighting && lighting->volumes && v < lighting->volumeCount; v++)
			{
				for (const auto& set : lighting->volumes[v].gridSets)
				{
					for (auto g = 0u; set.grids && g < set.gridCount; g++)
					{
						const auto& grid = set.grids[g];
						const auto point_count = static_cast<std::size_t>(grid.sizeX) * grid.sizeY * grid.sizeZ;
						for (auto p = 0u; grid.points && p < point_count; p++)
						{
							const auto& point = grid.points[p];
							const auto intensity = half_float::half_to_float(point.sh[0]);
							if (is_unset_point(point) || !std::isfinite(intensity))
							{
								continue;
							}

							sum[0] += intensity * static_cast<float>(point.color & 0x3FF) / 1023.0f;
							sum[1] += intensity * static_cast<float>((point.color >> 10) & 0x3FF) / 1023.0f;
							sum[2] += intensity * static_cast<float>((point.color >> 20) & 0x3FF) / 1023.0f;
							count++;
						}
					}
				}
			}

			if (!count)
			{
				return {};
			}

			constexpr auto sh_y0 = 0.28209479f;
			rgb result{};
			for (auto c = 0; c < 3; c++)
			{
				result[c] = std::max(sum[c] / static_cast<float>(count) * sh_y0 / std::numbers::pi_v<float>, 0.0f) * comworld::light_unit_scale;
			}

			return scene_to_target(result);
		}

		unsigned int get_block_count(unsigned int size, const unsigned int levels)
		{
			auto count = 0u;
			for (auto level = 0u; level < levels; level++)
			{
				const auto blocks = std::max((size + 3) / 4, 1u);
				count += blocks * blocks;
				size = std::max(size / 2, 1u);
			}

			return count;
		}

		unsigned int get_texel_count(unsigned int size, const unsigned int levels)
		{
			auto count = 0u;
			for (auto level = 0u; level < levels; level++)
			{
				count += size * size;
				size = std::max(size / 2, 1u);
			}

			return count;
		}

		std::string make_bc6h_block(const rgb& color)
		{
			DirectX::ScratchImage image;
			if (FAILED(image.Initialize2D(DXGI_FORMAT_R32G32B32A32_FLOAT, 4, 4, 1, 1)))
			{
				return {};
			}

			auto* texels = reinterpret_cast<float*>(image.GetPixels());
			for (auto i = 0; i < 16; i++)
			{
				texels[i * 4 + 0] = color[0];
				texels[i * 4 + 1] = color[1];
				texels[i * 4 + 2] = color[2];
				texels[i * 4 + 3] = 1.0f;
			}

			const auto compressed = image_compress::compress(image, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
			if (!compressed || compressed->GetPixelsSize() < 16)
			{
				return {};
			}

			return {reinterpret_cast<const char*>(compressed->GetPixels()), 16};
		}

		std::uint32_t pack_r11g11b10(const rgb& color)
		{
			DirectX::PackedVector::XMFLOAT3PK packed(color[0], color[1], color[2]);
			return packed.v;
		}

		target::GfxImage* make_buffer_image(const std::string& name, const target::MapType map_type, const target::GfxImageCategory category,
			const DXGI_FORMAT format, const unsigned int width, const unsigned int height, const unsigned int depth, const unsigned int levels,
			const unsigned int total_size, utils::memory::allocator& allocator, const target::GfxImageSemantic semantic = target::IMG_SEMANTIC_UNKNOWN)
		{
			auto* image = allocator.allocate<target::GfxImage>();
			image->semantic = semantic;
			image->name = allocator.duplicate_string(name);
			image->hash = image::hash_name(name);
			image->mapType = map_type;
			image->category = category;
			image->width = image->width1 = static_cast<std::uint16_t>(width);
			image->height = image->height1 = static_cast<std::uint16_t>(height);
			image->depth = static_cast<std::uint16_t>(depth);
			image->levelCount = image->levelCount1 = static_cast<std::uint8_t>(levels);
			image->alignment = 16;
			image->streaming = 4; // pixels come from a world stream buffer
			image->totalSize = total_size;
			image->format = static_cast<std::uint32_t>(format);
			write_asset(target::ASSET_TYPE_IMAGE, image, name);
			return image;
		}

		void set_buffer(target::StreamWrappedBuffer& buffer, const std::string& name, const target::StreamWrappedType type, const std::string& data,
			const bool streamed, utils::memory::allocator& allocator)
		{
			buffer.handle = -1;
			buffer.name = allocator.duplicate_string(name);
			buffer.type = type;
			buffer.mode = streamed ? target::SWM_STREAMED : target::SWM_RESIDENT;
			buffer.dataSize = static_cast<target::uint>(data.size());
			buffer.data = allocator.allocate_array<target::byte>(data.size());
			buffer.xpakEntry.key = target::xpak::make_key(name);
			if (streamed)
			{
				write_stream(buffer.xpakEntry.key, data);
				return;
			}

			std::memcpy(buffer.data, data.data(), data.size());
		}

		target::StreamWrappedBuffer* make_buffer(const std::string& name, const target::StreamWrappedType type, const std::string& data,
			const bool streamed, utils::memory::allocator& allocator)
		{
			auto* buffer = allocator.allocate<target::StreamWrappedBuffer>();
			set_buffer(*buffer, name, type, data, streamed, allocator);
			return buffer;
		}

		state_dummies make_state_dummies(utils::memory::allocator& allocator)
		{
			const std::array<float, 1> unoccluded{137438953472.0f}; // 2^37, stock dummy tree element

			auto* tree = allocator.allocate<target::GfxStreamedShadowTreeBuffer>();
			set_buffer(tree->elements, "shadowTree", target::SWT_SST, {reinterpret_cast<const char*>(unoccluded.data()), sizeof(unoccluded)}, false,
				allocator);
			tree->mipCount = 1;
			tree->mipByteOffsets = allocator.allocate<std::uint32_t>();
			tree->mipElementCounts = allocator.allocate<std::uint32_t>();
			tree->mipElementCounts[0] = 1;
			tree->totalElementCount = 1;
			tree->fallback = allocator.allocate<target::GfxShadowTreeBuffer>();
			tree->fallback->elementStrideBytes = sizeof(unoccluded);
			tree->fallback->elementCount = 1;
			tree->fallback->elements = allocator.allocate_array<target::byte>(sizeof(unoccluded));
			std::memcpy(tree->fallback->elements, unoccluded.data(), sizeof(unoccluded));

			const auto tree_count = get_texel_count(min_max_size, min_max_levels);
			const auto value_count = tree_count + 1; // stock image holds one more texel
			auto* image = allocator.allocate<target::GfxImage>();
			image->name = "sstMinMax_dummy";
			image->hash = image::hash_name(image->name);
			image->mapType = target::MAPTYPE_2D;
			image->category = target::IMG_CATEGORY_LIGHTMAP;
			image->width = image->width1 = min_max_size;
			image->height = image->height1 = min_max_size;
			image->depth = 1;
			image->levelCount = image->levelCount1 = min_max_levels;
			image->alignment = 16;
			image->format = DXGI_FORMAT_R16_UNORM;
			image->totalSize = value_count * sizeof(std::uint16_t);
			auto* pixels = allocator.allocate_array<std::uint16_t>(value_count);
			std::fill_n(pixels, tree_count, 0x8000);
			image->pixels = reinterpret_cast<target::byte*>(pixels);
			write_asset(target::ASSET_TYPE_IMAGE, image, image->name);

			auto* values = allocator.allocate_array<std::uint16_t>(tree_count);
			std::fill_n(values, tree_count, 0x8000);
			return {tree, image, values, tree_count};
		}

		void set_state_dummies(target::GfxSunVolume& volume, const unsigned int state, const state_dummies& dummies)
		{
			volume.multiResSST[state].shadowTree = dummies.shadow_tree;

			auto& min_max = volume.sstMinMaxs[state];
			min_max.mip0Width = min_max_size;
			min_max.mip0Height = min_max_size;
			min_max.sstTexScale[0] = 1.0f / static_cast<float>(min_max_size - 1);
			min_max.sstTexScale[1] = 1.0f / static_cast<float>(min_max_size - 1);
			min_max.sstMinMaxCount = dummies.min_max_count;
			min_max.sstMaxCPU = dummies.min_max_values;
			min_max.sstMaxGPU = dummies.min_max_image;
			min_max.treeMax = 131072.0f;
		}

		void build_reflection_probes(target::GfxReflectionProbeArray& probes, const std::string& name, const rgb& color, const int global_umbra_id,
			utils::memory::allocator& allocator)
		{
			const auto probe_count = 2u;
			const auto block = make_bc6h_block(color);
			const auto face_blocks = get_block_count(reflection_probe_size, reflection_probe_levels);
			std::string data;
			data.reserve(block.size() * face_blocks * 6 * probe_count);
			for (auto i = 0u; i < face_blocks * 6 * probe_count; i++)
			{
				data += block;
			}

			const auto all_levels = static_cast<unsigned int>(std::bit_width(reflection_probe_size));
			const auto image_size = get_block_count(reflection_probe_size, all_levels) * 6 * probe_count * 16;
			probes.probeImages = make_buffer_image(name, target::MAPTYPE_CUBE_ARRAY, target::IMG_CATEGORY_AUTO_GENERATED, DXGI_FORMAT_BC6H_UF16,
				reflection_probe_size, reflection_probe_size, probe_count, reflection_probe_levels, image_size, allocator);
			probes.pixelData = make_buffer(name, target::SWT_PROBE_ARRAY, data, false, allocator); // TODO: streamed world buffers stay at loader state 1
			probes.localReflectionProbeCount = probe_count - 1;
			probes.configs = allocator.allocate_array<target::GfxReflectionProbe>(probe_count);

			const float exposures[] = {4.0f, 15.0f}; // stock dummy probes
			for (auto i = 0u; i < probe_count; i++)
			{
				auto& config = probes.configs[i];
				config.exposure = exposures[i];
				config.avgCubeColor[0] = config.avgCubeColor[1] = config.avgCubeColor[2] = 1.0f;
				config.exploderFade[0] = config.exploderFade[1] = 1.0f;
				config.umbraId = i == 0 ? global_umbra_id : 0x50001;
			}
		}

		float get_probe_source_level(const std::uint32_t level) // T9 reads level 6 x (32 x roughness - 1) / 31, BO3 level 5 x (1 - gloss / 17)
		{
			const auto last_level = reflection_probe_levels - 1;
			const auto gloss = 17.0f * (1.0f - static_cast<float>(level) / 5.0f);
			const auto roughness = std::pow(2.0f / (2.0f + std::exp2(gloss)), 0.25f);
			return level == last_level ? static_cast<float>(last_level) : std::clamp(6.0f * (32.0f * roughness - 1.0f) / 31.0f, 0.0f, static_cast<float>(last_level));
		}

		void convert_primaries(const DirectX::ScratchImage& texels)
		{
			auto* values = reinterpret_cast<float*>(texels.GetPixels());
			for (auto i = 0ull; i < texels.GetPixelsSize() / sizeof(float); i += 4)
			{
				std::ranges::copy(scene_to_target({values[i], values[i + 1], values[i + 2]}), values + i);
			}
		}

		std::optional<DirectX::ScratchImage> decode_probe_cube(const DirectX::ScratchImage& cube)
		{
			DirectX::ScratchImage texels;
			if (FAILED(DirectX::Decompress(cube.GetImages(), cube.GetImageCount(), cube.GetMetadata(), DXGI_FORMAT_R32G32B32A32_FLOAT, texels)))
			{
				return {};
			}

			convert_primaries(texels);
			return texels;
		}

		std::optional<DirectX::ScratchImage> match_probe_blur(const DirectX::ScratchImage& texels, const std::uint32_t first_level)
		{
			DirectX::ScratchImage result;
			const auto size = reflection_probe_size / 2;
			if (FAILED(result.InitializeCube(DXGI_FORMAT_R32G32B32A32_FLOAT, size, size, 1, reflection_probe_levels - 1)))
			{
				return {};
			}

			for (auto level = 1u; level < reflection_probe_levels; level++)
			{
				const auto source_level = get_probe_source_level(level);
				const auto weight = source_level - std::floor(source_level);
				for (auto face = 0u; face < 6; face++)
				{
					const auto* target = result.GetImage(level - 1, face, 0);
					std::array<DirectX::ScratchImage, 2> sources;
					for (auto i = 0u; i < sources.size(); i++)
					{
						const auto index = std::max(static_cast<std::uint32_t>(source_level) + i, first_level);
						const auto* image = texels.GetImage(std::min(index, static_cast<std::uint32_t>(texels.GetMetadata().mipLevels) - 1), face, 0);
						if (FAILED(DirectX::Resize(*image, target->width, target->height, DirectX::TEX_FILTER_LINEAR | DirectX::TEX_FILTER_FORCE_NON_WIC, sources[i])))
						{
							return {};
						}
					}

					auto* values = reinterpret_cast<float*>(target->pixels);
					const auto* sharp = reinterpret_cast<const float*>(sources[0].GetPixels());
					const auto* blurred = reinterpret_cast<const float*>(sources[1].GetPixels());
					for (auto i = 0u; i < target->slicePitch / sizeof(float); i++)
					{
						values[i] = std::lerp(sharp[i], blurred[i], weight);
					}
				}
			}

			return image_compress::compress(result, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
		}

		std::optional<std::vector<std::string>> make_probe_cube(const GfxImage* source)
		{
			if (zonetool::t9::image::is_placeholder(source))
			{
				if (const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(source->name))))
				{
					source = loaded;
				}
			}

			auto cube = zonetool::t9::load_image(source);
			if (!cube || cube->GetMetadata().arraySize != 6)
			{
				return {};
			}

			const auto& metadata = cube->GetMetadata();
			auto first_level = 0u;
			while (first_level < metadata.mipLevels && cube->GetImage(first_level, 0, 0)->width > reflection_probe_size)
			{
				first_level++;
			}

			const auto copy_blocks = metadata.format == DXGI_FORMAT_BC6H_UF16 && first_level + reflection_probe_levels <= metadata.mipLevels &&
				cube->GetImage(first_level, 0, 0)->width == reflection_probe_size;
			if (!copy_blocks)
			{
				DirectX::ScratchImage texels;
				if (FAILED(DirectX::IsCompressed(metadata.format) ? DirectX::Decompress(cube->GetImages(), cube->GetImageCount(), metadata,
					DXGI_FORMAT_R32G32B32A32_FLOAT, texels) : DirectX::Convert(cube->GetImages(), cube->GetImageCount(), metadata,
					DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_FORCE_NON_WIC, DirectX::TEX_THRESHOLD_DEFAULT, texels)))
				{
					return {};
				}

				std::vector<DirectX::Image> faces;
				for (auto face = 0u; face < 6; face++)
				{
					faces.emplace_back(*texels.GetImage(0, face, 0));
				}

				auto face_metadata = texels.GetMetadata();
				face_metadata.mipLevels = 1;
				DirectX::ScratchImage resized;
				DirectX::ScratchImage mips;
				if (FAILED(DirectX::Resize(faces.data(), faces.size(), face_metadata, reflection_probe_size, reflection_probe_size, DirectX::TEX_FILTER_LINEAR | DirectX::TEX_FILTER_FORCE_NON_WIC, resized)) ||
					FAILED(DirectX::GenerateMipMaps(resized.GetImages(), resized.GetImageCount(), resized.GetMetadata(), DirectX::TEX_FILTER_LINEAR | DirectX::TEX_FILTER_FORCE_NON_WIC,
						reflection_probe_levels, mips)))
				{
					return {};
				}

				convert_primaries(mips);
				auto encoded = image_compress::compress(mips, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
				if (!encoded)
				{
					return {};
				}

				cube = std::move(encoded);
				first_level = 0;
			}

			const auto texels = copy_blocks ? decode_probe_cube(*cube) : std::nullopt;
			if (texels && get_look().wide_scene > 0.0f)
			{
				cube = image_compress::compress(*texels, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
				if (!cube)
				{
					return {};
				}
			}

			const auto blurred = texels && get_look().probe_blur > 0.0f ? match_probe_blur(*texels, first_level) : std::nullopt;
			std::vector<std::string> levels(reflection_probe_levels);
			for (auto level = 0u; level < reflection_probe_levels; level++)
			{
				for (auto face = 0u; face < 6; face++)
				{
					const auto* image = blurred && level ? blurred->GetImage(level - 1, face, 0) : cube->GetImage(first_level + level, face, 0);
					levels[level].append(reinterpret_cast<const char*>(image->pixels), image->slicePitch);
				}
			}

			return levels;
		}

		void set_world_plane(float (&target_plane)[4], const float (&source_plane)[4], const LightingProbeConfig& source) // T9 planes are relative to the probe
		{
			auto distance = -source_plane[3];
			for (auto i = 0; i < 3; i++)
			{
				target_plane[i] = 0.0f;
				for (auto axis = 0; axis < 3; axis++)
				{
					target_plane[i] += source_plane[axis] * source.rotation[axis][i];
				}

				distance += target_plane[i] * source.origin[i];
			}

			target_plane[3] = distance;
		}

		void convert_probe_config(target::GfxConfig_Probe& target_config, const LightingProbeConfig& source)
		{
			std::copy_n(source.origin, 3, target_config.origin);
			for (auto axis = 0; axis < 3; axis++)
			{
				std::copy_n(source.rotation[axis], 3, target_config.rotation[axis]);
			}

			std::copy_n(source.sizeMin, 3, target_config.size_min);
			std::copy_n(source.sizeMax, 3, target_config.size_max);
			std::copy_n(source.cullOrigin, 3, target_config.cullOrigin);
			target_config.cullRadius = source.cullRadius;
			target_config.resolution = source.resolution;
			target_config.grid_density = source.gridDensity;
			std::copy_n(source.gridDim, 3, target_config.gridDim);
			target_config.evcomp = source.evcomp;
			target_config.brightnessAdjust = source.brightnessAdjust;
			target_config.ao_range = source.aoRange;
			target_config.ao_strength = source.aoStrength;
			target_config.ao_strength_double_sided = source.aoStrengthDoubleSided;
			target_config.ao_power = source.aoPower;
			target_config.inpaint_occluded_rays = source.inpaintOccludedRays;
			target_config.planeCount = std::min(source.planeCount, 6u); // the game packs 6 planes without a check (sub_141C50870)
			for (auto plane = 0u; plane < target_config.planeCount; plane++)
			{
				set_world_plane(target_config.wldClipPlanes[plane], source.clipPlanes[plane], source);
			}

			target_config.guid = source.guid;
			target_config.isDynamic = source.isDynamic;
			target_config.isVolumetric = source.isVolumetric;
			target_config.isOverride = source.isOverride;
		}

		void convert_probe_blend(target::GfxConfig_ProbeBlend& target_blend, const LightingProbeBlend& source)
		{
			std::copy_n(source.origin, 3, target_blend.origin);
			for (auto axis = 0; axis < 3; axis++)
			{
				std::copy_n(source.rotation[axis], 3, target_blend.rotation[axis]);
			}

			std::copy_n(source.sizeMin, 3, target_blend.size_min);
			std::copy_n(source.sizeMax, 3, target_blend.size_max);
			std::copy_n(source.blendMins, 3, target_blend.blend_mins);
			std::copy_n(source.blendMaxs, 3, target_blend.blend_maxs);
			target_blend.faceCount = source.faceCount;
			for (auto face = 0; face < 24; face++)
			{
				std::copy_n(source.faces[face], 4, target_blend.faces[face]);
			}

			std::copy_n(source.blends, 24, target_blend.blends);
			std::copy_n(source.cullOrigin, 3, target_blend.cullOrigin);
			target_blend.cullRadius = source.cullRadius;
			target_blend.evcomp = source.evcomp;
			target_blend.negative = source.negative;
		}

		bool build_t9_reflection_probes(target::GfxReflectionProbeArray& probes, const LightingVolumeGroup& group, const std::string& name,
			utils::memory::allocator& allocator)
		{
			const auto probe_count = group.localProbeCount + 1u;
			if (!group.probes)
			{
				return false;
			}

			if (!group.images || group.imageCount != probe_count)
			{
				ZONETOOL_WARNING("reflection probes \"%s\": %llu T9 cubes for %u probes", name.data(), static_cast<unsigned long long>(group.imageCount), probe_count);
			}

			auto missing = 0u;
			const auto fallback = make_bc6h_block({1.0f, 1.0f, 1.0f});
			std::vector<std::vector<std::string>> cubes(probe_count);
			for (auto i = 0u; i < probe_count; i++)
			{
				if (auto cube = group.images && i < group.imageCount && group.images[i] ? make_probe_cube(group.images[i]) : std::nullopt)
				{
					cubes[i] = std::move(*cube);
					continue;
				}

				missing++;
				cubes[i].resize(reflection_probe_levels);
				for (auto level = 0u; level < reflection_probe_levels; level++)
				{
					for (auto block = 0u; block < get_block_count(reflection_probe_size >> level, 1) * 6; block++)
					{
						cubes[i][level] += fallback;
					}
				}
			}

			std::string data;
			for (auto level = 0u; level < reflection_probe_levels; level++) // mip-major
			{
				for (const auto& cube : cubes)
				{
					data += cube[level];
				}
			}

			const auto all_levels = static_cast<unsigned int>(std::bit_width(reflection_probe_size));
			const auto image_size = get_block_count(reflection_probe_size, all_levels) * 6 * probe_count * 16;
			probes.probeImages = make_buffer_image(name, target::MAPTYPE_CUBE_ARRAY, target::IMG_CATEGORY_AUTO_GENERATED, DXGI_FORMAT_BC6H_UF16,
				reflection_probe_size, reflection_probe_size, probe_count, reflection_probe_levels, image_size, allocator);
			probes.pixelData = make_buffer(name, target::SWT_PROBE_ARRAY, data, false, allocator);
			probes.localReflectionProbeCount = probe_count - 1;
			probes.configs = allocator.allocate_array<target::GfxReflectionProbe>(probe_count);
			for (auto i = 0u; i < probe_count; i++)
			{
				const auto& source = group.probes[i];
				auto& config = probes.configs[i];
				config.exposure = source.exposure;
				std::ranges::copy(scene_to_target({source.avgCubeColor[0], source.avgCubeColor[1], source.avgCubeColor[2]}), config.avgCubeColor);
				std::copy_n(source.volumeCoordMul[0], 3, config.volumeCoordMul);
				std::copy_n(source.volumeCoordAdd[0], 3, config.volumeCoordAdd);
				config.firstBlend = source.firstBlend;
				config.numBlends = source.numBlends;
				convert_probe_config(config.config, source.config);
				std::copy_n(source.exploderFade, 2, config.exploderFade);
				std::copy_n(source.exploderDisabled, 2, config.exploderDisabled);
				config.umbraId = i == 0 ? 0x50000 : -1; // -1: culled by its box, not by a tome id (sub_141C99C30)
			}

			probes.probeBlendsCount = group.blendCount;
			probes.blends = allocator.allocate_array<target::GfxConfig_ProbeBlend>(std::max(group.blendCount, 1u));
			for (auto i = 0u; group.blends && i < group.blendCount; i++)
			{
				convert_probe_blend(probes.blends[i], group.blends[i]);
			}

			ZONETOOL_INFO("reflection probes \"%s\": %u T9 probes, %u blends, %u cubes missing, exposure of the map probe %g", name.data(), probe_count,
				group.blendCount, missing, group.probes[0].exposure);
			return true;
		}

		void build_probe_volume(target::GfxProbeVolumeTextures& textures, const std::string& prefix, const std::string& map_name,
			utils::memory::allocator& allocator)
		{
			const rgb values[] = {{0.6484375f, 0.6484375f, 0.640625f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}}; // TODO: stock global probe volume, convert the T9 light grid
			const char* axes[] = {"x", "y", "z"};
			target::GfxImage** images[] = {&textures.X, &textures.Y, &textures.Z};

			std::string data;
			for (auto i = 0; i < 3; i++)
			{
				const auto texel = pack_r11g11b10(values[i]);
				data.append(reinterpret_cast<const char*>(&texel), sizeof(texel));
				*images[i] = make_buffer_image(std::format("{}_probe_{}_dummy_{}", prefix, axes[i], map_name), target::MAPTYPE_3D, target::IMG_CATEGORY_LIGHTMAP,
					DXGI_FORMAT_R11G11B10_FLOAT, 1, 1, 1, 1, sizeof(texel), allocator);
			}

			textures.pixelData = make_buffer(textures.X->name, target::SWT_PROBE_VOLUME, data, false, allocator);
		}

		void build_skybox(target::GfxSkyBox& skybox, const std::string& name, utils::memory::allocator& allocator)
		{
			const auto size = 8u;
			const auto block = make_bc6h_block({});
			std::string data;
			for (auto i = 0u; i < get_block_count(size, 1) * 6; i++)
			{
				data += block;
			}

			skybox.size = 8000.0f;
			skybox.image = allocator.allocate<target::GfxSkyBoxImage>();
			skybox.image->image = make_buffer_image(name, target::MAPTYPE_CUBE, target::IMG_CATEGORY_LOAD_FROM_FILE, DXGI_FORMAT_BC6H_UF16, size, size, 1,
				1, static_cast<unsigned int>(data.size()), allocator, target::IMG_SEMANTIC_HDR);
			set_buffer(skybox.image->pixelData, name, target::SWT_SKY_BOX, data, false, allocator);
		}

		std::array<float, 3> get_sun_light(const LightingVolumeState& state);

		struct sky_air // the air before the sky picture, for one row of it
		{
			rgb passed{}; // share of the picture that is left
			rgb light{}; // of the ground fog and the ambient
			rgb sun{}; // times the phase
		};

		sky_air get_sky_air(const LightingVolumeState& state, const float elevation) // TODO: hint (CodLegacyClient, T9 0xc785f00 and its sky program): all powers are of 2
		{
			const auto* medium = state.unknown724; // as in set_fog
			const auto* ground = state.unknown7CC;
			const auto eye = 64.0f; // units over the map origin
			const auto up = std::sin(elevation);
			const auto sun_light = get_sun_light(state);

			const auto get_depth = [](const float value) { return value < 0.0f ? std::exp2(value) : value + 1.0f; };
			auto ground_share = 0.0f;
			if (ground[2] > 0.0f && ground[5] > 0.0f)
			{
				const auto level = (ground[1] - eye) / ground[5];
				const auto depth = up > 0.0f ? get_depth(level) * ground[5] / up : std::numeric_limits<float>::max();
				ground_share = 1.0f - std::max(std::exp2(std::min((ground[0] - depth) / ground[2], 0.0f)), std::clamp(ground[6], 0.0f, 1.0f));
			}

			const auto top = (medium[0] - eye) * medium[1];
			const auto drop = up * medium[2] * medium[1];
			const auto distance = std::abs(drop) > 1e-6f ? medium[2] * (get_depth(top) - get_depth(top - drop)) / drop : medium[2] * std::min(get_depth(top), 1.0f);
			const auto steps = 64;
			const auto length = medium[2] / static_cast<float>(steps);
			sky_air result{};
			for (auto c = 0; c < 3; c++)
			{
				const auto extinction = medium[4 + c] + medium[8 + c];
				const auto albedo = extinction > 0.0f ? medium[4 + c] / extinction : 0.0f;
				const auto sky_passed = std::exp2(-distance * extinction);
				auto passed = 1.0f;
				auto scattered = 0.0f;
				for (auto i = 0; i < steps; i++)
				{
					const auto height = eye + up * length * (static_cast<float>(i) + 0.5f);
					const auto density = std::exp2(std::min((medium[0] - height) * medium[1], 0.0f));
					const auto left = std::exp2(-length * extinction * density);
					scattered += passed * (1.0f - left);
					passed *= left;
				}

				result.passed[c] = sky_passed * (1.0f - ground_share);
				result.light[c] = sky_passed * ground_share * ground[7 + c] + scattered * albedo * (1.0f - medium[15]) * medium[12 + c];
				result.sun[c] = scattered * albedo * sun_light[c] * medium[11];
			}

			return result;
		}

		std::optional<DirectX::ScratchImage> add_sky_air(const DirectX::Image& surface, const LightingVolumeState& state, const float scale)
		{
			DirectX::ScratchImage light;
			if (FAILED(DirectX::Decompress(surface, DXGI_FORMAT_R16G16B16A16_FLOAT, light)))
			{
				return {};
			}

			const auto pi = std::numbers::pi_v<float>;
			const auto& texels = *light.GetImage(0, 0, 0);
			const auto sun_elevation = state.sunPitch * pi / 180.0f;
			const auto g = state.unknown724[7];
			const auto k = 1.55f * g - 0.55f * g * g * g; // Schlick's phase
			const auto rows = std::views::iota(std::size_t{}, texels.height);
			std::for_each(std::execution::par, rows.begin(), rows.end(), [&](const std::size_t y)
			{
				const auto elevation = (0.5f - (static_cast<float>(y) + 0.5f) / static_cast<float>(texels.height)) * pi;
				const auto air = get_sky_air(state, elevation);
				auto* row = reinterpret_cast<DirectX::PackedVector::XMHALF4*>(texels.pixels + y * texels.rowPitch);
				for (auto x = 0u; x < texels.width; x++)
				{
					const auto azimuth = (0.5f - (static_cast<float>(x) + 0.5f) / static_cast<float>(texels.width)) * 2.0f * pi; // from the sun, the middle column
					const auto angle = std::cos(elevation) * std::cos(sun_elevation) * std::cos(azimuth) + std::sin(elevation) * std::sin(sun_elevation);
					const auto phase = (1.0f - k * k) / (4.0f * pi * (1.0f - k * angle) * (1.0f - k * angle));
					DirectX::XMFLOAT4 color;
					DirectX::XMStoreFloat4(&color, DirectX::PackedVector::XMLoadHalf4(row + x));
					rgb picture{color.x, color.y, color.z};
					rgb air_light{};
					for (auto c = 0; c < 3; c++)
					{
						picture[c] *= get_look().sky_picture * air.passed[c];
						air_light[c] = (air.light[c] + phase * air.sun[c]) / scale;
					}

					picture = bt2020_to_bt709(picture);
					air_light = scene_to_target(air_light);
					DirectX::PackedVector::XMStoreHalf4(row + x, DirectX::XMVectorSet(std::min(picture[0] + air_light[0], 65000.0f), std::min(picture[1] + air_light[1], 65000.0f),
						std::min(picture[2] + air_light[2], 65000.0f), 1.0f));
				}
			});

			const auto air = get_sky_air(state, pi / 12.0f);
			ZONETOOL_INFO("sky: at 15 degrees %g %g %g of the picture pass, light of the air %g %g %g, sun %g %g %g", air.passed[0], air.passed[1], air.passed[2], air.light[0],
				air.light[1], air.light[2], air.sun[0], air.sun[1], air.sun[2]);
			return image_compress::compress(light, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
		}

		std::string make_sky(const DirectX::Image& surface, const GfxImage* source, const LightingVolumeState& state, const float scale)
		{
			const auto path = std::filesystem::path(filesystem::get_dump_path()) / "cache" / (xhash_name(source->name) + ".bc6h");
			const auto key = fingerprint{}.add_value(cache_revision::t9_t7_sky).add(xhash_name(source->name)).add_value(surface.width).add_value(state.unknown724).add_value(state.unknown7CC).add_value(get_sun_light(state)).add_value(state.sunPitch).add_value(scale).add_value(get_look().sky_picture).add_value(get_look().wide_scene).value();
			if (is_dump_current(path, key))
			{
				std::ifstream file(path, std::ios::binary);
				std::string data((std::istreambuf_iterator<char>(file)), {});
				if (data.size() == surface.slicePitch)
				{
					return data;
				}
			}

			const auto sky = add_sky_air(surface, state, scale);
			if (!sky)
			{
				return {reinterpret_cast<const char*>(surface.pixels), surface.slicePitch};
			}

			std::string data(reinterpret_cast<const char*>(sky->GetPixels()), sky->GetPixelsSize());
			std::filesystem::create_directories(path.parent_path());
			std::ofstream(path, std::ios::binary).write(data.data(), static_cast<std::streamsize>(data.size()));
			update_dump_cache(path, key);
			return data;
		}

		float get_sky_rotation(const target::GfxGlobalLightSettings& sun) // middle column: T9 at the azimuth of the sun, BO3 at -(rotation + azimuth)
		{
			const auto azimuth = sun.yaw + (std::abs(sun.pitch) < 90.0f ? 180.0f : 0.0f);
			const auto rotation = std::fmod(-2.0f * azimuth, 360.0f);
			return rotation < 0.0f ? rotation + 360.0f : rotation;
		}

		bool build_sky(target::GfxSkyBox& skybox, target::GfxGlobalLightSettings& settings, const LightingModelRef& ref, const LightingVolumeState& air,
			const std::string& map_name, utils::memory::allocator& allocator)
		{
			const auto* source = ref.image;
			if (source && zonetool::t9::image::is_placeholder(source))
			{
				if (const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(source->name))))
				{
					source = loaded;
				}
			}

			if (!source || !ref.model)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the T9 lighting volume has no sky model or image", map_name.data());
				return false;
			}

			float values[4]{};
			std::memcpy(values, ref.__pad0, sizeof(values));
			const auto image = zonetool::t9::load_image(source);
			if (!image)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": cannot read the T9 sky image \"%s\"", map_name.data(), xhash_name(source->name).data());
				return false;
			}

			const auto& metadata = image->GetMetadata();
			ZONETOOL_INFO("gfxworld \"%s\": T9 sky model \"%s\" image \"%s\" %zux%zu format %u, %zu levels, %zu layers, values %g %g %g %g", map_name.data(),
				xhash_name(ref.model->name).data(), xhash_name(source->name).data(), metadata.width, metadata.height, metadata.format, metadata.mipLevels,
				metadata.arraySize, values[0], values[1], values[2], values[3]);
			if (metadata.format != DXGI_FORMAT_BC6H_UF16 || metadata.dimension != DirectX::TEX_DIMENSION_TEXTURE2D || metadata.arraySize != 1)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the T9 sky image is not one BC6H 2D texture, the map has no sky", map_name.data());
				return false;
			}

			const DirectX::Image* surface = nullptr;
			for (auto level = 0u; level < metadata.mipLevels; level++)
			{
				surface = image->GetImage(level, 0, 0);
				if (surface->slicePitch <= 0x2000000) // stock sky images are 32 MB at most
				{
					break;
				}
			}

			const auto name = std::format("skybox_{}", map_name);
			const auto data = make_sky(*surface, source, air, material::get_sky_scale(ref.model));
			skybox.image = allocator.allocate<target::GfxSkyBoxImage>();
			skybox.image->image = make_buffer_image(name, target::MAPTYPE_2D, target::IMG_CATEGORY_LOAD_FROM_FILE, DXGI_FORMAT_BC6H_UF16,
				static_cast<unsigned int>(surface->width), static_cast<unsigned int>(surface->height), 1, 1, static_cast<unsigned int>(data.size()), allocator,
				target::IMG_SEMANTIC_HDR);
			set_buffer(skybox.image->pixelData, name, target::SWT_SKY_BOX, data, false, allocator);

			const auto material_name = material::dump_sky(map_name, name, ref.model);
			const auto model_name = material_name.empty() ? std::string() : material::dump_sky_model(map_name, material_name);
			if (model_name.empty())
			{
				return false;
			}

			skybox.model = allocator.allocate<target::XModel>();
			skybox.model->name = allocator.duplicate_string(model_name);
			skybox.size = 65000.0f; // stock map skies
			skybox.rotation = get_sky_rotation(settings);
			std::memcpy(settings.skyboxmodel, name.data(), std::min(name.size(), sizeof(settings.skyboxmodel) - 1));
			return true;
		}

		bool build_state(target::GfxSunVolume& volume, const unsigned int volume_index, const unsigned int state, const std::string& map_name,
			const rgb& ambient, const state_dummies& dummies, const LightingModelRef* sky_ref, const LightingVolumeState* air,
			const LightingVolumeGroup* probe_group, utils::memory::allocator& allocator)
		{
			const auto prefix = std::format("volume{}_state{}", volume_index, state);
			const auto is_main = volume_index == 0 && state == 0;
			set_state_dummies(volume, state, dummies);
			const auto probe_name = std::format("{}_reflection_probes_{}", prefix, map_name);
			const auto t9_probes = is_main && probe_group && build_t9_reflection_probes(volume.reflectionProbes[state], *probe_group, probe_name, allocator);
			if (!t9_probes)
			{
				build_reflection_probes(volume.reflectionProbes[state], probe_name, is_main ? ambient : rgb{1.0f, 1.0f, 1.0f}, is_main ? 0x50000 : 0x50001, allocator);
			}

			build_probe_volume(volume.probeVolumes[state], prefix, map_name, allocator);
			if (!is_main || !sky_ref || !air || !build_sky(volume.skyboxes[state], volume.sun.settings[state], *sky_ref, *air, map_name, allocator))
			{
				build_skybox(volume.skyboxes[state], std::format("skybox_{}_black_{}", map_name, prefix), allocator);
			}
			volume.exposureGrid[state].baseValue = 0.18f;
			if (is_main && t9_probes)
			{
				volume.exposureGrid[state].baseValue = volume.reflectionProbes[state].configs[0].exposure;
			}
			else if (is_main && volume.sun.settings[0].intensity > 0.0f)
			{
				const auto exposure = volume.sun.settings[0].intensity / 2.8f; // TODO: T9 exposure, stock sun intensity / global probe exposure is 2.73 (Biodome) and 2.95 (Freerun)
				for (auto i = 0u; i <= volume.reflectionProbes[state].localReflectionProbeCount; i++)
				{
					volume.reflectionProbes[state].configs[i].exposure = exposure;
				}

				volume.exposureGrid[state].baseValue = exposure;
			}

			return t9_probes;
		}

		using axis_colors = std::array<rgb, 6>; // +x -x +y -y +z -z, the D3D cube face order

		std::optional<axis_colors> get_probe_light(const GfxImage* image) // the cube level that BO3 reads for diffuse light (cda0b752: level 6)
		{
			const auto cube = image ? make_probe_cube(image) : std::nullopt;
			const auto level = 6u;
			if (!cube || cube->size() <= level)
			{
				return {};
			}

			const auto size = reflection_probe_size >> level;
			axis_colors colors{};
			for (auto face = 0u; face < 6; face++)
			{
				const DirectX::Image surface{size, size, DXGI_FORMAT_BC6H_UF16, 16, 16, reinterpret_cast<std::uint8_t*>(const_cast<char*>((*cube)[level].data())) + face * 16};
				DirectX::ScratchImage texels;
				if (FAILED(DirectX::Decompress(surface, DXGI_FORMAT_R32G32B32A32_FLOAT, texels)))
				{
					return {};
				}

				const auto* values = reinterpret_cast<const float*>(texels.GetPixels());
				const auto middle = size / 2;
				for (const auto i : {(middle - 1) * size + middle - 1, (middle - 1) * size + middle, middle * size + middle - 1, middle * size + middle})
				{
					for (auto c = 0; c < 3; c++)
					{
						colors[face][c] += values[i * 4 + c] * 0.25f;
					}
				}
			}

			return colors;
		}

		struct light_grid // T9 picture: the three axes side by side, the positive directions in the first half of the depth
		{
			DirectX::ScratchImage pixels;
			unsigned int level;
			unsigned int dims[3];
			unsigned int offset[3];
		};

		std::optional<light_grid> load_light_grid(const LightingImageTriple& levels, const unsigned int first_level)
		{
			for (auto level = first_level; level < 3; level++) // the grid at full, half and quarter size
			{
				const auto* image = levels.images[level];
				if (!image || image->mapType != MAPTYPE_3D)
				{
					continue;
				}

				auto pixels = zonetool::t9::load_image(image);
				if (pixels && pixels->GetMetadata().width == image->width)
				{
					return light_grid{std::move(*pixels), level, {image->width / 3u, image->height, image->depth / 2u}, {}};
				}
			}

			return {};
		}

		std::size_t get_cell_count(const light_grid& grid)
		{
			return static_cast<std::size_t>(grid.dims[0]) * grid.dims[1] * grid.dims[2];
		}

		void fill_buried_cells(const DirectX::ScratchImage& texels, const unsigned int depth) // TODO: T9 cell validity, the coarse map grid holds black cells below the ground
		{
			for (auto z = depth - 1; z-- > 0;)
			{
				for (const auto half : {0u, depth})
				{
					const auto& slice = *texels.GetImage(0, 0, half + z);
					const auto& above = *texels.GetImage(0, 0, half + z + 1);
					for (auto i = 0u; i < slice.width * slice.height; i++)
					{
						auto* cell = reinterpret_cast<float*>(slice.pixels) + i * 4;
						const auto* lit = reinterpret_cast<const float*>(above.pixels) + i * 4;
						if (cell[0] + cell[1] + cell[2] < (lit[0] + lit[1] + lit[2]) * 0.5f)
						{
							std::copy_n(lit, 3, cell);
						}
					}
				}
			}
		}

		struct atlas_shelf
		{
			unsigned int y;
			unsigned int height;
			unsigned int width; // in use
		};

		struct atlas_tower // grids on top of each other in depth
		{
			unsigned int x;
			unsigned int y;
			unsigned int width;
			unsigned int height;
			unsigned int depth; // in use
		};

		struct atlas_slab
		{
			unsigned int z;
			unsigned int depth;
			std::vector<atlas_shelf> shelves;
			std::vector<atlas_tower> towers;
		};

		std::optional<atlas_tower> find_atlas_place(atlas_slab& slab, const unsigned int* size, const unsigned int width, const unsigned int height)
		{
			for (auto& tower : slab.towers)
			{
				if (size[0] <= tower.width && size[1] <= tower.height && tower.depth + size[2] <= slab.depth)
				{
					const auto place = tower;
					tower.depth += size[2];
					return place;
				}
			}

			auto bottom = 0u;
			for (auto& shelf : slab.shelves)
			{
				if (size[1] <= shelf.height && shelf.width + size[0] <= width)
				{
					slab.towers.push_back({shelf.width, shelf.y, size[0], size[1], size[2]});
					shelf.width += size[0];
					return atlas_tower{shelf.width - size[0], shelf.y, size[0], size[1], 0};
				}

				bottom = shelf.y + shelf.height;
			}

			if (bottom + size[1] > height || size[2] > slab.depth)
			{
				return {};
			}

			slab.shelves.push_back({bottom, size[1], size[0]});
			slab.towers.push_back({0, bottom, size[0], size[1], size[2]});
			return atlas_tower{0, bottom, size[0], size[1], 0};
		}

		unsigned int pack_light_grids(const std::vector<light_grid*>& order, const unsigned int width, const unsigned int height) // the depth in use
		{
			std::vector<atlas_slab> slabs;
			auto depth = 0u;
			for (auto* grid : order)
			{
				const unsigned int size[] = {(grid->dims[0] + 3) / 4 * 4, (grid->dims[1] + 3) / 4 * 4, grid->dims[2]}; // whole BC6H blocks
				if (size[0] > width || size[1] > height)
				{
					return std::numeric_limits<unsigned int>::max();
				}

				std::optional<atlas_tower> place;
				auto z = 0u;
				for (auto slab = slabs.begin(); slab != slabs.end() && !place; ++slab)
				{
					place = find_atlas_place(*slab, size, width, height);
					z = slab->z;
				}

				if (!place)
				{
					z = depth;
					slabs.push_back({z, grid->dims[2], {}, {}});
					place = find_atlas_place(slabs.back(), size, width, height);
					depth += grid->dims[2];
				}

				grid->offset[0] = place->x;
				grid->offset[1] = place->y;
				grid->offset[2] = z + place->depth;
			}

			return depth;
		}

		void pack_light_grids(std::vector<std::optional<light_grid>>& grids, unsigned int* dims)
		{
			std::vector<light_grid*> order;
			for (auto& grid : grids)
			{
				if (grid)
				{
					order.push_back(&*grid);
				}
			}

			std::fill_n(dims, 3, 0u);
			std::ranges::stable_sort(order, std::ranges::greater(), [](const light_grid* grid) { return std::tuple(grid->dims[2], grid->dims[1], grid->dims[0]); });
			const auto largest_depth = 1024u; // both directions share the 2048 of a D3D11 volume
			for (const auto width : {128u, 192u, 256u, 384u, 512u, 768u, 1024u})
			{
				for (const auto height : {128u, 192u, 256u, 384u, 512u, 768u})
				{
					const auto depth = pack_light_grids(order, width, height);
					if (depth <= largest_depth && (!dims[0] || static_cast<std::size_t>(width) * height * depth < static_cast<std::size_t>(dims[0]) * dims[1] * dims[2]))
					{
						dims[0] = width;
						dims[1] = height;
						dims[2] = depth;
					}
				}
			}

			if (dims[0])
			{
				pack_light_grids(order, dims[0], dims[1]);
			}
		}

		std::vector<std::optional<light_grid>> load_light_grids(const LightingImageTripleList& triples, const unsigned int count, unsigned int* dims)
		{
			const std::size_t largest_size = 248 * 280 * 608 * 3; // bytes of the stock volume of mp_redwood
			std::vector<std::optional<light_grid>> grids(count);
			for (auto i = 0u; triples.triples && i < count && i < triples.tripleCount; i++)
			{
				grids[i] = load_light_grid(triples.triples[i], 0);
			}

			while (true)
			{
				pack_light_grids(grids, dims);
				std::optional<light_grid>* largest = nullptr;
				for (auto& grid : grids)
				{
					if (grid && grid->level < 2 && (!largest || get_cell_count(*grid) > get_cell_count(**largest)))
					{
						largest = &grid;
					}
				}

				const auto fits = dims[0] && static_cast<std::size_t>(dims[0]) * dims[1] * dims[2] * 6 <= largest_size;
				if (fits || !largest)
				{
					return grids;
				}

				*largest = load_light_grid(triples.triples[largest - grids.data()], (*largest)->level + 1);
			}
		}

		struct lit_box // a T9 probe and the light of its grid
		{
			const LightingReflectionProbe* probe;
			std::array<unsigned int, 3> dims;
			std::vector<std::uint32_t> cells; // as in the T9 picture

			rgb get_cell(const unsigned int half, const unsigned int axis, const std::array<unsigned int, 3>& cell) const
			{
				const auto index = (static_cast<std::size_t>(half * this->dims[2] + cell[2]) * this->dims[1] + cell[1]) * this->dims[0] * 3 + axis * this->dims[0] + cell[0];
				DirectX::XMFLOAT3 color;
				DirectX::XMStoreFloat3(&color, DirectX::PackedVector::XMLoadFloat3PK(reinterpret_cast<const DirectX::PackedVector::XMFLOAT3PK*>(&this->cells[index])));
				return {color.x, color.y, color.z};
			}

			rgb sample(const rgb& point, const rgb& direction) const
			{
				const auto& config = this->probe->config;
				std::array<unsigned int, 3> first{};
				rgb share{};
				rgb local_direction{};
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto* row = config.rotation[axis];
					const auto offset = row[0] * (point[0] - config.cullOrigin[0]) + row[1] * (point[1] - config.cullOrigin[1]) + row[2] * (point[2] - config.cullOrigin[2]);
					const auto size = std::max(std::abs(config.sizeMin[axis] + config.sizeMax[axis]), 0.001f);
					const auto position = std::clamp(offset / size + 0.5f, 0.0f, 1.0f) * static_cast<float>(this->dims[axis] - 1);
					first[axis] = std::min(static_cast<unsigned int>(position), std::max(this->dims[axis], 2u) - 2);
					share[axis] = position - static_cast<float>(first[axis]);
					local_direction[axis] = row[0] * direction[0] + row[1] * direction[1] + row[2] * direction[2];
				}

				rgb light{};
				for (auto axis = 0u; axis < 3; axis++)
				{
					const auto axis_weight = local_direction[axis] * local_direction[axis] * this->probe->exposure;
					for (auto corner = 0u; corner < 8 && axis_weight > 0.0001f * this->probe->exposure; corner++)
					{
						auto weight = axis_weight;
						auto cell = first;
						for (auto i = 0; i < 3; i++)
						{
							const auto side = corner >> i & 1;
							weight *= side ? share[i] : 1.0f - share[i];
							cell[i] = std::min(first[i] + side, this->dims[i] - 1);
						}

						const auto color = weight > 0.0f ? this->get_cell(local_direction[axis] > 0.0f ? 0 : 1, axis, cell) : rgb{};
						for (auto c = 0; c < 3; c++)
						{
							light[c] += weight * color[c];
						}
					}
				}

				return light;
			}
		};

		float get_blend_weight(const LightingProbeBlend& blend, const rgb& point)
		{
			const rgb offset{point[0] - blend.origin[0], point[1] - blend.origin[1], point[2] - blend.origin[2]};
			rgb local{};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto* row = blend.rotation[axis];
				local[axis] = row[0] * offset[0] + row[1] * offset[1] + row[2] * offset[2];
			}

			auto weight = 1.0f;
			for (auto axis = 0; axis < 3 && !blend.faceCount; axis++)
			{
				weight *= std::clamp((blend.sizeMax[axis] + blend.blendMaxs[axis] - local[axis]) / std::max(blend.blendMaxs[axis], 0.01f), 0.0f, 1.0f);
				weight *= std::clamp((local[axis] + blend.sizeMin[axis] + blend.blendMins[axis]) / std::max(blend.blendMins[axis], 0.01f), 0.0f, 1.0f);
			}

			for (auto i = 0u; i < std::min<std::size_t>(blend.faceCount, std::size(blend.faces)); i++)
			{
				const auto* face = blend.faces[i];
				const auto inside = (blend.negative ? 0.0f : blend.blends[i]) - face[3] + face[0] * local[0] + face[1] * local[1] + face[2] * local[2];
				weight *= std::clamp(inside / std::max(blend.blends[i], 0.1f), 0.0f, 1.0f);
			}

			return weight;
		}

		float get_probe_weight(const LightingVolumeGroup& group, const LightingReflectionProbe& probe, const rgb& point)
		{
			auto weight = 0.0f;
			for (const auto negative : {false, true})
			{
				for (auto i = 0u; group.blends && i < probe.numBlends; i++)
				{
					const auto& blend = group.blends[probe.firstBlend + i];
					if (blend.negative == negative)
					{
						const auto part = get_blend_weight(blend, point);
						weight = negative ? weight * (1.0f - part) : std::max(weight, part);
					}
				}
			}

			return weight * probe.exploderFade[0];
		}

		std::vector<std::uint32_t> average_overlaps(const LightingVolumeGroup& group, const std::vector<std::optional<lit_box>>& boxes, const std::size_t index) // T9 takes the mean of probes that overlap, in BO3 the first one covers the others
		{
			const auto& box = *boxes[index];
			const auto& config = box.probe->config;
			std::vector<const lit_box*> others;
			for (auto i = 1u; i < boxes.size(); i++)
			{
				if (i == index || !boxes[i])
				{
					continue;
				}

				const auto& other = boxes[i]->probe->config;
				const auto x = other.cullOrigin[0] - config.cullOrigin[0], y = other.cullOrigin[1] - config.cullOrigin[1], z = other.cullOrigin[2] - config.cullOrigin[2];
				if (std::sqrt(x * x + y * y + z * z) < other.cullRadius + config.cullRadius)
				{
					others.push_back(&*boxes[i]);
				}
			}

			auto cells = box.cells;
			const auto rows = std::views::iota(0u, box.dims[1] * box.dims[2]);
			std::for_each(std::execution::par, rows.begin(), rows.end(), [&](const unsigned int row)
			{
				std::vector<std::pair<const lit_box*, float>> lit;
				for (auto x = 0u; x < box.dims[0]; x++)
				{
					const std::array<unsigned int, 3> cell{x, row % box.dims[1], row / box.dims[1]};
					rgb point{config.cullOrigin[0], config.cullOrigin[1], config.cullOrigin[2]};
					for (auto axis = 0; axis < 3; axis++)
					{
						const auto last = static_cast<float>(std::max(box.dims[axis], 2u) - 1);
						const auto position = std::clamp(static_cast<float>(cell[axis]), 0.5f, last - 0.5f); // no own weight on a face
						const auto offset = (position / last - 0.5f) * std::abs(config.sizeMin[axis] + config.sizeMax[axis]);
						for (auto i = 0; i < 3; i++)
						{
							point[i] += offset * config.rotation[axis][i];
						}
					}

					lit.clear();
					auto own_weight = get_probe_weight(group, *box.probe, point);
					auto override_sum = config.isOverride ? own_weight : 0.0f;
					auto sum = own_weight;
					for (const auto* other : others)
					{
						if (const auto weight = get_probe_weight(group, *other->probe, point); weight > 0.0f)
						{
							lit.emplace_back(other, weight);
							sum += weight;
							override_sum += other->probe->config.isOverride ? weight : 0.0f;
						}
					}

					if (override_sum >= 1.0f) // override probes first (cs 4c71dda300a27546)
					{
						std::erase_if(lit, [](const auto& entry) { return !entry.first->probe->config.isOverride; });
						own_weight = config.isOverride ? own_weight : 0.0f;
						sum = override_sum;
					}

					if (lit.empty())
					{
						continue;
					}

					for (auto side = 0u; side < 6; side++)
					{
						const auto half = side / 3;
						const auto axis = side % 3;
						const auto sign = half ? -1.0f : 1.0f;
						const rgb direction{sign * config.rotation[axis][0], sign * config.rotation[axis][1], sign * config.rotation[axis][2]};
						const auto own = box.get_cell(half, axis, cell);
						rgb light{};
						for (const auto& [other, weight] : lit)
						{
							const auto color = other->sample(point, direction);
							for (auto c = 0; c < 3; c++)
							{
								light[c] += color[c] * weight;
							}
						}

						for (auto c = 0; c < 3; c++)
						{
							light[c] = (light[c] / std::max(box.probe->exposure, 0.001f) + own[c] * own_weight) / sum;
						}

						cells[(static_cast<std::size_t>(half * box.dims[2] + cell[2]) * box.dims[1] + cell[1]) * box.dims[0] * 3 + axis * box.dims[0] + x] = pack_r11g11b10(light);
					}
				}
			});

			return cells;
		}

		std::string compress_probe_volume(const std::vector<std::uint32_t>& texels, const unsigned int* dims)
		{
			DirectX::ScratchImage slices;
			const auto slice_size = static_cast<std::size_t>(dims[0]) * dims[1];
			if (FAILED(slices.Initialize2D(DXGI_FORMAT_R16G16B16A16_FLOAT, dims[0], dims[1], texels.size() / slice_size, 1)))
			{
				return {};
			}

			for (auto i = 0u; i < texels.size(); i++)
			{
				const auto color = DirectX::PackedVector::XMLoadFloat3PK(reinterpret_cast<const DirectX::PackedVector::XMFLOAT3PK*>(&texels[i]));
				const auto& slice = *slices.GetImage(0, i / slice_size, 0);
				DirectX::PackedVector::XMStoreHalf4(reinterpret_cast<DirectX::PackedVector::XMHALF4*>(slice.pixels) + i % slice_size, DirectX::XMVectorSetW(color, 1.0f));
			}

			const auto blocks = image_compress::compress(slices, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
			return blocks ? std::string(reinterpret_cast<const char*>(blocks->GetPixels()), blocks->GetPixelsSize()) : std::string();
		}

		probe_volume native_volume;
		float native_exposure_bias{};

		void write_probe_volume(target::GfxSunVolume& volume, const probe_volume& source, const std::string& map_name, utils::memory::allocator& allocator)
		{
			const char* axes[] = {"x", "y", "z"};
			target::GfxImage** images[] = {&volume.probeVolumes[0].X, &volume.probeVolumes[0].Y, &volume.probeVolumes[0].Z};
			for (auto axis = 0; axis < 3; axis++)
			{
				*images[axis] = make_buffer_image(std::format("volume0_state0_probe_{}_texture_{}", axes[axis], map_name), target::MAPTYPE_3D, target::IMG_CATEGORY_LIGHTMAP,
					source.format, source.dims[0], source.dims[1], source.dims[2], 1, static_cast<unsigned int>(source.data.size() / 3), allocator);
			}

			volume.probeVolumes[0].pixelData = make_buffer(volume.probeVolumes[0].X->name, target::SWT_PROBE_VOLUME, source.data, false, allocator);
			ZONETOOL_INFO("gfxworld \"%s\": probe volumes %ux%ux%u of format %u go over as they are", map_name.data(), source.dims[0], source.dims[1], source.dims[2],
				static_cast<unsigned int>(source.format));
		}

		void build_probe_volumes(target::GfxSunVolume& volume, const LightingVolumeGroup& group, const LightingImageTripleList& triples, const std::string& map_name,
			utils::memory::allocator& allocator)
		{
			if (!native_volume.data.empty())
			{
				write_probe_volume(volume, native_volume, map_name, allocator);
				return;
			}

			auto& probes = volume.reflectionProbes[0];
			auto& map_box = probes.configs[0].config;
			for (auto axis = 0; axis < 3; axis++) // the reaches of the T9 map box can have the other sign
			{
				const auto half = std::abs(map_box.size_min[axis] + map_box.size_max[axis]) * 0.5f;
				map_box.origin[axis] = map_box.cullOrigin[axis];
				map_box.size_min[axis] = map_box.size_max[axis] = half;
			}

			unsigned int dims[3]{};
			const auto grids = load_light_grids(triples, probes.localReflectionProbeCount + 1, dims);
			const auto loaded = static_cast<unsigned int>(std::ranges::count_if(grids, [](const auto& grid) { return grid.has_value(); }));
			const auto full = static_cast<unsigned int>(std::ranges::count_if(grids, [](const auto& grid) { return grid && grid->level == 0; }));
			if (!loaded || !dims[0])
			{
				ZONETOOL_WARNING("gfxworld \"%s\": no T9 light grid picture (%llu records), the probe volumes stay neutral", map_name.data(), static_cast<unsigned long long>(triples.tripleCount));
				return;
			}

			std::array<std::vector<std::uint32_t>, 3> texels;
			for (auto& plane : texels)
			{
				plane.resize(static_cast<std::size_t>(dims[0]) * dims[1] * dims[2] * 2, pack_r11g11b10({1.0f, 1.0f, 1.0f}));
			}

			std::vector<std::optional<lit_box>> boxes(grids.size());
			for (auto i = 0u; i < grids.size(); i++)
			{
				DirectX::ScratchImage light_cells;
				if (!grids[i] || FAILED(DirectX::Decompress(grids[i]->pixels.GetImages(), grids[i]->pixels.GetImageCount(), grids[i]->pixels.GetMetadata(),
					DXGI_FORMAT_R32G32B32A32_FLOAT, light_cells)))
				{
					continue;
				}

				const auto& grid = *grids[i];
				if (i == 0)
				{
					fill_buried_cells(light_cells, grid.dims[2]);
				}

				auto& box = boxes[i].emplace(lit_box{&group.probes[i], {grid.dims[0], grid.dims[1], grid.dims[2]}, {}});
				box.cells.reserve(get_cell_count(grid) * 6);
				for (auto z = 0u; z < grid.dims[2] * 2; z++)
				{
					const auto& slice = *light_cells.GetImage(0, 0, z);
					for (auto y = 0u; y < grid.dims[1]; y++)
					{
						const auto* row = reinterpret_cast<const float*>(slice.pixels + y * slice.rowPitch);
						for (auto x = 0u; x < grid.dims[0] * 3; x++)
						{
							box.cells.push_back(pack_r11g11b10(scene_to_target({row[x * 4], row[x * 4 + 1], row[x * 4 + 2]})));
						}
					}
				}
			}

			const auto override_count = std::ranges::count_if(boxes, [](const auto& box) { return box && box->probe->config.isOverride; });
			ZONETOOL_INFO("gfxworld \"%s\": %u of %u light grids are of override probes", map_name.data(), static_cast<unsigned int>(override_count), loaded);

			const auto diffuse_mean = 1.066f; // roughness 0.75 (cs 4c71dda300a27546)
			auto lowest = FLT_MAX;
			auto highest = 0.0f;
			for (auto i = 0u; i < grids.size(); i++)
			{
				auto& probe = probes.configs[i];
				if (!boxes[i])
				{
					std::fill_n(probe.volumeCoordMul, 3, 0.0f);
					std::fill_n(probe.volumeCoordAdd, 3, 0.0f);
					continue;
				}

				const auto& grid = *grids[i];
				const auto cells = i ? average_overlaps(group, boxes, i) : boxes[i]->cells;
				const auto light = group.images && i < group.imageCount ? get_probe_light(group.images[i]) : std::nullopt;
				auto sum = 0.0f;
				for (auto z = 0u; z < grid.dims[2] * 2; z++)
				{
					const auto negative = z / grid.dims[2];
					for (auto y = 0u; y < grid.dims[1]; y++)
					{
						for (auto x = 0u; x < grid.dims[0] * 3; x++)
						{
							const auto axis = x / grid.dims[0];
							DirectX::XMFLOAT4 color;
							DirectX::XMStoreFloat4(&color, DirectX::PackedVector::XMLoadFloat3PK(reinterpret_cast<const DirectX::PackedVector::XMFLOAT3PK*>(&cells[(static_cast<std::size_t>(z) * grid.dims[1] + y) * grid.dims[0] * 3 + x])));
							const float source[] = {color.x, color.y, color.z};
							rgb ratio{};
							for (auto c = 0; c < 3; c++) // BO3 multiplies the volume by the probe cube along the axis (cda0b752), T9 does not
							{
								ratio[c] = std::min(source[c] * diffuse_mean / std::max(light ? (*light)[axis * 2 + negative][c] : 1.0f, 0.001f), 64.0f);
								sum += ratio[c];
							}

							const auto depth = grid.offset[2] + z % grid.dims[2] + negative * dims[2];
							texels[axis][(static_cast<std::size_t>(depth) * dims[1] + grid.offset[1] + y) * dims[0] + grid.offset[0] + x % grid.dims[0]] = pack_r11g11b10(ratio);
						}
					}
				}

				const auto mean = sum / static_cast<float>(grid.dims[0] * grid.dims[1] * grid.dims[2] * 18);
				lowest = std::min(lowest, mean);
				highest = std::max(highest, mean);
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto depth = static_cast<float>(axis == 2 ? dims[2] * 2 : dims[axis]);
					probe.volumeCoordMul[axis] = static_cast<float>(grid.dims[axis] - 1) / depth; // stock: (gridDim - 1) / texture size
					probe.volumeCoordAdd[axis] = (static_cast<float>(grid.offset[axis]) + 0.5f) / depth;
					probe.config.gridDim[axis] = grid.dims[axis];
				}
			}

			const char* axes[] = {"x", "y", "z"};
			target::GfxImage** images[] = {&volume.probeVolumes[0].X, &volume.probeVolumes[0].Y, &volume.probeVolumes[0].Z};
			std::string data;
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto blocks = compress_probe_volume(texels[axis], dims);
				const auto size = static_cast<unsigned int>(blocks.size());
				data += blocks;
				*images[axis] = make_buffer_image(std::format("volume0_state0_probe_{}_texture_{}", axes[axis], map_name), target::MAPTYPE_3D, target::IMG_CATEGORY_LIGHTMAP,
					DXGI_FORMAT_BC6H_UF16, dims[0], dims[1], dims[2] * 2, 1, size, allocator);
			}

			volume.probeVolumes[0].pixelData = make_buffer(volume.probeVolumes[0].X->name, target::SWT_PROBE_VOLUME, data, false, allocator);
			ZONETOOL_INFO("gfxworld \"%s\": probe volumes %ux%ux%u from %u of %zu T9 light grids, %u of them at full size, mean over the cube light %g..%g, map box %g %g %g half size %g %g %g",
				map_name.data(), dims[0], dims[1], dims[2] * 2, loaded, grids.size(), full, lowest, highest, map_box.origin[0], map_box.origin[1], map_box.origin[2], map_box.size_min[0],
				map_box.size_min[1], map_box.size_min[2]);
		}

		void set_world_probe(target::GfxSunVolume& volume, const float* mins, const float* maxs, utils::memory::allocator& allocator)
		{
			float center[3]{};
			float half[3]{};
			auto radius = 0.0f;
			for (auto axis = 0; axis < 3; axis++)
			{
				center[axis] = (mins[axis] + maxs[axis]) * 0.5f;
				half[axis] = (maxs[axis] - mins[axis]) * 0.5f;
				radius += half[axis] * half[axis];
			}

			radius = std::sqrt(radius);
			const auto blend_width = 3.0f; // stock blend margin

			auto& probes = volume.reflectionProbes[0];
			for (auto i = 0u; i <= probes.localReflectionProbeCount; i++) // local probe i pairs with blend i - 1 and exposure probe i - 1
			{
				auto& config = probes.configs[i].config;
				std::copy_n(center, 3, config.origin);
				std::copy_n(half, 3, config.size_min);
				std::copy_n(half, 3, config.size_max);
				std::copy_n(center, 3, config.cullOrigin);
				config.cullRadius = radius;
				config.rotation[0][0] = config.rotation[1][1] = config.rotation[2][2] = 1.0f;
				std::fill_n(probes.configs[i].volumeCoordAdd, 3, 0.5f);
			}

			auto& local = probes.configs[1];
			local.numBlends = 1;
			probes.probeBlendsCount = 1;
			probes.blends = allocator.allocate<target::GfxConfig_ProbeBlend>();
			auto& blend = probes.blends[0];
			std::copy_n(center, 3, blend.origin);
			blend.rotation[0][0] = blend.rotation[1][1] = blend.rotation[2][2] = 1.0f;
			for (auto axis = 0; axis < 3; axis++)
			{
				blend.size_min[axis] = blend.size_max[axis] = half[axis] - blend_width;
				blend.blend_mins[axis] = blend.blend_maxs[axis] = blend_width;
			}

			std::copy_n(center, 3, blend.cullOrigin);
			blend.cullRadius = radius;

			auto& grid = volume.exposureGrid[0];
			grid.nProbe = 1;
			grid.baseValue = probes.configs[0].exposure;
			grid.pEprobe = allocator.allocate<target::GfxExposureProbe>();
			auto& exposure = grid.pEprobe[0];
			std::copy_n(center, 3, exposure.pos);
			std::copy_n(half, 3, exposure.size);
			exposure.value = probes.configs[0].exposure * 0.47f; // TODO: T9 exposure, stock exposure probe value / global probe exposure is 0.47 (Biodome, Freerun)
			exposure.dX = exposure.dY = exposure.dZ = 1;
			exposure.pData = allocator.allocate_array<std::uint16_t>(6);
			std::fill_n(exposure.pData, 6, half_float::float_to_half(1.0f)); // TODO: T9 exposure, stock voxels hold 6 halves
			exposure.numBlends = 1;
			exposure.blends = allocator.allocate<target::GfxExposureProbeBlend>();
			std::copy_n(center, 3, exposure.blends[0].pos);
			std::copy_n(half, 3, exposure.blends[0].size);
			std::fill_n(exposure.blends[0].blendMins, 3, blend_width);
			std::fill_n(exposure.blends[0].blendMaxs, 3, blend_width);
		}

		struct curve_share // T9 takes the curve at the eye for the picture too (0x7ff6e094b161), BO3 one bias for the map
		{
			float mean;
			float picture_over_eye;
		};

		class exposure_law
		{
		public:
			exposure_law(const LightingVolumeState& state, const GfxWorld* world)
			{
				this->outside.minimum = state.exposureEvMin;
				this->outside.maximum = state.exposureEvMax;
				std::ranges::copy(state.exposureCompensation, this->outside.compensation.begin());
				if (world && world->cellData.values1)
				{
					this->read_volumes(*world);
				}
			}

			float apply(const float light, const std::array<float, 3>& point, const curve_share& curve) const // metered light to the light that the map is exposed for
			{
				const auto metered = std::log2(get_look().picture_meter > 0.0f ? light : 2.0f * light) + 3.0f; // the T9 weights sum to 2
				auto ev = 0.0f;
				auto rest = 1.0f;
				for (const auto kind : {0u, 1u, 2u, 3u}) // inner volumes go over outer ones (0x7FF6E453B110)
				{
					auto sum = 0.0f;
					auto total = 0.0f;
					for (const auto& volume : this->volumes)
					{
						const auto weight = volume.source.kind == kind ? category_volume::get_weight(volume.source, category_index, point) : 0.0f;
						sum += weight;
						total += weight > 0.0f ? weight * volume.limits.get_ev(metered, curve) : 0.0f;
					}

					ev += rest * total / std::max(sum, 1.0f);
					rest *= 1.0f - std::min(sum, 1.0f);
				}

				ev += rest > 0.0f ? rest * this->outside.get_ev(metered, curve) : 0.0f;
				return std::exp2(ev - 3.0f) * 0.5f;
			}

			std::pair<float, float> get_range() const // the curve can fall
			{
				auto lowest = FLT_MAX;
				auto highest = -FLT_MAX;
				const auto add = [&](const ev_limits& limits)
				{
					for (auto step = 0; step <= 64; step++)
					{
						const auto ev = limits.get_ev(std::lerp(limits.minimum, limits.maximum, step / 64.0f));
						lowest = std::min(lowest, ev);
						highest = std::max(highest, ev);
					}
				};

				add(this->outside);
				for (const auto& volume : this->volumes)
				{
					const auto before = highest;
					add(volume.limits);
					highest = volume.limits.maximum < 31.0f ? highest : before; // 31: no limit, for rooms
				}

				return {lowest, highest};
			}

			float get_mean_compensation(const std::vector<exposure::view_block>& blocks) const // BO3 has one bias, no curve
			{
				auto sum = 0.0;
				auto count = 0.0;
				for (const auto& block : blocks)
				{
					const auto vertex_count = block.values.size() / 6;
					for (auto i = 0u; i < block.values.size(); i++)
					{
						if (i / vertex_count % 3 == 2) // up and down
						{
							continue;
						}

						const auto ev = this->outside.clamp(std::log2(block.values[i]) + 3.0f);
						sum += this->outside.get_ev(ev) - ev;
						count += 1.0;
					}
				}

				return count > 0.0 ? static_cast<float>(sum / count) : 0.0f;
			}

		private:
			struct ev_limits
			{
				float minimum;
				float maximum;
				std::array<std::uint16_t, 256> compensation;

				float clamp(const float metered) const
				{
					return this->maximum > this->minimum ? std::clamp(metered, this->minimum, this->maximum) : this->minimum;
				}

				float get_ev(const float metered) const // 0x7ff6e094b161
				{
					const auto ev = this->clamp(metered);
					const auto position = (std::clamp(ev, -32.0f, 32.0f) + 32.0f) * 255.0f / 64.0f;
					const auto index = std::min(static_cast<unsigned int>(position), 254u);
					const auto value = std::lerp(half_float::half_to_float(this->compensation[index]), half_float::half_to_float(this->compensation[index + 1]), position - index);
					return ev + (std::isfinite(value) ? value : 0.0f);
				}

				float get_ev(const float metered, const curve_share& curve) const
				{
					const auto ev = this->get_ev(metered);
					return ev + std::clamp(curve.picture_over_eye * (ev - this->clamp(metered) - curve.mean), -1.0f, 1.0f); // exposure_compute stays 1 stop around it
				}
			};

			struct exposure_volume
			{
				category_volume::volume source;
				ev_limits limits;
			};

			static constexpr auto category_index = 11u;
			ev_limits outside{};
			std::vector<exposure_volume> volumes;

			void read_volumes(const GfxWorld& world)
			{
				const auto start_bank = 0x10u;
				const auto& cells = world.cellData;
				const auto& category = cells.categories[category_index];
				const auto count = std::accumulate(std::begin(category.counts), std::end(category.counts), 0u);
				for (auto i = category.start; i < category.start + count && i < cells.values1Count; i++)
				{
					const auto volume = category_volume::find(cells, cells.values1[i]);
					if (!volume.source)
					{
						ZONETOOL_WARNING("exposure volume %u of kind %u is not converted", cells.values1[i] >> 2, volume.kind);
						continue;
					}

					const auto record = volume.source->records[category_index];
					if (!(volume.source->flags & 1u) || !(volume.source->flags & start_bank) || record >= world.exposureRecords.count)
					{
						continue;
					}

					const auto& source = world.exposureRecords.values[record];
					exposure_volume target{volume, {source.evMin, source.evMax, {}}};
					std::ranges::copy(source.compensation, target.limits.compensation.begin());
					this->volumes.push_back(target);
					ZONETOOL_INFO("exposure volume %u of kind %u: flags %08X, weight %g, EV %g..%g", cells.values1[i] >> 2, volume.kind, volume.source->flags, volume.source->weights[category_index], source.evMin, source.evMax);
				}
			}
		};

		float read_stored_light(std::vector<exposure::view_block>& blocks, const eye_light::grid_set& grids) // mean change in EV
		{
			constexpr std::array<std::array<float, 3>, 6> directions{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {-1, 0, 0}, {0, -1, 0}, {0, 0, -1}}};
			std::vector<double> changes(blocks.size());
			std::for_each(std::execution::par, blocks.begin(), blocks.end(), [&](exposure::view_block& block)
			{
				const auto vertex_count = block.values.size() / directions.size();
				auto& change = changes[&block - blocks.data()];
				for (auto vertex = 0u; vertex < vertex_count; vertex++)
				{
					const auto point = block.get_point(vertex);
					std::array<float, 6> measured{};
					for (auto i = 0u; i < directions.size(); i++)
					{
						measured[i] = block.values[vertex + i * vertex_count];
					}

					const auto stored = grids.read(point, directions, measured);
					for (auto i = 0u; i < directions.size(); i++)
					{
						block.values[vertex + i * vertex_count] = stored[i];
						change += std::log2(std::max(stored[i], 1e-4f) / std::max(measured[i], 1e-4f));
					}
				}
			});

			const auto count = std::accumulate(blocks.begin(), blocks.end(), std::size_t{}, [](const std::size_t sum, const exposure::view_block& block) { return sum + block.values.size(); });
			return static_cast<float>(std::accumulate(changes.begin(), changes.end(), 0.0) / static_cast<double>(std::max<std::size_t>(count, 1)));
		}

		std::optional<std::vector<float>> get_cube_light(const GfxImage* image, const float probe_exposure) // as the T9 meter weights it
		{
			const auto cube = image ? make_probe_cube(image) : std::nullopt;
			if (!cube)
			{
				return {};
			}

			const auto size = exposure::cube_size;
			const auto level = std::countr_zero(reflection_probe_size / size);
			const auto row_pitch = static_cast<std::size_t>(size / 4) * 16;
			const auto face_size = row_pitch * (size / 4);
			std::vector<float> light;
			light.reserve(static_cast<std::size_t>(size) * size * 6);
			for (auto face = 0u; face < 6; face++)
			{
				const DirectX::Image surface{size, size, DXGI_FORMAT_BC6H_UF16, row_pitch, face_size, reinterpret_cast<std::uint8_t*>(const_cast<char*>((*cube)[level].data())) + face * face_size};
				DirectX::ScratchImage texels;
				if (FAILED(DirectX::Decompress(surface, DXGI_FORMAT_R32G32B32A32_FLOAT, texels)))
				{
					return {};
				}

				const auto* values = reinterpret_cast<const float*>(texels.GetPixels());
				for (auto i = 0u; i < size * size; i++)
				{
					const auto texel = target_to_scene({values[i * 4], values[i * 4 + 1], values[i * 4 + 2]});
					light.push_back((0.5788574f * texel[0] + 1.2443848f * texel[1] + 0.17675781f * texel[2]) * probe_exposure);
				}
			}

			return light;
		}

		std::optional<std::vector<exposure::light_cube>> read_light_cubes(const LightingVolumeGroup& group)
		{
			std::vector<exposure::light_cube> cubes;
			for (auto i = 0u; i <= group.localProbeCount; i++)
			{
				const auto& probe = group.probes[i];
				auto light = get_cube_light(group.images && i < group.imageCount ? group.images[i] : nullptr, probe.exposure);
				if (!light && i == 0)
				{
					return {};
				}

				auto& cube = cubes.emplace_back();
				std::copy_n(probe.config.origin, 3, cube.origin.begin());
				cube.light = light ? std::move(*light) : cubes.front().light;
				for (auto k = 0u; light && group.blends && k < probe.numBlends; k++)
				{
					cube.blends.push_back(&group.blends[probe.firstBlend + k]);
				}
			}

			return cubes;
		}

		exposure::sun_air get_sun_air(const LightingVolumeState& state)
		{
			const auto* medium = state.unknown724; // as in set_fog
			const auto pitch = state.sunPitch * std::numbers::pi_v<float> / 180.0f;
			const auto yaw = state.sunYaw * std::numbers::pi_v<float> / 180.0f;
			const auto extinction = (medium[4] + medium[5] + medium[6] + medium[8] + medium[9] + medium[10]) / 3.0f;
			return {{-std::cos(pitch) * std::cos(yaw), -std::cos(pitch) * std::sin(yaw), std::sin(pitch)}, extinction, medium[2] > 0.0f ? medium[2] : 65000.0f,
				1.55f * medium[7] - 0.55f * medium[7] * medium[7] * medium[7]};
		}

		float set_exposure_probes(target::GfxSunVolume& volume, const LightingVolumeGroup& group, const LightingGridSet& eye_grids, const exposure_law& law, const LightingVolumeState& state, const Districts* districts,
			const TerrainRegionList* terrain, const EntityList* entities, const std::string& map_name, utils::memory::allocator& allocator)
		{
			const auto cubes = read_light_cubes(group);
			if (!cubes)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the map probe has no cube, no exposure probes", map_name.data());
				return 1.0f;
			}

			std::array<float, 3> mins{FLT_MAX, FLT_MAX, FLT_MAX};
			std::array<float, 3> maxs{-FLT_MAX, -FLT_MAX, -FLT_MAX};
			for (auto i = 1u; i <= group.localProbeCount; i++)
			{
				const auto& config = group.probes[i].config;
				for (auto axis = 0; axis < 3; axis++)
				{
					auto low = config.origin[axis];
					auto high = config.origin[axis];
					for (auto row = 0; row < 3; row++)
					{
						const auto a = -config.rotation[row][axis] * config.sizeMin[row];
						const auto b = config.rotation[row][axis] * config.sizeMax[row];
						low += std::min(a, b);
						high += std::max(a, b);
					}

					mins[axis] = std::min(mins[axis], low);
					maxs[axis] = std::max(maxs[axis], high);
				}
			}

			const auto reach = 2048.0f; // geometry behind it is read from the map probe
			if (exposure::get_cell_count(mins, maxs) > 0x80000000ull) // 4 GB
			{
				std::array<float, 3> first{FLT_MAX, FLT_MAX, FLT_MAX};
				std::array<float, 3> last{-FLT_MAX, -FLT_MAX, -FLT_MAX};
				const auto frame = mapents::find_minimap_frame(entities);
				auto count = 0u;
				for (auto i = 1u; i <= group.localProbeCount; i++)
				{
					const auto* origin = group.probes[i].config.origin;
					if (frame && (origin[0] < frame->mins[0] - 1024.0f || origin[0] > frame->maxs[0] + 1024.0f || origin[1] < frame->mins[1] - 1024.0f || origin[1] > frame->maxs[1] + 1024.0f))
					{
						continue;
					}

					count++;
					for (auto axis = 0; axis < 3; axis++)
					{
						first[axis] = std::min(first[axis], origin[axis]);
						last[axis] = std::max(last[axis], origin[axis]);
					}
				}

				ZONETOOL_INFO("gfxworld \"%s\": probe boxes from %g %g %g to %g %g %g are cut to %g units around %u of %u probes, %g %g %g to %g %g %g", map_name.data(), mins[0], mins[1], mins[2],
					maxs[0], maxs[1], maxs[2], reach, count, group.localProbeCount, first[0], first[1], first[2], last[0], last[1], last[2]);
				for (auto axis = 0; axis < 3; axis++)
				{
					mins[axis] = std::max(mins[axis], first[axis] - reach);
					maxs[axis] = std::min(maxs[axis], last[axis] + reach);
				}
			}

			const auto heights = mapents::find_spawn_heights(entities);
			if (heights && maxs[2] - mins[2] > 4 * reach) // no player is that far above or below
			{
				mins[2] = std::max(mins[2], (*heights)[0] - reach / 2);
				maxs[2] = std::min(maxs[2], (*heights)[1] + reach / 2);
			}

			std::vector<exposure::triangle> triangles;
			minimap::for_each_scene_triangle(districts, terrain, map_name, [&](const float* a, const float* b, const float* c, const xmodel::triangle_uvs&, const Material* material, const minimap::scene_part)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					if (std::min({a[axis], b[axis], c[axis]}) > maxs[axis] + reach || std::max({a[axis], b[axis], c[axis]}) < mins[axis] - reach)
					{
						return;
					}
				}

				const auto list = material ? material::get_world_list(material) : material::world_list::opaque;
				if (list == material::world_list::opaque || list == material::world_list::forward)
				{
					triangles.push_back({a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2]});
				}
			});

			const auto triangle_count = triangles.size();
			auto [blocks, lit_air] = exposure::measure_views(std::move(triangles), *cubes, mins, maxs, mapents::find_minimap_frame(entities), get_sun_air(state));
			if (const eye_light::grid_set grids(eye_grids); !grids.empty() && get_look().picture_meter > 0.0f)
			{
				const auto change = read_stored_light(blocks, grids);
				ZONETOOL_INFO("gfxworld \"%s\": light at the eye from %u T9 grids, %g EV over the light of the cubes", map_name.data(), eye_grids.gridCount, change);
			}

			auto& grid = volume.exposureGrid[0];
			const auto curve = get_look().picture_meter > 0.0f ? law.get_mean_compensation(blocks) : 0.0f;
			volume.sun.settings[0].evcmp += curve;
			const auto probe_weight = 0.5f; // default of the dvar 0xDBE3190E (sub_141CED500)
			const auto share = get_look().picture_meter > 0.0f ? std::clamp((1.0f - state.exposureCurveWeight) / probe_weight, 1.0f / 16.0f, 1.0f) : 1.0f;
			const auto bias_scale = std::exp2(-get_look().picture_meter - curve); // BO3 raises the baked light by the bias too
			const curve_share at_eye{curve, get_look().picture_meter > 0.0f ? (1.0f - probe_weight * share) / (probe_weight * share) : 0.0f};
			const auto map_light = law.apply(exposure::measure_horizon(cubes->front()), {FLT_MAX, FLT_MAX, FLT_MAX}, at_eye);
			grid.baseValue = map_light * bias_scale;
			grid.nProbe = static_cast<std::uint32_t>(blocks.size());
			grid.pEprobe = allocator.allocate_array<target::GfxExposureProbe>(std::max(grid.nProbe, 1u));
			auto lowest = FLT_MAX;
			auto highest = 0.0f;
			for (auto i = 0u; i < grid.nProbe; i++)
			{
				const auto& block = blocks[i];
				auto& probe = grid.pEprobe[i];
				std::ranges::copy(block.center, probe.pos);
				std::ranges::copy(block.half, probe.size);
				probe.value = grid.baseValue;
				probe.dX = block.dims[0];
				probe.dY = block.dims[1];
				probe.dZ = block.dims[2];
				probe.pData = allocator.allocate_array<std::uint16_t>(block.values.size());
				const auto vertex_count = block.values.size() / 6;
				for (auto k = 0u; k < block.values.size(); k++)
				{
					const auto vertex = k % vertex_count;
					const auto light = law.apply(block.values[k], block.get_point(vertex), at_eye);
					lowest = std::min(lowest, light);
					highest = std::max(highest, light);
					probe.pData[k] = half_float::float_to_half((light * bias_scale / probe.value - (1.0f - share)) / share);
				}

				probe.numBlends = 1;
				probe.blends = allocator.allocate<target::GfxExposureProbeBlend>();
				std::ranges::copy(block.center, probe.blends->pos);
				std::ranges::copy(block.half, probe.blends->size);
				std::fill_n(probe.blends->blendMins, 3, 3.0f); // stock blend margin
				std::fill_n(probe.blends->blendMaxs, 3, 3.0f);
				if (share < 1.0f)
				{
					const auto margin = 1048576.0f; // both sides of the axis fade at once, 1 - 2 x size / margin at every point
					probe.blends->size[0] = (share - 1.0f) * 0.5f * margin;
					probe.blends->blendMins[0] = probe.blends->blendMaxs[0] = margin;
				}
			}

			ZONETOOL_INFO("gfxworld \"%s\": %u exposure probes from %zu triangles and %zu T9 cubes, map light %g, local light %g..%g, the sun reaches %g of the air", map_name.data(), grid.nProbe,
				triangle_count, cubes->size(), grid.baseValue, lowest, highest, lit_air);
			return lit_air;
		}

		struct shadow_tile
		{
			unsigned int step; // tree cells per sample
			unsigned int smallest_block; // cells, larger than 4: one plane a block that never shadows its own surface
			float samples_per_cell; // of the coarsest tree level
			float sample_size;
			float x; // pin position of the first sample, rows go down
			float y;
			float span;
			std::vector<float> depth;
			std::vector<float> bias; // depth change over half a sample

			unsigned int width() const
			{
				return 128 / this->step;
			}
		};

		const auto shadow_tree_far = 0x52000000u; // 2^37, stock dummy tree element
		const auto shadow_tree_tolerance = 0.5f;
		const auto shadow_tree_fine_limit = std::size_t{32000000}; // words, a root reaches 2^25
		const auto shadow_strip_limit = std::size_t{16000000}; // triangles in memory

		float get_grazing_offset(const float steepness) // BO3 has the same offset along the ray (sub_141C51410), T9 along the normal
		{
			return get_look().wall_shadow_offset * (std::min(steepness, 10.0f) - 1.0f);
		}

		std::uint32_t make_constant_word(const float depth)
		{
			std::uint32_t bits;
			std::memcpy(&bits, &depth, sizeof(bits));
			return (bits >> 2) | 0x40000000; // depth_fill_from_sst reads the float as word << 2
		}

		std::vector<std::uint32_t> encode_shadow_plane(const shadow_tile& tile, const unsigned int x0, const unsigned int y0, const unsigned int size, const bool cover)
		{
			const auto middle = (size - 1) * 0.5;
			auto sum = 0.0, sum_x = 0.0, sum_y = 0.0;
			for (auto y = 0u; y < size; y++)
			{
				for (auto x = 0u; x < size; x++)
				{
					const auto depth = tile.depth[static_cast<std::size_t>(y0 + y) * tile.width() + x0 + x];
					if (depth == FLT_MAX)
					{
						return {};
					}

					sum += depth;
					sum_x += depth * (x - middle);
					sum_y += depth * (y - middle);
				}
			}

			const auto count = static_cast<double>(size) * size;
			const auto spread = count * (count - 1.0) / 12.0;
			const auto slope_x = half_float::float_to_half(static_cast<float>(sum_x / spread / tile.sample_size));
			const auto slope_y = half_float::float_to_half(static_cast<float>(-sum_y / spread / tile.sample_size)); // pin y is up
			const auto step_x = static_cast<double>(half_float::half_to_float(slope_x)) * tile.sample_size;
			const auto step_y = -static_cast<double>(half_float::half_to_float(slope_y)) * tile.sample_size;
			const auto average = sum / count;
			auto above = 0.0;
			for (auto y = 0u; y < size; y++)
			{
				for (auto x = 0u; x < size; x++)
				{
					const auto depth = tile.depth[static_cast<std::size_t>(y0 + y) * tile.width() + x0 + x];
					const auto difference = depth - (average + (x - middle) * step_x + (y - middle) * step_y);
					if (!cover && std::abs(difference) > shadow_tree_tolerance)
					{
						return {};
					}

					above = std::max(above, difference);
				}
			}

			const auto center_x = tile.x / tile.sample_size + x0 + middle;
			const auto center_y = tile.y / tile.sample_size + y0 + middle;
			const auto base = static_cast<float>(average + (cover ? above : 0.0) - center_x * step_x - center_y * step_y);
			std::uint32_t bits;
			std::memcpy(&bits, &base, sizeof(bits));
			return {(bits >> 2) | 0x80000000, static_cast<std::uint32_t>(slope_x) << 16 | slope_y};
		}

		struct shadow_block_range
		{
			float min = FLT_MAX;
			float max = -FLT_MAX;
			bool has_surface = false;
			bool has_hole = false;
		};

		shadow_block_range get_block_range(const shadow_tile& tile, const unsigned int x0, const unsigned int y0, const unsigned int size)
		{
			shadow_block_range range;
			for (auto y = y0; y < y0 + size; y++)
			{
				for (auto x = x0; x < x0 + size; x++)
				{
					const auto depth = tile.depth[static_cast<std::size_t>(y) * tile.width() + x];
					if (depth == FLT_MAX)
					{
						range.has_hole = true;
						continue;
					}

					range.has_surface = true;
					range.min = std::min(range.min, depth);
					range.max = std::max(range.max, depth);
				}
			}

			return range;
		}

		std::vector<std::uint32_t> encode_shadow_samples(const shadow_tile& tile, const unsigned int x0, const unsigned int y0)
		{
			std::array<float, 16> depths{};
			auto lowest = tile.span;
			auto highest = 0.0f;
			for (auto i = 0u; i < 16; i++)
			{
				const auto index = static_cast<std::size_t>(y0 + i / 4) * tile.width() + x0 + i % 4;
				depths[i] = tile.depth[index] == FLT_MAX ? tile.span : std::min(tile.depth[index] + tile.bias[index], tile.span);
				lowest = std::min(lowest, depths[i]);
				highest = std::max(highest, depths[i]);
			}

			const auto min_step = static_cast<std::uint32_t>(std::clamp(std::floor(lowest / tile.span * 16384.0f), 0.0f, 16383.0f));
			const auto min = static_cast<float>(min_step) / 16384.0f * tile.span;
			const auto scale_step = static_cast<std::uint32_t>(std::clamp(std::ceil((highest - min) / tile.span * 32768.0f), 1.0f, 32767.0f));
			const auto scale = static_cast<float>(scale_step) / 32768.0f * tile.span;
			const auto narrow = scale / 255.0f <= shadow_tree_tolerance * 0.5f;
			std::vector<std::uint32_t> words(narrow ? 5 : 9);
			words[0] = (min_step << 15) | scale_step | (narrow ? 0x20000000u : 0u);
			for (auto y = 0u; y < 4; y++)
			{
				for (auto x = 0u; x < 4; x++)
				{
					const auto value = (depths[y * 4 + x] - min) / scale;
					const auto steps = narrow ? 255.0f : 65535.0f;
					const auto sample = static_cast<std::uint32_t>(std::clamp(std::ceil(value * steps), 0.0f, steps));
					words[narrow ? 1 + y : 1 + y * 2 + (x >> 1)] |= sample << (narrow ? x * 8 : (x & 1) * 16);
				}
			}

			return words;
		}

		std::vector<std::uint32_t> encode_shadow_block(const shadow_tile& tile, const unsigned int x0, const unsigned int y0, const unsigned int size) // samples
		{
			const auto cells = size * tile.step;
			const auto range = get_block_range(tile, x0, y0, size);
			if (!range.has_surface)
			{
				return {make_constant_word(tile.span)}; // stock empty roots hold the span (mp_nuketown_x, mp_sector)
			}

			if (!range.has_hole && range.max - range.min <= shadow_tree_tolerance)
			{
				return {make_constant_word(range.max)};
			}

			const auto smallest = cells == tile.smallest_block;
			if (auto plane = encode_shadow_plane(tile, x0, y0, size, smallest && cells > 4); !plane.empty())
			{
				return plane;
			}

			if (smallest)
			{
				return cells > 4 ? std::vector{make_constant_word(tile.span)} : encode_shadow_samples(tile, x0, y0);
			}

			const auto half = size / 2;
			std::array<std::vector<std::uint32_t>, 4> children; // index (y bit << 1) | x bit
			for (auto q = 0u; q < 4; q++)
			{
				children[q] = encode_shadow_block(tile, x0 + (q & 1) * half, y0 + (q >> 1) * half, half);
			}

			std::vector<std::uint32_t> words;
			if (cells >= 64)
			{
				words.resize(2);
				std::uint32_t offset = 2;
				for (auto q = 0u; q < 4; q++)
				{
					auto& node = words[q >> 1 ? 0 : 1];
					node |= offset << ((q & 1) * 13);
					offset += static_cast<std::uint32_t>(children[q].size());
					words.insert(words.end(), children[q].begin(), children[q].end());
				}

				return words;
			}

			words.resize(1);
			words.insert(words.end(), children[3].begin(), children[3].end());
			for (auto q = 0u; q < 3; q++)
			{
				words[0] |= static_cast<std::uint32_t>(words.size()) << (q * 10);
				words.insert(words.end(), children[q].begin(), children[q].end());
			}

			return words;
		}

		struct sun_triangle
		{
			std::array<float, 9> points; // cells x, cells y, depth
			std::uint32_t cutout; // index + 1, 0 without an opacity map
		};

		struct sun_cutout
		{
			xmodel::triangle_uvs uvs;
			const image::opacity_mask* mask;
		};

		struct tile_range
		{
			unsigned int first_x;
			unsigned int last_x;
			unsigned int first_y;
			unsigned int last_y;
		};

		void draw_shadow_triangle(shadow_tile& tile, const std::array<float, 9>& t, const sun_cutout* cutout, const float tile_x, const float tile_y) // tile corner in cells
		{
			const auto scale = tile.samples_per_cell;
			const auto width = static_cast<int>(tile.width());
			float px[3], py[3], pz[3];
			for (auto k = 0; k < 3; k++)
			{
				px[k] = (t[k * 3] - tile_x) * scale;
				py[k] = (t[k * 3 + 1] - tile_y) * scale;
				pz[k] = t[k * 3 + 2];
			}

			const auto put = [&](const int x, const int y, const float depth, const float bias)
			{
				if (x < 0 || y < 0 || x >= width || y >= width)
				{
					return;
				}

				const auto index = static_cast<std::size_t>(y) * width + x;
				if (depth < tile.depth[index])
				{
					tile.depth[index] = depth;
					tile.bias[index] = bias;
				}
			};

			const auto put_corners = [&](const float offset)
			{
				for (auto k = 0; k < 3 && !cutout; k++)
				{
					put(static_cast<int>(std::floor(px[k])), static_cast<int>(std::floor(py[k])), pz[k] + offset, 0.0f);
				}
			};

			const auto area = (px[1] - px[0]) * (py[2] - py[0]) - (px[2] - px[0]) * (py[1] - py[0]);
			if (std::abs(area) < 1e-8f)
			{
				put_corners(get_grazing_offset(FLT_MAX));
				return;
			}

			const auto slope_x = ((pz[1] - pz[0]) * (py[2] - py[0]) - (pz[2] - pz[0]) * (py[1] - py[0])) / area;
			const auto slope_y = ((pz[2] - pz[0]) * (px[1] - px[0]) - (pz[1] - pz[0]) * (px[2] - px[0])) / area;
			const auto bias = std::min((std::abs(slope_x) + std::abs(slope_y)) * 0.5f, tile.sample_size * 4.0f);
			const auto offset = cutout ? 0.0f : get_grazing_offset(std::hypot(1.0f, slope_x / tile.sample_size, slope_y / tile.sample_size)); // cutouts are moved before
			const auto x0 = std::max(0, static_cast<int>(std::floor(std::min({px[0], px[1], px[2]}))));
			const auto x1 = std::min(width - 1, static_cast<int>(std::ceil(std::max({px[0], px[1], px[2]}))));
			const auto y0 = std::max(0, static_cast<int>(std::floor(std::min({py[0], py[1], py[2]}))));
			const auto y1 = std::min(width - 1, static_cast<int>(std::ceil(std::max({py[0], py[1], py[2]}))));
			const auto get_row = [&](const int y) // a long triangle covers little of its box
			{
				const auto cy = y + 0.5;
				const double steps[2] = {(py[1] - py[2]) / area, (py[2] - py[0]) / area};
				const double starts[2] = {(px[1] * (py[2] - cy) - px[2] * (py[1] - cy)) / area, (px[2] * (py[0] - cy) - px[0] * (py[2] - cy)) / area};
				const std::array<std::array<double, 2>, 3> weights{{{steps[0], starts[0]}, {steps[1], starts[1]}, {-steps[0] - steps[1], 1.0 - starts[0] - starts[1]}}};
				auto low = static_cast<double>(x0), high = static_cast<double>(x1);
				for (const auto& [step, start] : weights)
				{
					const auto limit = (-0.001 - start) / step;
					if (step > 1e-9)
					{
						low = std::max(low, limit - 2.0);
					}
					else if (step < -1e-9)
					{
						high = std::min(high, limit + 2.0);
					}
				}

				return std::pair{static_cast<int>(std::min(low, x1 + 1.0)), static_cast<int>(std::max(high, x0 - 1.0))};
			};

			auto covers_sample = false;
			for (auto y = y0; y <= y1; y++)
			{
				const auto [first, last] = get_row(y);
				for (auto x = first; x <= last; x++)
				{
					const auto cx = x + 0.5f, cy = y + 0.5f;
					const auto w0 = ((px[1] - cx) * (py[2] - cy) - (px[2] - cx) * (py[1] - cy)) / area;
					const auto w1 = ((px[2] - cx) * (py[0] - cy) - (px[0] - cx) * (py[2] - cy)) / area;
					const auto w2 = 1.0f - w0 - w1;
					if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f)
					{
						continue;
					}

					covers_sample = true;
					if (cutout)
					{
						const auto& uvs = cutout->uvs;
						if (!cutout->mask->is_opaque(w0 * uvs[0][0] + w1 * uvs[1][0] + w2 * uvs[2][0], w0 * uvs[0][1] + w1 * uvs[1][1] + w2 * uvs[2][1]))
						{
							continue;
						}
					}

					put(x, y, w0 * pz[0] + w1 * pz[1] + w2 * pz[2] + offset, bias);
				}
			}

			if (!covers_sample)
			{
				put_corners(offset);
			}
		}

		void move_from_sun(std::array<float, 9>& points, const float cell, const float distance) // T9 moves the lit point instead (filterBiasSphere, cs 0054_189F4)
		{
			const auto get_edge = [&](const int corner)
			{
				return std::array<float, 3>{(points[corner * 3] - points[0]) * cell, (points[corner * 3 + 1] - points[1]) * cell, points[corner * 3 + 2] - points[2]};
			};

			const auto a = get_edge(1);
			const auto b = get_edge(2);
			const std::array<float, 3> normal{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
			const auto length = std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
			if (length <= 0.0f)
			{
				return;
			}

			const auto scale = (normal[2] < 0.0f ? -distance : distance) / length;
			for (auto k = 0; k < 3; k++)
			{
				points[k * 3] += normal[0] * scale / cell;
				points[k * 3 + 1] += normal[1] * scale / cell;
				points[k * 3 + 2] += normal[2] * scale;
			}
		}

		std::vector<std::uint32_t> load_or_build_words(const std::string& path, const std::uint64_t inputs, const std::function<std::vector<std::uint32_t>()>& build)
		{
			if (is_dump_current(path, inputs))
			{
				std::vector<std::uint32_t> words(std::filesystem::file_size(path) / sizeof(std::uint32_t));
				std::ifstream file(path, std::ios::binary);
				if (file.read(reinterpret_cast<char*>(words.data()), static_cast<std::streamsize>(words.size() * sizeof(std::uint32_t))))
				{
					return words;
				}
			}

			const auto words = build();
			std::ofstream file(path, std::ios::binary);
			file.write(reinterpret_cast<const char*>(words.data()), static_cast<std::streamsize>(words.size() * sizeof(std::uint32_t)));
			file.close();
			update_dump_cache(path, inputs);
			return words;
		}

		bool build_shadow_tree(target::GfxMultiResSST& sst, const Districts* districts, const TerrainRegionList* terrain, const target::GfxGlobalLightSettings& sun,
			const float* world_mins, const float* world_maxs, const std::optional<mapents::minimap_frame>& play_area, const std::string& map_name,
			utils::memory::allocator& allocator)
		{
			const auto pitch = sun.pitch * std::numbers::pi_v<float> / 180.0f;
			const auto yaw = sun.yaw * std::numbers::pi_v<float> / 180.0f;
			const std::array<float, 3> forward{std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), -std::sin(pitch)}; // stock wldToPinTransform column 2
			if (forward[2] >= -0.05f)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the sun is at the horizon, no sun shadow tree", map_name.data());
				return false;
			}

			const std::array<float, 3> helper{0.0f, 0.0f, 1.0f};
			std::array<float, 3> right{forward[1] * helper[2] - forward[2] * helper[1], forward[2] * helper[0] - forward[0] * helper[2], forward[0] * helper[1] - forward[1] * helper[0]};
			const auto right_length = std::sqrt(right[0] * right[0] + right[1] * right[1] + right[2] * right[2]);
			for (auto& v : right)
			{
				v /= right_length;
			}

			const std::array<float, 3> up{forward[1] * right[2] - forward[2] * right[1], forward[2] * right[0] - forward[0] * right[2], forward[0] * right[1] - forward[1] * right[0]};
			const auto dot = [](const std::array<float, 3>& a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };

			auto x_min = FLT_MAX, x_max = -FLT_MAX, y_min = FLT_MAX, y_max = -FLT_MAX;
			for (auto corner = 0; corner < 8; corner++)
			{
				const float point[3] = {corner & 1 ? world_maxs[0] : world_mins[0], corner & 2 ? world_maxs[1] : world_mins[1], corner & 4 ? world_maxs[2] : world_mins[2]};
				x_min = std::min(x_min, dot(right, point));
				x_max = std::max(x_max, dot(right, point));
				y_min = std::min(y_min, dot(up, point));
				y_max = std::max(y_max, dot(up, point));
			}

			const auto cell = 2.2f; // stock
			const auto reach = cell * 128.0f * 384.0f * 0.5f;
			const auto* center_mins = play_area ? play_area->mins : world_mins;
			const auto* center_maxs = play_area ? play_area->maxs : world_maxs;
			const float center[3] = {(center_mins[0] + center_maxs[0]) * 0.5f, (center_mins[1] + center_maxs[1]) * 0.5f, 0.0f};
			x_min = std::max(x_min, dot(right, center) - reach);
			x_max = std::min(x_max, dot(right, center) + reach);
			y_min = std::max(y_min, dot(up, center) - reach);
			y_max = std::min(y_max, dot(up, center) + reach);
			const auto tiles_x = static_cast<unsigned int>(std::ceil((x_max - x_min) / (cell * 128.0f)));
			const auto tiles_y = static_cast<unsigned int>(std::ceil((y_max - y_min) / (cell * 128.0f)));
			const auto x_center = (x_min + x_max) * 0.5f;
			const auto y_center = (y_min + y_max) * 0.5f;
			const auto width = static_cast<float>(tiles_x * 128);
			const auto height = static_cast<float>(tiles_y * 128);

			std::unordered_map<const Material*, std::optional<image::opacity_mask>> masks;
			const auto for_each_caster = [&](const auto& callback)
			{
				minimap::for_each_scene_triangle(districts, terrain, map_name, [&](const float* a, const float* b, const float* c, const xmodel::triangle_uvs& uvs, const Material* material, const minimap::scene_part part)
				{
					if (material && material::is_sea(material))
					{
						return; // its waves go below the plane
					}

					std::array<float, 9> projected{};
					const float* points[3] = {a, b, c};
					for (auto k = 0; k < 3; k++)
					{
						projected[k * 3 + 0] = (dot(right, points[k]) - x_center) / cell + width * 0.5f;
						projected[k * 3 + 1] = -(dot(up, points[k]) - y_center) / cell + height * 0.5f;
						projected[k * 3 + 2] = dot(forward, points[k]);
					}

					const image::opacity_mask* mask = nullptr;
					if (material)
					{
						const auto [found, added] = masks.try_emplace(material);
						if (added)
						{
							found->second = material::read_opacity(material);
						}

						if (found->second)
						{
							mask = &*found->second;
							move_from_sun(projected, cell, get_look().leaf_shadow_offset);
						}
					}

					const auto lo_x = std::min({projected[0], projected[3], projected[6]});
					const auto hi_x = std::max({projected[0], projected[3], projected[6]});
					const auto lo_y = std::min({projected[1], projected[4], projected[7]});
					const auto hi_y = std::max({projected[1], projected[4], projected[7]});
					if (hi_x < 0.0f || hi_y < 0.0f || lo_x >= width || lo_y >= height)
					{
						return;
					}

					const tile_range range
					{
						static_cast<unsigned int>(std::max(lo_x, 0.0f) / 128.0f), static_cast<unsigned int>(std::min(hi_x, width - 1.0f) / 128.0f),
						static_cast<unsigned int>(std::max(lo_y, 0.0f) / 128.0f), static_cast<unsigned int>(std::min(hi_y, height - 1.0f) / 128.0f),
					};
					callback(projected, sun_cutout{uvs, mask}, range, part == minimap::scene_part::model_first && material && material::is_impostor(material));
				});
			};

			fingerprint inputs;
			std::unordered_map<const image::opacity_mask*, std::size_t> mask_hashes;
			auto z_min = FLT_MAX, z_max = -FLT_MAX;
			std::size_t triangle_count = 0;
			std::size_t cutout_count = 0;
			auto card_count = 0u;
			std::vector<std::size_t> row_triangles(tiles_y);
			for_each_caster([&](const std::array<float, 9>& points, const sun_cutout& cutout, const tile_range& range, const bool is_card)
			{
				z_min = std::min({z_min, points[2], points[5], points[8]});
				z_max = std::max({z_max, points[2], points[5], points[8]});
				triangle_count++;
				card_count += is_card;
				inputs.add_value(points);
				if (cutout.mask)
				{
					cutout_count++;
					const auto [found, added] = mask_hashes.try_emplace(cutout.mask);
					if (added)
					{
						found->second = std::hash<std::vector<bool>>{}(cutout.mask->texels);
					}

					inputs.add_value(cutout.uvs).add_value(found->second);
				}

				for (auto y = range.first_y; y <= range.last_y; y++)
				{
					row_triangles[y]++;
				}
			});

			if (!triangle_count)
			{
				return false;
			}

			const auto z_offset = 8.0f - z_min;
			const auto span = std::ceil((z_max - z_min + 16.0f) / 64.0f) * 64.0f;

			std::array<float, 4> detail{0.0f, 0.0f, width, height}; // cells
			if (play_area)
			{
				detail = {FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX};
				for (auto corner = 0; corner < 8; corner++)
				{
					const float point[3] = {corner & 1 ? play_area->maxs[0] : play_area->mins[0], corner & 2 ? play_area->maxs[1] : play_area->mins[1], corner & 4 ? 1024.0f : -512.0f};
					const auto x = (dot(right, point) - x_center) / cell + width * 0.5f;
					const auto y = -(dot(up, point) - y_center) / cell + height * 0.5f;
					detail = {std::min(detail[0], x), std::min(detail[1], y), std::max(detail[2], x), std::max(detail[3], y)};
				}
			}

			std::vector<sun_triangle> triangles; // of one strip
			std::vector<sun_cutout> cutouts;
			const auto encode_tile = [&](shadow_tile& tile, const std::vector<std::uint32_t>& triangle_indices, const float tile_x, const float tile_y)
			{
				tile.sample_size = cell / tile.samples_per_cell;
				tile.x = (tile_x - width * 0.5f) * cell + tile.sample_size * 0.5f;
				tile.y = (tile_y - height * 0.5f) * cell + tile.sample_size * 0.5f;
				tile.span = span;
				tile.depth.assign(static_cast<std::size_t>(tile.width()) * tile.width(), FLT_MAX);
				tile.bias.assign(tile.depth.size(), 0.0f);
				for (const auto triangle : triangle_indices)
				{
					const auto& [points, cutout] = triangles[triangle];
					draw_shadow_triangle(tile, points, cutout ? &cutouts[cutout - 1] : nullptr, tile_x, tile_y);
				}

				return encode_shadow_block(tile, 0, 0, tile.width());
			};

			const unsigned int scales[3] = {8, 2, 1}; // root cells per tile and axis of each tree level
			std::uint32_t root_offsets[3]{};
			std::uint32_t root_words = 0;
			for (auto level = 0; level < 3; level++)
			{
				root_offsets[level] = root_words;
				root_words += tiles_x * scales[level] * tiles_y * scales[level];
			}

			std::size_t fine_count = 0;
			std::size_t fine_total = 0;
			auto strip_count = 0u;
			const auto build_words = [&]
			{
				std::vector<std::vector<std::uint32_t>> tiles(static_cast<std::size_t>(tiles_x) * tiles_y);
				std::vector<std::array<std::vector<std::uint32_t>, 16>> fine_blocks(tiles.size()); // quarters of a tile and axis
				std::vector<std::vector<std::uint32_t>> tile_triangles(tiles.size());
				const auto build_tile = [&](const std::uint32_t index)
				{
					if (tile_triangles[index].empty())
					{
						tiles[index] = {make_constant_word(span)};
						return;
					}

					const auto tile_x = static_cast<float>(index % tiles_x * 128);
					const auto tile_y = static_cast<float>(index / tiles_x * 128);
					const auto distance = std::max({detail[0] - tile_x - 128.0f, tile_x - detail[2], detail[1] - tile_y - 128.0f, tile_y - detail[3], 0.0f}) * cell;
					shadow_tile tile;
					tile.step = distance <= 0.0f ? 1 : distance < 8192.0f ? 2 : 4;
					tile.smallest_block = distance <= 0.0f ? 4 : distance < 8192.0f ? 8 : 32;
					tile.samples_per_cell = 1.0f / static_cast<float>(tile.step);
					tiles[index] = encode_tile(tile, tile_triangles[index], tile_x, tile_y);
					if (distance > 0.0f || tiles[index].size() == 1)
					{
						return;
					}

					tile.samples_per_cell = 4.0f; // 0.55 units, the near cascade has texels of about 0.7
					for (auto i = 0u; i < 16; i++)
					{
						fine_blocks[index][i] = encode_tile(tile, tile_triangles[index], tile_x + static_cast<float>(i % 4 * 32), tile_y + static_cast<float>(i / 4 * 32));
					}
				};

				const auto read_strip = [&](const unsigned int first_row, const unsigned int last_row, const std::size_t size)
				{
					triangles.clear();
					triangles.reserve(size);
					cutouts.clear();
					for_each_caster([&](const std::array<float, 9>& points, const sun_cutout& cutout, const tile_range& range, bool)
					{
						if (range.last_y < first_row || range.first_y > last_row)
						{
							return;
						}

						const auto triangle = static_cast<std::uint32_t>(triangles.size());
						if (cutout.mask)
						{
							cutouts.push_back(cutout);
						}

						auto& added = triangles.emplace_back(points, cutout.mask ? static_cast<std::uint32_t>(cutouts.size()) : 0u);
						for (auto k = 2; k < 9; k += 3)
						{
							added.points[k] += z_offset;
						}

						for (auto y = std::max(range.first_y, first_row); y <= std::min(range.last_y, last_row); y++)
						{
							for (auto x = range.first_x; x <= range.last_x; x++)
							{
								tile_triangles[static_cast<std::size_t>(y) * tiles_x + x].push_back(triangle);
							}
						}
					});
				};

				for (auto row = 0u; row < tiles_y;)
				{
					const auto first_row = row;
					auto size = row_triangles[row++];
					while (row < tiles_y && size + row_triangles[row] <= shadow_strip_limit)
					{
						size += row_triangles[row++];
					}

					read_strip(first_row, row - 1, std::min(size, triangle_count));
					std::vector<std::uint32_t> tile_indices(static_cast<std::size_t>(row - first_row) * tiles_x);
					std::iota(tile_indices.begin(), tile_indices.end(), first_row * tiles_x);
					std::for_each(std::execution::par, tile_indices.begin(), tile_indices.end(), build_tile);
					for (const auto index : tile_indices)
					{
						std::vector<std::uint32_t>().swap(tile_triangles[index]);
					}

					strip_count++;
				}

				std::vector<sun_triangle>().swap(triangles);
				std::vector<sun_cutout>().swap(cutouts);

				std::vector<std::uint32_t> words(root_words);
				std::vector<std::uint32_t> tile_addresses(tiles.size());
				for (auto i = 0u; i < tiles.size(); i++)
				{
					tile_addresses[i] = static_cast<std::uint32_t>(words.size());
					if (tiles[i].size() > 1)
					{
						words.insert(words.end(), tiles[i].begin(), tiles[i].end());
					}
				}

				const auto get_share = [](const unsigned int position, const float low, const float high) // 0 in the middle of the play area, 1 at its edge
				{
					return std::abs(static_cast<float>(position * 32 + 16) - (low + high) * 0.5f) / std::max((high - low) * 0.5f, 1.0f);
				};

				std::vector<std::pair<float, std::uint32_t>> fine_order; // distance, block
				for (auto i = 0u; i < fine_blocks.size() * 16; i++)
				{
					if (!fine_blocks[i / 16][i % 16].empty())
					{
						const auto x = i / 16 % tiles_x * 4 + i % 4;
						const auto y = i / 16 / tiles_x * 4 + i % 16 / 4;
						fine_order.emplace_back(std::max(get_share(x, detail[0], detail[2]), get_share(y, detail[1], detail[3])), i);
					}
				}

				std::ranges::sort(fine_order);
				std::unordered_map<std::uint32_t, std::uint32_t> fine_words; // block, constant word or address
				for (const auto& [distance, block] : fine_order)
				{
					const auto& data = fine_blocks[block / 16][block % 16];
					if (words.size() + data.size() > shadow_tree_fine_limit)
					{
						break;
					}

					fine_words[block] = data.size() == 1 ? data[0] : static_cast<std::uint32_t>(words.size());
					if (data.size() > 1)
					{
						words.insert(words.end(), data.begin(), data.end());
					}
				}

				for (auto level = 0; level < 3; level++)
				{
					const auto root_width = tiles_x * scales[level];
					for (auto y = 0u; y < tiles_y * scales[level]; y++)
					{
						for (auto x = 0u; x < root_width; x++)
						{
							const auto tile = (y / scales[level]) * tiles_x + x / scales[level];
							const auto address = root_offsets[level] + y * root_width + x;
							const auto block = tile * 16 + y % 8 / 2 * 4 + x % 8 / 2;
							if (const auto fine = fine_words.find(block); level == 0 && fine != fine_words.end())
							{
								words[address] = fine_blocks[tile][block % 16].size() == 1 ? fine->second : (4u << 25) | (fine->second - address); // root scale 4: cells across a quarter
								continue;
							}

							words[address] = tiles[tile].size() == 1 ? tiles[tile][0] : (1u << 25) | (tile_addresses[tile] - address); // root scale 1: cells across the whole tile
						}
					}
				}

				fine_count = fine_words.size();
				fine_total = fine_order.size();
				return words;
			};

			inputs.add_value(std::array{width, height, span, cell, shadow_tree_tolerance, get_look().wall_shadow_offset}).add_value(detail).add_value(shadow_tree_fine_limit);
			const auto words = load_or_build_words(filesystem::get_dump_path() + "sun_shadow_tree.bin", inputs.value(), build_words);
			if (words.size() >= (1u << 25))
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the sun shadow tree has %zu words, more than a root can reach", map_name.data(), words.size());
				return false;
			}

			auto& config = sst.config;
			config.mipDrop = 0;
			std::copy_n(root_offsets, 3, config.rootOffsets);
			auto& mip = config.uniformMip;
			for (auto i = 0; i < 3; i++)
			{
				mip.wldToPinTransform[i][0] = right[i];
				mip.wldToPinTransform[i][1] = up[i];
				mip.wldToPinTransform[i][2] = forward[i];
			}

			mip.wldToPinTransform[3][0] = -x_center;
			mip.wldToPinTransform[3][1] = -y_center;
			mip.wldToPinTransform[3][2] = z_offset;
			mip.wldToPinTransform[3][3] = 1.0f;
			mip.dimensionInTiles[0] = static_cast<float>(tiles_x);
			mip.dimensionInTiles[1] = static_cast<float>(tiles_y);
			mip.inchesPerTexel = cell;
			mip.spanInInches = span;
			mip.yaw = sun.yaw;
			mip.pitch = sun.pitch;

			const std::string data(reinterpret_cast<const char*>(words.data()), words.size() * sizeof(std::uint32_t));
			auto* tree = allocator.allocate<target::GfxStreamedShadowTreeBuffer>();
			set_buffer(tree->elements, std::format("shadowTree_{}", map_name), target::SWT_SST, data, false, allocator);
			tree->mipCount = 1;
			tree->mipByteOffsets = allocator.allocate<std::uint32_t>();
			tree->mipElementCounts = allocator.allocate<std::uint32_t>();
			tree->mipElementCounts[0] = static_cast<std::uint32_t>(words.size());
			tree->totalElementCount = static_cast<std::uint32_t>(words.size());
			tree->fallback = allocator.allocate<target::GfxShadowTreeBuffer>();
			tree->fallback->elementStrideBytes = sizeof(std::uint32_t);
			tree->fallback->elementCount = 1;
			tree->fallback->elements = allocator.allocate_array<target::byte>(sizeof(std::uint32_t));
			std::memcpy(tree->fallback->elements, &shadow_tree_far, sizeof(std::uint32_t));
			sst.shadowTree = tree;

			ZONETOOL_INFO("gfxworld \"%s\": sun shadow tree %ux%u tiles, cells of %g units, %zu triangles in %u strips, %zu with an opacity map, depth span %g, %zu words, %zu of %zu fine blocks", map_name.data(), tiles_x, tiles_y, cell,
				triangle_count, strip_count, cutout_count, span, words.size(), fine_count, fine_total);
			if (card_count)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": %u trees cast the shadow of their far card, they have no other mesh", map_name.data(), card_count);
			}

			return true;
		}

		void set_exposure(target::GfxGlobalLightSettings& settings, const LightingVolumeState& state, const GfxWorld* source) // T9 meters EV log2(2 L) + 3, BO3 log2(L / 0.18) + 3
		{
			const exposure_law law(state, source);
			settings.evcmp = native_exposure_bias + get_look().picture_meter;
			const auto meter_offset = std::log2(1.0f / (2.0f * 0.18f)) + std::log2(comworld::light_unit_scale);
			const auto [lowest, highest] = law.get_range();
			settings.evmin = lowest + meter_offset;
			settings.evmax = highest + meter_offset;
		}

		std::array<float, 3> get_sun_transmittance(const LightingVolumeState& state) // TODO: hint (CodLegacyClient, T9 0xc782da0): Schuler's Chapman function at world height 0
		{
			const auto& air = state.atmosphere;
			if (air.groundRadius <= 1000.0f || air.topRadius <= air.groundRadius || air.rayleighHeight <= 0.0f || air.mieHeight <= 0.0f)
			{
				return {1.0f, 1.0f, 1.0f};
			}

			const auto up = std::sin(state.sunPitch * std::numbers::pi_v<float> / 180.0f);
			const auto radius = std::clamp(air.altitudeOffset, air.groundRadius, air.topRadius);
			const auto get_depth = [&](const float scale_height)
			{
				const auto x = std::sqrt(radius / scale_height);
				const auto chapman = (0.5f / x + x) * std::sqrt(std::numbers::pi_v<float> * 0.5f);
				return chapman * scale_height * std::exp((air.groundRadius - radius) / scale_height) / ((chapman - 1.0f) * std::max(up, 0.0f) + 1.0f);
			};

			const auto rayleigh = get_depth(air.rayleighHeight);
			const auto mie = get_depth(air.mieHeight);
			std::array<float, 3> xyz{};
			for (auto i = 0; i < 9; i++)
			{
				const auto passed = std::exp(-(rayleigh * air.rayleighExtinction[i] + mie * air.mieExtinction));
				for (auto c = 0; c < 3; c++)
				{
					xyz[c] += passed * air.wavelengthToXyz[i][c];
				}
			}

			std::array<float, 3> result{};
			for (auto c = 0; c < 3; c++)
			{
				result[c] = std::max(air.xyzToRgb[c][0] * xyz[0] + air.xyzToRgb[c][1] * xyz[1] + air.xyzToRgb[c][2] * xyz[2], 0.0f);
			}

			return result;
		}

		std::array<float, 3> get_sun_light(const LightingVolumeState& state)
		{
			const auto transmittance = get_sun_transmittance(state);
			std::array<float, 3> light{};
			for (auto c = 0; c < 3; c++)
			{
				light[c] = state.sunColor[c] * state.sunIntensity * transmittance[c] * comworld::light_unit_scale;
			}

			return light;
		}

		std::array<float, 3> get_map_air_sun_light(const LightingVolumeState& state) // cs 270fd489b: 512 steps, CIE weights, XYZ to BT.2020
		{
			constexpr float weights[9][3] = {{0.00009361f, 0.00011624f, 0.00307482f}, {0.12574887f, 0.00477613f, 0.63787794f}, {0.04639885f, 0.06413736f, 0.37226436f},
				{0.07341211f, 0.39972588f, 0.01979445f}, {0.4233717f, 0.40114346f, 0.00020713f}, {0.30182812f, 0.12127544f, 0.00000031f}, {0.01695185f, 0.00868877f, 0.0f},
				{0.00007013f, 0.0001363f, 0.0f}, {0.00000002f, 0.00000046f, 0.0f}};
			constexpr float xyz_to_scene[3][3] = {{1.7165384f, -0.35543555f, -0.25344542f}, {-0.66664815f, 1.6164359f, 0.01576774f}, {0.017640252f, -0.04277269f, 0.9420586f}};
			const auto& air = state.atmosphere;
			if (air.groundRadius <= 1000.0f || air.topRadius <= air.groundRadius || air.rayleighHeight <= 0.0f || air.mieHeight <= 0.0f)
			{
				return get_sun_light(state);
			}

			const auto steps = 512;
			const auto up = std::sin(static_cast<double>(state.sunPitch) * std::numbers::pi / 180.0);
			const auto radius = static_cast<double>(std::clamp(air.altitudeOffset, air.groundRadius, air.topRadius));
			const auto length = std::sqrt(radius * radius * (up * up - 1.0) + static_cast<double>(air.topRadius) * air.topRadius) - radius * up;
			auto rayleigh = 0.0;
			auto mie = 0.0;
			for (auto i = 0; i <= steps; i++)
			{
				const auto distance = length * i / steps;
				const auto height = std::sqrt(radius * radius + distance * distance + 2.0 * radius * up * distance) - air.groundRadius;
				const auto share = (i == 0 || i == steps ? 0.5 : 1.0) * length / steps;
				rayleigh += std::exp(-height / air.rayleighHeight) * share;
				mie += std::exp(-height / air.mieHeight) * share;
			}

			float xyz[3]{};
			for (auto i = 0; i < 9; i++)
			{
				const auto passed = static_cast<float>(std::exp(-(rayleigh * air.rayleighExtinction[i] + mie * air.mieExtinction)));
				for (auto c = 0; c < 3; c++)
				{
					xyz[c] += passed * weights[i][c];
				}
			}

			std::array<float, 3> light{};
			for (auto c = 0; c < 3; c++)
			{
				const auto passed = std::max(xyz_to_scene[c][0] * xyz[0] + xyz_to_scene[c][1] * xyz[1] + xyz_to_scene[c][2] * xyz[2], 0.0f);
				light[c] = state.sunColor[c] * state.sunIntensity * passed * comworld::light_unit_scale;
			}

			return light;
		}

		std::array<float, 3> get_surface_sun_light(const LightingVolumeState& state) // cs 4c71dda300a27546, color 0x7FF6E453C860
		{
			const auto& air = state.atmosphere;
			const auto* table = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(xhash("$pbrsky_transmittance_sun"))));
			if (air.groundRadius <= 1000.0f || air.topRadius <= air.groundRadius || air.rayleighHeight <= 0.0f || air.mieHeight <= 0.0f || !table)
			{
				return get_map_air_sun_light(state);
			}

			const auto ground = 6360000.0;
			const auto top = 6440000.0;
			const auto up = std::sin(static_cast<double>(state.sunPitch) * std::numbers::pi / 180.0);
			const auto radius = std::clamp(static_cast<double>(air.altitudeOffset), ground, top);
			const auto ground_horizon = std::sqrt(radius * radius - ground * ground);
			const auto top_horizon = std::sqrt(top * top - ground * ground);
			const auto distance = std::sqrt(radius * radius * (up * up - 1.0) + top * top) - radius * up;
			const auto shortest = top - radius;
			const auto passed = image::sample_color(table, 32, 128, static_cast<float>(ground_horizon / top_horizon),
				static_cast<float>((distance - shortest) / (ground_horizon + top_horizon - shortest)));
			if (!passed)
			{
				ZONETOOL_WARNING("no air table for the sun of Cold War, the sun gets the air of the map");
				return get_map_air_sun_light(state);
			}

			std::array<float, 3> light{};
			for (auto c = 0; c < 3; c++)
			{
				light[c] = state.sunColor[c] * state.sunIntensity * (*passed)[c] * comworld::light_unit_scale;
			}

			const auto map_light = get_map_air_sun_light(state);
			ZONETOOL_INFO("sun on surfaces: air table passes %g %g %g, the air of the map %g %g %g", (*passed)[0], (*passed)[1], (*passed)[2], map_light[0] / light[0] * (*passed)[0],
				map_light[1] / light[1] * (*passed)[1], map_light[2] / light[2] * (*passed)[2]);
			return light;
		}

		void set_sun_cookie(target::GfxGlobalLightSettings& settings, const LightingVolumeState& state) // same law in both games (0x7FF6E4544100, 0x141C4FF40)
		{
			const std::string name(state.sunCookieName, strnlen(state.sunCookieName, sizeof(state.sunCookieName)));
			settings.sunCookieIndex = name.empty() || state.sunCookieIntensity <= 0.0f ? 0 : image::add_cookie(name);
			if (!settings.sunCookieIndex)
			{
				return;
			}

			std::memcpy(settings.sunCookieLightDefName, state.sunCookieName, sizeof(settings.sunCookieLightDefName));
			settings.sunCookieIntensity = state.sunCookieIntensity;
			settings.sunCookieScale = state.sunCookieScale;
			settings.sunCookieAngle = state.sunCookieAngle;
			settings.sunCookieRotation = state.sunCookieRotation;
			std::ranges::copy(state.sunCookieOffset, settings.sunCookieOffset);
			std::ranges::copy(state.sunCookieScroll, settings.sunCookieScroll);
			settings.sunVolumetricCookieIntensity = state.sunVolumetricCookieIntensity;
			ZONETOOL_INFO("sun cookie \"%s\": intensity %g, scale %g, angle %g, offset %g %g, scroll %g %g", name.data(), state.sunCookieIntensity, state.sunCookieScale, state.sunCookieAngle,
				state.sunCookieOffset[0], state.sunCookieOffset[1], state.sunCookieScroll[0], state.sunCookieScroll[1]);
		}

		void set_sun(target::GfxConfig_Sun& sun, const LightingVolumeState& state, const GfxWorld* source, const float* center)
		{
			sun.shadowSplitDistance = state.sunShadowDistance;
			sun.shadowBiasScale = 1.0f;
			sun.lightStateMask = 1;
			std::copy_n(center, 3, sun.globalProbeCenter);
			sun.maxGridDimension = 8;
			sun.gridDimensions[0] = sun.gridDimensions[1] = sun.gridDimensions[2] = 8;

			auto& settings = sun.settings[0];
			settings.pitch = state.sunPitch;
			settings.yaw = state.sunYaw;
			auto light = scene_to_target(get_surface_sun_light(state));
			std::ranges::transform(light, get_look().sun_light, light.begin(), [](const float value, const float match) { return value * match * get_look().direct_light; });
			settings.intensity = std::max({light[0], light[1], light[2]});
			for (auto c = 0; c < 3; c++)
			{
				settings.color[c] = settings.intensity > 0.0f ? light[c] / settings.intensity : 0.0f;
			}

			settings.specScale = 1.0f;
			settings.penumbra_inches = 1.25f; // TODO: no T9 source, stock Biodome
			settings.shadow = false;
			settings.unknown61 = 1;
			settings.unknown70 = 4;
			set_exposure(settings, state, source);
			set_sun_cookie(settings, state);
			for (auto i = 1u; i < std::size(sun.settings); i++)
			{
				sun.settings[i].evmin = -32.0f; // stock unused states
				sun.settings[i].evmax = 31.0f;
				sun.settings[i].unknown70 = 4;
			}
		}

		void set_box_planes(target::vec4_t* planes, const float* mins, const float* maxs)
		{
			const float normals[6][3] = {{0, 0, -1}, {0, 0, 1}, {0, -1, 0}, {1, 0, 0}, {0, 1, 0}, {-1, 0, 0}};
			for (auto i = 0; i < 6; i++)
			{
				auto distance = 0.0f;
				for (auto axis = 0; axis < 3; axis++)
				{
					distance += normals[i][axis] * (normals[i][axis] > 0.0f ? maxs[axis] : mins[axis]);
				}

				std::copy_n(normals[i], 3, planes[i]);
				planes[i][3] = -distance;
			}
		}

		void set_fog_off(target::GfxConfig_FogBank& bank)
		{
			bank = {};
			bank.fogopacity = 1.0f;
			bank.fogintensity = 1.0f;
			bank.probebakeworldfogdensityscaler = 1.0f;
			bank.sunfogopacity = 1.0f;
			bank.sunfogintensity = 1.0f;
			bank.atmospheresunstrength = 1.0f;
			bank.atmospherepbramount = 1.0f;
			bank.worldfogskysize = 65000.0f;
		}

		struct fog_sample
		{
			float distance;
			float rise;
			rgb passed{};
			rgb light{}; // of the ground fog and the ambient
			rgb sun{}; // times the phase
		};

		struct fog_layer // BO3 has one, grey, with a share of the light that always passes
		{
			float half_height;
			float start;
			float density;
			float share;
			rgb light{};
			rgb sun{};
		};

		const auto fog_eye = 64.0f; // units over the map origin, as in get_sky_air

		float get_mean_density(const float level, const float drop)
		{
			const auto get_depth = [](const float value) { return value < 0.0f ? std::exp2(value) : value + 1.0f; };
			return std::abs(drop) < 1e-6f ? std::clamp(get_depth(level), 0.0f, 1.0f) : (get_depth(level + drop) - get_depth(level)) / drop;
		}

		fog_sample get_fog_sample(const LightingVolumeState& state, const rgb& sun_light, const float distance, const float up) // cs 4c71dda300a27546, rows 74 to 76 and 96 to 98
		{
			const auto* medium = state.unknown724; // TODO: hint (CodLegacyClient, T9 0xc785f00): base height, fall-off, trace distance, samples, scattering rgb, g, absorption rgb, sun factor, ambient rgb, ambient cut
			const auto* ground = state.unknown7CC; // TODO: hint, as above: start distance, base height, distance scale, fall-off, floor, sky fall-off, sky floor, colour rgb
			fog_sample result{distance, distance * up};
			auto ground_passed = 1.0f;
			if (ground[2] > 0.0f && ground[3] > 0.0f)
			{
				const auto depth = distance * get_mean_density((ground[1] - fog_eye) / ground[3], -result.rise / ground[3]);
				ground_passed = std::max(std::exp2(std::min((ground[0] - depth) / ground[2], 0.0f)), ground[4]);
			}

			const auto traced = std::min(distance, medium[2]);
			const auto depth = traced * get_mean_density((medium[0] - fog_eye) * medium[1], -traced * up * medium[1]);
			for (auto c = 0; c < 3; c++)
			{
				const auto extinction = medium[4 + c] + medium[8 + c];
				const auto passed = std::exp2(-extinction * depth);
				const auto scattered = extinction > 0.0f ? (1.0f - passed) * medium[4 + c] / extinction : 0.0f;
				result.passed[c] = ground_passed * passed;
				result.light[c] = (1.0f - ground_passed) * ground[7 + c] * passed + scattered * (1.0f - medium[15]) * medium[12 + c];
				result.sun[c] = scattered * sun_light[c] * medium[11];
			}

			return result;
		}

		float get_phase_spread(const LightingVolumeState& state)
		{
			const auto g = state.unknown724[7];
			return 1.55f * g - 0.55f * g * g * g;
		}

		std::optional<fog_layer> fit_fog(const LightingVolumeState& state, const rgb& sun_light) // least relative error on a lit and a dark surface
		{
			std::vector<fog_sample> samples;
			for (const auto up : {0.02f, 0.1f, 0.25f, 0.5f})
			{
				for (auto i = 0; i <= 16; i++) // 250 to 64000 units
				{
					samples.emplace_back(get_fog_sample(state, sun_light, 250.0f * std::exp2(static_cast<float>(i) * 0.5f), up));
				}
			}

			const auto k = get_phase_spread(state);
			const auto sun = get_sun_light(state);
			const auto lit = (sun[0] + sun[1] + sun[2]) / 3.0f * 0.15f; // a grey surface
			struct view
			{
				float surface;
				float phase;
			};

			std::vector<view> views;
			for (const auto cosine : {0.87f, 0.0f, -0.87f}) // to the sun, across, away
			{
				const auto phase = 0.25f * std::numbers::inv_pi_v<float> * (1.0f - k * k) / ((1.0f - k * cosine) * (1.0f - k * cosine));
				views.emplace_back(lit, phase);
				views.emplace_back(lit * 0.1f, phase);
			}

			std::optional<fog_layer> best;
			auto best_error = std::numeric_limits<double>::max();
			std::vector<float> fogged(samples.size());
			const auto try_layer = [&](fog_layer layer)
			{
				auto error = 0.0;
				for (auto c = 0; c < 3; c++)
				{
					auto aa = 0.0, ab = 0.0, bb = 0.0, a = 0.0, b = 0.0, rest = 0.0; // light and sun of the least squares
					for (auto i = 0u; i < samples.size(); i++)
					{
						const auto& sample = samples[i];
						for (const auto& [surface, phase] : views)
						{
							const auto seen = surface * sample.passed[c] + sample.light[c] + sample.sun[c] * phase;
							const double share = layer.share * fogged[i] / seen;
							const double missing = 1.0 - surface * (1.0f - layer.share * fogged[i]) / seen;
							aa += share * share;
							ab += share * share * phase;
							bb += share * share * phase * phase;
							a += share * missing;
							b += share * phase * missing;
							rest += missing * missing;
						}
					}

					const auto determinant = aa * bb - ab * ab;
					auto light = determinant > 1e-9 * aa * bb ? (a * bb - b * ab) / determinant : 0.0;
					auto scattered = determinant > 1e-9 * aa * bb ? (b * aa - a * ab) / determinant : 0.0;
					if (light <= 0.0 || scattered <= 0.0)
					{
						light = light > 0.0 || b <= 0.0 ? std::max(a / aa, 0.0) : 0.0;
						scattered = light > 0.0 ? 0.0 : std::max(b / bb, 0.0);
					}

					layer.light[c] = static_cast<float>(light);
					layer.sun[c] = static_cast<float>(scattered);
					error += rest + light * light * aa + 2.0 * light * scattered * ab + scattered * scattered * bb - 2.0 * (light * a + scattered * b);
				}

				if (error < best_error)
				{
					best_error = error;
					best = layer;
				}
			};

			if (lit <= 0.0f || std::ranges::all_of(samples, [](const fog_sample& sample) { return std::ranges::min(sample.passed) > 0.999f; }))
			{
				return {};
			}

			for (auto height = 0; height <= 8; height++)
			{
				const auto half_height = 500.0f * std::exp2(static_cast<float>(height) * 0.5f);
				for (const auto start : {0.0f, 125.0f, 250.0f, 500.0f, 750.0f, 1000.0f, 1500.0f, 2000.0f, 3000.0f, 4000.0f, 6000.0f, 8000.0f})
				{
					for (auto power = 16; power <= 34; power++) // thinner ones need a light that is out of range
					{
						const auto density = std::exp2(static_cast<float>(power) * -0.5f);
						for (auto i = 0u; i < samples.size(); i++)
						{
							const auto fall = std::numbers::ln2_v<float> * samples[i].rise / half_height;
							const auto depth = (1.0f - std::exp(-fall)) / fall * std::exp2(-fog_eye / half_height);
							fogged[i] = 1.0f - std::exp2(-std::max(samples[i].distance - start, 0.0f) * depth * density);
						}

						for (auto share = 1; share <= 20; share++)
						{
							try_layer({half_height, start, density, static_cast<float>(share) / 20.0f});
						}
					}
				}
			}

			return best;
		}

		void set_fog(target::GfxConfig_FogBank& bank, const LightingVolumeState& state, const float lit_air) // constants: sub_141C4EE10
		{
			bank = {};
			bank.fogintensity = 1.0f;
			bank.probebakeworldfogdensityscaler = 1.0f;
			bank.sunfogintensity = 1.0f;
			bank.worldfogskysize = 1.0f; // add_sky_air has the air of the sky

			auto sun_light = get_sun_light(state);
			for (auto& value : sun_light)
			{
				value *= lit_air * get_look().sun_haze; // T9 tests the shadow along the ray (PS 0323)
			}

			const auto layer = fit_fog(state, sun_light);
			if (!layer)
			{
				return;
			}

			const auto light = scene_to_target(layer->light);
			const auto sun = scene_to_target(layer->sun);
			const auto inscatter = (light[0] + light[1] + light[2] + sun[0] + sun[1] + sun[2]) / 3.0f;
			if (inscatter <= 0.0f)
			{
				return;
			}

			const auto haze = 1.0f / 64.0f; // the phase of the ambient has the same weight, T9 has none
			for (auto c = 0; c < 3; c++)
			{
				bank._atmospherefogcolor[c] = light[c] / inscatter / (1.0f - haze);
				bank._atmospherehazecolor[c] = sun[c] / inscatter / haze;
			}

			bank.basedist = layer->start * std::numbers::ln2_v<float>; // BO3 scales the distance alone
			bank.halfdist = std::numbers::ln2_v<float> / layer->density;
			bank.halfheight = layer->half_height;
			bank.atmospherefogdensity = 1.0f;
			bank.atmospherehazedensity = 1.0f;
			bank.atmospherehazespread = 1.0f - get_phase_spread(state);
			bank.atmospherehazefadedist = 1.0f;
			bank.atmosphereinscatterstrength = std::log2(inscatter);
			bank.atmosphereextinctionstrength = layer->share;
			bank.atmospheresunstrength = haze;
		}

		void build_fog_volume(target::GfxWorld& world, const LightingVolumeState& state, const float lit_air, const std::string& map_name, utils::memory::allocator& allocator)
		{
			world.worldFogVolumeCount = 1;
			world.worldFogVolumes = allocator.allocate<target::GfxWorldFogVolume>();
			world.worldFogVolumePlaneCount = 6;
			world.worldFogVolumePlanes = allocator.allocate_array<target::vec4_t>(6);
			set_box_planes(world.worldFogVolumePlanes, world.mins, world.maxs);

			auto& volume = world.worldFogVolumes[0];
			volume.planeCount = 6;
			volume.fogTransitionTime = 0.001f; // stock
			volume.lightingStateMask = 1;
			volume.unknown2C = 7; // stock, tested by sub_141CAA160
			for (auto i = 0; i < 3; i++)
			{
				set_fog(volume.bank[i], state, lit_air);
			}

			set_fog_off(volume.bank[3]);
			const auto& bank = volume.bank[0];
			const auto* ground = state.unknown7CC;
			ZONETOOL_INFO("gfxworld \"%s\": ground fog from %g, scale %g, floor %g, color %g %g %g, fall-off %g", map_name.data(), ground[0], ground[2], ground[4], ground[7], ground[8], ground[9],
				ground[3]);
			ZONETOOL_INFO("gfxworld \"%s\": fog from %g halfdist %g halfheight %g haze %g (%g %g %g) ambient (%g %g %g) spread %g inscatter %g share %g", map_name.data(), bank.basedist, bank.halfdist,
				bank.halfheight, bank.atmospherehazedensity, bank._atmospherehazecolor[0], bank._atmospherehazecolor[1], bank._atmospherehazecolor[2], bank._atmospherefogcolor[0],
				bank._atmospherefogcolor[1], bank._atmospherefogcolor[2], bank.atmospherehazespread, bank.atmosphereinscatterstrength, bank.atmosphereextinctionstrength);
		}

		void build_outdoor_volume(target::GfxWorld& world, const state_dummies& dummies, utils::memory::allocator& allocator)
		{
			world.outdoorVolumeCount = 1;
			world.outdoorVolumes = allocator.allocate<target::GfxOutdoorVolume>();
			for (auto& state : world.outdoorVolumes[0].state)
			{
				state.outdoorTree = dummies.shadow_tree;
			}
		}
	}

	void set_probe_volume(probe_volume volume)
	{
		native_volume = std::move(volume);
	}

	void set_exposure_bias(const float bias)
	{
		native_exposure_bias = bias;
	}

	namespace
	{
		const auto water_multiple_scattering = 2.0f; // TODO: these two are matched to a Cold War picture, gPbrSEAscatteringTex2D is not read
		const auto water_scene_share = 0.05f;

		rgb get_water_light(const LightingVolumeState& state, const rgb& sky)
		{
			const auto pi = std::numbers::pi_v<float>;
			const auto& water = state.seaWater;
			const auto refraction = 1.33f;
			const auto up = std::sin(std::max(state.sunPitch, 1.0f) * pi / 180.0f);
			const auto up_in_water = std::sqrt(1.0f - (1.0f - up * up) / (refraction * refraction));
			const auto parallel = (refraction * up - up_in_water) / (refraction * up + up_in_water);
			const auto crossed = (up - refraction * up_in_water) / (up + refraction * up_in_water);
			const auto passed = 1.0f - (parallel * parallel + crossed * crossed) * 0.5f;
			rgb light{};
			for (auto c = 0; c < 3; c++)
			{
				const auto extinction = water.scattering[c] + water.absorption[c];
				const auto albedo = extinction > 0.0f ? water.scattering[c] / extinction : 0.0f;
				const auto ambient = (1.0f - water.skyShare) * water.ambientColor[c] + water.skyShare * sky[c] + std::numbers::inv_pi_v<float> * water.fogColor[c];
				const auto sun = water.sunColor[c] * passed * up_in_water / (1.0f + up_in_water) / (4.0f * pi * pi);
				light[c] = 0.5569f * albedo * (ambient + sun) * water_multiple_scattering + water_scene_share * sky[c]; // 0.5569: PS 4c2b006b52be1c05
			}

			return light;
		}
	}

	std::optional<sea::sea_light> get_sea_light(const Districts* asset)
	{
		const auto* lighting = comworld::find_lighting(asset);
		const auto* volume = lighting && lighting->volumes && lighting->volumeCount ? &lighting->volumes[0] : nullptr;
		const auto* source = volume ? volume->modelRefs[0].image : nullptr;
		if (source && zonetool::t9::image::is_placeholder(source))
		{
			source = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(source->name)));
		}

		const auto image = source ? zonetool::t9::load_image(source) : std::nullopt;
		if (!image || image->GetMetadata().format != DXGI_FORMAT_BC6H_UF16)
		{
			return {};
		}

		const auto* surface = image->GetImage(0, 0, 0);
		for (auto level = 1u; level < image->GetMetadata().mipLevels && surface->width > 256; level++)
		{
			surface = image->GetImage(level, 0, 0);
		}

		const auto scale = material::get_sky_scale(volume->modelRefs[0].model);
		const auto sky_picture = add_sky_air(*surface, volume->states[0], scale);
		DirectX::ScratchImage texels;
		if (!sky_picture || FAILED(DirectX::Decompress(*sky_picture->GetImage(0, 0, 0), DXGI_FORMAT_R32G32B32A32_FLOAT, texels)))
		{
			return {};
		}

		struct band
		{
			float from; // degrees over the horizon
			float to;
			rgb light{};
			float weight = 0.0f;
		};

		const auto& picture = *texels.GetImage(0, 0, 0);
		band ambient{0.0f, 90.0f}, sky{2.0f, 45.0f};
		for (auto y = 0u; y < picture.height; y++)
		{
			const auto angle = 90.0f - (static_cast<float>(y) + 0.5f) / static_cast<float>(picture.height) * 180.0f;
			const auto radians = angle * std::numbers::pi_v<float> / 180.0f;
			for (auto* band : {&ambient, &sky})
			{
				const auto* row = reinterpret_cast<const float*>(picture.pixels + y * picture.rowPitch);
				if (angle < band->from || angle > band->to)
				{
					continue;
				}

				const auto weight = std::cos(radians) * (band == &ambient ? std::sin(radians) : 1.0f);
				for (auto x = 0u; x < picture.width; x++)
				{
					for (auto c = 0; c < 3; c++)
					{
						band->light[c] += row[x * 4 + c] * weight;
					}

					band->weight += weight;
				}
			}
		}

		const auto sun_light = scene_to_target(get_surface_sun_light(volume->states[0]));
		sea::sea_light result{};
		rgb sky_light{};
		for (auto c = 0; c < 3; c++)
		{
			const auto sun = sun_light[c] * get_look().sun_light[c] * get_look().direct_light;
			sky_light[c] = ambient.light[c] / ambient.weight * scale;
			const auto white = std::max(sky_light[c] + 0.5f * sun, 0.001f); // PS_water_shore_flow_nonflat: half of the sun at any angle
			result.sky[c] = sky.light[c] / sky.weight * scale / white;
		}

		result.water = scene_to_target(get_water_light(volume->states[0], target_to_scene(sky_light)));
		result.sun_azimuth = (volume->states[0].sunYaw + 180.0f) * std::numbers::pi_v<float> / 180.0f;
		result.sun_height = volume->states[0].sunPitch * std::numbers::pi_v<float> / 180.0f;
		const auto& water = volume->states[0].seaWater;
		for (auto c = 0; c < 3; c++)
		{
			const auto sun = sun_light[c] * get_look().sun_light[c] * get_look().direct_light;
			result.color[c] = std::clamp(result.water[c] / std::max(sky_light[c] + sun * std::sin(std::max(result.sun_height, 0.0f)), 0.001f), 0.0f, 1.0f);
			result.extinction[c] = water.scattering[c] + water.absorption[c];
		}

		ZONETOOL_INFO("sea: sky scale %g, sun %g %g %g, sky light %g %g %g, water %g %g %g", scale, sun_light[0], sun_light[1], sun_light[2], sky_light[0], sky_light[1], sky_light[2],
			result.water[0], result.water[1], result.water[2]);
		return result;
	}

	namespace
	{
		std::optional<rgb> get_measured_white(const LightingVolume& volume) // TODO: T9 measures it at the eye (sub_7FF6E0986EC0), this is the mean of the light grids
		{
			rgb sum{};
			auto count = 0u;
			for (auto g = 0u; g < 4 && !count; g++)
			{
				const auto& group = volume.groups[g];
				const auto& triples = volume.imageTripleLists[g];
				for (auto i = 1u; group.probes && triples.triples && i < triples.tripleCount && i <= group.localProbeCount; i++)
				{
					const auto grid = load_light_grid(triples.triples[i], 1);
					DirectX::ScratchImage cells;
					if (!grid || FAILED(DirectX::Decompress(grid->pixels.GetImages(), grid->pixels.GetImageCount(), grid->pixels.GetMetadata(), DXGI_FORMAT_R32G32B32A32_FLOAT, cells)))
					{
						continue;
					}

					const auto* values = reinterpret_cast<const float*>(cells.GetPixels());
					const auto value_count = cells.GetPixelsSize() / sizeof(float);
					for (auto c = 0u; c < 3; c++)
					{
						auto light = 0.0f;
						for (auto v = static_cast<std::size_t>(c); v < value_count; v += 4)
						{
							light += values[v];
						}

						sum[c] += std::sqrt(light * 4.0f / static_cast<float>(value_count) * group.probes[i].exposure);
					}

					count++;
				}
			}

			if (!count)
			{
				return {};
			}

			std::ranges::transform(sum, sum.begin(), [count](const float value) { return value / static_cast<float>(count); });
			return sum;
		}
	}

	std::array<float, 3> get_white_balance(const Districts* asset)
	{
		const auto* lighting = comworld::find_lighting(asset);
		if (!lighting || !lighting->volumes || !lighting->volumeCount)
		{
			return {1.0f, 1.0f, 1.0f};
		}

		const auto& state = lighting->volumes[0].states[0];
		const auto share = std::clamp(state.exposureAutoWhite, 0.0f, 1.0f);
		const auto measured = (share > 0.0f ? get_measured_white(lighting->volumes[0]) : std::nullopt).value_or(rgb{1.0f, 1.0f, 1.0f});
		std::array<float, 3> white{};
		for (auto c = 0; c < 3; c++)
		{
			white[c] = std::max(std::lerp(state.exposureWhite[c], measured[c], share), 0.05f);
		}

		const auto brightest = std::ranges::max(white);
		std::ranges::transform(white, white.begin(), [brightest](const float value) { return brightest / value; });
		ZONETOOL_INFO("exposure white %g %g %g, measured %g %g %g, share %g, balance %g %g %g", state.exposureWhite[0], state.exposureWhite[1], state.exposureWhite[2], measured[0], measured[1],
			measured[2], share, white[0], white[1], white[2]);
		return white;
	}

	void build(const Districts* asset, const GfxWorld* source, const TerrainRegionList* terrain, const std::string& map_name, const unsigned int light_count, const EntityList* entities, target::GfxWorld& world,
		utils::memory::allocator& allocator)
	{
		const auto* lighting = comworld::find_lighting(asset);
		const auto* source_state = lighting && lighting->volumes && lighting->volumeCount ? &lighting->volumes[0].states[0] : nullptr;
		if (!source_state)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": the T9 map has no lighting volume, the sun is off", map_name.data());
		}

		const auto ambient = get_average_ambient(lighting);
		if (!ambient)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": the T9 light grid has no probes, the reflection probe is white", map_name.data());
		}

		float center[3]{};
		for (auto axis = 0; axis < 3; axis++)
		{
			center[axis] = (world.mins[axis] + world.maxs[axis]) * 0.5f;
		}

		const auto dummies = make_state_dummies(allocator);
		const auto* sky_ref = lighting && lighting->volumes && lighting->volumeCount ? &lighting->volumes[0].modelRefs[0] : nullptr;

		world.sunVolumeCount = 2;
		world.sunVolumes = allocator.allocate_array<target::GfxSunVolume>(2);
		world.sunVolumePlanesCount = 6;
		world.sunVolumePlanes = allocator.allocate_array<target::vec4_t>(6);
		set_box_planes(world.sunVolumePlanes, world.mins, world.maxs);

		auto& main = world.sunVolumes[0];
		main.planeCount = 6;
		main.lightExportFlags = 9;
		main.lightingStateMask = 1;
		main.lightCount = light_count;
		main.lights = allocator.allocate_array<target::ushort>(light_count);
		std::iota(main.lights, main.lights + light_count, static_cast<target::ushort>(0));
		if (source_state)
		{
			set_sun(main.sun, *source_state, source, center);
		}

		const LightingVolumeGroup* probe_group = nullptr;
		const LightingImageTripleList* light_grids = nullptr;
		const LightingGridSet* eye_grids = nullptr;
		for (auto v = 0u; lighting && lighting->volumes && v < lighting->volumeCount; v++)
		{
			for (auto g = 0u; g < 4; g++)
			{
				const auto& group = lighting->volumes[v].groups[g];
				ZONETOOL_INFO("gfxworld \"%s\": T9 probe group %u.%u: %llu cubes, %u local probes, %u blends, records %s", map_name.data(), v, g,
					static_cast<unsigned long long>(group.imageCount), group.localProbeCount, group.blendCount, group.probes ? "yes" : "no");
				if (!probe_group && group.probes)
				{
					probe_group = &group;
					light_grids = &lighting->volumes[v].imageTripleLists[g];
					eye_grids = &lighting->volumes[v].gridSets[g];
				}
			}
		}
		auto t9_probes = false;
		world.sunVolumes[1].lightingStateMask = 1;
		for (auto v = 0u; v < world.sunVolumeCount; v++)
		{
			for (auto state = 0u; state < 4; state++)
			{
				t9_probes |= build_state(world.sunVolumes[v], v, state, map_name, ambient.value_or(rgb{1.0f, 1.0f, 1.0f}), dummies, sky_ref, source_state,
					probe_group, allocator);
			}
		}

		if (source_state && build_shadow_tree(main.multiResSST[0], asset, terrain, main.sun.settings[0], world.mins, world.maxs, mapents::find_minimap_frame(entities), map_name, allocator))
		{
			main.sun.settings[0].shadow = true;
		}

		auto lit_air = 1.0f;
		if (t9_probes && source_state)
		{
			lit_air = set_exposure_probes(main, *probe_group, *eye_grids, exposure_law(*source_state, source), *source_state, asset, terrain, entities, map_name, allocator);
		}
		else
		{
			set_world_probe(main, world.mins, world.maxs, allocator);
		}

		if (t9_probes)
		{
			build_probe_volumes(main, *probe_group, *light_grids, map_name, allocator);
		}

		build_outdoor_volume(world, dummies, allocator);

		if (source_state)
		{
			build_fog_volume(world, *source_state, get_look().wide_scene > 0.0f ? lit_air : 1.0f, map_name, allocator);

			const auto& settings = main.sun.settings[0];
			ZONETOOL_INFO("gfxworld \"%s\": sun pitch %g yaw %g color %g %g %g intensity %g, split %g, exposure EV %g..%g bias %g", map_name.data(), settings.pitch,
				settings.yaw, settings.color[0], settings.color[1], settings.color[2], settings.intensity, main.sun.shadowSplitDistance, settings.evmin,
				settings.evmax, settings.evcmp);
		}

		if (ambient)
		{
			ZONETOOL_INFO("gfxworld \"%s\": reflection probe color %g %g %g from the T9 light grid", map_name.data(), (*ambient)[0], (*ambient)[1], (*ambient)[2]);
		}

	}
}
