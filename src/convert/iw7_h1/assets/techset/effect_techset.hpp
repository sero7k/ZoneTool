#pragma once

namespace zonetool::iw7::converter::h1::techset::native
{
	enum class effect_type
	{
		none,
		sprite,
		cloud,
	};

	std::string_view get_type_name(const MaterialTechniqueSet* asset);
	effect_type get_effect_type(const MaterialTechniqueSet* asset);
	std::int32_t find_effect_slot(const MaterialTechniqueSet* asset, std::int32_t h1_slot);
	zonetool::h1::MaterialVertexDeclaration* make_effect_decl(utils::memory::allocator& allocator);
}
