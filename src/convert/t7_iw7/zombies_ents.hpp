#pragma once

#include "map_entities.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::zombies_ents
	{
		using position = std::array<float, 3>;

		struct scriptable_size
		{
			const char* def;
			unsigned int server_parts;
			unsigned int client_parts;
			unsigned int server_events;
			unsigned int client_events;
			std::uint64_t memory;
		};

		struct scriptable
		{
			const scriptable_size* size;
			std::string targetname;
			std::string debug_name;
			position origin{};
			position angles{};
		};

		struct window
		{
			position origin{};
			float yaw = 0.0f;
			std::string id;
		};

		struct zone_volume
		{
			std::string name;
			std::string zone;
		};

		struct zone_link
		{
			std::string from;
			std::string to;
			std::string flag;
		};

		struct perk
		{
			const char* bo3;
			const char* iw7;
		};

		struct wall_gun
		{
			const char* bo3;
			const char* iw7;
		};

		constexpr float use_trigger_half_size = 40.0f;

		position vec3(const std::string* text);
		position offset(const position& origin, float yaw, const position& local);

		std::vector<zone_volume> zone_volumes(const std::vector<map_entities::entity>& ents);
		std::vector<window> windows(const std::vector<map_entities::entity>& ents);
		std::vector<zone_link> zone_links(const std::vector<map_entities::entity>& ents, const std::string& t7_map);
		std::vector<const XModel*> models(const std::vector<map_entities::entity>& ents);
		std::vector<map_entities::entity> use_triggers(const std::vector<map_entities::entity>& ents, std::size_t trigger_model);

		std::vector<scriptable> convert(std::vector<map_entities::entity>& ents, const std::string& t7_map);
	}
}
