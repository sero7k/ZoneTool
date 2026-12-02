#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class behavior_tree : public walked_asset<behavior_tree, BehaviorTree, ASSET_TYPE_BEHAVIOR_TREE>
	{
	public:
		static constexpr auto folder = "behaviortree";
		static constexpr auto extension = ".behaviortreeb";

		template <typename Walk>
		static void walk(Walk walk, BehaviorTree& asset);
	};

	extern template class walked_asset<behavior_tree, BehaviorTree, ASSET_TYPE_BEHAVIOR_TREE>;
}
