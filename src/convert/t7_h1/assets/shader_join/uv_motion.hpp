#pragma once

namespace zonetool::t7::converter::h1::shader_join
{
	struct uv_motion
	{
		std::map<std::string, std::uint32_t> constants; // byte offsets in the material constants
		std::uint32_t time_slot = 0;
		std::uint32_t time_row = 0;
	};

	std::string add_uv_motion(const std::string& program, const uv_motion& motion); // moves TEXCOORD0 like the vertex shaders 4d68731a54 and 2205712f93
}
