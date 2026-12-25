#include <std_include.hpp>

#include "../../include.hpp"
#include "path_builder.hpp"

#include <parallel.hpp>

namespace zonetool::iw7::converter::h1::aipaths
{
	namespace
	{
		namespace target = zonetool::h1;

		float get_distance(const target::pathnode_constant_t& a, const target::pathnode_constant_t& b, const int axis_count)
		{
			auto sum = 0.0f;
			for (auto axis = 0; axis < axis_count; axis++)
			{
				const auto offset = b.vLocalOrigin[axis] - a.vLocalOrigin[axis];
				sum += offset * offset;
			}

			return std::sqrt(sum);
		}

		vec3 get_eye(const target::pathnode_t& node, const float height)
		{
			const auto& origin = node.constant.vLocalOrigin;
			return {origin[0], origin[1], origin[2] + height};
		}

		void add_links(target::pathnode_constant_t& node, const std::size_t count, utils::memory::allocator& allocator)
		{
			node.totalLinkCount = static_cast<unsigned short>(count);
			node.Links = count ? allocator.allocate_array<target::pathlink_s>(count) : nullptr;
		}

		node_zones find_zones(const std::vector<path_node>& nodes)
		{
			node_zones zones{std::vector<std::uint8_t>(nodes.size(), 0xFF), {}};
			for (auto seed = 0ull; seed < nodes.size() && zones.neighbors.size() < 0xFF; seed++)
			{
				if (zones.nodes[seed] != 0xFF || nodes[seed].links.empty())
				{
					continue;
				}

				const auto zone = static_cast<std::uint8_t>(zones.neighbors.size());
				zones.neighbors.emplace_back();
				zones.nodes[seed] = zone;
				std::vector queue{seed};
				for (auto next = 0ull; next < queue.size(); next++)
				{
					for (const auto& link : nodes[queue[next]].links)
					{
						if (zones.nodes[link.node] == 0xFF && get_distance(nodes[seed].constant, nodes[link.node].constant, 2) <= 384.0f)
						{
							zones.nodes[link.node] = zone;
							queue.push_back(link.node);
						}
					}
				}
			}

			for (auto i = 0ull; i < nodes.size(); i++)
			{
				for (const auto& link : nodes[i].links)
				{
					const auto zone = zones.nodes[i];
					const auto neighbor = zones.nodes[link.node];
					if (zone != neighbor && zone != 0xFF && neighbor != 0xFF)
					{
						zones.neighbors[zone].insert(neighbor);
						zones.neighbors[neighbor].insert(zone);
					}
				}
			}

			return zones;
		}

		void add_path_nodes(target::PathData& asset, const std::vector<path_node>& nodes, utils::memory::allocator& allocator)
		{
			for (auto i = 0ull; i < nodes.size(); i++)
			{
				auto& node = asset.nodes[i].constant;
				node = nodes[i].constant;
				add_links(node, nodes[i].links.size(), allocator);
				for (auto j = 0ull; j < nodes[i].links.size(); j++)
				{
					const auto& link = nodes[i].links[j];
					node.Links[j].nodeNum = link.node;
					node.Links[j].negotiationLink = link.is_negotiation;
					node.Links[j].fDist = get_distance(node, nodes[link.node].constant, 2);
				}
			}
		}

		void set_zone_origin(target::pathnode_constant_t& zone_node, const std::vector<path_node>& nodes, const node_zones& zones, const std::size_t zone)
		{
			std::vector<const target::pathnode_constant_t*> members;
			target::pathnode_constant_t center{};
			for (auto i = 0ull; i < nodes.size(); i++)
			{
				if (zones.nodes[i] == zone)
				{
					members.push_back(&nodes[i].constant);
					center.vLocalOrigin[0] += nodes[i].constant.vLocalOrigin[0];
					center.vLocalOrigin[1] += nodes[i].constant.vLocalOrigin[1];
				}
			}

			center.vLocalOrigin[0] /= static_cast<float>(members.size());
			center.vLocalOrigin[1] /= static_cast<float>(members.size());
			const auto* nearest = std::ranges::min(members, {}, [&](const target::pathnode_constant_t* member)
			{
				return get_distance(center, *member, 2);
			});

			std::ranges::copy(nearest->vLocalOrigin, zone_node.vLocalOrigin);
		}

		void add_zones(target::PathData& asset, const std::vector<path_node>& nodes, const node_zones& zones, utils::memory::allocator& allocator)
		{
			auto* zone_nodes = asset.nodes + nodes.size();
			for (auto i = 0ull; i < zones.neighbors.size(); i++)
			{
				zone_nodes[i].constant.wOverlapNode[0] = -1;
				zone_nodes[i].constant.wOverlapNode[1] = -1;
				set_zone_origin(zone_nodes[i].constant, nodes, zones, i);
			}

			for (auto i = 0ull; i < zones.neighbors.size(); i++)
			{
				auto& node = zone_nodes[i].constant;
				add_links(node, zones.neighbors[i].size(), allocator);
				auto* link = node.Links;
				for (const auto neighbor : zones.neighbors[i])
				{
					link->nodeNum = static_cast<unsigned short>(nodes.size() + neighbor);
					link->fDist = get_distance(node, zone_nodes[neighbor].constant, 3);
					link++;
				}
			}

			asset.zoneCount = static_cast<int>(zones.neighbors.size());
			asset.zonesBytes = static_cast<int>(asset.nodeCount);
			asset.pathZones = allocator.allocate_array<unsigned char>(asset.nodeCount);
			std::ranges::copy(zones.nodes, asset.pathZones);
			std::iota(asset.pathZones + nodes.size(), asset.pathZones + asset.nodeCount, static_cast<unsigned char>(0));
		}

		target::pathnode_tree_t* add_tree(target::PathData& asset, const std::span<unsigned short> nodes)
		{
			box bounds;
			for (const auto node : nodes)
			{
				bounds.include(get_eye(asset.nodes[node], 0.0f));
			}

			auto* tree = &asset.nodeTree[asset.nodeTreeCount++];
			const auto axis = bounds.max[1] - bounds.min[1] > bounds.max[0] - bounds.min[0] ? 1 : 0;
			if (nodes.size() < 4 || bounds.max[axis] - bounds.min[axis] <= 192.0f)
			{
				tree->axis = -1;
				tree->u.s.nodeCount = static_cast<int>(nodes.size());
				tree->u.s.nodes = nodes.data();
				return tree;
			}

			tree->axis = axis;
			tree->dist = (bounds.min[axis] + bounds.max[axis]) * 0.5f;
			const auto above = std::ranges::partition(nodes, [&](const unsigned short node)
			{
				return asset.nodes[node].constant.vLocalOrigin[axis] < tree->dist;
			});

			const auto below_count = nodes.size() - above.size();
			tree->u.child[0] = add_tree(asset, nodes.first(below_count));
			tree->u.child[1] = add_tree(asset, nodes.subspan(below_count));
			return tree;
		}

		std::vector<std::uint8_t> count_routes(const target::PathData& asset)
		{
			std::vector<double> routes(asset.nodeCount);
			for (auto start = 0u; start < asset.nodeCount; start++)
			{
				std::vector distances(asset.nodeCount, std::numeric_limits<float>::max());
				std::vector<unsigned int> parents(asset.nodeCount, start);
				std::vector<unsigned int> order;
				std::vector<bool> closed(asset.nodeCount);
				std::priority_queue<std::pair<float, unsigned int>, std::vector<std::pair<float, unsigned int>>, std::greater<>> open;
				distances[start] = 0.0f;
				open.emplace(0.0f, start);
				while (!open.empty())
				{
					const auto [distance, index] = open.top();
					open.pop();
					if (closed[index])
					{
						continue;
					}

					closed[index] = true;
					order.push_back(index);
					const auto& node = asset.nodes[index].constant;
					for (auto i = 0; i < node.totalLinkCount; i++)
					{
						const auto& link = node.Links[i];
						if (distance + link.fDist < distances[link.nodeNum])
						{
							distances[link.nodeNum] = distance + link.fDist;
							parents[link.nodeNum] = index;
							open.emplace(distances[link.nodeNum], link.nodeNum);
						}
					}
				}

				std::vector<double> targets(asset.nodeCount);
				for (const auto index : order | std::views::drop(1) | std::views::reverse)
				{
					routes[index] += targets[index];
					targets[parents[index]] += targets[index] + 1.0;
				}
			}

			const auto most = std::max(1.0, std::ranges::max(routes));
			std::vector<std::uint8_t> result;
			std::ranges::transform(routes, std::back_inserter(result), [&](const double count)
			{
				return static_cast<std::uint8_t>(std::lround(count / most * 255.0));
			});

			return result;
		}

		std::vector<std::uint8_t> find_visible_stances(const target::PathData& asset, const sight_lines& sight)
		{
			const std::array eye_heights{60.0f, 40.0f, 20.0f}; // stand, crouch, prone
			std::vector<std::uint8_t> stances(static_cast<std::size_t>(asset.nodeCount) * asset.nodeCount);
			parallel::for_each(stances.size(), asset.nodeCount, [&](const std::size_t begin, const std::size_t end)
			{
				for (auto i = begin; i < end; i++)
				{
					const auto from = i / asset.nodeCount;
					const auto to = i % asset.nodeCount;
					const auto target_eye = get_eye(asset.nodes[to], eye_heights[0]);
					while (from != to && stances[i] < eye_heights.size()
						&& sight.is_clear(get_eye(asset.nodes[from], eye_heights[stances[i]]), target_eye))
					{
						stances[i]++;
					}
				}
			});

			return stances;
		}

		void add_visibility(target::PathData& asset, const std::vector<std::uint8_t>& stances, utils::memory::allocator& allocator)
		{
			const auto count = static_cast<std::size_t>(asset.nodeCount);
			asset.visBytes = static_cast<int>((count * (count - 1) / 2 + 7) / 8);
			asset.pathVis = allocator.allocate_array<unsigned char>(asset.visBytes);
			for (auto high = 1ull; high < count; high++)
			{
				for (auto low = 0ull; low < high; low++)
				{
					if (stances[high * count + low])
					{
						const auto bit = low + high * (high - 1) / 2;
						asset.pathVis[bit >> 3] |= static_cast<unsigned char>(1 << (bit & 7));
					}
				}
			}
		}

		std::size_t get_sector(const target::pathnode_t& from, const target::pathnode_t& to)
		{
			const auto& a = from.constant.vLocalOrigin;
			const auto& b = to.constant.vLocalOrigin;
			const auto turns = std::atan2(b[1] - a[1], b[0] - a[0]) / (2.0f * std::numbers::pi_v<float>);
			return static_cast<std::size_t>((turns + 0.5f) * 8.0f) & 7;
		}

		void add_exposure(target::PathData& asset, const std::vector<std::uint8_t>& stances, const sight_lines& sight, utils::memory::allocator& allocator)
		{
			const auto count = static_cast<std::size_t>(asset.nodeCount);
			const auto sky_list_size = (count + 7) / 8;
			const auto traffic = count_routes(asset);
			asset.exposureBytes = static_cast<int>(count * 33 + 2 * sky_list_size);
			asset.pathExposure = allocator.allocate_array<unsigned char>(asset.exposureBytes);
			auto* sky_lists = asset.pathExposure + count * 33;
			for (auto i = 0ull; i < count; i++)
			{
				const auto& node = asset.nodes[i];
				std::array<float, 32> values{};
				for (auto j = 0ull; j < count; j++)
				{
					const auto stance_count = stances[i * count + j];
					if (!stance_count)
					{
						continue;
					}

					const auto sector = get_sector(node, asset.nodes[j]);
					const auto range = get_distance(node.constant, asset.nodes[j].constant, 3) / 96.0f;
					for (auto stance = 0ull; stance < stance_count; stance++)
					{
						values[stance * 8 + sector] = std::max(values[stance * 8 + sector], range);
					}

					values[24 + sector] += static_cast<float>(traffic[j]) / 8.0f;
				}

				auto* bytes = asset.pathExposure + i * 33;
				std::ranges::transform(values, bytes, [](const float value)
				{
					return static_cast<unsigned char>(std::lround(std::min(value, 255.0f)));
				});
				bytes[32] = traffic[i];

				if (sight.is_clear(get_eye(node, 60.0f), get_eye(node, 100000.0f)))
				{
					sky_lists[i >> 3] |= static_cast<unsigned char>(1 << (i & 7));
					sky_lists[sky_list_size + (i >> 3)] |= static_cast<unsigned char>(1 << (i & 7));
				}
			}
		}

		sight_lines make_sight_lines(const std::vector<path_node>& nodes, const target::clipMap_t& clipmap, const std::vector<sight_triangle>& blockers)
		{
			box bounds;
			for (const auto& node : nodes)
			{
				const auto& origin = node.constant.vLocalOrigin;
				bounds.include(vec3{origin[0], origin[1], origin[2]});
				bounds.include(vec3{origin[0], origin[1], origin[2] + 2048.0f});
			}

			return {clipmap, bounds, blockers};
		}
	}

	zonetool::h1::PathData* build_path_data(const char* name, const std::vector<path_node>& nodes, const zonetool::h1::clipMap_t& clipmap,
		utils::memory::allocator& allocator, const std::vector<sight_triangle>& blockers)
	{
		const auto zones = find_zones(nodes);
		auto* asset = allocator.allocate<zonetool::h1::PathData>();
		asset->name = name;
		asset->version = 26;
		asset->nodeCount = static_cast<unsigned int>(nodes.size() + zones.neighbors.size());
		asset->nodes = allocator.allocate_array<zonetool::h1::pathnode_t>(asset->nodeCount);
		add_path_nodes(*asset, nodes, allocator);
		add_zones(*asset, nodes, zones, allocator);

		auto* tree_nodes = allocator.allocate_array<unsigned short>(nodes.size());
		std::iota(tree_nodes, tree_nodes + nodes.size(), static_cast<unsigned short>(0));
		asset->nodeTree = allocator.allocate_array<zonetool::h1::pathnode_tree_t>(2 * nodes.size());
		add_tree(*asset, {tree_nodes, nodes.size()});

		const auto sight = make_sight_lines(nodes, clipmap, blockers);
		const auto stances = find_visible_stances(*asset, sight);
		add_visibility(*asset, stances, allocator);
		add_exposure(*asset, stances, sight, allocator);
		return asset;
	}
}
