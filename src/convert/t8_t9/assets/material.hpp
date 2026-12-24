#pragma once
#include "image.hpp"

#include <formats/dxil.hpp>

namespace zonetool::t8::converter::t9::material
{
	struct reflection
	{
		std::vector<dxil::cbuffer> constant_buffers;
		std::vector<std::string> texture_names;
		std::uint32_t color_mask;
	};

	using reflection_writer = std::function<void(const std::uint8_t* bytecode, const reflection& reflection)>;

	void set_reflection_writer(reflection_writer writer);
	zonetool::t9::Material* convert(const Material* source, converted_assets& assets);
}
