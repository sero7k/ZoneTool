#pragma once

#include "../effects.hpp"

namespace zonetool::t7::converter::h1::effects
{
	struct element_context
	{
		const FxEffectDef* effect;
		const FxElemDef* elem;
		int index;
		float light_scale; // hdrLightingFrac of the lit sprites
		float light_level; // 0 when the effect has no place
		effect_variant variant;
		int max_copies; // of an element that spawns several at a time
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
	bool is_always_there(const FxElemDef* elem); // a looping element that spawns again before it dies
	bool is_played(const FxElemDef* elem, const effect_variant& variant);
	effect_variant whole_size(const effect_variant& variant);
	effect_variant child_variant(const FxElemDef* elem, const effect_variant& variant); // of the emitted and the attached effect
	bool is_sprite(FxElemType type);
	int extended_size(const target::FxElemDef& elem);
}
