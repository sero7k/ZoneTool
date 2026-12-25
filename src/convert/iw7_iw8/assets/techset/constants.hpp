#pragma once

#include "stage.hpp"

namespace zonetool::iw7::converter::iw8::techset::native
{
	void convert_constants(shader_stage& stage, bool fogged, std::optional<std::uint32_t> atmosphere = {});
}
