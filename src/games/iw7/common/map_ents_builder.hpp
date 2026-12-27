#pragma once

#include <array>
#include <string>
#include <vector>

#include "clip_collision.hpp"
#include "navpower_builder.hpp"

namespace zonetool::iw7
{
	namespace map_ents_builder
	{
		PhysicsAsset* generate_physics_asset(const char* name, const char* body_name, utils::memory::allocator& allocator,
			std::uint32_t body_quality_crc = 0x7923E35Cu); // PBQ_Dynamic
		std::string fix_entity_model_references(const std::string& source, const std::vector<clip_collision::bounds>& cmodel_bounds,
			const MapTriggers& triggers);
		std::string add_default_entities(const std::string& source, const clip_collision::bounds* world);
		std::string make_spawn_list(const std::string& source, SpawnPointRecordList& list, utils::memory::allocator& allocator);
		std::string convert_entity_keys(const std::string& source);
		void audit_trigger_references(const char* entity_string, int character_count, unsigned int model_count);
		std::vector<std::array<float, 3>> find_spawn_origins(const std::string& source);

		void build_world_shape(clip_collision::world_collision world, clipMap_t* clip, utils::memory::allocator& allocator,
			std::vector<havok::builder::shape_tag>& world_tags);
		std::vector<unsigned short> build_entity_shapes(MapEnts* ents, const clip_collision::source& clip,
			const std::vector<havok::builder::shape_tag>& world_tags, utils::memory::allocator& allocator);
		void build_cmodels(MapEnts* ents, const clip_collision::source& clip, const cplane_s* planes, int plane_count,
			const std::vector<unsigned short>& cmodel_shape_index, utils::memory::allocator& allocator);

		void dump_navmesh(const char* name, const std::vector<navpower::builder::triangle>& floors,
			const std::vector<std::array<float, 3>>& spawn_origins);
	}
}
