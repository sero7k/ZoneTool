#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::gfxworld
{
	struct placed_model
	{
		const XModel* model;
		unsigned int source_instance;
		vec3_t origin;
		vec3_t axis[3];
		float scale;
	};

	struct world_build
	{
		const map_source& source;
		target::GfxWorld* world;
		utils::memory::allocator& allocator;
		std::vector<unsigned int> surface_source; // T7 surface of each H1 surface
		std::vector<placed_model> models; // one for each H1 static model
	};

	void dump(const map_source& source);
}
