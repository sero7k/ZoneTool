#pragma once

#include "fx.hpp"
#include "glasses.hpp"
#include "navmesh.hpp"

namespace zonetool::t9::converter::t7::clipmap
{
	class ground_query;
}

namespace zonetool::t9::converter::t7::reference_map
{
	struct converted_map;
}

namespace zonetool::t9::converter::t7::mapents
{
	using entity = std::vector<std::pair<std::string, std::string>>;

	struct trigger
	{
		entity keys;
		std::vector<zonetool::t7::TriggerHull> hulls;
		std::vector<zonetool::t7::TriggerSlab> slabs;
	};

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
		std::string env_slot;
		std::array<float, 3> origin;
		std::array<float, 3> angles;
		float scale;
	};

	struct destructible_prop
	{
		std::size_t entity;
		std::string model;
		std::string definition;
		std::string group;
		std::array<float, 3> origin;
		std::array<float, 3> angles;
		float scale;
		std::vector<std::size_t> clips;
	};

	struct placed_brush
	{
		std::uint32_t model;
		std::array<float, 3> origin;
		std::array<float, 3> angles;
		std::string targetname;
		bool is_zone_edge; // line around a flag or a hardpoint
	};

	struct placed_scene
	{
		std::string bundle;
		std::array<float, 3> origin;
		std::array<float, 3> angles;
		float scale;
		bool plays;
		bool waits; // stays in its first shot
	};

	struct rope_anchor
	{
		std::string prefab;
		int number;
		std::array<float, 3> origin;
		float width;
		float length_scale;
		float length; // 0: not given
	};

	struct zip_line
	{
		std::array<float, 3> start;
		std::array<float, 3> end;
		float radius; // of the use trigger
		float height;
		std::string modes; // empty: all
	};

	struct placed_cable
	{
		std::array<float, 3> start;
		std::array<float, 3> end;
		float width;
		float length_scale;
	};

	std::string_view find_value(const entity& entity, std::string_view key);
	void set_value(entity& entity, const std::string& key, const std::string& value);
	std::array<float, 3> parse_origin(std::string_view text);
	std::vector<entity> find_objectives(const EntityList* entities, const TriggerList* triggers);
	std::optional<std::array<float, 2>> find_spawn_heights(const EntityList* entities);
	std::optional<minimap_frame> find_minimap_frame(const EntityList* entities);
	std::string find_lut_name(const EntityList* entities);
	std::vector<entity> find_models(const EntityList* entities);
	std::vector<placed_vehicle> find_destructible_vehicles(const EntityList* entities);
	std::map<std::string, std::array<float, 3>> find_bone_turns(const EntityList* entities, const float* origin);
	std::vector<destructible_prop> find_destructible_props(const EntityList* entities);
	std::vector<placed_brush> find_static_brushes(const EntityList* entities, bool of_modes = false);
	std::vector<placed_scene> find_scenes(const EntityList* entities);
	std::vector<entity> find_vehicle_nodes(const EntityList* entities);
	entity find_named_entity(const EntityList* entities, std::string_view target_name);
	std::vector<zip_line> find_zip_lines(const EntityList* entities);
	std::vector<placed_cable> find_cables(const EntityList* entities);
	std::map<std::string, int> find_flag_rings(const TriggerList* triggers);
	std::set<std::string> find_room_names(const TriggerList* triggers);
	std::map<std::string, bool> find_script_sounds(const EntityList* entities, const TriggerList* triggers);
	std::vector<brush_entity> find_brush_entities(const EntityList* entities, const ClipMap* clip_map, std::uint32_t first_brush_model, const std::string& map_name);
	void dump(const EntityList* entities, const TriggerList* triggers, const clipmap::ground_query* ground, const std::vector<glasses::pane>& panes,
		const std::vector<brush_entity>& brush_entities, const std::vector<fx::placed_effect>& effects, const std::vector<navmesh::jump>& jumps,
		const std::set<std::string>& animated_scenes, const reference_map::converted_map* reference, const std::string& sun_flare, const std::string& map_name);
}
