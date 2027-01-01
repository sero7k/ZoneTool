#pragma once
#include "mapents.hpp"

namespace zonetool::t9::converter::t7::scene_props
{
	const XModel* find_model(const ScriptBundleObject& object);
	struct event_script
	{
		std::vector<std::string> bundles;
		std::string rumble;
		std::vector<float> rumble_seconds;
	};

	bool is_drawn(const XModel* model);
	bool dump_object(const ScriptBundleObject& object, bool waits);
	bool is_animated(const mapents::placed_scene& scene);
	std::set<std::string> dump(const EntityList* entities);
	std::vector<std::string> find_sounds();
	event_script find_event_script();
}
