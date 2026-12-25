#include <std_include.hpp>
#include "script_clips.hpp"
#include "../scripts/map_events.hpp"

#include <t7_iw7/map_common.hpp>

#include <numbers>

namespace zonetool::t7::converter::h1::clipmap
{
	namespace
	{
		using plane_list = std::vector<iw7::convex::plane>;

		plane_list make_brush_planes(const BrushWrapper& brush)
		{
			plane_list planes;
			for (auto axis = 0; axis < 3; axis++)
			{
				auto& low = planes.emplace_back();
				low[axis] = -1.0f;
				low[3] = -brush.mins[axis];
				auto& high = planes.emplace_back();
				high[axis] = 1.0f;
				high[3] = brush.maxs[axis];
			}

			for (const auto& side : std::span(brush.sides, brush.sides ? brush.numsides : 0))
			{
				if (side.plane)
				{
					planes.push_back({side.plane->normal[0], side.plane->normal[1], side.plane->normal[2], side.plane->dist});
				}
			}

			return planes;
		}

		plane_list make_cylinder_planes(const PhysGeomInfo& geom)
		{
			constexpr auto side_count = 12;
			plane_list planes;
			const auto add = [&](const vec3& normal, const float distance)
			{
				const auto center = normal[0] * geom.offset[0] + normal[1] * geom.offset[1] + normal[2] * geom.offset[2];
				planes.push_back({normal[0], normal[1], normal[2], center + distance});
			};

			const auto* axis = geom.orientation[0];
			add({axis[0], axis[1], axis[2]}, geom.halfLengths[0]);
			add({-axis[0], -axis[1], -axis[2]}, geom.halfLengths[0]);
			for (auto i = 0; i < side_count; i++)
			{
				const auto angle = 2.0f * std::numbers::pi_v<float> * static_cast<float>(i) / side_count;
				vec3 normal{};
				for (auto component = 0; component < 3; component++)
				{
					normal[component] = geom.orientation[1][component] * std::cos(angle) + geom.orientation[2][component] * std::sin(angle);
				}

				add(normal, geom.halfLengths[1]);
			}

			return planes;
		}

		plane_list move_planes(const plane_list& planes, const scripts::map_events::script_model& clip)
		{
			float axis[3][3]{};
			iw7::map::angles_to_axis(clip.angles.data(), axis);
			plane_list result;
			for (const auto& plane : planes)
			{
				auto& moved = result.emplace_back();
				moved[3] = plane[3];
				for (auto component = 0; component < 3; component++)
				{
					moved[component] = plane[0] * axis[0][component] + plane[1] * axis[1][component] + plane[2] * axis[2][component];
					moved[3] += moved[component] * clip.origin[component];
				}
			}

			return result;
		}

		std::size_t add_clip(const XModel* model, const scripts::map_events::script_model& clip, source_shape& world)
		{
			std::size_t count = 0;
			for (const auto& collmap : std::span(model->collmaps, model->collmaps ? model->numCollmaps : 0))
			{
				for (const auto& geom : std::span(collmap.geomList ? collmap.geomList->geoms : nullptr, collmap.geomList ? collmap.geomList->count : 0))
				{
					const auto planes = geom.brush ? make_brush_planes(*geom.brush) : geom.type == PHYS_GEOM_CYLINDER ? make_cylinder_planes(geom) : plane_list{};
					source_solid solid{};
					if (!iw7::convex::closed_from_planes(move_planes(planes, clip), solid.hull))
					{
						continue;
					}

					solid.contents = static_cast<std::uint32_t>(geom.brush ? geom.brush->contents : collmap.geomList->contents);
					solid.face_flags.resize(solid.hull.faces.size());
					world.solids.push_back(std::move(solid));
					count++;
				}
			}

			return count;
		}
	}

	void add_script_clips(const map_source& source, source_shape& world)
	{
		const auto& clips = scripts::map_events::get(source).clips;
		std::size_t count = 0;
		for (const auto& clip : clips)
		{
			const auto* model = iw7::find_asset<XModel>(ASSET_TYPE_XMODEL, clip.name.data());
			const auto added = model ? add_clip(model, clip, world) : 0;
			count += added;
			if (!added)
			{
				ZONETOOL_WARNING("clipmap: \"%s\" of the BO3 map script has no collision here", clip.name.data());
			}
		}

		if (!clips.empty())
		{
			ZONETOOL_INFO("clipmap: %zu collision models of the BO3 map script are %zu brushes", clips.size(), count);
		}
	}
}
