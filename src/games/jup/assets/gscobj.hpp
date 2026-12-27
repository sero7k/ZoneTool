#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class gsc_obj : public walked_asset<gsc_obj, GscObj, ASSET_TYPE_GSCOBJ>
	{
	public:
		static constexpr auto folder = "gscobj";
		static constexpr auto extension = ".gscobjb";

		template <typename Walk>
		static void walk(Walk walk, GscObj& asset);

		static GscObj* parse_compiled(const std::string& name, zone_memory* mem);
		static void dump(GscObj* asset);
	};

	extern template class walked_asset<gsc_obj, GscObj, ASSET_TYPE_GSCOBJ>;
}
