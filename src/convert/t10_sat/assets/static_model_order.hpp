#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::static_model_order
{
	struct order
	{
		std::vector<unsigned int> source_collections;
		std::vector<unsigned int> target_collections;
		std::vector<unsigned int> source_instances;
		std::vector<unsigned int> target_instances;
		std::vector<target::StaticModelKind> kinds;
		unsigned int splined_instances{};
		unsigned int moving_instances{};
	};

	unsigned short get_moving_instance(const GfxWorldStaticModelIndirection& indirection);

	const GfxWorldData* find_world();
	const order& get(const GfxWorldData* world);

	unsigned int target_collection(const order& order, unsigned int collection);
	unsigned int target_instance(const order& order, unsigned int instance);
}
