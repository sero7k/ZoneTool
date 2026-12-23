#pragma once
#include "mapents.hpp"

namespace zonetool::t9::converter::t7::scene_props
{
	const XModel* find_model(const ScriptBundleObject& object);
	const XAnim* find_animation(const ScriptBundleObject& object, const XModel* model);
	std::set<std::string> dump(const EntityList* entities);
}
