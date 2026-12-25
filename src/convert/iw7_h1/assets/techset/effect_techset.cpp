#include <std_include.hpp>

#include "../../include.hpp"
#include "effect_techset.hpp"
#include "slots.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		std::int32_t find_first_slot(const MaterialTechniqueSet* asset, const std::initializer_list<std::int32_t> slots)
		{
			const auto slot = std::ranges::find_if(slots, [&](const std::int32_t entry)
			{
				return find_technique(asset, entry) != nullptr;
			});

			return slot == slots.end() ? -1 : *slot;
		}
	}

	std::string_view get_type_name(const MaterialTechniqueSet* asset)
	{
		std::string_view name(asset->name);
		if (name.starts_with("iw8_"))
		{
			name.remove_prefix(name.starts_with("iw8_t") ? 5 : 4);
		}

		return name;
	}

	effect_type get_effect_type(const MaterialTechniqueSet* asset)
	{
		const auto name = get_type_name(asset);
		if (name.starts_with("particle_cloud"))
		{
			return effect_type::cloud;
		}

		const auto prefix = name.substr(0, name.find('_'));
		return prefix == "eq" || prefix == "el" || prefix == "ev" || prefix == "elc" || prefix == "elcq" ? effect_type::sprite : effect_type::none;
	}

	std::int32_t find_effect_slot(const MaterialTechniqueSet* asset, const std::int32_t h1_slot)
	{
		switch (h1_slot)
		{
		case target::TECHNIQUE_UNLIT:
			return find_first_slot(asset, {TECHNIQUE_UNLIT});
		case target::TECHNIQUE_EMISSIVE:
		case target::TECHNIQUE_EMISSIVE_DFOG:
		case target::TECHNIQUE_EMISSIVE_SHADOW:
		case target::TECHNIQUE_EMISSIVE_SHADOW_DFOG:
			return find_first_slot(asset, {TECHNIQUE_EMISSIVE, TECHNIQUE_UNLIT});
		default:
			return -1;
		}
	}

	target::MaterialVertexDeclaration* make_effect_decl(utils::memory::allocator& allocator)
	{
		const auto streams = std::to_array<target::MaterialStreamRouting>(
		{
			{target::STREAM_SRC_POSITION, target::STREAM_DST_POSITION, 0xF},
			{target::STREAM_SRC_COLOR, target::STREAM_DST_COLOR_0, 0xF},
			{target::STREAM_SRC_TEXCOORD_0, target::STREAM_DST_TEXCOORD_0, 0x3},
			{target::STREAM_SRC_NORMAL, target::STREAM_DST_NORMAL, 0x7},
			{target::STREAM_SRC_TANGENT, target::STREAM_DST_TEXCOORD_1, 0x7},
		});

		auto* decl = allocator.allocate<target::MaterialVertexDeclaration>();
		decl->name = allocator.duplicate_string(::game::add_source_postfix("pp.fcc0.ft0t0.3nn.7tt1.7", ::game::iw7));
		decl->streamCount = static_cast<unsigned char>(streams.size());
		std::ranges::copy(streams, decl->routing.data);
		return decl;
	}
}
