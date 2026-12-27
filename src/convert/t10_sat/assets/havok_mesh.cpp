#include <std_include.hpp>
#include "havok_mesh.hpp"

namespace zonetool::t10::converter::sat::havok
{
	namespace
	{
		constexpr auto bit_scale = 512.0f;

		std::array<std::uint16_t, 3> quantize(const vec3& point, const std::array<std::int32_t, 3>& offset)
		{
			std::array<std::uint16_t, 3> result{};
			for (auto axis = 0u; axis < 3; axis++)
			{
				const auto value = std::llround(point[axis] * bit_scale) - offset[axis];
				result[axis] = static_cast<std::uint16_t>(std::clamp<long long>(value, 0, 0xFFFF));
			}

			return result;
		}

		std::size_t count_points(const std::vector<mesh_primitive>& primitives, const std::span<const std::uint32_t> items)
		{
			std::set<std::array<long long, 3>> points;
			for (const auto item : items)
			{
				for (const auto& point : primitives[item].points)
				{
					points.insert({std::llround(point[0] * bit_scale), std::llround(point[1] * bit_scale), std::llround(point[2] * bit_scale)});
				}
			}

			return points.size();
		}

		template <typename T>
		void sort_by_center(const std::span<std::uint32_t> items, const int axis, const T& get_box)
		{
			std::ranges::sort(items, {}, [&](const std::uint32_t item)
			{
				const auto box = get_box(item);
				return box.min[axis] + box.max[axis];
			});
		}

		template <typename T>
		bounds merge_boxes(const std::span<const std::uint32_t> items, const T& get_box)
		{
			bounds result;
			for (const auto item : items)
			{
				result.add(get_box(item));
			}

			return result;
		}

		void split_sections(const std::vector<mesh_primitive>& primitives, const std::span<std::uint32_t> items,
			std::vector<std::vector<std::uint32_t>>& sections)
		{
			const auto get_box = [&](const std::uint32_t item) { return primitives[item].box(); };
			const auto box = merge_boxes(items, get_box);
			const auto axis = box.longest_axis();
			if (items.size() == 1 || (items.size() <= 32 && (box.max[axis] - box.min[axis]) * bit_scale < 65000.0f && count_points(primitives, items) <= 256))
			{
				sections.emplace_back(items.begin(), items.end());
				return;
			}

			sort_by_center(items, axis, get_box);
			split_sections(primitives, items.subspan(0, items.size() / 2), sections);
			split_sections(primitives, items.subspan(items.size() / 2), sections);
		}

		bvh_node make_bvh_node()
		{
			bvh_node result{};
			for (auto& axis : result.low)
			{
				axis.fill(0xFF);
			}

			return result;
		}

		void set_bvh_slot(bvh_node& entry, const std::size_t slot, const bounds& box, const mesh_section& section)
		{
			for (auto axis = 0u; axis < 3; axis++)
			{
				const auto scale = section.bvh_scale[axis];
				const auto offset = section.bvh_offset[axis];
				auto low = static_cast<int>(std::floor(box.min[axis] / scale)) - offset;
				auto high = static_cast<int>(std::ceil(box.max[axis] / scale)) - offset;
				while (low > 0 && static_cast<float>(low + offset) * scale > box.min[axis])
				{
					low--;
				}
				while (high < 0xFF && static_cast<float>(high + offset) * scale < box.max[axis])
				{
					high++;
				}

				entry.low[axis][slot] = static_cast<std::uint8_t>(std::clamp(low, 0, 0xFF));
				entry.high[axis][slot] = static_cast<std::uint8_t>(std::clamp(high, 0, 0xFF));
			}
		}

		void build_bvh_node(mesh_section& section, const std::size_t index, const std::vector<bounds>& boxes, const std::span<std::uint32_t> items)
		{
			const auto get_box = [&](const std::uint32_t item) { return boxes[item]; };
			sort_by_center(items, merge_boxes(items, get_box).longest_axis(), get_box);

			if (items.size() <= 4)
			{
				std::vector<std::uint32_t> leaf(items.begin(), items.end());
				if (leaf.size() >= 3) // leaf when data[2] > data[3]
				{
					std::swap(*std::ranges::max_element(leaf), leaf[2]);
				}

				for (std::size_t slot = 0; slot < leaf.size(); slot++)
				{
					set_bvh_slot(section.nodes[index], slot, boxes[leaf[slot]], section);
					section.nodes[index].data[slot] = static_cast<std::uint8_t>(leaf[slot]);
				}

				if (leaf.size() < 3)
				{
					section.nodes[index].data[2] = 1;
				}
				return;
			}

			const auto groups = std::min<std::size_t>(4, (items.size() + 3) / 4);
			const auto first_child = section.nodes.size();
			section.nodes.resize(first_child + groups, make_bvh_node());
			for (std::size_t slot = 0; slot < 4; slot++)
			{
				section.nodes[index].data[slot] = static_cast<std::uint8_t>(first_child + std::min(slot, groups - 1));
			}

			for (std::size_t group = 0; group < groups; group++)
			{
				const auto begin = items.size() * group / groups;
				const auto group_items = items.subspan(begin, items.size() * (group + 1) / groups - begin);
				set_bvh_slot(section.nodes[index], group, merge_boxes(group_items, get_box), section);
				build_bvh_node(section, first_child + group, boxes, group_items);
			}
		}

		mesh_section build_section(const std::vector<mesh_primitive>& primitives, const std::vector<std::uint32_t>& items)
		{
			mesh_section section{};
			const auto source_box = merge_boxes(items, [&](const std::uint32_t item) { return primitives[item].box(); });
			for (auto axis = 0u; axis < 3; axis++)
			{
				section.offset[axis] = static_cast<std::int32_t>(std::floor(source_box.min[axis] * bit_scale));
			}

			section.interior.resize((items.size() * 2 + 7) / 8);
			std::map<std::array<std::uint16_t, 3>, std::uint8_t> vertex_ids;
			std::vector<bounds> boxes;
			for (std::size_t i = 0; i < items.size(); i++)
			{
				const auto& primitive = primitives[items[i]];
				auto& ids = section.primitives.emplace_back();
				bounds box;
				for (auto corner = 0u; corner < 4; corner++)
				{
					const auto vertex = quantize(primitive.points[corner], section.offset);
					const auto [entry, inserted] = vertex_ids.try_emplace(vertex, static_cast<std::uint8_t>(section.vertices.size()));
					if (inserted)
					{
						section.vertices.push_back(vertex);
					}

					ids[corner] = entry->second;
					box.add(vec3{static_cast<float>(section.offset[0] + vertex[0]) / bit_scale, static_cast<float>(section.offset[1] + vertex[1]) / bit_scale,
						static_cast<float>(section.offset[2] + vertex[2]) / bit_scale});
				}

				if (!primitive.is_quad)
				{
					ids[3] = ids[2];
				}

				section.interior[i / 4] |= static_cast<std::uint8_t>(primitive.interior_triangles << (i % 4 * 2));
				section.shape_tags.push_back(primitive.shape_tag);
				section.box.add(box);
				boxes.push_back(box);
			}

			for (auto axis = 0u; axis < 3; axis++)
			{
				const auto extent = section.box.max[axis] - section.box.min[axis];
				const auto magnitude = std::max(std::abs(section.box.min[axis]), std::abs(section.box.max[axis]));
				section.bvh_scale[axis] = std::max({extent / 250.0f, magnitude / 32000.0f, 1.0f / (bit_scale * 16.0f)});
				section.bvh_offset[axis] = static_cast<std::int32_t>(std::floor(section.box.min[axis] / section.bvh_scale[axis]));
			}

			std::vector<std::uint32_t> local_items(items.size());
			std::iota(local_items.begin(), local_items.end(), 0u);
			section.nodes.push_back(make_bvh_node());
			build_bvh_node(section, 0, boxes, local_items);
			return section;
		}

		void build_tree_node(std::vector<tree_node>& nodes, const std::size_t index, const std::vector<bounds>& boxes, const std::span<std::uint32_t> items)
		{
			const auto get_box = [&](const std::uint32_t item) { return boxes[item]; };
			nodes[index].is_leaf = items.size() <= 4;
			if (nodes[index].is_leaf)
			{
				for (const auto item : items)
				{
					nodes[index].children.push_back({boxes[item], item});
				}
				return;
			}

			sort_by_center(items, merge_boxes(items, get_box).longest_axis(), get_box);
			const auto groups = std::min<std::size_t>(4, (items.size() + 3) / 4);
			const auto first_child = nodes.size();
			nodes.resize(first_child + groups);
			for (std::size_t group = 0; group < groups; group++)
			{
				const auto begin = items.size() * group / groups;
				const auto group_items = items.subspan(begin, items.size() * (group + 1) / groups - begin);
				nodes[index].children.push_back({merge_boxes(group_items, get_box), static_cast<std::uint32_t>(first_child + group)});
				build_tree_node(nodes, first_child + group, boxes, group_items);
			}
		}

		template <typename T>
		node make_integers(const T& values)
		{
			std::vector<node> elements;
			for (const auto value : values)
			{
				elements.push_back(node::make_integer(value));
			}

			return node::make_array(std::move(elements));
		}

		node make_float3(const float x, const float y, const float z)
		{
			return node::make_record("hkFloat3", {{"x", node::make_real(x)}, {"y", node::make_real(y)}, {"z", node::make_real(z)}});
		}

		node make_float4(const std::array<float, 4>& values)
		{
			std::vector<node> elements;
			for (const auto value : values)
			{
				elements.push_back(node::make_real(value));
			}

			return node::make_array(std::move(elements));
		}

		node make_section(const mesh_section& section, const bool is_last)
		{
			std::vector<node> nodes;
			for (const auto& entry : section.nodes)
			{
				nodes.push_back(node::make_record("hknpAabb8TreeNode",
				{
					{"lx", node::make_integer(std::bit_cast<std::uint32_t>(entry.low[0]))},
					{"hx", node::make_integer(std::bit_cast<std::uint32_t>(entry.high[0]))},
					{"ly", node::make_integer(std::bit_cast<std::uint32_t>(entry.low[1]))},
					{"hy", node::make_integer(std::bit_cast<std::uint32_t>(entry.high[1]))},
					{"lz", node::make_integer(std::bit_cast<std::uint32_t>(entry.low[2]))},
					{"hz", node::make_integer(std::bit_cast<std::uint32_t>(entry.high[2]))},
					{"data", make_integers(entry.data)},
				}));
			}

			std::vector<node> primitives;
			for (const auto& ids : section.primitives)
			{
				primitives.push_back(node::make_record("hknpMeshShape::GeometrySection::Primitive",
				{
					{"aId", node::make_integer(ids[0])},
					{"bId", node::make_integer(ids[1])},
					{"cId", node::make_integer(ids[2])},
					{"dId", node::make_integer(ids[3])},
				}));
			}

			std::vector<std::uint8_t> vertices;
			for (const auto& vertex : section.vertices)
			{
				for (const auto value : vertex)
				{
					vertices.push_back(static_cast<std::uint8_t>(value));
					vertices.push_back(static_cast<std::uint8_t>(value >> 8));
				}
			}
			vertices.resize(vertices.size() + (is_last ? 2 : 0));

			return node::make_record("hknpMeshShape::GeometrySection",
			{
				{"sectionBvh", node::make_array(std::move(nodes))},
				{"primitives", node::make_array(std::move(primitives))},
				{"vertexBuffer", make_integers(vertices)},
				{"interiorPrimitiveBitField", make_integers(section.interior)},
				{"sectionOffset", make_integers(section.offset)},
				{"bitScale8Inv", make_float3(section.bvh_scale[0], section.bvh_scale[1], section.bvh_scale[2])},
				{"bitOffset", make_integers(section.bvh_offset)},
			});
		}

		node make_tag_table(const std::vector<mesh_section>& sections)
		{
			std::vector<node> table;
			const auto add_entry = [&](const std::size_t key, const std::uint16_t shape_tag)
			{
				table.push_back(node::make_record("hknpMeshShape::ShapeTagTableEntry",
				{
					{"meshPrimitiveKey", node::make_integer(static_cast<std::int64_t>(key))},
					{"shapeTag", node::make_integer(shape_tag)},
				}));
			};

			for (std::size_t section = 0; section < sections.size(); section++)
			{
				const auto& shape_tags = sections[section].shape_tags;
				for (std::size_t primitive = 0; primitive < shape_tags.size(); primitive++)
				{
					if (table.empty() || table.back()["shapeTag"].integer != shape_tags[primitive])
					{
						add_entry(section << 9 | primitive << 1, shape_tags[primitive]);
					}
				}
			}

			add_entry(sections.size() << 9 | 0x1FE, 0xFFFF);
			return node::make_array(std::move(table));
		}

		std::unordered_map<std::uint32_t, bounds> read_primitive_boxes(const node& tree, const tree_reader& source)
		{
			auto nodes = tree["nodes"];
			source.unpack(nodes);
			std::unordered_map<std::uint32_t, bounds> result;
			for (const auto& entry : nodes.elements)
			{
				for (std::size_t slot = 0; entry["isLeaf"].integer && slot < 4; slot++)
				{
					bounds box;
					box.min = {static_cast<float>(entry["lx"].elements[slot].real), static_cast<float>(entry["ly"].elements[slot].real),
						static_cast<float>(entry["lz"].elements[slot].real)};
					box.max = {static_cast<float>(entry["hx"].elements[slot].real), static_cast<float>(entry["hy"].elements[slot].real),
						static_cast<float>(entry["hz"].elements[slot].real)};
					result.emplace(static_cast<std::uint32_t>(entry["data"].elements[slot].integer), box);
				}
			}

			return result;
		}

		template <typename T>
		std::vector<T> read_integers(const node& array, const tree_reader& source)
		{
			auto unpacked = array;
			source.unpack(unpacked);
			std::vector<T> result;
			for (const auto& element : unpacked.elements)
			{
				result.push_back(static_cast<T>(element.integer));
			}

			return result;
		}

		vec3 read_vec3(const node& vector)
		{
			return {static_cast<float>(vector.elements.at(0).real), static_cast<float>(vector.elements.at(1).real), static_cast<float>(vector.elements.at(2).real)};
		}
	}

	void bounds::add(const vec3& point)
	{
		for (auto axis = 0u; axis < 3; axis++)
		{
			this->min[axis] = std::min(this->min[axis], point[axis]);
			this->max[axis] = std::max(this->max[axis], point[axis]);
		}
	}

	void bounds::add(const bounds& other)
	{
		this->add(other.min);
		this->add(other.max);
	}

	int bounds::longest_axis() const
	{
		const vec3 extent{this->max[0] - this->min[0], this->max[1] - this->min[1], this->max[2] - this->min[2]};
		return static_cast<int>(std::ranges::max_element(extent) - extent.begin());
	}

	bounds mesh_primitive::box() const
	{
		bounds result;
		for (const auto& point : this->points)
		{
			result.add(point);
		}

		return result;
	}

	std::vector<tree_node> make_box_tree(const std::vector<bounds>& boxes)
	{
		std::vector<std::uint32_t> items(boxes.size());
		std::iota(items.begin(), items.end(), 0u);
		std::vector<tree_node> result(2);
		build_tree_node(result, 1, boxes, items);
		return result;
	}

	node make_simd_tree(const std::vector<tree_node>& nodes)
	{
		std::vector<std::uint32_t> parents(nodes.size());
		std::vector<std::uint32_t> depths(nodes.size());
		std::vector<std::uint32_t> leaf_counts(nodes.size());
		const auto visit = [&](const auto& self, const std::uint32_t index) -> void
		{
			const auto& entry = nodes.at(index);
			depths[index] = 1;
			for (const auto& child : entry.children)
			{
				if (entry.is_leaf)
				{
					leaf_counts[index]++;
					continue;
				}

				parents.at(child.data) = index;
				self(self, child.data);
				depths[index] = std::max(depths[index], depths[child.data] + 1);
				leaf_counts[index] += leaf_counts[child.data];
			}
		};

		if (nodes.size() > 1)
		{
			visit(visit, 1);
		}

		const auto empty_low = std::bit_cast<float>(0x7F7FFFEEu);
		std::vector<node> elements;
		for (std::size_t i = 0; i < nodes.size(); i++)
		{
			std::array<std::array<float, 4>, 3> low;
			std::array<std::array<float, 4>, 3> high;
			low.fill({empty_low, empty_low, empty_low, empty_low});
			high.fill({-empty_low, -empty_low, -empty_low, -empty_low});
			std::array<std::uint32_t, 4> data{};
			data.fill(nodes[i].is_leaf ? 0xFFFFFFFF : 0);
			for (std::size_t slot = 0; slot < nodes[i].children.size(); slot++)
			{
				const auto& child = nodes[i].children[slot];
				for (auto axis = 0u; axis < 3; axis++)
				{
					low[axis][slot] = child.box.min[axis];
					high[axis][slot] = child.box.max[axis];
				}
				data[slot] = child.data;
			}

			elements.push_back(node::make_record("hkcdSimdTreeNamespace::Node",
			{
				{"lx", make_float4(low[0])},
				{"hx", make_float4(high[0])},
				{"ly", make_float4(low[1])},
				{"hy", make_float4(high[1])},
				{"lz", make_float4(low[2])},
				{"hz", make_float4(high[2])},
				{"data", make_integers(data)},
				{"filterMasks", {}},
				{"flags", node::make_integer(nodes[i].is_leaf)},
				{"maxDepth", node::make_integer(depths[i])},
				{"splittingAxisCache", {}},
				{"numAddRemoveOperationsSinceLastRebalance", {}},
				{"parent", node::make_integer(parents[i])},
				{"numLeaves", node::make_integer(leaf_counts[i])},
			}));
		}

		return node::make_record("hkcdSimdTreeNamespace::hkcdSimdTree",
		{
			{"nodes", node::make_array(std::move(elements))},
			{"root", node::make_integer(1)},
			{"firstFreeIndex", node::make_integer(0)},
			{"firstDeferredFreeIndex", node::make_integer(0)},
			{"isCompact", node::make_integer(1)},
			{"workaroundOnInvalidData", node::make_integer(0)},
		});
	}

	node make_mesh_shape(const std::vector<mesh_primitive>& primitives, node properties)
	{
		std::vector<std::uint32_t> items(primitives.size());
		std::iota(items.begin(), items.end(), 0u);
		std::vector<std::vector<std::uint32_t>> section_items;
		split_sections(primitives, items, section_items);

		std::vector<mesh_section> sections;
		for (const auto& section : section_items)
		{
			sections.push_back(build_section(primitives, section));
		}

		std::vector<node> section_nodes;
		for (std::size_t i = 0; i < sections.size(); i++)
		{
			section_nodes.push_back(make_section(sections[i], i + 1 == sections.size()));
		}

		std::vector<bounds> boxes;
		std::ranges::transform(sections, std::back_inserter(boxes), &mesh_section::box);

		return node::make_record("hknpMeshShape",
		{
			{"sizeAndFlags", {}},
			{"refCount", {}},
			{"type", node::make_integer(7)},
			{"dispatchType", node::make_integer(2)},
			{"flags", node::make_integer(0x4000)},
			{"numShapeKeyBits", node::make_integer(9 + std::bit_width(sections.size() - 1))},
			{"properties", std::move(properties)},
			{"userData", node::make_integer(0)},
			{"shapeTagCodecInfo", node::make_integer(0xFFFFFFFF)},
			{"vertexConversionUtil", node::make_record("hknpMeshShapeVertexConversionUtil",
			{
				{"bitScale16", make_float4({bit_scale, bit_scale, bit_scale, 0.0f})},
				{"bitScale16Inv", make_float4({1.0f / bit_scale, 1.0f / bit_scale, 1.0f / bit_scale, 0.0f})},
			})},
			{"shapeTagTable", make_tag_table(sections)},
			{"topLevelTree", make_simd_tree(make_box_tree(boxes))},
			{"geometrySections", node::make_array(std::move(section_nodes))},
			{"primitiveMapping", {}},
		});
	}

	std::vector<mesh_primitive> read_compressed_mesh(const node& shape, const tree_reader& source)
	{
		const auto& mesh_tree = (*shape["data"].target)["meshTree"];
		const auto interior = read_integers<std::uint32_t>(shape["triangleIsInterior"]["words"], source);
		const auto domain_min = read_vec3(mesh_tree["domain"]["min"]);
		const auto domain_max = read_vec3(mesh_tree["domain"]["max"]);
		const auto shared_indices = read_integers<std::uint16_t>(mesh_tree["sharedVerticesIndex"], source);
		const auto shared_vertices = read_integers<std::uint64_t>(mesh_tree["sharedVertices"], source);
		const auto packed_vertices = read_integers<std::uint32_t>(mesh_tree["packedVertices"], source);
		auto primitives = mesh_tree["primitives"];
		source.unpack(primitives);
		auto data_runs = mesh_tree["primitiveDataRuns"];
		source.unpack(data_runs);

		std::vector<mesh_primitive> result;
		const auto& sections = mesh_tree["sections"].elements;
		for (std::size_t section_index = 0; section_index < sections.size(); section_index++)
		{
			const auto& section = sections[section_index];
			const auto packed_count = static_cast<std::uint32_t>(section["numPackedVertices"].integer);
			const auto& codec = section["codecParms"].elements;

			const auto get_vertex = [&](const std::uint32_t index) -> vec3
			{
				vec3 position{};
				if (index < packed_count)
				{
					const auto packed = packed_vertices.at(section["firstPackedVertexIndex"].integer + index);
					const std::array<std::uint32_t, 3> raw{packed & 0x7FF, (packed >> 11) & 0x7FF, packed >> 22};
					for (auto axis = 0u; axis < 3; axis++)
					{
						position[axis] = static_cast<float>(codec[axis].real + raw[axis] * codec[3 + axis].real);
					}
					return position;
				}

				const auto page_start = static_cast<std::size_t>(section["page"].integer) * 0x10000;
				const auto shared = shared_vertices.at(page_start + shared_indices.at(section["firstSharedVertexIndex"].integer + index - packed_count));
				const std::array<std::uint64_t, 3> raw{shared & 0x1FFFFF, (shared >> 21) & 0x1FFFFF, shared >> 42};
				const std::array<std::uint64_t, 3> steps{1 << 21, 1 << 21, 1 << 22};
				for (auto axis = 0u; axis < 3; axis++)
				{
					position[axis] = domain_min[axis] + static_cast<float>(raw[axis]) * (domain_max[axis] - domain_min[axis]) / static_cast<float>(steps[axis]);
				}
				return position;
			};

			const auto get_shape_tag = [&](const std::int64_t primitive)
			{
				const auto first_run = section["firstDataRunIndex"].integer;
				for (auto run = first_run; run < first_run + section["numDataRuns"].integer; run++)
				{
					const auto& entry = data_runs.elements.at(run);
					if (primitive >= entry["index"].integer && primitive < entry["index"].integer + entry["count"].integer)
					{
						return static_cast<std::uint16_t>(entry["value"].integer);
					}
				}

				throw std::runtime_error("havok mesh: primitive without a shape tag");
			};

			for (std::int64_t i = 0; i < section["numPrimitives"].integer; i++)
			{
				const auto& indices = primitives.elements.at(section["firstPrimitiveIndex"].integer + i)["indices"].elements;
				std::array<std::uint32_t, 4> ids{};
				std::ranges::transform(indices, ids.begin(), [](const node& index) { return static_cast<std::uint32_t>(index.integer); });
				mesh_primitive primitive{};
				primitive.is_quad = ids[2] != ids[3];
				primitive.shape_tag = get_shape_tag(i);
				const auto key = section_index << 8 | static_cast<std::size_t>(i) << 1;
				primitive.interior_triangles = key / 32 < interior.size() ? interior[key / 32] >> (key % 32) & (primitive.is_quad ? 3 : 1) : 0;
				std::ranges::transform(ids, primitive.points.begin(), get_vertex);
				result.push_back(primitive);
			}
		}

		return result;
	}

	std::vector<convex_primitive> read_compressed_convexes(const node& shape, const tree_reader& source)
	{
		const auto& data = *shape["data"].target;
		const auto& mesh_tree = data["meshTree"];
		const auto shared_indices = read_integers<std::uint16_t>(mesh_tree["sharedVerticesIndex"], source);
		const auto shared_vertices = read_integers<std::uint64_t>(mesh_tree["sharedVertices"], source);
		const auto boxes = read_primitive_boxes(data["simdTree"], source);
		auto primitives = mesh_tree["primitives"];
		source.unpack(primitives);

		std::vector<convex_primitive> result;
		const auto& sections = mesh_tree["sections"].elements;
		for (std::size_t section_index = 0; section_index < sections.size(); section_index++)
		{
			const auto& section = sections[section_index];
			for (std::int64_t i = 0; i < section["numPrimitives"].integer; i++)
			{
				const auto& indices = primitives.elements.at(section["firstPrimitiveIndex"].integer + i)["indices"].elements;
				if (indices[2].integer != 3) // extern shape reference
				{
					continue;
				}

				const auto entry = static_cast<std::size_t>(section["firstSharedVertexIndex"].integer + indices[0].integer);
				const auto count = static_cast<std::size_t>(shared_indices.at(entry) >> 8);
				const auto& box = boxes.at(static_cast<std::uint32_t>(section_index << 8 | static_cast<std::size_t>(i) << 1));
				convex_primitive primitive{};
				primitive.radius = std::bit_cast<float>(static_cast<std::uint32_t>(shared_indices.at(entry + 2)) << 16);
				for (std::size_t j = 0; j < count; j++)
				{
					const auto pair = shared_vertices.at(shared_indices.at(entry + 1) + j / 2);
					const auto packed = static_cast<std::uint32_t>(pair >> (j % 2 * 32));
					const std::array<std::uint32_t, 3> raw{packed & 0x7FF, (packed >> 11) & 0x7FF, packed >> 22};
					const std::array<float, 3> steps{2047.0f, 2047.0f, 1023.0f};
					vec3 point{};
					for (auto axis = 0u; axis < 3; axis++)
					{
						const auto step = (box.max[axis] - box.min[axis]) / steps[axis];
						point[axis] = box.min[axis] + static_cast<float>(raw[axis]) * step;
						primitive.precision = std::max(primitive.precision, step);
					}
					primitive.points.push_back(point);
				}
				result.push_back(std::move(primitive));
			}
		}

		return result;
	}
}
