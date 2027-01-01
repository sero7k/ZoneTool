#pragma once
#include "t7.hpp"

namespace zonetool::t7::sun_shadow_tree // the baked sun shadow of a world
{
	using triangle_uvs = std::array<std::array<float, 2>, 3>;

	struct cutout_mask
	{
		std::size_t width;
		std::size_t height;
		std::vector<bool> texels;

		bool is_opaque(float u, float v) const;
	};

	struct area
	{
		float mins[2];
		float maxs[2];
	};

	using triangle_callback = std::function<void(const float* a, const float* b, const float* c, const triangle_uvs& uvs, const cutout_mask* mask)>;

	struct scene
	{
		const float* mins;
		const float* maxs;
		std::optional<area> play_area;
		float cutout_offset; // units away from the sun
		std::string cache_path;
		std::function<void(const triangle_callback& callback)> for_each_triangle; // the masks have to outlive the call of build
	};

	using buffer_factory = std::function<void(StreamWrappedBuffer& buffer, const std::string& name, StreamWrappedType type, const std::string& data)>;

	bool build(GfxMultiResSST& sst, const scene& input, const GfxGlobalLightSettings& sun, const std::string& map_name, const buffer_factory& set_buffer, utils::memory::allocator& allocator);
}
