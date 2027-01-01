#include <std_include.hpp>
#include "zone_markers.hpp"
#include "../clipmap.hpp"

namespace zonetool::h1::converter::t7::mapents::zone_markers
{
	namespace
	{
		using point = std::array<float, 2>;

		std::span<const TriggerHull> get_hulls(const entity& trigger, const MapTriggers& triggers)
		{
			const auto& model = trigger.get("model");
			const auto index = model.starts_with('?') ? std::strtoul(model.data() + 1, nullptr, 10) : triggers.count;
			return index < triggers.count ? std::span<const TriggerHull>(triggers.hulls + triggers.models[index].firstHull, triggers.models[index].hullCount) : std::span<const TriggerHull>{};
		}

		bool is_upright(const TriggerSlab& slab)
		{
			return std::abs(slab.dir[2]) < 0.1f;
		}

		bool is_inside(const TriggerHull& hull, const MapTriggers& triggers, const point& place)
		{
			const auto& [middle, half] = hull.bounds;
			if (std::abs(place[0] - middle[0]) > half[0] || std::abs(place[1] - middle[1]) > half[1])
			{
				return false;
			}

			return std::ranges::all_of(std::span(triggers.slabs + hull.firstSlab, hull.slabCount), [&](const TriggerSlab& slab)
			{
				return !is_upright(slab) || std::abs(place[0] * slab.dir[0] + place[1] * slab.dir[1] - slab.midPoint) <= slab.halfSize;
			});
		}

		std::vector<point> clip(const std::vector<point>& outline, const point& normal, const float limit)
		{
			std::vector<point> clipped;
			for (std::size_t i = 0; i < outline.size(); i++)
			{
				const auto& a = outline[i];
				const auto& b = outline[(i + 1) % outline.size()];
				const auto side_a = a[0] * normal[0] + a[1] * normal[1] - limit;
				const auto side_b = b[0] * normal[0] + b[1] * normal[1] - limit;
				if (side_a <= 0.0f)
				{
					clipped.push_back(a);
				}

				if (side_a * side_b < 0.0f)
				{
					const auto share = side_a / (side_a - side_b);
					clipped.push_back({std::lerp(a[0], b[0], share), std::lerp(a[1], b[1], share)});
				}
			}

			return clipped;
		}

		std::vector<point> get_outline(const TriggerHull& hull, const MapTriggers& triggers) // counterclockwise
		{
			const auto& [middle, half] = hull.bounds;
			std::vector<point> outline{{middle[0] - half[0], middle[1] - half[1]}, {middle[0] + half[0], middle[1] - half[1]},
				{middle[0] + half[0], middle[1] + half[1]}, {middle[0] - half[0], middle[1] + half[1]}};
			for (const auto& slab : std::span(triggers.slabs + hull.firstSlab, hull.slabCount))
			{
				if (is_upright(slab))
				{
					outline = clip(outline, {slab.dir[0], slab.dir[1]}, slab.midPoint + slab.halfSize);
					outline = clip(outline, {-slab.dir[0], -slab.dir[1]}, slab.halfSize - slab.midPoint);
				}
			}

			return outline;
		}

		std::optional<float> find_marker_height(const map_source& map, const point& place, const point& inward, const float bottom) // none at a wall
		{
			if (!map.clip_map)
			{
				return bottom;
			}

			const auto floor = clipmap::find_floor(map, place[0], place[1], bottom + 48.0f, 80.0f);
			if (!floor || clipmap::is_blocked(map, {place[0] + inward[0] * 24.0f, place[1] + inward[1] * 24.0f, *floor + 40.0f},
				{place[0] - inward[0] * 24.0f, place[1] - inward[1] * 24.0f, *floor + 40.0f}))
			{
				return {};
			}

			return floor;
		}
	}

	std::vector<entity> make(const entity& center, const std::vector<entity>& entities, const map_source& map)
	{
		constexpr auto spacing = 64.0f; // stock zones, mp_sector and mp_biodome
		const auto& triggers = map.map_ents->trigger;
		const auto middle = center.get_vector("origin");
		std::vector<entity> markers;
		for (const auto& trigger : entities)
		{
			const auto origin = trigger.get_vector("origin");
			const auto hulls = trigger.is("targetname", "hp_zone_trigger") ? get_hulls(trigger, triggers) : std::span<const TriggerHull>{};
			if (std::ranges::none_of(hulls, [&](const TriggerHull& hull) { return is_inside(hull, triggers, {middle[0] - origin[0], middle[1] - origin[1]}); }))
			{
				continue;
			}

			for (const auto& hull : hulls)
			{
				const auto bottom = origin[2] + hull.bounds.midPoint[2] - hull.bounds.halfSize[2];
				const auto outline = get_outline(hull, triggers);
				for (std::size_t edge = 0; edge < outline.size(); edge++)
				{
					const auto& a = outline[edge];
					const auto& b = outline[(edge + 1) % outline.size()];
					const auto length = std::hypot(b[0] - a[0], b[1] - a[1]);
					const auto count = static_cast<int>(length / spacing);
					const point inward{-(b[1] - a[1]) / length, (b[0] - a[0]) / length};
					for (auto step = 0; step < count; step++)
					{
						const auto share = (static_cast<float>(step) + 0.5f) / static_cast<float>(count);
						const point place{std::lerp(a[0], b[0], share), std::lerp(a[1], b[1], share)};
						const point outside{place[0] - inward[0] * 4.0f, place[1] - inward[1] * 4.0f};
						if (std::ranges::any_of(hulls, [&](const TriggerHull& other) { return &other != &hull && is_inside(other, triggers, outside); }))
						{
							continue;
						}

						const auto height = find_marker_height(map, {origin[0] + place[0], origin[1] + place[1]}, inward, bottom);
						if (!height)
						{
							continue;
						}

						const auto yaw = std::atan2(inward[1], inward[0]) * 180.0f / std::numbers::pi_v<float>;
						markers.push_back({{"classname", "script_struct"}, {"targetname", "visuals_" + center.get("script_index")}, {"script_gameobjectname", "koth"},
							{"origin", make_text(vector{origin[0] + place[0], origin[1] + place[1], *height})}, {"angles", std::format("0 {} 0", yaw < 0.0f ? yaw + 360.0f : yaw)},
							{"script_fxid", *height > bottom + 24.0f ? "zoneEdgeMarkerWndw" : "zoneEdgeMarker"}});
					}
				}
			}
		}

		return markers;
	}
}
