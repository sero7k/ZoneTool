#pragma once

namespace zonetool::iw7::converter::h1::material
{
	using load_bits = std::array<std::uint32_t, 6>;

	struct state_table
	{
		std::array<std::uint8_t, zonetool::h1::TECHNIQUE_COUNT> entries;
		std::vector<load_bits> states;

		const load_bits* find(std::int32_t h1_slot) const;
	};

	load_bits default_state();
	bool is_solid(const load_bits& state);
	bool is_free_decal(const Material* asset);
	state_table convert_states(const Material* asset, const zonetool::h1::MaterialTechniqueSet* techset);
	void dump_statebits_map(const std::string& techset, const std::string& material, const std::vector<load_bits>& states);
}
