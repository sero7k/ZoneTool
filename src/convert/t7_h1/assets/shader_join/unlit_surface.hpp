#pragma once

namespace zonetool::t7::converter::h1::shader_join
{
	enum class unlit_blend
	{
		opaque,
		premultiplied,
		alpha,
		additive,
		additive_alpha,
	};

	std::string make_unlit_surface(const std::string& program, unlit_blend blend); // targets of a forward surface that only glows
}
