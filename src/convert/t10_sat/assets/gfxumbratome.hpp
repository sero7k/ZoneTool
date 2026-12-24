#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::gfxumbratome
{
	struct object
	{
		unsigned int id;
		ExtentBounds bounds;
	};

	struct tome_view
	{
		unsigned int object_count{};
		const ExtentBounds* bounds{};
		const unsigned int* id_starts{};
		std::size_t ids_offset{};
		std::size_t id_count{};
	};

	std::vector<object> get_objects(const GfxUmbraTome* asset);

	void dump(GfxUmbraTome* asset);
}
