#include <std_include.hpp>

#include "../include.hpp"
#include "comworld.hpp"
#include "image.hpp"
#include "material.hpp"
#include "sun.hpp"
#include "xmodel.hpp"

#include <formats/image_compress.hpp>
#include <shared.hpp>

#include <DirectXPackedVector.h>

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

			return result;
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

		bool build_sky(target::GfxSkyBox& skybox, target::GfxGlobalLightSettings& settings, const LightingModelRef& ref, const std::string& map_name,
			utils::memory::allocator& allocator)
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
			const std::string data(reinterpret_cast<const char*>(surface->pixels), surface->slicePitch);
			skybox.image = allocator.allocate<target::GfxSkyBoxImage>();
			skybox.image->image = make_buffer_image(name, target::MAPTYPE_2D, target::IMG_CATEGORY_LOAD_FROM_FILE, DXGI_FORMAT_BC6H_UF16,
				static_cast<unsigned int>(surface->width), static_cast<unsigned int>(surface->height), 1, 1, static_cast<unsigned int>(data.size()), allocator,
				target::IMG_SEMANTIC_HDR);
			set_buffer(skybox.image->pixelData, name, target::SWT_SKY_BOX, data, false, allocator);

			const auto material_name = material::dump_sky(map_name, name);
			const auto model_name = material_name.empty() ? std::string() : material::dump_sky_model(map_name, material_name);
			if (model_name.empty())
			{
				return false;
			}

			skybox.model = allocator.allocate<target::XModel>();
			skybox.model->name = allocator.duplicate_string(model_name);
			skybox.size = 65000.0f; // stock map skies
			std::memcpy(settings.skyboxmodel, name.data(), std::min(name.size(), sizeof(settings.skyboxmodel) - 1));
			return true;
		}

		void build_state(target::GfxSunVolume& volume, const unsigned int volume_index, const unsigned int state, const std::string& map_name,
			const rgb& ambient, const state_dummies& dummies, const LightingModelRef* sky_ref, utils::memory::allocator& allocator)
		{
			const auto prefix = std::format("volume{}_state{}", volume_index, state);
			const auto is_main = volume_index == 0 && state == 0;
			set_state_dummies(volume, state, dummies);
			build_reflection_probes(volume.reflectionProbes[state], std::format("{}_reflection_probes_{}", prefix, map_name), is_main ? ambient : rgb{1.0f, 1.0f, 1.0f},
				is_main ? 0x50000 : 0x50001, allocator);
			build_probe_volume(volume.probeVolumes[state], prefix, map_name, allocator);
			if (!is_main || !sky_ref || !build_sky(volume.skyboxes[state], volume.sun.settings[state], *sky_ref, map_name, allocator))
			{
				build_skybox(volume.skyboxes[state], std::format("skybox_{}_black_{}", map_name, prefix), allocator);
			}
			volume.exposureGrid[state].baseValue = 0.18f;
			if (is_main && volume.sun.settings[0].intensity > 0.0f)
			{
				const auto exposure = volume.sun.settings[0].intensity / 2.8f; // TODO: T9 exposure, stock sun intensity / global probe exposure is 2.73 (Biodome) and 2.95 (Freerun)
				for (auto i = 0u; i <= volume.reflectionProbes[state].localReflectionProbeCount; i++)
				{
					volume.reflectionProbes[state].configs[i].exposure = exposure;
				}

				volume.exposureGrid[state].baseValue = exposure;
			}
		}

		struct grid_sample
		{
			float l0[3];
			float l1[3][3];
		};

		const LightingGridSet* find_grid_set(const Lighting* lighting)
		{
			for (auto v = 0u; lighting && lighting->volumes && v < lighting->volumeCount; v++)
			{
				for (const auto& set : lighting->volumes[v].gridSets)
				{
					if (set.gridCount && set.grids)
					{
						return &set;
					}
				}
			}

			return nullptr;
		}

		std::array<float, 3> to_grid_space(const LightingGrid& grid, const float* point)
		{
			const auto yaw = grid.angles[1] * std::numbers::pi_v<float> / 180.0f;
			const auto x = point[0] - grid.origin[0];
			const auto y = point[1] - grid.origin[1];
			return {std::cos(yaw) * x + std::sin(yaw) * y, std::cos(yaw) * y - std::sin(yaw) * x, point[2] - grid.origin[2]};
		}

		bool sample_grid(const LightingGrid& grid, const std::array<float, 3>& local, grid_sample& result) // trilinear over set points, T9 SH order L00, L1y, L1z, L1x
		{
			const unsigned int size[3] = {grid.sizeX, grid.sizeY, grid.sizeZ};
			unsigned int base[3]{};
			float fraction[3]{};
			for (auto a = 0; a < 3; a++)
			{
				const auto extent = std::max(grid.halfSize[a] * 2.0f, 1.0f);
				const auto cell = std::clamp((local[a] + grid.halfSize[a]) / extent * size[a] - 0.5f, 0.0f, size[a] - 1.0f);
				base[a] = std::min(static_cast<unsigned int>(cell), size[a] - 1);
				fraction[a] = cell - base[a];
			}

			result = {};
			auto total = 0.0f;
			for (auto corner = 0u; corner < 8; corner++)
			{
				unsigned int index[3]{};
				auto weight = 1.0f;
				for (auto a = 0; a < 3; a++)
				{
					const auto upper = (corner >> a) & 1;
					index[a] = std::min(base[a] + upper, size[a] - 1);
					weight *= upper ? fraction[a] : 1.0f - fraction[a];
				}

				const auto& point = grid.points[(static_cast<std::size_t>(index[2]) * grid.sizeY + index[1]) * grid.sizeX + index[0]];
				if (weight <= 0.0f || is_unset_point(point))
				{
					continue;
				}

				float sh[4]{};
				for (auto k = 0; k < 4; k++)
				{
					const auto value = half_float::half_to_float(point.sh[k]);
					sh[k] = std::isfinite(value) ? value : 0.0f;
				}

				const float color[3] = {static_cast<float>(point.color & 0x3FF) / 1023.0f, static_cast<float>((point.color >> 10) & 0x3FF) / 1023.0f,
					static_cast<float>((point.color >> 20) & 0x3FF) / 1023.0f};
				for (auto c = 0; c < 3; c++)
				{
					result.l0[c] += weight * sh[0] * color[c];
					result.l1[c][0] += weight * sh[3] * color[c];
					result.l1[c][1] += weight * sh[1] * color[c];
					result.l1[c][2] += weight * sh[2] * color[c];
				}

				total += weight;
			}

			if (total <= 0.0f)
			{
				return false;
			}

			for (auto c = 0; c < 3; c++)
			{
				result.l0[c] /= total;
				for (auto& value : result.l1[c])
				{
					value /= total;
				}
			}

			return true;
		}

		std::optional<grid_sample> sample_grid_set(const LightingGridSet& set, const float* point)
		{
			std::optional<grid_sample> best;
			auto best_volume = FLT_MAX;
			for (auto i = 0u; i < set.gridCount; i++)
			{
				const auto& grid = set.grids[i];
				if (!grid.points || !grid.sizeX || !grid.sizeY || !grid.sizeZ)
				{
					continue;
				}

				const auto local = to_grid_space(grid, point);
				if (std::abs(local[0]) > grid.halfSize[0] || std::abs(local[1]) > grid.halfSize[1] || std::abs(local[2]) > grid.halfSize[2])
				{
					continue;
				}

				const auto volume = grid.halfSize[0] * grid.halfSize[1] * grid.halfSize[2];
				grid_sample sample{};
				if (volume < best_volume && sample_grid(grid, local, sample))
				{
					best = sample;
					best_volume = volume;
				}
			}

			return best;
		}

		void build_light_grid_volume(target::GfxSunVolume& volume, const Lighting* lighting, const std::string& map_name, utils::memory::allocator& allocator)
		{
			const auto* set = find_grid_set(lighting);
			if (!set)
			{
				return;
			}

			const auto cell_size = 128.0f;
			unsigned int dims[3]{};
			for (auto axis = 0; axis < 3; axis++)
			{
				dims[axis] = std::clamp(static_cast<unsigned int>(std::ceil((set->maxs[axis] - set->mins[axis]) / cell_size)), 2u, axis == 2 ? 64u : 128u);
			}

			auto average = 0.0;
			auto average_count = 0u;
			std::vector<std::optional<grid_sample>> samples(static_cast<std::size_t>(dims[0]) * dims[1] * dims[2]);
			for (auto z = 0u; z < dims[2]; z++)
			{
				for (auto y = 0u; y < dims[1]; y++)
				{
					for (auto x = 0u; x < dims[0]; x++)
					{
						const unsigned int index[3] = {x, y, z};
						float point[3]{};
						for (auto axis = 0; axis < 3; axis++)
						{
							point[axis] = set->mins[axis] + (set->maxs[axis] - set->mins[axis]) * index[axis] / (dims[axis] - 1);
						}

						auto& sample = samples[(static_cast<std::size_t>(z) * dims[1] + y) * dims[0] + x];
						sample = sample_grid_set(*set, point);
						if (sample)
						{
							average += (sample->l0[0] + sample->l0[1] + sample->l0[2]) / 3.0f;
							average_count++;
						}
					}
				}
			}

			if (!average_count || average <= 0.0)
			{
				return;
			}

			constexpr auto sh_y0 = 0.28209479f;
			constexpr auto sh_y1 = 0.48860251f;
			const auto global = std::numbers::pi_v<float> * sh_y0 * static_cast<float>(average / average_count);
			const char* axes[] = {"x", "y", "z"};
			target::GfxImage** images[] = {&volume.probeVolumes[0].X, &volume.probeVolumes[0].Y, &volume.probeVolumes[0].Z};
			std::string data;
			for (auto axis = 0; axis < 3; axis++)
			{
				for (auto half = 0; half < 2; half++) // stock depth: positive directions, then negative
				{
					const auto sign = half ? -1.0f : 1.0f;
					for (const auto& sample : samples)
					{
						rgb ratio{1.0f, 1.0f, 1.0f};
						if (sample)
						{
							for (auto c = 0; c < 3; c++)
							{
								const auto irradiance = std::numbers::pi_v<float> * sh_y0 * sample->l0[c] + 2.0f * std::numbers::pi_v<float> / 3.0f * sh_y1 * sign * sample->l1[c][axis];
								ratio[c] = std::clamp(irradiance / global, 0.0f, 4.0f);
							}
						}

						const auto texel = pack_r11g11b10(ratio);
						data.append(reinterpret_cast<const char*>(&texel), sizeof(texel));
					}
				}

				*images[axis] = make_buffer_image(std::format("volume0_state0_probe_{}_texture_{}", axes[axis], map_name), target::MAPTYPE_3D, target::IMG_CATEGORY_LIGHTMAP,
					DXGI_FORMAT_R11G11B10_FLOAT, dims[0], dims[1], dims[2] * 2, 1, dims[0] * dims[1] * dims[2] * 2 * 4, allocator);
			}

			volume.probeVolumes[0].pixelData = make_buffer(volume.probeVolumes[0].X->name, target::SWT_PROBE_VOLUME, data, false, allocator);

			auto& probes = volume.reflectionProbes[0];
			for (auto i = 0u; i <= probes.localReflectionProbeCount; i++)
			{
				auto& probe = probes.configs[i];
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto half = (set->maxs[axis] - set->mins[axis]) * 0.5f;
					probe.config.origin[axis] = set->mins[axis] + half;
					probe.config.size_min[axis] = probe.config.size_max[axis] = half;
					const auto depth = axis == 2 ? dims[2] * 2 : dims[axis];
					probe.volumeCoordMul[axis] = static_cast<float>(dims[axis] - 1) / depth; // stock: (gridDim - 1) / texture size
					probe.volumeCoordAdd[axis] = 0.5f / depth;
					probe.config.gridDim[axis] = dims[axis];
				}

				probe.config.grid_density = static_cast<target::uint>(cell_size);
			}

			ZONETOOL_INFO("gfxworld \"%s\": probe volume %ux%ux%u from %u T9 light grids (%u of %u cells sampled)", map_name.data(), dims[0], dims[1], dims[2],
				set->gridCount, average_count, static_cast<unsigned int>(samples.size()));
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

		void set_sun(target::GfxConfig_Sun& sun, const LightingVolumeState& state, const float* center)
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
			const auto max_channel = std::max({state.sunColor[0], state.sunColor[1], state.sunColor[2]});
			for (auto c = 0; c < 3; c++)
			{
				settings.color[c] = max_channel > 0.0f ? state.sunColor[c] / max_channel : 0.0f;
			}

			settings.intensity = state.sunIntensity * max_channel * comworld::light_unit_scale;
			settings.specScale = 1.0f;
			settings.penumbra_inches = 1.25f; // TODO: no T9 source, stock Biodome
			settings.shadow = false; // TODO: convert the sun shadow tree
			settings.unknown61 = 1;
			settings.unknown70 = 4;
			settings.exposureBias = 1.5f; // TODO: hint (CodLegacyClient FOREIGN_OWN_EXPOSURE), stock 0 and 1
			settings.exposureEvMin = state.exposureEvMax > state.exposureEvMin ? state.exposureEvMin + std::log2(comworld::light_unit_scale) : 10.0f;
			settings.exposureEvMax = state.exposureEvMax > state.exposureEvMin ? state.exposureEvMax + std::log2(comworld::light_unit_scale) : 11.75f;
			for (auto i = 1u; i < std::size(sun.settings); i++)
			{
				sun.settings[i].exposureEvMin = -32.0f; // stock unused states
				sun.settings[i].exposureEvMax = 31.0f;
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

		void set_fog(target::GfxConfig_FogBank& bank, const LightingVolumeState& state)
		{
			const auto* medium = state.unknown724; // TODO: hint (CodLegacyClient fog.rs): base height, fall-off, trace distance, samples, scattering rgb, g, absorption rgb, sun factor, ambient rgb, ambient cut
			bank = {};
			bank.fogintensity = 1.0f;
			bank.probebakeworldfogdensityscaler = 1.0f;
			bank.sunfogintensity = 1.0f;
			bank.worldfogskysize = 65000.0f;

			float extinction[3]{};
			float mie[3]{};
			float rayleigh[3]{};
			auto inscatter = 0.0f;
			for (auto c = 0; c < 3; c++)
			{
				extinction[c] = medium[4 + c] + medium[8 + c];
				const auto albedo = extinction[c] > 0.0f ? medium[4 + c] / extinction[c] : 0.0f;
				mie[c] = albedo * state.sunColor[c] * state.sunIntensity * medium[11];
				rayleigh[c] = albedo * (1.0f - medium[15]) * medium[12 + c] * 4.0f * std::numbers::pi_v<float>; // over the mean rayleigh phase
				inscatter += mie[c] / 3.0f;
			}

			const auto mean_extinction = (extinction[0] + extinction[1] + extinction[2]) / 3.0f;
			if (mean_extinction <= 0.0f || inscatter <= 0.0f)
			{
				return;
			}

			auto mie_mean = 0.0f;
			auto total = 0.0f;
			for (auto c = 0; c < 3; c++)
			{
				mie[c] /= inscatter;
				rayleigh[c] /= inscatter;
				mie_mean += mie[c] / 3.0f;
				total += (mie[c] + rayleigh[c]) / 3.0f;
			}

			const auto haze = mie_mean / total;
			for (auto c = 0; c < 3; c++)
			{
				bank._atmospherehazecolor[c] = mie[c] / haze;
				bank._atmospherefogcolor[c] = haze < 1.0f ? rayleigh[c] / (1.0f - haze) : 0.0f;
			}

			const auto g = medium[7];
			bank.halfdist = std::numbers::ln2_v<float> * total / mean_extinction;
			bank.baseheight = std::min(medium[0], 0.0f);
			bank.halfheight = std::numbers::ln2_v<float> * (medium[0] - bank.baseheight) + (medium[1] > 0.0f ? 1.0f / medium[1] : 65000.0f);
			bank.worldfogskysize = medium[2] > 0.0f ? medium[2] : 65000.0f;
			bank.atmospherefogdensity = 1.0f;
			bank.atmospherehazedensity = haze;
			bank.atmospherehazespread = 1.0f - (1.55f * g - 0.55f * g * g * g);
			bank.atmospherehazefadedist = 1.0f;
			bank.atmosphereinscatterstrength = std::log2(inscatter);
			bank.atmosphereextinctionstrength = 1.0f;
			bank.atmospheresunstrength = 1.0f;
		}

		void build_fog_volume(target::GfxWorld& world, const LightingVolumeState& state, const std::string& map_name, utils::memory::allocator& allocator)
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
				set_fog(volume.bank[i], state);
			}

			set_fog_off(volume.bank[3]);
			const auto& bank = volume.bank[0];
			ZONETOOL_INFO("gfxworld \"%s\": fog halfdist %g halfheight %g haze %g (%g %g %g) ambient (%g %g %g) spread %g inscatter %g", map_name.data(), bank.halfdist,
				bank.halfheight, bank.atmospherehazedensity, bank._atmospherehazecolor[0], bank._atmospherehazecolor[1], bank._atmospherehazecolor[2], bank._atmospherefogcolor[0],
				bank._atmospherefogcolor[1], bank._atmospherefogcolor[2], bank.atmospherehazespread, bank.atmosphereinscatterstrength);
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

	void build(const Districts* asset, const std::string& map_name, const unsigned int light_count, target::GfxWorld& world,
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
			set_sun(main.sun, *source_state, center);
		}

		world.sunVolumes[1].lightingStateMask = 1;
		for (auto v = 0u; v < world.sunVolumeCount; v++)
		{
			for (auto state = 0u; state < 4; state++)
			{
				build_state(world.sunVolumes[v], v, state, map_name, ambient.value_or(rgb{1.0f, 1.0f, 1.0f}), dummies, sky_ref, allocator);
			}
		}

		set_world_probe(main, world.mins, world.maxs, allocator);
		build_light_grid_volume(main, lighting, map_name, allocator);
		build_outdoor_volume(world, dummies, allocator);

		if (source_state)
		{
			build_fog_volume(world, *source_state, map_name, allocator);

			const auto& settings = main.sun.settings[0];
			ZONETOOL_INFO("gfxworld \"%s\": sun pitch %g yaw %g color %g %g %g intensity %g, split %g, exposure EV %g..%g", map_name.data(), settings.pitch,
				settings.yaw, settings.color[0], settings.color[1], settings.color[2], settings.intensity, main.sun.shadowSplitDistance, settings.exposureEvMin,
				settings.exposureEvMax);
		}

		if (ambient)
		{
			ZONETOOL_INFO("gfxworld \"%s\": reflection probe color %g %g %g from the T9 light grid", map_name.data(), (*ambient)[0], (*ambient)[1], (*ambient)[2]);
		}

		ZONETOOL_WARNING("gfxworld \"%s\": no sun shadows yet (stock dummy data)", map_name.data());
	}
}
