#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class behavior_tree : public walked_asset<behavior_tree, BehaviorTree, ASSET_TYPE_BEHAVIOR_TREE>
	{
	public:
		static constexpr auto folder = "behaviortree";
		static constexpr auto extension = ".behaviortreeb";

		template <typename Walk>
		static void walk(Walk walk, BehaviorTree& asset);
	};

	class behavior_sequencer : public walked_asset<behavior_sequencer, BehaviorSequencer, ASSET_TYPE_BEHAVIORSEQUENCER>
	{
	public:
		static constexpr auto folder = "behaviorsequencer";
		static constexpr auto extension = ".behaviorsequencerb";

		template <typename Walk>
		static void walk(Walk walk, BehaviorSequencer& asset);
	};

	class ai_event_list : public walked_asset<ai_event_list, AIEventList, ASSET_TYPE_AI_EVENTLIST>
	{
	public:
		static constexpr auto folder = "aieventlist";
		static constexpr auto extension = ".aieventlistb";

		template <typename Walk>
		static void walk(Walk walk, AIEventList& asset);
	};

	extern template class walked_asset<ai_event_list, AIEventList, ASSET_TYPE_AI_EVENTLIST>;
	extern template class walked_asset<behavior_sequencer, BehaviorSequencer, ASSET_TYPE_BEHAVIORSEQUENCER>;
	extern template class walked_asset<behavior_tree, BehaviorTree, ASSET_TYPE_BEHAVIOR_TREE>;
}
