#include <std_include.hpp>

#include "../include.hpp"
#include "aipaths.hpp"
#include "aipaths/path_builder.hpp"
#include "aipaths/waypoints.hpp"

namespace zonetool::iw7::converter::h1::aipaths
{
	namespace
	{
		namespace target = zonetool::h1;

		const PathData* pending_paths = nullptr;
		const NavMeshData* pending_navmesh = nullptr;

		const std::unordered_map<std::uint16_t, std::uint16_t> node_types
		{
			{NODE_ERROR, target::NODE_ERROR},
			{NODE_PATHNODE, target::NODE_PATHNODE},
			{NODE_COVER_STAND, target::NODE_COVER_STAND},
			{NODE_COVER_CROUCH, target::NODE_COVER_CROUCH},
			{NODE_COVER_CROUCH_WINDOW, target::NODE_COVER_CROUCH_WINDOW},
			{NODE_COVER_PRONE, target::NODE_COVER_PRONE},
			{NODE_COVER_RIGHT, target::NODE_COVER_RIGHT},
			{NODE_COVER_LEFT, target::NODE_COVER_LEFT},
			{NODE_AMBUSH, target::NODE_AMBUSH},
			{NODE_EXPOSED, target::NODE_EXPOSED},
			{NODE_CONCEALMENT_STAND, target::NODE_CONCEALMENT_STAND},
			{NODE_CONCEALMENT_CROUCH, target::NODE_CONCEALMENT_CROUCH},
			{NODE_CONCEALMENT_PRONE, target::NODE_CONCEALMENT_PRONE},
			{NODE_DOOR, target::NODE_DOOR},
			{NODE_DOOR_INTERIOR, target::NODE_DOOR_INTERIOR},
			{NODE_SCRIPTED, target::NODE_SCRIPTED},
			{NODE_NEGOTIATION_BEGIN, target::NODE_NEGOTIATION_BEGIN},
			{NODE_NEGOTIATION_END, target::NODE_NEGOTIATION_END},
			{NODE_TURRET, target::NODE_TURRET},
			{NODE_GUARD, target::NODE_GUARD},
			{NODE_PATHNODE_3D, target::NODE_PATHNODE_3D},
			{NODE_COVER_STAND_3D, target::NODE_COVER_UP_3D},
			{NODE_EXPOSED_3D, target::NODE_EXPOSED_3D},
			{NODE_SCRIPTED_3D, target::NODE_SCRIPTED_3D},
			{NODE_NEGOTIATION_BEGIN_3D, target::NODE_NEGOTIATION_BEGIN_3D},
			{NODE_NEGOTIATION_END_3D, target::NODE_NEGOTIATION_END_3D},
			{NODE_COVER_MULTI, target::NODE_COVER_MULTI},
		};

		std::uint16_t convert_type(const std::uint16_t type)
		{
			const auto iter = node_types.find(type);
			if (iter == node_types.end())
			{
				ZONETOOL_WARNING("path node type %u has no H1 type, it becomes a plain path node", type);
				return target::NODE_PATHNODE;
			}

			return iter->second;
		}

		node_order get_node_order(const PathData& asset)
		{
			const auto first_zone = asset.nodeCount - asset.zoneCount;
			const auto first_spawn_slot = first_zone - asset.maxDynamicSpawnedNodeCount;

			node_order order{};
			order.converted.resize(asset.nodeCount, 0xFFFF);
			for (auto i = 0u; i < asset.nodeCount; i++)
			{
				if (i < first_spawn_slot || i >= first_zone)
				{
					order.converted[i] = static_cast<std::uint16_t>(order.sources.size());
					order.sources.push_back(i);
				}
			}

			return order;
		}

		std::uint16_t convert_index(const node_order& order, const std::uint16_t index)
		{
			return index < order.converted.size() ? order.converted[index] : std::uint16_t{0xFFFF};
		}

		template <typename T, typename S>
		void copy_same_layout(T& to, const S& from)
		{
			static_assert(sizeof(T) == sizeof(S));
			std::memcpy(&to, &from, sizeof(T));
		}

		void convert_links(const pathnode_constant_t& from, target::pathnode_constant_t& to, const node_order& order,
			utils::memory::allocator& allocator)
		{
			if (!from.Links || !from.totalLinkCount)
			{
				return;
			}

			to.Links = allocator.allocate_array<target::pathlink_s>(from.totalLinkCount);
			for (auto i = 0; i < from.totalLinkCount; i++)
			{
				const auto node = convert_index(order, from.Links[i].nodeNum);
				if (node == 0xFFFF)
				{
					continue;
				}

				auto& link = to.Links[to.totalLinkCount++];
				copy_same_layout(link, from.Links[i]);
				link.nodeNum = node;
			}
		}

		void convert_node(const pathnode_t& source, target::pathnode_t& node, const node_order& order, utils::memory::allocator& allocator)
		{
			const auto& from = source.constant;
			auto& to = node.constant;

			to.type = convert_type(from.type);
			to.spawnflags = from.spawnflags;
			to.targetname = static_cast<target::scr_string_t>(from.targetname);
			to.script_linkName = static_cast<target::scr_string_t>(from.script_linkName);
			to.script_noteworthy = static_cast<target::scr_string_t>(from.script_noteworthy);
			to.target = static_cast<target::scr_string_t>(from.target);
			to.animscript = static_cast<target::scr_string_t>(from.animscript);
			to.animscriptfunc = from.animscriptfunc;
			copy_same_layout(to.vLocalOrigin, from.vLocalOrigin);
			copy_same_layout(to.___u9, from.orientation);
			copy_same_layout(to.parent, from.parent);
			copy_same_layout(to.___u11, from.___u11);
			for (auto i = 0; i < 2; i++)
			{
				to.wOverlapNode[i] = static_cast<short>(convert_index(order, from.wOverlapNode[i]));
			}

			convert_links(from, to, order, allocator);
			copy_same_layout(node.dynamic, source.dynamic);
		}

		target::pathnode_tree_t* convert_tree(const pathnode_tree_t* source, tree_context& context);

		void fill_tree(const pathnode_tree_t& source, target::pathnode_tree_t& tree, tree_context& context)
		{
			tree.axis = source.axis;
			tree.dist = source.dist;
			if (source.axis >= 0)
			{
				tree.u.child[0] = convert_tree(source.u.child[0], context);
				tree.u.child[1] = convert_tree(source.u.child[1], context);
				return;
			}

			auto& leaf = tree.u.s;
			leaf.nodes = context.allocator.allocate_array<unsigned short>(source.u.s.nodeCount);
			for (auto i = 0; i < source.u.s.nodeCount; i++)
			{
				const auto node = convert_index(context.order, source.u.s.nodes[i]);
				if (node != 0xFFFF)
				{
					leaf.nodes[leaf.nodeCount++] = node;
				}
			}
		}

		target::pathnode_tree_t* convert_tree(const pathnode_tree_t* source, tree_context& context)
		{
			if (!source)
			{
				return nullptr;
			}

			if (const auto iter = context.trees.find(source); iter != context.trees.end())
			{
				return iter->second;
			}

			const auto tree = context.allocator.allocate<target::pathnode_tree_t>();
			context.trees[source] = tree;
			fill_tree(*source, *tree, context);
			return tree;
		}

		target::pathnode_tree_t* convert_tree_array(const pathnode_tree_t* sources, const int count, tree_context& context)
		{
			if (!sources)
			{
				return nullptr;
			}

			const auto trees = context.allocator.allocate_array<target::pathnode_tree_t>(count);
			for (auto i = 0; i < count; i++)
			{
				context.trees[&sources[i]] = &trees[i];
			}
			for (auto i = 0; i < count; i++)
			{
				fill_tree(sources[i], trees[i], context);
			}

			return trees;
		}

		bool read_bit(const char* bits, const std::size_t index)
		{
			return (static_cast<unsigned char>(bits[index / 8]) >> (index % 8)) & 1;
		}

		void set_bit(unsigned char* bits, const std::size_t index)
		{
			bits[index / 8] |= static_cast<unsigned char>(1 << (index % 8));
		}

		std::size_t get_pair_index(const std::size_t low, const std::size_t high)
		{
			return low + high * (high - 1) / 2;
		}

		void convert_visibility(const PathData& asset, target::PathData& new_asset, const node_order& order, utils::memory::allocator& allocator)
		{
			if (!asset.pathVis)
			{
				return;
			}

			const auto count = order.sources.size();
			new_asset.visBytes = static_cast<int>((get_pair_index(0, count) + 7) / 8);
			new_asset.pathVis = allocator.allocate_array<unsigned char>(new_asset.visBytes);
			for (auto high = 1ull; high < count; high++)
			{
				for (auto low = 0ull; low < high; low++)
				{
					if (read_bit(asset.pathVis, get_pair_index(order.sources[low], order.sources[high])))
					{
						set_bit(new_asset.pathVis, get_pair_index(low, high));
					}
				}
			}
		}

		void convert_no_peek_visibility(const PathData& asset, target::PathData& new_asset, const node_order& order, utils::memory::allocator& allocator)
		{
			const auto row_table_size = static_cast<int>(asset.nodeCount * sizeof(std::int16_t));
			if (asset.noPeekVisBytes <= row_table_size)
			{
				return;
			}

			const auto count = order.sources.size();
			const auto row_size = asset.nodeCount / 8 + 1;
			const auto new_row_size = count / 8 + 1;
			const auto* rows = asset.pathNoPeekVis + row_table_size;
			const auto row_count = (asset.noPeekVisBytes - row_table_size) / row_size;

			new_asset.noPeekVisBytes = static_cast<int>(count * sizeof(std::int16_t) + row_count * new_row_size);
			new_asset.pathNoPeekVis = allocator.allocate_array<unsigned char>(new_asset.noPeekVisBytes);
			auto* new_rows = new_asset.pathNoPeekVis + count * sizeof(std::int16_t);
			for (auto i = 0ull; i < count; i++)
			{
				std::memcpy(new_asset.pathNoPeekVis + i * sizeof(std::int16_t),
					asset.pathNoPeekVis + order.sources[i] * sizeof(std::int16_t), sizeof(std::int16_t));
				for (auto row = 0ull; row < row_count; row++)
				{
					if (read_bit(rows + row * row_size, order.sources[i]))
					{
						set_bit(new_rows + row * new_row_size, i);
					}
				}
			}
		}

		void convert_exposure(const PathData& asset, target::PathData& new_asset, const node_order& order, utils::memory::allocator& allocator)
		{
			if (!asset.pathExposure)
			{
				return;
			}

			const auto node_size = 33ull;
			const auto count = order.sources.size();
			const auto sky_list_size = (count + 7) / 8;
			const auto* sky_list = asset.pathExposure + asset.nodeCount * node_size;

			new_asset.exposureBytes = static_cast<int>(count * node_size + 2 * sky_list_size);
			new_asset.pathExposure = allocator.allocate_array<unsigned char>(new_asset.exposureBytes);
			auto* new_sky_lists = new_asset.pathExposure + count * node_size;
			for (auto i = 0ull; i < count; i++)
			{
				std::memcpy(new_asset.pathExposure + i * node_size, asset.pathExposure + order.sources[i] * node_size, node_size);
				if (read_bit(sky_list, order.sources[i]))
				{
					set_bit(new_sky_lists, i);
					set_bit(new_sky_lists + sky_list_size, i);
				}
			}
		}

		void convert_zones(const PathData& asset, target::PathData& new_asset, const node_order& order, utils::memory::allocator& allocator)
		{
			new_asset.zoneCount = asset.zoneCount;
			if (!asset.pathZones)
			{
				return;
			}

			new_asset.zonesBytes = static_cast<int>(order.sources.size());
			new_asset.pathZones = allocator.allocate_array<unsigned char>(new_asset.zonesBytes);
			for (auto i = 0ull; i < order.sources.size(); i++)
			{
				new_asset.pathZones[i] = static_cast<unsigned char>(asset.pathZones[order.sources[i]]);
			}
		}

		void convert_trees(const PathData& asset, target::PathData& new_asset, const node_order& order, utils::memory::allocator& allocator)
		{
			tree_context context{order, {}, allocator};
			new_asset.nodeTreeCount = asset.nodeTreeCount;
			new_asset.nodeTree = convert_tree_array(asset.nodeTree, asset.nodeTreeCount, context);

			if (!asset.dynamicNodeGroups)
			{
				return;
			}

			new_asset.dynamicNodeGroupCount = asset.dynamicNodeGroupCount;
			new_asset.dynamicNodeGroups = allocator.allocate_array<target::PathDynamicNodeGroup>(asset.dynamicNodeGroupCount);
			for (auto i = 0; i < asset.dynamicNodeGroupCount; i++)
			{
				const auto& from = asset.dynamicNodeGroups[i];
				auto& to = new_asset.dynamicNodeGroups[i];
				to.parentIndex = from.parentIndex;
				to.nodeTreeCount = from.nodeTreeCount;
				to.nodeTree = convert_tree_array(from.nodeTree, from.nodeTreeCount, context);
			}
		}

		target::PathData* convert(const PathData& asset, utils::memory::allocator& allocator)
		{
			const auto order = get_node_order(asset);
			const auto new_asset = allocator.allocate<target::PathData>();
			new_asset->name = allocator.duplicate_string(convert_map_name(asset.name));
			new_asset->parentIndexResolved = asset.parentIndexResolved;
			new_asset->version = 26;
			new_asset->nodeCount = static_cast<unsigned int>(order.sources.size());
			new_asset->nodes = allocator.allocate_array<target::pathnode_t>(new_asset->nodeCount);
			for (auto i = 0u; i < new_asset->nodeCount; i++)
			{
				convert_node(asset.nodes[order.sources[i]], new_asset->nodes[i], order, allocator);
			}

			convert_visibility(asset, *new_asset, order, allocator);
			convert_trees(asset, *new_asset, order, allocator);
			convert_exposure(asset, *new_asset, order, allocator);
			convert_no_peek_visibility(asset, *new_asset, order, allocator);
			convert_zones(asset, *new_asset, order, allocator);
			if (asset.pathDynStates)
			{
				ZONETOOL_WARNING("bot paths \"%s\": %d bytes of sight line states have no conversion", asset.name, asset.dynStatesBytes);
			}

			return new_asset;
		}

		bool is_traversal(const std::uint16_t type)
		{
			return type == NODE_NEGOTIATION_BEGIN || type == NODE_NEGOTIATION_END;
		}

		bool has_walkable_nodes(const PathData& asset)
		{
			const auto order = get_node_order(asset);
			return std::ranges::any_of(order.sources, [&](const std::uint32_t index)
			{
				const auto type = asset.nodes[index].constant.type;
				return type != NODE_ERROR && !is_traversal(type);
			});
		}

		std::vector<path_node> read_traversals(const PathData* asset, utils::memory::allocator& allocator)
		{
			std::vector<path_node> nodes;
			if (!asset)
			{
				return nodes;
			}

			const auto order = get_node_order(*asset);
			for (const auto source : order.sources)
			{
				if (!is_traversal(asset->nodes[source].constant.type))
				{
					continue;
				}

				target::pathnode_t node{};
				convert_node(asset->nodes[source], node, order, allocator);
				auto& traversal = nodes.emplace_back(path_node{node.constant, {}});
				for (auto i = 0; i < node.constant.totalLinkCount; i++)
				{
					traversal.links.push_back({node.constant.Links[i].nodeNum, true});
				}
			}

			return nodes;
		}

		std::vector<path_node> make_path_nodes(const PathData* source, const NavMeshData& navmesh, utils::memory::allocator& allocator)
		{
			auto nodes = read_traversals(source, allocator);
			std::vector<vec3> origins;
			for (const auto& node : nodes)
			{
				std::ranges::copy(node.constant.vLocalOrigin, origins.emplace_back().begin());
			}

			const auto waypoints = build_waypoints(nav_surface{navmesh}, origins);
			for (auto i = nodes.size(); i < waypoints.size(); i++)
			{
				auto& node = nodes.emplace_back().constant;
				node.type = target::NODE_PATHNODE;
				node.wOverlapNode[0] = -1;
				node.wOverlapNode[1] = -1;
				node.___u9.yaw_orient.localForward[0] = 1.0f;
				std::ranges::copy(waypoints[i].point.position, node.vLocalOrigin);
			}

			for (auto i = 0ull; i < nodes.size(); i++)
			{
				for (const auto link : waypoints[i].links)
				{
					if (std::ranges::find(nodes[i].links, link, &path_link::node) == nodes[i].links.end())
					{
						nodes[i].links.push_back({link, false});
					}
				}
			}

			return nodes;
		}

		void dump_paths(target::PathData* asset)
		{
			target::path_data::dump(asset);
			add_csv_row("aipaths", asset->name);

			auto link_count = 0u;
			for (auto i = 0u; i < asset->nodeCount; i++)
			{
				link_count += asset->nodes[i].constant.totalLinkCount;
			}

			ZONETOOL_INFO("bot paths \"%s\": %u nodes, %d zones, %u links", asset->name, asset->nodeCount - asset->zoneCount, asset->zoneCount, link_count);
		}
	}

	void dump(PathData* asset)
	{
		pending_paths = asset;
	}

	void dump_navmesh(NavMeshData* asset)
	{
		pending_navmesh = asset;
	}

	std::vector<std::array<float, 3>> finish(const zonetool::h1::clipMap_t* clipmap)
	{
		const auto* paths = std::exchange(pending_paths, nullptr);
		const auto* navmesh = std::exchange(pending_navmesh, nullptr);
		utils::memory::allocator allocator;
		if (paths && (has_walkable_nodes(*paths) || !navmesh || !clipmap))
		{
			dump_paths(convert(*paths, allocator));
			return {};
		}

		if (!navmesh || !clipmap)
		{
			return {};
		}

		const auto nodes = make_path_nodes(paths, *navmesh, allocator);
		if (nodes.empty())
		{
			ZONETOOL_WARNING("bot paths \"%s\": the navigation mesh has no area", navmesh->name);
			return {};
		}

		dump_paths(build_path_data(allocator.duplicate_string(convert_map_name(navmesh->name)), nodes, *clipmap, allocator));

		std::vector<vec3> origins;
		for (const auto& node : nodes)
		{
			if (node.constant.type == target::NODE_PATHNODE)
			{
				std::ranges::copy(node.constant.vLocalOrigin, origins.emplace_back().begin());
			}
		}

		return origins;
	}
}
