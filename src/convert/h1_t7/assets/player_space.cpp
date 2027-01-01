#include <std_include.hpp>
#include "clipmap.hpp"
#include "player_space.hpp"

namespace zonetool::h1::converter::t7::player_space
{
	std::optional<float> find_standing_floor(const map_source& map, const geometry::vec3& place, const float reach)
	{
		const auto floor = clipmap::find_floor(map, place[0], place[1], place[2], reach);
		const auto has_room = floor && std::ranges::all_of(std::array{step_height + 2.0f, 40.0f, 68.0f}, [&](const float height)
		{
			const auto z = *floor + height;
			return !clipmap::is_blocked(map, {place[0] - half_width, place[1] - half_width, z}, {place[0] + half_width, place[1] + half_width, z})
				&& !clipmap::is_blocked(map, {place[0] - half_width, place[1] + half_width, z}, {place[0] + half_width, place[1] - half_width, z});
		});

		return has_room ? floor : std::nullopt;
	}
}
