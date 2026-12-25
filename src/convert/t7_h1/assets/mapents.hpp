#pragma once

#include "../include.hpp"

#include <t7_iw7/map_entities.hpp>

namespace zonetool::t7::converter::h1::mapents
{
	using entity = iw7::map_entities::entity;

	std::vector<entity> read_source(const map_source& source); // of BO3
	const std::vector<entity>& get_entities(const map_source& source); // of H1, built once
	std::string entity_text(const map_source& source);
	void dump(const map_source& source);
	void clear();
}
