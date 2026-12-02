#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class xcam : public walked_asset<xcam, XCam, ASSET_TYPE_XCAM>
	{
	public:
		static constexpr auto folder = "xcam";
		static constexpr auto extension = ".xcamb";

		template <typename Walk>
		static void walk(Walk walk, XCam& asset);
	};

	class execution_def : public walked_asset<execution_def, ExecutionDef, ASSET_TYPE_EXECUTION>
	{
	public:
		static constexpr auto folder = "executiondef";
		static constexpr auto extension = ".executiondefb";

		template <typename Walk>
		static void walk(Walk walk, ExecutionDef& asset);
	};

	extern template class walked_asset<xcam, XCam, ASSET_TYPE_XCAM>;
	extern template class walked_asset<execution_def, ExecutionDef, ASSET_TYPE_EXECUTION>;
}
