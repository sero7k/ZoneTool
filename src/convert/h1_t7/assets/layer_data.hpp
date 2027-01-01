#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::layer_data
{
	struct layout // of one vertex: the uvs, a turn for each layer normal, weights of the layers from the fifth on
	{
		std::uint32_t uv_count;
		std::uint32_t turn_count;
		bool has_weights;
		std::uint32_t stride; // in the source, with values that only displacement reads

		std::uint32_t get_texel_count() const; // with the first uv, 16 bytes each
	};

	constexpr auto picture_slot = "layerMap";
	constexpr auto picture_width = 4096u;

	std::optional<layout> get_layout(const Material* material);
	std::string get_image_name();
	std::uint32_t get_stride(const Material* material); // 0 without layers
	std::optional<std::uint32_t> add(const Material* material, std::span<const std::uint8_t> layer_bytes, std::span<const std::array<float, 2>> uvs); // number of the first vertex
	void dump();
}
