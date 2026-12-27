#pragma once
#include "mapents.hpp"
#include "xmodel.hpp"

namespace zonetool::t9::converter::t7::destructibles
{
	struct source_destructible
	{
		const XModel* model;
		const DestructibleDef* definition;
		float scale;
		const XModel* painted_wreck;
		std::vector<xmodel::attached_model> plates;
	};

	struct converted_destructible
	{
		std::string model;
		std::string definition;
	};

	struct stage_sound
	{
		XHash name;
		bool looping;
	};

	bool dump(const mapents::placed_vehicle& vehicle);
	const converted_destructible* convert_prop(const mapents::destructible_prop& prop);
	std::vector<mapents::entity> make_entities(const EntityList* entities);
	std::vector<stage_sound> find_sounds(const EntityList* entities);
}
