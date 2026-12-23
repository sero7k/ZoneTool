#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::glass
	{
		std::vector<const Material*> materials(const GfxWorld* world);
		void dump(const GfxWorld* world, const std::string& name);
	}
}
