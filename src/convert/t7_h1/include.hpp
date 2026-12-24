#pragma once

#include <t7_iw7/include.hpp>
#include <h1/h1.hpp>

namespace zonetool::t7::converter::h1
{
	namespace target = zonetool::h1;

	struct map_source
	{
		std::string zone;
		std::string map;
		const GfxWorld* gfx_world{};
		const ComWorld* com_world{};
		const clipMap_t* clip_map{};
		const GameWorld* game_world{};
		const MapEnts* map_ents{};
		const NavMeshData* navmesh{};
		const Glasses* glasses{};
		std::vector<const XModel*> models;
		std::vector<const XAnimParts*> anims;
		std::vector<const FxEffectDef*> effects;
		std::vector<const Material*> materials;
		std::vector<std::pair<std::int32_t, const void*>> others;
	};

	std::string bsp_name(const map_source& source);
	void add_csv_row(std::string_view type, std::string_view name, bool referenced = false);
	bool has_module(std::string_view name); // -direct <name>+<name>, every module without the flag
}
