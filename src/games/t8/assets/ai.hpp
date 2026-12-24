#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class aim_table
	{
	public:
		static void read(zone_reader& reader, AimTable* asset);
	};

	class ai_type
	{
	public:
		static void read(zone_reader& reader, AIType* asset);
	};

	class anim_mapping_table
	{
	public:
		static void read(zone_reader& reader, AnimMappingTable* asset);
	};

	class anim_selector_table
	{
	public:
		static void read(zone_reader& reader, AnimSelectorTable* asset);
	};

	class anim_state_machine
	{
	public:
		static void read(zone_reader& reader, AnimStateMachine* asset);
	};

	class behavior_state_machine
	{
	public:
		static void read(zone_reader& reader, BehaviorStateMachine* asset);
	};

	class behavior_tree
	{
	public:
		static void read(zone_reader& reader, BehaviorTree* asset);
	};

	class character
	{
	public:
		static void read(zone_reader& reader, Character* asset);
	};

	class shoot_table
	{
	public:
		static void read(zone_reader& reader, ShootTable* asset);
	};

	class tactical_query
	{
	public:
		static void read(zone_reader& reader, TacticalQuery* asset);
	};

	class xmodel_alias
	{
	public:
		static void read(zone_reader& reader, XModelAlias* asset);
	};
}
