#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class vehicle : public walked_asset<vehicle, VehicleDef, ASSET_TYPE_VEHICLE>
	{
	public:
		static constexpr auto folder = "vehicle";
		static constexpr auto extension = ".vehicleb";

		template <typename Walk>
		static void walk(Walk walk, VehicleDef& asset);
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

	extern template class walked_asset<vehicle, VehicleDef, ASSET_TYPE_VEHICLE>;
	extern template class walked_asset<vehicle_trick, VehicleTrick, ASSET_TYPE_VEHICLETRICK>;
	extern template class walked_asset<skeleton_constraints, SkeletonConstraints, ASSET_TYPE_SKELETONCONSTRAINTS>;
}
