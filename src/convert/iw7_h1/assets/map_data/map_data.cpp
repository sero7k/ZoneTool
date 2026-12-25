#include <std_include.hpp>

#include "../../include.hpp"
#include "lights.hpp"
#include "lookup_tables.hpp"
#include "map_data.hpp"
#include "model_probes.hpp"
#include "reflection_probes.hpp"
#include "spot_shadows.hpp"
#include "texture.hpp"
#include "view_constants.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	void build(GfxWorld* world, const ComWorld* com_world)
	{
		const auto* light_world = com_world ? com_world : static_cast<const ComWorld*>(db_find_asset(ASSET_TYPE_COMWORLD, world->name)); // dumpasset gfx_map
		if (!light_world)
		{
			throw std::runtime_error(std::format("map data: \"{}\" has no com_map", world->name));
		}

		reset_registry(world);
		auto lights = collect_lights(world, light_world);
		write_spot_shadows(world, light_world, lights);
		write_lights(world, lights);
		add_sun_constants(world, light_world);
		add_view_constants();
		add_dust_images(world);
		write_lookup_tables(world);
		write_reflection_probes(world);
		write_light_volume(world);
		begin_model_probes(world);
	}

	void finish()
	{
		write_model_probes();
		clear_registry();
	}
}
