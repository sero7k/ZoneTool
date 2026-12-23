#pragma once
#include "mapents.hpp"

namespace zonetool::t9::converter::t7::scene_props
{
	const XModel* find_model(const ScriptBundleObject& object);
	const XAnim* find_animation(const ScriptBundleObject& object, const XModel* model);
	bool dump_object(const ScriptBundleObject& object);
	std::set<std::string> dump(const EntityList* entities);
}
