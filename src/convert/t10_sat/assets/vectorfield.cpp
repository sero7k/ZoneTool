#include <std_include.hpp>
#include "vectorfield.hpp"

namespace zonetool::t10::converter::sat::vectorfield
{
	void dump(VectorField* asset)
	{
		target::VectorField result;
		copy_field(result, *asset);
		std::ranges::fill(std::span(result.unknown3C).last<4>(), '\0');
		dump_target<target::vector_field>(target::ASSET_TYPE_VECTORFIELD, &result);
	}
}
