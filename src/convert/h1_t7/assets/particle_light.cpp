#include <std_include.hpp>
#include "light_volume.hpp"
#include "particle_light.hpp"
#include "placements.hpp"

namespace zonetool::h1::converter::t7::particle_light
{
	namespace
	{
		struct summed_light
		{
			geometry::vec3 light;
			float count;
		};

		std::map<std::string, summed_light> lights; // "": all places, for the effects that others start
	}

	void read(const map_source& map)
	{
		lights.clear();
		const auto volume = map.gfx_world ? light_volume::read_grid(map.gfx_world->lightGrid, {}) : std::nullopt;
		if (!volume)
		{
			ZONETOOL_WARNING("effects \"%s\": no light grid, particles have only their own light", map.name.data());
			return;
		}

		for (const auto& effect : placements::read(map.name).effects)
		{
			const auto sides = light_volume::sample(*volume, effect.origin);
			for (const auto& name : {effect.name, std::string()})
			{
				auto& sum = lights[name];
				sum.count += static_cast<float>(sides.size());
				for (const auto& side : sides)
				{
					std::ranges::transform(sum.light, side, sum.light.begin(), std::plus<>());
				}
			}
		}
	}

	geometry::vec3 find(const std::string& effect_name)
	{
		auto found = lights.find(effect_name);
		found = found != lights.end() ? found : lights.find("");
		return found != lights.end() ? geometry::scale(found->second.light, 1.0f / found->second.count) : geometry::vec3{};
	}
}
