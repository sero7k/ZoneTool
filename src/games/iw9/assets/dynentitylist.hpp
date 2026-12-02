#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class dyn_entity_list : public walked_asset<dyn_entity_list, DynEntityList, ASSET_TYPE_DYN_ENTITY_LIST>
	{
	public:
		static constexpr auto folder = "dynentitylist";
		static constexpr auto extension = ".dynentitylistb";

		template <typename Walk>
		static void walk(Walk walk, DynEntityList& asset);
	};

	extern template class walked_asset<dyn_entity_list, DynEntityList, ASSET_TYPE_DYN_ENTITY_LIST>;
}
