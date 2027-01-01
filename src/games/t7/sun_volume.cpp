#include <std_include.hpp>
#include "sun_volume.hpp"
#include "xpak.hpp"

#include <shared.hpp>

#include <DirectXPackedVector.h>

namespace zonetool::t7::sun_volume
{
	namespace
	{
		const auto min_max_size = 512u;
		const auto min_max_levels = 9u;
		const auto reflection_probe_size = 256u;
		const auto reflection_probe_levels = 7u;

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
	}

	bc6h_block make_bc6h_block(const rgb& color) // mode 11, both ends the same
	{
		bc6h_block block{};
		auto position = 0u;
		const auto write = [&](const std::uint32_t value, const std::uint32_t bits)
		{
			for (auto i = 0u; i < bits; i++, position++)
			{
				block[position / 8] |= static_cast<std::uint8_t>((value >> i & 1) << position % 8);
			}
		};

		write(3, 5);
		for (auto end = 0; end < 2; end++)
		{
			for (const auto value : color)
			{
				const auto half = static_cast<std::uint32_t>(half_float::float_to_half(std::clamp(value, 0.0f, 65000.0f)));
				write(std::min(half * 64 / 31 / 64, 1023u), 10);
			}
		}

		return block;
	}

	void set_buffer(StreamWrappedBuffer& buffer, const std::string& name, const StreamWrappedType type, const std::string& data, utils::memory::allocator& allocator)
	{
		buffer.handle = -1;
		buffer.name = allocator.duplicate_string(name);
		buffer.type = type;
		buffer.mode = SWM_RESIDENT;
		buffer.dataSize = static_cast<uint>(data.size());
		buffer.data = allocator.allocate_array<byte>(data.size());
		buffer.xpakEntry.key = xpak::make_key(name);
		std::memcpy(buffer.data, data.data(), data.size());
	}

	StreamWrappedBuffer* make_buffer(const std::string& name, const StreamWrappedType type, const std::string& data, utils::memory::allocator& allocator)
	{
		auto* buffer = allocator.allocate<StreamWrappedBuffer>();
		set_buffer(*buffer, name, type, data, allocator);
		return buffer;
	}

	GfxImage* make_buffer_image(const std::string& name, const image_layout& layout, const asset_writer& writer, utils::memory::allocator& allocator)
	{
		auto* image = allocator.allocate<GfxImage>();
		image->semantic = layout.semantic;
		image->name = allocator.duplicate_string(name);
		image->hash = writer.hash_name(name);
		image->mapType = layout.map_type;
		image->category = layout.category;
		image->width = image->width1 = static_cast<std::uint16_t>(layout.width);
		image->height = image->height1 = static_cast<std::uint16_t>(layout.height);
		image->depth = static_cast<std::uint16_t>(layout.depth);
		image->levelCount = image->levelCount1 = static_cast<std::uint8_t>(layout.levels);
		image->alignment = 16;
		image->streaming = 4; // pixels come from a world stream buffer
		image->totalSize = layout.total_size;
		image->format = static_cast<std::uint32_t>(layout.format);
		writer.write_asset(ASSET_TYPE_IMAGE, image, name);
		return image;
	}

	state_dummies make_state_dummies(const asset_writer& writer, utils::memory::allocator& allocator)
	{
		const std::array<float, 1> unoccluded{137438953472.0f}; // 2^37, stock dummy tree element

		auto* tree = allocator.allocate<GfxStreamedShadowTreeBuffer>();
		set_buffer(tree->elements, "shadowTree", SWT_SST, {reinterpret_cast<const char*>(unoccluded.data()), sizeof(unoccluded)}, allocator);
		tree->mipCount = 1;
		tree->mipByteOffsets = allocator.allocate<std::uint32_t>();
		tree->mipElementCounts = allocator.allocate<std::uint32_t>();
		tree->mipElementCounts[0] = 1;
		tree->totalElementCount = 1;
		tree->fallback = allocator.allocate<GfxShadowTreeBuffer>();
		tree->fallback->elementStrideBytes = sizeof(unoccluded);
		tree->fallback->elementCount = 1;
		tree->fallback->elements = allocator.allocate_array<byte>(sizeof(unoccluded));
		std::memcpy(tree->fallback->elements, unoccluded.data(), sizeof(unoccluded));

		const auto tree_count = get_texel_count(min_max_size, min_max_levels);
		const auto value_count = tree_count + 1; // stock image holds one more texel
		auto* image = allocator.allocate<GfxImage>();
		image->name = "sstMinMax_dummy";
		image->hash = writer.hash_name(image->name);
		image->mapType = MAPTYPE_2D;
		image->category = IMG_CATEGORY_LIGHTMAP;
		image->width = image->width1 = min_max_size;
		image->height = image->height1 = min_max_size;
		image->depth = 1;
		image->levelCount = image->levelCount1 = min_max_levels;
		image->alignment = 16;
		image->format = DXGI_FORMAT_R16_UNORM;
		image->totalSize = value_count * sizeof(std::uint16_t);
		auto* pixels = allocator.allocate_array<std::uint16_t>(value_count);
		std::fill_n(pixels, tree_count, 0x8000);
		image->pixels = reinterpret_cast<byte*>(pixels);
		writer.write_asset(ASSET_TYPE_IMAGE, image, image->name);

		auto* values = allocator.allocate_array<std::uint16_t>(tree_count);
		std::fill_n(values, tree_count, 0x8000);
		return {tree, image, values, tree_count};
	}

	void set_state_dummies(GfxSunVolume& volume, const unsigned int state, const state_dummies& dummies)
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

	void set_unused_sun(GfxGlobalLightSettings& settings) // stock unused states
	{
		settings.evmin = -32.0f;
		settings.evmax = 31.0f;
		settings.unknown70 = 4;
	}

	void build_constant_probe_volume(GfxProbeVolumeTextures& textures, const std::string& prefix, const std::string& map_name, const std::array<rgb, 3>& values,
		const asset_writer& writer, utils::memory::allocator& allocator)
	{
		const char* axes[] = {"x", "y", "z"};
		GfxImage** images[] = {&textures.X, &textures.Y, &textures.Z};
		std::string data;
		for (auto i = 0; i < 3; i++)
		{
			const DirectX::PackedVector::XMFLOAT3PK texel(values[i][0], values[i][1], values[i][2]);
			data.append(reinterpret_cast<const char*>(&texel.v), sizeof(texel.v));
			const image_layout layout{MAPTYPE_3D, IMG_CATEGORY_LIGHTMAP, DXGI_FORMAT_R11G11B10_FLOAT, 1, 1, 1, 1, sizeof(texel.v), IMG_SEMANTIC_UNKNOWN};
			*images[i] = make_buffer_image(std::format("{}_probe_{}_dummy_{}", prefix, axes[i], map_name), layout, writer, allocator);
		}

		textures.pixelData = make_buffer(textures.X->name, SWT_PROBE_VOLUME, data, allocator);
	}

	void build_constant_reflection_probes(GfxReflectionProbeArray& probes, const std::string& name, const bc6h_block& color, const bool is_main, const asset_writer& writer,
		utils::memory::allocator& allocator, const std::uint32_t probe_count)
	{
		std::string data;
		for (auto i = 0u; i < get_block_count(reflection_probe_size, reflection_probe_levels) * 6 * probe_count; i++)
		{
			data.append(reinterpret_cast<const char*>(color.data()), color.size());
		}

		const auto all_levels = static_cast<unsigned int>(std::bit_width(reflection_probe_size));
		const auto image_size = get_block_count(reflection_probe_size, all_levels) * 6 * probe_count * 16;
		probes.probeImages = make_buffer_image(name, {MAPTYPE_CUBE_ARRAY, IMG_CATEGORY_AUTO_GENERATED, DXGI_FORMAT_BC6H_UF16, reflection_probe_size, reflection_probe_size,
			probe_count, reflection_probe_levels, image_size, IMG_SEMANTIC_UNKNOWN}, writer, allocator);
		probes.pixelData = make_buffer(name, SWT_PROBE_ARRAY, data, allocator);
		probes.localReflectionProbeCount = probe_count - 1;
		probes.configs = allocator.allocate_array<GfxReflectionProbe>(probe_count);

		const float exposures[] = {4.0f, 15.0f}; // stock dummy probes
		for (auto i = 0u; i < probe_count; i++)
		{
			auto& config = probes.configs[i];
			config.exposure = exposures[std::min(i, 1u)];
			std::fill_n(config.avgCubeColor, 3, 1.0f);
			std::fill_n(config.exploderFade, 2, 1.0f);
			config.umbraId = i == 0 && is_main ? 0x50000 : 0x50001;
		}
	}

	void build_black_sky(GfxSkyBox& skybox, const std::string& name, const asset_writer& writer, utils::memory::allocator& allocator)
	{
		const auto size = 8u;
		const std::string data(get_block_count(size, 1) * 6 * sizeof(bc6h_block), '\0');
		skybox.size = 8000.0f;
		skybox.image = allocator.allocate<GfxSkyBoxImage>();
		skybox.image->image = make_buffer_image(name, {MAPTYPE_CUBE, IMG_CATEGORY_LOAD_FROM_FILE, DXGI_FORMAT_BC6H_UF16, size, size, 1, 1,
			static_cast<std::uint32_t>(data.size()), IMG_SEMANTIC_HDR}, writer, allocator);
		set_buffer(skybox.image->pixelData, name, SWT_SKY_BOX, data, allocator);
	}

	void set_world_probe(GfxSunVolume& volume, const float* mins, const float* maxs, utils::memory::allocator& allocator)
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
		probes.blends = allocator.allocate<GfxConfig_ProbeBlend>();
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
		grid.pEprobe = allocator.allocate<GfxExposureProbe>();
		auto& exposure = grid.pEprobe[0];
		std::copy_n(center, 3, exposure.pos);
		std::copy_n(half, 3, exposure.size);
		exposure.value = probes.configs[0].exposure * 0.47f; // TODO: T9 exposure, stock exposure probe value / global probe exposure is 0.47 (Biodome, Freerun)
		exposure.dX = exposure.dY = exposure.dZ = 1;
		exposure.pData = allocator.allocate_array<std::uint16_t>(6);
		std::fill_n(exposure.pData, 6, half_float::float_to_half(1.0f)); // TODO: T9 exposure, stock voxels hold 6 halves
		exposure.numBlends = 1;
		exposure.blends = allocator.allocate<GfxExposureProbeBlend>();
		std::copy_n(center, 3, exposure.blends[0].pos);
		std::copy_n(half, 3, exposure.blends[0].size);
		std::fill_n(exposure.blends[0].blendMins, 3, blend_width);
		std::fill_n(exposure.blends[0].blendMaxs, 3, blend_width);
	}

	void set_box_planes(vec4_t* planes, const float* mins, const float* maxs)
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

	void set_fog_off(GfxConfig_FogBank& bank)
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
}
