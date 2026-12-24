#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::effects
{
	struct element_context
	{
		const FxEffectDef* effect;
		const FxElemDef* elem;
		int index;
		float light_scale; // hdrLightingFrac of the lit sprites
		float light_level; // 0 when the effect has no place
		utils::memory::allocator& allocator;
	};

	template <typename T>
	T* name_reference(const std::string& name, utils::memory::allocator& allocator)
	{
		if (name.empty())
		{
			return nullptr;
		}

		const auto reference = allocator.allocate<T>();
		reference->name = allocator.duplicate_string(name);
		return reference;
	}

	std::vector<target::FxElemDef> convert_element(const element_context& context, bool looping);
	bool is_sprite(FxElemType type);
	int extended_size(const target::FxElemDef& elem);
}
