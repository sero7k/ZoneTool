#pragma once
#include "t7.hpp"

#include <dxgiformat.h>

namespace zonetool::t7::sun_volume // the parts of a sun volume that do not depend on the source game
{
	using rgb = std::array<float, 3>;
	using bc6h_block = std::array<std::uint8_t, 16>;

	struct asset_writer
	{
		std::function<void(XAssetType type, void* header, const std::string& name)> write_asset;
		std::uint32_t (*hash_name)(std::string_view name);
	};

	struct image_layout
	{
		MapType map_type;
		GfxImageCategory category;
		DXGI_FORMAT format;
		std::uint32_t width;
		std::uint32_t height;
		std::uint32_t depth;
		std::uint32_t levels;
		std::uint32_t total_size;
		GfxImageSemantic semantic;
	};

	struct state_dummies
	{
		GfxStreamedShadowTreeBuffer* shadow_tree;
		GfxImage* min_max_image;
		std::uint16_t* min_max_values;
		std::uint32_t min_max_count;
	};

	bc6h_block make_bc6h_block(const rgb& color); // one color, positive
	void set_buffer(StreamWrappedBuffer& buffer, const std::string& name, StreamWrappedType type, const std::string& data, utils::memory::allocator& allocator); // resident
	StreamWrappedBuffer* make_buffer(const std::string& name, StreamWrappedType type, const std::string& data, utils::memory::allocator& allocator);
	GfxImage* make_buffer_image(const std::string& name, const image_layout& layout, const asset_writer& writer, utils::memory::allocator& allocator);

	state_dummies make_state_dummies(const asset_writer& writer, utils::memory::allocator& allocator);
	void set_state_dummies(GfxSunVolume& volume, std::uint32_t state, const state_dummies& dummies);
	void set_unused_sun(GfxGlobalLightSettings& settings);
	void build_constant_probe_volume(GfxProbeVolumeTextures& textures, const std::string& prefix, const std::string& map_name, const std::array<rgb, 3>& values,
		const asset_writer& writer, utils::memory::allocator& allocator);
	void build_constant_reflection_probes(GfxReflectionProbeArray& probes, const std::string& name, const bc6h_block& color, bool is_main, const asset_writer& writer,
		utils::memory::allocator& allocator, std::uint32_t probe_count = 2); // with the one of the map
	void build_black_sky(GfxSkyBox& skybox, const std::string& name, const asset_writer& writer, utils::memory::allocator& allocator);
	void set_world_probe(GfxSunVolume& volume, const float* mins, const float* maxs, utils::memory::allocator& allocator); // one probe box around the map
	void set_box_planes(vec4_t* planes, const float* mins, const float* maxs);
	void set_fog_off(GfxConfig_FogBank& bank);
}
