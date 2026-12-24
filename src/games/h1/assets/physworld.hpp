#pragma once
#include "../h1.hpp"

namespace zonetool::h1
{
	struct triangle_t
	{
		int verts[3];
		int material;
	};

	struct world_triangle
	{
		std::array<std::array<float, 3>, 3> verts;
		int material;
	};

	struct position_hash
	{
		std::size_t operator()(const std::array<int, 3>& position) const
		{
			return (static_cast<std::size_t>(position[0]) * 73856093) ^ (static_cast<std::size_t>(position[1]) * 19349663)
				^ (static_cast<std::size_t>(position[2]) * 83492791);
		}
	};

	class phys_world : public asset_interface
	{
	private:
		std::string name_;
		PhysWorld* asset_ = nullptr;

		std::vector<std::pair<scr_string_t*, const char*>> script_strings;
		void add_script_string(scr_string_t* ptr, const char* str);
		const char* get_script_string(scr_string_t* ptr);

	public:
		PhysWorld* parse(const std::string& name, zone_memory* mem);

		void init(const std::string& name, zone_memory* mem) override;
		void prepare(zone_buffer* buf, zone_memory* mem) override;
		void load_depending(zone_base* zone) override;

		void* pointer() override { return asset_; }
		bool referenced() override { return name_.starts_with(","); }
		std::string name() override;
		std::int32_t type() override;
		static void read_mesh(zone_reader& reader, dmMeshData* mesh);
		static void write_mesh_data(zone_buffer* buf, dmMeshData* data, dmMeshData* dest);
		static void read(zone_reader& reader, PhysWorld* asset);
		void write(zone_base* zone, zone_buffer* buffer) override;

		static void dump(PhysWorld* asset);
		static PhysWorld* generate(clipMap_t* asset, const char* entity_string, utils::memory::allocator& allocator,
			const std::vector<world_triangle>& world_triangles = {});
	};
}
