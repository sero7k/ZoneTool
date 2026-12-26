#include <std_include.hpp>
#include "world_light.hpp"

#include "world_light/light_grid.hpp"
#include "world_light/lightmaps.hpp"
#include "world_light/outdoor_image.hpp"
#include "world_light/reflection_probes.hpp"
#include "world_light/surface_lights.hpp"

namespace zonetool::t7::converter::h1::world_light
{
	namespace
	{
		const GfxWorld* current_world{};
		std::unique_ptr<light_scene> current_scene;
		std::unique_ptr<probe_lookup> current_probes;

		light_scene& get_scene(const gfxworld::world_build& build)
		{
			if (current_world != build.source.gfx_world || !current_scene)
			{
				current_world = build.source.gfx_world;
				current_probes.reset();
				current_scene = std::make_unique<light_scene>(build.source);
			}

			return *current_scene;
		}

		const probe_lookup& get_probes(const gfxworld::world_build& build)
		{
			auto& scene = get_scene(build);
			if (!current_probes)
			{
				current_probes = std::make_unique<probe_lookup>(build.source, scene);
			}

			return *current_probes;
		}
	}

	void bake_lightmaps(gfxworld::world_build& build)
	{
		surface_lights::assign(build, get_scene(build));
		lightmaps::bake(build, get_scene(build));
	}

	void build_reflection_probes(gfxworld::world_build& build)
	{
		reflection_probes::build(build, get_scene(build), get_probes(build));
	}

	void build_light_grid(gfxworld::world_build& build)
	{
		voxel_lighting::build(build, get_scene(build));
	}

	void build_outdoor_image(gfxworld::world_build& build)
	{
		outdoor_image::build(build, get_scene(build));
	}

	unsigned char find_reflection_probe(const gfxworld::world_build& build, const float* origin)
	{
		return get_probes(build).find(to_vector(origin));
	}

	void clear()
	{
		current_probes.reset();
		current_scene.reset();
		current_world = nullptr;
	}
}
