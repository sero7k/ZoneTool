#include <std_include.hpp>
#include "clip_source.hpp"
#include "collision_tree.hpp"
#include "surface_flags.hpp"
#include "../clipmap.hpp"

namespace zonetool::t7::converter::h1::clipmap
{
	namespace
	{
		constexpr auto trigger_contents = 0x28000001; // every IW7 trigger in the maps ported before

		struct trigger_set
		{
			std::vector<target::TriggerModel> models;
			std::vector<target::TriggerHull> hulls;
			std::vector<target::TriggerSlab> slabs;
		};

		bool is_axial(const float* normal)
		{
			return std::any_of(normal, normal + 3, [](const float value) { return std::abs(value) > 0.9999f; });
		}

		bool is_opposite(const float* a, const float* b)
		{
			return std::abs(a[0] + b[0]) < 1e-4f && std::abs(a[1] + b[1]) < 1e-4f && std::abs(a[2] + b[2]) < 1e-4f;
		}

		float lowest_corner(const cbrush_t& brush, const float* normal)
		{
			auto result = 0.0f;
			for (auto axis = 0; axis < 3; axis++)
			{
				result += std::min(brush.mins[axis] * normal[axis], brush.maxs[axis] * normal[axis]);
			}

			return result;
		}

		void add_hull(trigger_set& triggers, const cbrush_t& brush)
		{
			target::TriggerHull hull{};
			for (auto axis = 0; axis < 3; axis++)
			{
				hull.bounds.midPoint[axis] = (brush.mins[axis] + brush.maxs[axis]) * 0.5f;
				hull.bounds.halfSize[axis] = (brush.maxs[axis] - brush.mins[axis]) * 0.5f;
			}

			hull.contents = trigger_contents;
			hull.firstSlab = static_cast<unsigned short>(triggers.slabs.size());

			std::vector<const cplane_t*> planes;
			for (auto i = 0u; i < brush.numsides; i++)
			{
				if (const auto* plane = brush.sides[i].plane; plane && !is_axial(plane->normal))
				{
					planes.push_back(plane);
				}
			}

			while (!planes.empty())
			{
				const auto* plane = planes.front();
				planes.erase(planes.begin());
				auto lower = lowest_corner(brush, plane->normal);
				const auto opposite = std::ranges::find_if(planes, [&](const cplane_t* other) { return is_opposite(plane->normal, other->normal); });
				if (opposite != planes.end())
				{
					lower = -(*opposite)->dist;
					planes.erase(opposite);
				}

				auto& slab = triggers.slabs.emplace_back();
				std::ranges::copy(plane->normal, slab.dir);
				slab.midPoint = (plane->dist + lower) * 0.5f;
				slab.halfSize = (plane->dist - lower) * 0.5f;
			}

			hull.slabCount = static_cast<unsigned short>(triggers.slabs.size() - hull.firstSlab);
			triggers.hulls.push_back(hull);
		}

		const MapTriggers* find_triggers(const map_source& source)
		{
			const auto* ents = source.map_ents ? source.map_ents : source.clip_map ? source.clip_map->mapEnts : nullptr;
			return ents ? &ents->trigger : nullptr;
		}

		std::vector<int> water_brushes(const clipMap_t* clip_map)
		{
			std::set<int> moving;
			for (auto model = 1u; clip_map && model < clip_map->numSubModels; model++)
			{
				const auto brushes = model_brushes(clip_map, model);
				moving.insert(brushes.begin(), brushes.end());
			}

			std::vector<int> brushes;
			for (auto i = 0; clip_map && i < clip_map->info.numBrushes; i++)
			{
				if ((convert_contents(clip_map->info.brushes[i].contents) & target::CONTENTS_WATER) && !moving.contains(i))
				{
					brushes.push_back(i);
				}
			}

			return brushes;
		}
	}

	std::map<unsigned int, unsigned int> volume_triggers(const map_source& source)
	{
		std::map<unsigned int, unsigned int> result;
		const auto* triggers = find_triggers(source);
		if (!triggers || !source.clip_map)
		{
			return result;
		}

		const auto classes = brush_model_classes(source);
		for (auto model = 1u; model < classes.size(); model++)
		{
			if (classes[model] == "info_volume" || classes[model] == "undertow_volume")
			{
				result.emplace(model, static_cast<unsigned int>(triggers->count + result.size()));
			}
		}

		return result;
	}

	std::optional<unsigned int> water_trigger(const map_source& source)
	{
		const auto* triggers = find_triggers(source);
		if (!triggers || water_brushes(source.clip_map).empty())
		{
			return {};
		}

		return static_cast<unsigned int>(triggers->count + volume_triggers(source).size());
	}

	void convert_triggers(const map_source& source, target::MapTriggers& triggers, utils::memory::allocator& allocator)
	{
		const auto* source_triggers = find_triggers(source);
		if (!source_triggers)
		{
			return;
		}

		trigger_set result;
		for (const auto& model : std::span(source_triggers->models, source_triggers->count))
		{
			result.models.push_back({trigger_contents, model.hullCount, model.firstHull});
		}

		for (const auto& hull : std::span(source_triggers->hulls, source_triggers->hullCount))
		{
			auto& converted = result.hulls.emplace_back();
			static_assert(sizeof(converted.bounds) == sizeof(hull.bounds));
			std::memcpy(&converted.bounds, &hull.bounds, sizeof(converted.bounds));
			converted.contents = trigger_contents;
			converted.slabCount = hull.slabCount;
			converted.firstSlab = hull.firstSlab;
		}

		for (const auto& slab : std::span(source_triggers->slabs, source_triggers->slabCount))
		{
			auto& converted = result.slabs.emplace_back();
			std::ranges::copy(slab.dir, converted.dir);
			converted.midPoint = slab.midPoint;
			converted.halfSize = slab.halfSize;
		}

		for (const auto& [model, index] : volume_triggers(source))
		{
			const auto first_hull = result.hulls.size();
			for (const auto brush : model_brushes(source.clip_map, model))
			{
				add_hull(result, source.clip_map->info.brushes[brush]);
			}

			result.models.push_back({trigger_contents, static_cast<unsigned short>(result.hulls.size() - first_hull), static_cast<unsigned short>(first_hull)});
		}

		if (const auto brushes = water_brushes(source.clip_map); !brushes.empty())
		{
			const auto first_hull = result.hulls.size();
			for (const auto brush : brushes)
			{
				add_hull(result, source.clip_map->info.brushes[brush]);
			}

			result.models.push_back({trigger_contents, static_cast<unsigned short>(brushes.size()), static_cast<unsigned short>(first_hull)});
		}

		triggers.count = static_cast<unsigned int>(result.models.size());
		triggers.models = shared::copy_vector(result.models, allocator);
		triggers.hullCount = static_cast<unsigned int>(result.hulls.size());
		triggers.hulls = shared::copy_vector(result.hulls, allocator);
		triggers.slabCount = static_cast<unsigned int>(result.slabs.size());
		triggers.slabs = shared::copy_vector(result.slabs, allocator);
	}
}
