#pragma once

#include "lit_pixel.hpp"
#include "native.hpp"
#include "slots.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	struct convert_options
	{
		usage target_usage;
		bool sprite;
		bool shader_fog;
		bool shadow_only;
		bool dual_source;
		bool refracts;
		std::optional<alpha_test> test;
		std::optional<light_type> light;
		std::optional<velocity_type> velocity;
	};

	struct built_techset
	{
		zonetool::h1::MaterialTechniqueSet* asset;
		bool dumped;
	};

	struct conversion_state
	{
		utils::memory::allocator allocator;
		std::unordered_map<std::string, built_techset> techsets;
		std::unordered_set<std::string> supported;
		std::unordered_map<std::string, zonetool::h1::MaterialTechnique*> techniques;
		std::unordered_map<std::string, void*> shaders;
		std::unordered_map<std::string, std::string> failures;
		std::unordered_map<std::string, std::string> light_failures;
		std::unordered_map<std::string, bool> reactive;
		std::unordered_set<std::string> dumped_shaders;
	};
}
