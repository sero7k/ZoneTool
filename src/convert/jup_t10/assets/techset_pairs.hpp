#pragma once

namespace zonetool::jup::converter::t10::techset_pairs
{
	struct effect_pair
	{
		std::uint64_t jup;
		std::uint64_t t10;
		std::uint32_t global_flags;
		std::array<std::uint32_t, 7> buffer_layout;
	};

	struct surface_pair
	{
		std::uint64_t jup;
		std::uint64_t t10;
	};

	bool is_missing_in_t10(std::uint64_t jup_material);
	const effect_pair* find_effect(std::uint64_t jup_techset);
	std::optional<std::uint64_t> find_surface(std::uint64_t jup_techset);
}
