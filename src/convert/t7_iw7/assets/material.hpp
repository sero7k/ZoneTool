#pragma once

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace material
		{
			std::string get_converted_name(Material* asset);
			void dump(Material* asset, bool preserve_baked = false);

			std::string model_material_name(const std::string& bo3_name);

			void set_shared(const std::string& name, const std::string& shared);
		}
	}
}
