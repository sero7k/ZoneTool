#pragma once

#include "../../include.hpp"

#include <t7_iw7/map_entities.hpp>

namespace zonetool::t7::converter::h1::mapents::destructibles
{
	constexpr auto target_name = "t7_destructible"; // the stock script owns "destructible"
	constexpr auto part_name = "t7_destructible_part";

	struct destructible
	{
		const DestructibleDef* def;
		const XModel* model;
		std::vector<const XSubmodel*> parts; // drawn from the start
		std::vector<const XSubmodel*> damaged; // hold the damage states
		std::vector<const XSubmodel*> dead;
		std::set<std::string> bones; // of the model and the damage states
		std::set<std::string> hidden; // at the start
	};

	const destructible* find(const iw7::map_entities::entity& ent);
	std::vector<iw7::map_entities::entity> make_parts(const destructible& object, const iw7::map_entities::entity& ent);
	std::vector<const destructible*> used(); // by the entities so far
}
