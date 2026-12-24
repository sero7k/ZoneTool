#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::static_models
{
	bool is_alpha_test(const Material* material);
	void convert(const GfxWorldData* world, target::GfxWorldStaticModels& result, utils::memory::allocator& allocator);
}
