#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::layer_data
{
	std::uint32_t get_stride(const Material* material); // 0 without layers
	std::optional<std::uint32_t> add(const Material* material, std::span<const std::uint8_t> layer_bytes, std::span<const std::array<float, 2>> uvs); // number of the first vertex
}
