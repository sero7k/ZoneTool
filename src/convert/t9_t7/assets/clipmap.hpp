#pragma once
#include "placed_models.hpp"

namespace zonetool::t9::converter::t7::clipmap
{
	using vec3 = std::array<float, 3>;
	using dvec3 = std::array<double, 3>;

	constexpr auto max_world_brushes = 60000u; // 16 bit brush index, the rest for the brush models
	constexpr auto max_static_models = 65534u; // 16 bit sector links

	struct hull_plane
	{
		dvec3 normal;
		double distance;
	};

	struct collision_triangle
	{
		std::array<vec3, 3> verts;
		std::uint16_t material;
	};

	using collision_patch = std::vector<std::uint32_t>;

	struct box
	{
		vec3 min{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
		vec3 max{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};

		void include(const vec3& point)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				this->min[axis] = std::min(this->min[axis], point[axis]);
				this->max[axis] = std::max(this->max[axis], point[axis]);
			}
		}

		void include(const box& other)
		{
			this->include(other.min);
			this->include(other.max);
		}

		bool empty() const
		{
			return this->min[0] > this->max[0];
		}
	};

	struct clip_material
	{
		std::uint32_t surface_flags;
		std::uint32_t contents;

		auto operator<=>(const clip_material&) const = default;
	};

	struct collision_output
	{
		std::vector<zonetool::t7::CollisionAabbTree> aabb_trees;
		std::vector<zonetool::t7::CollisionPartition> partitions;
		std::vector<vec3> verts;
		std::vector<std::uint32_t> tri_indices;
		std::vector<std::uint32_t> unique_indices;
		std::vector<std::array<vec3, 3>> tri_verts;
		std::map<vec3, std::uint32_t> vert_lookup;
	};

	struct brush_side
	{
		vec3 normal;
		std::uint32_t surface_flags;
	};

	struct mesh_brush
	{
		std::uint32_t contents;
		std::vector<vec3> points;
		std::vector<hull_plane> planes;
		box bounds;
		std::vector<brush_side> sides;

		std::uint32_t get_surface_flags(const vec3& normal) const;
	};

	struct ladder
	{
		vec3 bottom;
		vec3 normal;
		float height;
		float half_width;
	};

	class ground_query
	{
	public:
		ground_query(std::vector<collision_triangle> triangles, std::vector<mesh_brush> brushes);
		std::optional<float> find_surface_above(float x, float y, float z, float reach) const;
		bool is_blocked(const vec3& start, const vec3& end) const;
		bool is_box_free(const box& bounds) const;

	private:
		std::vector<collision_triangle> triangles_;
		std::vector<mesh_brush> brushes_;
		std::unordered_map<std::uint64_t, std::vector<std::uint32_t>> cells_;
		std::unordered_map<std::uint64_t, std::vector<std::uint32_t>> brush_cells_;

		bool is_in_brush(const box& bounds) const;
	};

	std::vector<mesh_brush> read_mesh_brushes(const ClipMapMesh& mesh, const ClipMapTable* table, unsigned int& skipped, unsigned int& empty);
	zonetool::t7::cplane_t make_plane(const hull_plane& source);
	bool is_axial(const hull_plane& plane);
	std::vector<mesh_brush> read_model_brushes(const XModel* model, unsigned int& skipped);
	void add_ladders(std::vector<ladder>& ladders, const std::vector<vec3>& points, const std::vector<brush_side>& sides);
	std::vector<ladder> find_ladders(const ClipMap* asset);
	std::vector<collision_triangle> make_brush_faces(const mesh_brush& brush, std::uint16_t material);
	struct collision_source
	{
		std::vector<collision_triangle> triangles;
		std::vector<clip_material> materials;
		std::vector<mesh_brush> world_brushes;
		std::vector<std::vector<mesh_brush>> submodels; // brush model 1 and up
		std::vector<zonetool::t7::cStaticModel_t> static_models;
		const ClipMap* props{}; // holds the dynamic models
	};

	std::vector<hull_plane> find_brush_planes(const mesh_brush& brush);
	std::optional<ground_query> build(const collision_source& source, const std::string& map_name);
	std::optional<ground_query> dump(const ClipMap* asset, const TerrainGfx* terrain, const std::vector<const ClipMapMesh*>& submodels,
		const std::vector<placed_models::placed_model>& models, const std::optional<mapents::minimap_frame>& play_area, const std::string& map_name);
}
