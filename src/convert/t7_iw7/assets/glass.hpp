#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::glass
	{
		std::vector<const Material*> materials(const Glasses* asset);
		void dump(const Glasses* asset, const std::string& name);
	}
}
