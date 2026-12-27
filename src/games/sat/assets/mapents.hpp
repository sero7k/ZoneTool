#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void walk_map_triggers(Walk walk, MapTriggers& triggers)
	{
		if (const auto models = walk.array(triggers.models, triggers.count, 7))
		{
			for (auto i = 0u; i < triggers.count; i++)
			{
				walk.asset(ASSET_TYPE_PHYSICSASSET, models[i].physicsAsset);
			}
		}

		walk.array(triggers.hulls, triggers.hullCount, 3);
		walk.array(triggers.slabs, triggers.slabCount, 3);
		walk.array(triggers.windings, triggers.windingCount, 3);
		walk.array(triggers.windingPoints, triggers.windingPointCount, 3);
	}

	class map_fx_objects : public walked_asset<map_fx_objects, MapFxObjects, ASSET_TYPE_MAP_FX_OBJECTS>
	{
	public:
		static constexpr auto folder = "mapfxobjects";
		static constexpr auto extension = ".mapfxobjectsb";

		template <typename Walk>
		static void walk(Walk walk, MapFxObjects& asset);
	};

	class map_game_objects : public walked_asset<map_game_objects, MapGameObjects, ASSET_TYPE_MAP_GAME_OBJECTS>
	{
	public:
		static constexpr auto folder = "mapgameobjects";
		static constexpr auto extension = ".mapgameobjectsb";

		template <typename Walk>
		static void walk(Walk walk, MapGameObjects& asset);
	};

	extern template class walked_asset<map_fx_objects, MapFxObjects, ASSET_TYPE_MAP_FX_OBJECTS>;
	extern template class walked_asset<map_game_objects, MapGameObjects, ASSET_TYPE_MAP_GAME_OBJECTS>;

	class map_ents : public walked_asset<map_ents, MapEnts, ASSET_TYPE_MAP_ENTS>
	{
	public:
		static constexpr auto folder = "mapents";
		static constexpr auto extension = ".mapentsb";

		template <typename Walk>
		static void walk(Walk walk, MapEnts& asset);
	};

	class map_ents_tr_zone : public walked_asset<map_ents_tr_zone, MapEntsTrZone, ASSET_TYPE_MAP_ENTS_TRZONE>
	{
	public:
		static constexpr auto folder = "mapentstrzone";
		static constexpr auto extension = ".mapentstrzoneb";

		template <typename Walk>
		static void walk(Walk walk, MapEntsTrZone& asset);
	};

	extern template class walked_asset<map_ents, MapEnts, ASSET_TYPE_MAP_ENTS>;
	extern template class walked_asset<map_ents_tr_zone, MapEntsTrZone, ASSET_TYPE_MAP_ENTS_TRZONE>;
}
