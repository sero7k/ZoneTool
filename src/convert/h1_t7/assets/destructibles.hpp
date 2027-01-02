#pragma once
#include "mapents/entities.hpp"

namespace zonetool::h1::converter::t7::destructibles // cars and props of MWR that bullets and explosions break
{
	constexpr auto targetname = "destructible"; // found by _destructible.gsc
	constexpr auto damage_event = "mwr_car_damage";
	constexpr auto explosion_event = "mwr_car_explosion";

	struct blast
	{
		std::uint32_t radius;
		std::uint32_t most_damage;
		std::uint32_t least_damage;
	};

	struct converted
	{
		std::string definition;
		std::string model;
		blast explosion;
	};

	struct stage_sound
	{
		std::string alias;
		bool looping;
	};

	bool can_be_destroyed(const ScriptableDef* def);
	const converted* convert(const ScriptableDef* def); // null: it stays a model
	std::vector<stage_sound> find_sounds(const map_source& map);
	std::string make_script(const map_source& map); // one blast for each definition
}
