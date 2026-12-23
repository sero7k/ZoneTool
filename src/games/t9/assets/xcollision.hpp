#pragma once
#include "../t9.hpp"

namespace zonetool::t9
{
	struct collision_shape
	{
		ClipMapMesh mesh;
		ClipMapTable table;
	};

	struct model_collision
	{
		std::string data; // the shapes point into it
		std::vector<XCollisionMesh> meshes;
		std::vector<collision_shape> shapes;
	};

	std::optional<model_collision> read_model_collision(const XCollision* asset);
	void write_hull_raw(filesystem::file& file, const XCollisionHull* hull);

	class xcollision
	{
	public:
		static void read(auto& reader, XCollision* asset);
		static void dump(XCollision* asset);
	};

	class trigger_actions
	{
	public:
		static void read(auto&, TriggerActions*)
		{
		}
	};
}
