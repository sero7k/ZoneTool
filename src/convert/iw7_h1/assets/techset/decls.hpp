#pragma once

#include "native.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	enum class lighting_stream
	{
		none,
		lightmap_unwrap,
		world_lightmap,
	};

	struct converted_decl
	{
		zonetool::h1::MaterialVertexDeclaration* decl;
		bool self_visibility;
		bool probe_tuple;
	};

	converted_decl convert_decl(const MaterialVertexDeclaration* decl, lighting_stream lighting, utils::memory::allocator& allocator);
}
