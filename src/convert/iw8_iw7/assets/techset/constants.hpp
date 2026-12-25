#pragma once

#include "stage.hpp"

namespace zonetool::iw8::converter::iw7::techset::native
{
	void replace_known_constants(shader_stage& stage);
	void convert_scene_constants(shader_stage& stage, std::optional<std::uint32_t> position_input);
}
