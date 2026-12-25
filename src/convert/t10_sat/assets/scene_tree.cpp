#include <std_include.hpp>
#include "scene_tree.hpp"
#include "records.hpp"
#include "static_model_order.hpp"
#include "gfxumbratome.hpp"

namespace zonetool::t10::converter::sat::scene_tree
{
	namespace
	{
		ExtentBounds make_bounds(const Bounds& source)
		{
			ExtentBounds bounds{};
			for (auto axis = 0; axis < 3; axis++)
			{
				bounds.mins[axis] = source.midPoint[axis] - source.halfSize[axis];
				bounds.maxs[axis] = source.midPoint[axis] + source.halfSize[axis];
			}
			return bounds;
		}

		ExtentBounds make_bounds(const GfxReflectionProbeRecord& probe)
		{
			ExtentBounds bounds{};
			for (auto axis = 0; axis < 3; axis++)
			{
				auto extent = 0.0f;
				for (auto i = 0; i < 3; i++)
				{
					extent += std::abs(probe.rotation[axis][i]) * probe.halfSize[i];
				}

				bounds.mins[axis] = probe.origin[axis] - extent;
				bounds.maxs[axis] = probe.origin[axis] + extent;
			}
			return bounds;
		}

		ExtentBounds merge_bounds(const std::span<const item> items)
		{
			auto bounds = items.front().bounds;
			for (const auto& item : items)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					bounds.mins[axis] = std::min(bounds.mins[axis], item.bounds.mins[axis]);
					bounds.maxs[axis] = std::max(bounds.maxs[axis], item.bounds.maxs[axis]);
				}
			}
			return bounds;
		}

		void partition_items(const std::span<item> items, const std::size_t left_count)
		{
			const auto center = [](const item& item, const int axis)
			{
				return item.bounds.mins[axis] + item.bounds.maxs[axis];
			};

			auto split_axis = 0;
			auto split_size = -1.0f;
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto [low, high] = std::ranges::minmax_element(items, {}, [&](const item& item)
				{
					return center(item, axis);
				});
				const auto size = center(*high, axis) - center(*low, axis);
				if (size > split_size)
				{
					split_axis = axis;
					split_size = size;
				}
			}

			std::ranges::nth_element(items, items.begin() + left_count, {}, [&](const item& item)
			{
				return center(item, split_axis);
			});
		}

		void split_items(const std::span<item> items, const std::size_t part_size, std::vector<std::span<item>>& parts)
		{
			if (items.size() <= part_size)
			{
				parts.push_back(items);
				return;
			}

			const auto part_count = (items.size() + part_size - 1) / part_size;
			const auto left_count = part_count / 2 * part_size;
			partition_items(items, left_count);
			split_items(items.first(left_count), part_size, parts);
			split_items(items.subspan(left_count), part_size, parts);
		}

		void set_slot(target::SceneTreeNode& node, const std::size_t slot, const ExtentBounds& bounds)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				node.bounds[axis * 2][slot] = bounds.mins[axis];
				node.bounds[axis * 2 + 1][slot] = bounds.maxs[axis];
			}
		}

		void build_node(std::vector<target::SceneTreeNode>& nodes, const std::span<item> items, const unsigned int first_item)
		{
			const auto index = nodes.size();
			nodes.emplace_back();

			target::SceneTreeNode node{};
			node.header.itemCount = static_cast<unsigned int>(items.size());
			if (items.size() <= std::size(node.bounds[0]))
			{
				node.header.leaf = 1;
				node.header.lastSlot = static_cast<unsigned int>(items.size() - 1);
				node.links[0] = first_item;
				for (auto i = 0u; i < items.size(); i++)
				{
					set_slot(node, i, items[i].bounds);
				}
				nodes[index] = node;
				return;
			}

			auto part_size = std::size(node.bounds[0]);
			while (part_size * std::size(node.links) < items.size())
			{
				part_size *= std::size(node.links);
			}

			std::vector<std::span<item>> parts;
			split_items(items, part_size, parts);
			node.header.lastSlot = static_cast<unsigned int>(parts.size() - 1);
			for (auto i = 0u; i < parts.size(); i++)
			{
				node.links[i] = static_cast<unsigned int>((nodes.size() - index) * sizeof(target::SceneTreeNode) / sizeof(unsigned int));
				const auto part = parts[parts.size() - 1 - i]; // last child has the first item (0x569FCB)
				set_slot(node, i, merge_bounds(part));
				build_node(nodes, part, first_item + static_cast<unsigned int>(part.data() - items.data()));
			}
			nodes[index] = node;
		}

		std::string build_tree(const std::span<item> items, const unsigned int first_item)
		{
			std::vector<target::SceneTreeNode> nodes;
			build_node(nodes, items, first_item);

			std::string data(records<char>(nodes.data()), nodes.size() * sizeof(target::SceneTreeNode));
			data.resize(data.size() + (nodes.size() > 1 ? 1216 : 64)); // stock tail padding
			return data;
		}

		void pad_list(std::vector<unsigned int>& list)
		{
			list.resize((list.size() + 15) / 16 * 16 + 16, 0xFFFFFFFF);
		}

		unsigned int make_id(const target::SceneTreeItemType type, const unsigned int index)
		{
			return type | index << 8;
		}

		std::vector<const GfxWorldTransientZone*> find_zones()
		{
			std::vector<const GfxWorldTransientZone*> zones;
			db_enum_assets(ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE, [&](void* header)
			{
				zones.push_back(static_cast<const GfxWorldTransientZone*>(header));
			});
			return zones;
		}

		using zone_items = std::map<unsigned int, std::vector<item>>;

		void add_collections(const GfxWorldData* world, const GfxWorldTransientZone* zone, std::vector<item>& items)
		{
			const auto& order = static_model_order::get(world);
			const auto* bounds = records<Bounds>(world->smodels.collectionBounds);
			const auto add = [&](const unsigned int collection)
			{
				if (collection < order.kinds.size() && order.kinds[collection] != target::STATIC_MODEL_KIND_CLUTTER)
				{
					items.emplace_back(make_id(target::SCENE_TREE_ITEM_STATIC_MODEL_COLLECTION, static_model_order::target_collection(order, collection)),
						make_bounds(bounds[collection]));
				}
			};

			if (zone->collections)
			{
				for (auto i = 0u; i < zone->collections->collectionCount; i++)
				{
					add(zone->collections->collections[i]);
				}
			}
			else if (world->transientZoneCount == 1)
			{
				for (auto i = 0u; i < world->smodels.collectionCount; i++)
				{
					add(i);
				}
			}
		}

		void add_decals(const GfxWorldTransientZone* zone, std::vector<item>& items)
		{
			if (const auto* decals = zone->decalVolumes)
			{
				const auto* bounds = decals->collectionBounds;
				for (auto i = 0u; i < decals->collectionCount; i++)
				{
					items.emplace_back(make_id(target::SCENE_TREE_ITEM_DECAL_COLLECTION, decals->firstCollection + i), make_bounds(bounds[i]));
				}
			}
		}

		void add_unbounded_probes(const GfxWorldData* world, const GfxWorldTransientZone* zone, std::vector<item>& items)
		{
			const auto& probes = world->reflectionProbes;
			for (auto i = 0u; zone->reflectionProbes && i < probes.volumeCount; i++)
			{
				const auto& volume = probes.volumes[i];
				if (!volume.count || volume.probes[0].transientZoneOffset != zone->zoneOffset ||
					volume.probes[0].probeIndex >= zone->reflectionProbes->probeCount)
				{
					continue;
				}

				GfxReflectionProbeRecord probe{};
				copy_field(probe, zone->reflectionProbes->probes[volume.probes[0].probeIndex].unknown0);
				if (probe.halfSize[0] >= 524288.0f) // not in the tome
				{
					items.emplace_back(make_id(target::SCENE_TREE_ITEM_REFLECTION_PROBE, i), make_bounds(probe));
				}
			}
		}

		void add_tome_objects(const GfxWorldData* world, const GfxUmbraTome* tome, zone_items& zones)
		{
			auto surface_count = 0u;
			for (const auto& object : gfxumbratome::get_objects(tome))
			{
				const auto index = object.id & UMBRA_USER_ID_INDEX_MASK;
				switch (object.id & UMBRA_USER_ID_TYPE_MASK)
				{
				case UMBRA_USER_ID_SURFACE:
					surface_count = std::max(surface_count, index + 1);
					break;
				case UMBRA_USER_ID_VOLUMETRIC:
					zones[0].emplace_back(make_id(target::SCENE_TREE_ITEM_VOLUMETRIC, index), object.bounds);
					break;
				case UMBRA_USER_ID_PRIMARY_LIGHT:
					zones[0].emplace_back(make_id(target::SCENE_TREE_ITEM_PRIMARY_LIGHT, index), object.bounds);
					break;
				case UMBRA_USER_ID_REFLECTION_PROBE:
				{
					const auto& probes = world->reflectionProbes;
					const auto has_probe = index < probes.volumeCount && probes.volumes[index].count;
					zones[has_probe ? probes.volumes[index].probes[0].transientZoneOffset : 0].emplace_back(
						make_id(target::SCENE_TREE_ITEM_REFLECTION_PROBE, index), object.bounds);
					break;
				}
				default:
					break;
				}
			}

			const auto* bounds = records<Bounds>(world->surfaces.surfaceBounds);
			for (auto i = 0u; i < std::min(surface_count, world->surfaces.count); i++)
			{
				zones[world->surfaces.surfaceTransientZones[i]].emplace_back(make_id(target::SCENE_TREE_ITEM_SURFACE, i), make_bounds(bounds[i]));
			}
		}

		scene build_scene(const GfxWorldData* world)
		{
			const auto* tome = world->umbra.tomeCount ? world->umbra.tomes[0] : nullptr;
			if (!tome)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": no umbra tome, the scene tree is not built", xhash_name(world->name).data());
				return {};
			}

			zone_items zones;
			for (const auto* zone : find_zones())
			{
				auto& items = zones[zone->zoneOffset];
				add_collections(world, zone, items);
				add_decals(zone, items);
				add_unbounded_probes(world, zone, items);
			}
			add_tome_objects(world, tome, zones);

			scene result{};
			std::vector<item> trees;
			for (auto& [zone_offset, items] : zones)
			{
				if (items.empty())
				{
					continue;
				}

				std::vector<std::span<item>> parts;
				split_items(items, 4096, parts); // stock maximum

				auto& zone_trees = result.zones[zone_offset];
				const auto first_item = static_cast<unsigned int>(result.items.size());
				for (const auto& part : parts)
				{
					const auto offset = static_cast<unsigned int>(part.data() - items.data());
					trees.emplace_back(zone_offset | static_cast<unsigned int>(zone_trees.size()) << 16, merge_bounds(part));
					zone_trees.emplace_back(merge_bounds(part), build_tree(part, first_item + offset));
				}

				for (const auto& item : items)
				{
					result.items.push_back(item.id);
				}
				pad_list(result.items);
			}

			if (!trees.empty())
			{
				result.data = build_tree(trees, 0);
				for (const auto& tree : trees)
				{
					result.tree_ids.push_back(tree.id);
				}
				pad_list(result.tree_ids);
			}
			return result;
		}

		const scene& get_scene(const GfxWorldData* world)
		{
			static std::unordered_map<const GfxWorldData*, scene> scenes;
			const auto entry = scenes.find(world);
			return entry != scenes.end() ? entry->second : scenes.emplace(world, build_scene(world)).first->second;
		}

		unsigned char* copy_data(const std::string& data, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate_array<unsigned char>(data.size());
			std::memcpy(result, data.data(), data.size());
			return result;
		}

		unsigned int* copy_list(const std::vector<unsigned int>& list, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate_array<unsigned int>(list.size());
			std::ranges::copy(list, result);
			return result;
		}
	}

	void convert(const GfxWorldData* world, target::GfxWorldUnknown6498& result, utils::memory::allocator& allocator)
	{
		const auto& scene = get_scene(world);
		if (scene.data.empty())
		{
			return;
		}

		result.unknown0 = allocator.allocate<target::GfxWorldUnknown6498Buffer>();
		result.unknown0->data = copy_data(scene.data, allocator);
		result.unknown0->size = static_cast<unsigned int>(scene.data.size());
		result.unknown8 = copy_list(scene.tree_ids, allocator);
		result.unknown10 = copy_list(scene.items, allocator);
		result.unknown8Count = static_cast<unsigned int>(scene.tree_ids.size());
		result.unknown10Count = static_cast<unsigned int>(scene.items.size());
	}

	target::GfxTransientUnknown188* convert_zone(const GfxWorldData* world, const unsigned int zone_offset, utils::memory::allocator& allocator)
	{
		const auto& zones = get_scene(world).zones;
		const auto entry = zones.find(zone_offset);
		if (entry == zones.end())
		{
			return nullptr;
		}

		const auto& trees = entry->second;
		auto* bounds = allocator.allocate_array<ExtentBounds>(trees.size());
		auto* result = allocator.allocate<target::GfxTransientUnknown188>();
		result->unknown0 = raw<char>(bounds);
		result->entries = allocator.allocate_array<target::GfxTransientUnknown188Entry>(trees.size());
		result->entryCount = static_cast<unsigned int>(trees.size());
		for (auto i = 0u; i < trees.size(); i++)
		{
			bounds[i] = trees[i].bounds;
			result->entries[i].data = copy_data(trees[i].data, allocator);
			result->entries[i].size = static_cast<unsigned int>(trees[i].data.size());
		}
		return result;
	}
}
