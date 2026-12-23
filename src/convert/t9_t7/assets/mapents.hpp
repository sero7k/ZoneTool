#pragma once

#include "fx.hpp"
#include "glasses.hpp"
#include "navmesh.hpp"

namespace zonetool::t9::converter::t7::clipmap
{
	class ground_query;
}

namespace zonetool::t9::converter::t7::mapents
{
	struct minimap_frame
	{
		float mins[2];
		float maxs[2];
		float north_yaw;
	};

	struct brush_entity
	{
		std::uint64_t group;
		const ClipMapMesh* mesh;
		std::uint32_t brush_model;
	};

	struct placed_vehicle
	{
		std::string assembly;
		std::string preset;
		std::string locale_slot;
		std::array<float, 3> origin;
		std::array<float, 3> angles;
		float scale;
	};

	struct placed_brush
	{
		std::uint32_t model;
		std::array<float, 3> origin;
		std::array<float, 3> angles;
	};

	struct placed_scene
	{
		std::string bundle;
		std::array<float, 3> origin;
		std::array<float, 3> angles;
		float scale;
	};

	struct rope_anchor
	{
		std::string prefab;
		int number;
		std::array<float, 3> origin;
		float width;
		float length_scale;
	};

	struct placed_cable
	{
		std::array<float, 3> start;
		std::array<float, 3> end;
		float width;
		float length_scale;
	};

	std::optional<minimap_frame> find_minimap_frame(const EntityList* entities);
	std::vector<placed_vehicle> find_destructible_vehicles(const EntityList* entities);
	std::vector<placed_brush> find_static_brushes(const EntityList* entities);
	std::vector<placed_scene> find_scenes(const EntityList* entities);
	std::vector<placed_cable> find_cables(const EntityList* entities);
	std::map<std::string, bool> find_script_sounds(const EntityList* entities);
	std::vector<brush_entity> find_brush_entities(const EntityList* entities, const ClipMap* clip_map, std::uint32_t first_brush_model, const std::string& map_name);
	void dump(const EntityList* entities, const TriggerList* triggers, const clipmap::ground_query* ground, const std::vector<glasses::pane>& panes,
		const std::vector<brush_entity>& brush_entities, const std::vector<fx::placed_effect>& effects, const std::vector<navmesh::jump>& jumps,
		const std::set<std::string>& animated_scenes, const std::string& map_name);
}
