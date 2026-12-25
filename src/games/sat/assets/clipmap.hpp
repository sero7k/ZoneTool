#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class clip_map : public walked_asset<clip_map, clipMap_t, ASSET_TYPE_CLIPMAP>
	{
	public:
		static constexpr auto folder = "clipmap";
		static constexpr auto extension = ".clipmapb";

		void init(const std::string& name, zone_memory* mem) override;

		template <typename Walk>
		static void walk(Walk walk, clipMap_t& asset);
	};

	extern template class walked_asset<clip_map, clipMap_t, ASSET_TYPE_CLIPMAP>;
}
