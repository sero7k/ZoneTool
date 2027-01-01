#include <std_include.hpp>
#include "layer_data.hpp"

namespace zonetool::h1::converter::t7::layer_data
{
	std::uint32_t get_stride(const Material*) // TODO: layers are drawn with the first uv
	{
		return 0;
	}

	std::optional<std::uint32_t> add(const Material*, std::span<const std::uint8_t>, std::span<const std::array<float, 2>>)
	{
		return {};
	}
}
