#pragma once
#include <t8/t8.hpp>
#include <formats/dxbc_trace.hpp>

namespace zonetool::t8::converter::t9::shader_constants
{
	struct field // named as in the BO3 source, T8 strips the names
	{
		std::string name;
		std::vector<std::uint32_t> offsets; // of each component in the constants of the material
	};

	struct layout
	{
		std::vector<field> fields;
		std::uint32_t color_mask = 0;
		bool has_color_specular = false; // the picture holds a colour, not a mask
	};

	layout read(const MaterialDrawMethod& method);
}
