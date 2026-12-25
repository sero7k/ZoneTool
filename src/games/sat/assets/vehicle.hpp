#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class vehicle : public walked_asset<vehicle, VehicleDef, ASSET_TYPE_VEHICLE>
	{
	public:
		static constexpr auto folder = "vehicle";
		static constexpr auto extension = ".vehicleb";

		template <typename Walk>
		static void walk(Walk walk, VehicleDef& asset);
	};

	class vehicle_tunables : public walked_asset<vehicle_tunables, VehicleTunables, ASSET_TYPE_VEHICLETUNABLES>
	{
	public:
		static constexpr auto folder = "vehicletunables";
		static constexpr auto extension = ".vehicletunablesb";

		template <typename Walk>
		static void walk(Walk walk, VehicleTunables& asset);
	};

	class vehicle_trick : public walked_asset<vehicle_trick, VehicleTrick, ASSET_TYPE_VEHICLETRICK>
	{
	public:
		static constexpr auto folder = "vehicletrick";
		static constexpr auto extension = ".vehicletrickb";

		template <typename Walk>
		static void walk(Walk walk, VehicleTrick& asset);
	};

	class skeleton_constraints : public walked_asset<skeleton_constraints, SkeletonConstraints, ASSET_TYPE_SKELETONCONSTRAINTS>
	{
	public:
		static constexpr auto folder = "skeletonconstraints";
		static constexpr auto extension = ".skeletonconstraintsb";

		template <typename Walk>
		static void walk(Walk walk, SkeletonConstraints& asset);
	};

	class trigger_effect : public walked_asset<trigger_effect, TriggerEffect, ASSET_TYPE_TRIGGEREFFECT>
	{
	public:
		static constexpr auto folder = "triggereffect";
		static constexpr auto extension = ".triggereffectb";

		template <typename Walk>
		static void walk(Walk walk, TriggerEffect& asset);
	};

	extern template class walked_asset<vehicle, VehicleDef, ASSET_TYPE_VEHICLE>;
	extern template class walked_asset<vehicle_tunables, VehicleTunables, ASSET_TYPE_VEHICLETUNABLES>;
	extern template class walked_asset<vehicle_trick, VehicleTrick, ASSET_TYPE_VEHICLETRICK>;
	extern template class walked_asset<skeleton_constraints, SkeletonConstraints, ASSET_TYPE_SKELETONCONSTRAINTS>;
	extern template class walked_asset<trigger_effect, TriggerEffect, ASSET_TYPE_TRIGGEREFFECT>;
}
