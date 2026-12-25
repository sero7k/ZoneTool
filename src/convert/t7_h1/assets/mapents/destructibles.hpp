#pragma once

#include "../../include.hpp"

#include <t7_iw7/map_entities.hpp>

namespace zonetool::t7::converter::h1::mapents::destructibles
{
	constexpr auto target_name = "t7_destructible"; // the stock script owns "destructible"
	constexpr auto part_name = "t7_destructible_part";

	using vec3 = std::array<float, 3>;
	using matrix = std::array<vec3, 3>;

	struct placement
	{
		vec3 origin{};
		matrix axis{{{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
	};

	struct piece_bones
	{
		std::set<std::string> first;
		std::set<std::string> damaged;
		std::set<std::string> last;
	};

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

	const DestructibleDef* find_def(const iw7::map_entities::entity& ent);
	const destructible* find(const iw7::map_entities::entity& ent);
	std::vector<iw7::map_entities::entity> make_parts(const destructible& object, const iw7::map_entities::entity& ent);
	std::vector<const destructible*> used(); // by the entities so far
	std::map<std::string, std::set<int>> get_bone_stages(const XModel* model); // empty: no damage states
	void clear();
}
