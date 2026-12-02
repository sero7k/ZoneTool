#include <std_include.hpp>

#include "../include.hpp"
#include "havok.hpp"
#include "material.hpp"

#include <formats/havok_tagfile.hpp>
#include <iw8/zone/loader.hpp>
#include <iw9/assets/physics.hpp>
#include <iw9/zone/loader.hpp>

#include <game.hpp>
#include <io/game_files.hpp>

#include <bit>

namespace zonetool::iw9
{
	const game& definition();
}

namespace zonetool::iw8::converter::iw9::havok
{
	namespace
	{
		namespace tag = ::havok::tagfile;
		namespace target = zonetool::iw9;

		using tag_value = tag::value;
		using vec3 = std::array<float, 3>;

		struct mesh_primitive
		{
			std::array<vec3, 4> points;
			bool is_quad;
			unsigned short shape_tag;
		};

		struct bounds
		{
			vec3 min{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
			vec3 max{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};

			void add(const vec3& point)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					this->min[axis] = std::min(this->min[axis], point[axis]);
					this->max[axis] = std::max(this->max[axis], point[axis]);
				}
			}

			void add(const bounds& other)
			{
				this->add(other.min);
				this->add(other.max);
			}

			float extent(const int axis) const
			{
				return this->max[axis] - this->min[axis];
			}

			int longest_axis() const
			{
				return this->extent(0) >= this->extent(1) && this->extent(0) >= this->extent(2) ? 0 : this->extent(1) >= this->extent(2) ? 1 : 2;
			}
		};

		struct mesh_section
		{
			target::hknpMeshShapeGeometrySection header{};
			std::vector<target::hknpAabb8TreeNode> nodes;
			std::vector<target::hknpMeshShapePrimitive> primitives;
			std::vector<target::hknpMeshShapeVertex16_3> vertices;
			std::vector<unsigned char> interior;
			std::vector<unsigned short> shape_tags;
			bounds box;
		};

		constexpr auto bit_scale_16 = 512.0f;
		constexpr auto max_section_primitives = 32u;

		std::string full_name(const std::vector<tag::type_info>& types, const std::uint32_t type)
		{
			const auto& info = types.at(type);
			if (info.templates.empty())
			{
				return info.name;
			}

			auto name = info.name + "<";
			for (const auto& [template_name, value] : info.templates)
			{
				name += template_name.starts_with('t') ? full_name(types, value) : std::to_string(value);
				name += ",";
			}

			name.back() = '>';
			return name;
		}

		class type_names
		{
		public:
			explicit type_names(const std::vector<tag::type_info>& types)
			{
				for (auto i = 1u; i < types.size(); i++)
				{
					this->names_.try_emplace(full_name(types, i), i);
				}
			}

			std::uint32_t operator()(const std::string& name) const
			{
				const auto entry = this->names_.find(name);
				if (entry == this->names_.end())
				{
					throw std::runtime_error(std::format("the IW9 type compendium has no type {}", name));
				}

				return entry->second;
			}

		private:
			std::unordered_map<std::string, std::uint32_t> names_;
		};

		std::string load_source_compendium()
		{
			const auto path = game_files::find_zone("code_post_gfx");
			if (!path)
			{
				throw std::runtime_error("the IW8 zone code_post_gfx is missing");
			}

			const auto database = db_create();
			db_scope scope(*database);
			const auto zone = zonetool::iw8::load_zone(*path);
			for (const auto& asset : zone->assets)
			{
				const auto* library = static_cast<const PhysicsLibrary*>(asset.header);
				if (!asset.referenced && asset.type == ASSET_TYPE_PHYSICSLIBRARY && library->isGlobalTypeCompendium)
				{
					return std::string(library->havokData, library->havokDataSize);
				}
			}

			throw std::runtime_error("the IW8 zone code_post_gfx has no type compendium");
		}

		bool is_type_compendium(const target::loaded_asset& asset)
		{
			const auto* library = static_cast<const target::PhysicsLibrary*>(asset.header);
			return !asset.referenced && asset.type == target::ASSET_TYPE_PHYSICSLIBRARY && library->isGlobalTypeCompendium;
		}

		std::string load_target_compendium()
		{
			auto previous_files = game_files::exchange(target::definition().open_files(iw9_folder()));
			const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

			const auto path = game_files::find_zone("code_post_gfx");
			if (!path)
			{
				throw std::runtime_error("the IW9 zone code_post_gfx is missing");
			}

			const auto database = db_create();
			db_scope scope(*database);
			const auto zone = target::load_zone(*path, is_type_compendium);
			for (const auto& asset : zone->assets)
			{
				if (is_type_compendium(asset))
				{
					const auto* library = static_cast<const target::PhysicsLibrary*>(asset.header);
					return std::string(library->havokData, library->havokDataSize);
				}
			}

			throw std::runtime_error("the IW9 zone code_post_gfx has no type compendium");
		}

		const tag::file& source_compendium()
		{
			static const auto data = load_source_compendium();
			static const tag::file compendium(data);
			return compendium;
		}

		const tag::file& target_compendium()
		{
			static const auto data = load_target_compendium();
			static const tag::file compendium(data);
			return compendium;
		}

		template <typename T>
		std::vector<T> read_integers(const tag_value& array)
		{
			std::vector<T> result(array.size());
			for (auto i = 0u; i < result.size(); i++)
			{
				result[i] = static_cast<T>(array[i].as_int());
			}

			return result;
		}

		void read_floats(const tag_value& array, float* result, const std::size_t count)
		{
			for (auto i = 0u; i < count; i++)
			{
				result[i] = static_cast<float>(array[i].as_float());
			}
		}

		vec3 decode_packed_vertex(const std::uint32_t packed, const float* codec_parms)
		{
			const std::uint32_t raw[3] = {packed & 0x7FF, (packed >> 11) & 0x7FF, packed >> 22};

			vec3 position{};
			for (auto i = 0; i < 3; i++)
			{
				position[i] = codec_parms[i] + static_cast<float>(raw[i]) * codec_parms[3 + i];
			}

			return position;
		}

		vec3 decode_shared_vertex(const std::uint64_t packed, const vec3& min, const vec3& max)
		{
			const std::uint64_t raw[3] = {packed & 0x1FFFFF, (packed >> 21) & 0x1FFFFF, packed >> 42};
			const int bits[3] = {21, 21, 22};

			vec3 position{};
			for (auto i = 0; i < 3; i++)
			{
				position[i] = min[i] + static_cast<float>(raw[i]) * (max[i] - min[i]) / static_cast<float>(1ull << bits[i]);
			}

			return position;
		}

		bool is_extern_shape_primitive(const std::array<unsigned char, 4>& indices)
		{
			return indices[0] == indices[1] && indices[1] == indices[3] && indices[2] == 4;
		}

		template <typename T>
		T read_raw(const tag::file& source, const std::size_t offset)
		{
			T result{};
			std::memcpy(&result, source.data().data() + offset, sizeof(T));
			return result;
		}

		struct relative_array
		{
			std::size_t offset;
			std::uint16_t size;
		};

		relative_array read_relative_array(const tag::file& source, const tag_value& field)
		{
			const auto index = read_raw<std::uint32_t>(source, field.offset());
			if (!index)
			{
				return {};
			}

			const auto& target = source.get_item(index);
			return {target.offset, static_cast<std::uint16_t>(target.count)};
		}

		bool add_convex_instance(const tag::file& source, const tag_value& instance, std::vector<mesh_primitive>& result)
		{
			const auto shape = instance["shape"].deref();
			if (shape.is_null())
			{
				return false;
			}

			const auto transform = read_raw<std::array<float, 16>>(source, instance["transform"].offset());
			const auto scale = read_raw<std::array<float, 4>>(source, instance["scale"].offset());
			const auto vertices = read_relative_array(source, shape["vertices"]);
			const auto faces = read_relative_array(source, shape["faces"]);
			const auto indices = read_relative_array(source, shape["indices"]);
			const auto shape_tag = static_cast<unsigned short>(instance["shapeTag"].as_int());
			if (!faces.size)
			{
				return false;
			}

			for (auto face = 0u; face < faces.size; face++)
			{
				const auto first_index = read_raw<std::uint16_t>(source, faces.offset + face * 4);
				const auto num_indices = read_raw<std::uint8_t>(source, faces.offset + face * 4 + 2);
				if (first_index + num_indices > indices.size)
				{
					return false;
				}

				for (auto corner = 0u; corner < num_indices; corner++)
				{
					if (read_raw<std::uint8_t>(source, indices.offset + first_index + corner) >= vertices.size)
					{
						return false;
					}
				}
			}

			const auto get_point = [&](const std::uint8_t index)
			{
				const auto local = read_raw<std::array<float, 4>>(source, vertices.offset + index * 16);
				vec3 point{};
				for (auto axis = 0; axis < 3; axis++)
				{
					point[axis] = transform[12 + axis];
					for (auto column = 0; column < 3; column++)
					{
						point[axis] += transform[column * 4 + axis] * local[column] * scale[column];
					}
				}

				return point;
			};

			for (auto face = 0u; face < faces.size; face++)
			{
				const auto first_index = read_raw<std::uint16_t>(source, faces.offset + face * 4);
				const auto num_indices = read_raw<std::uint8_t>(source, faces.offset + face * 4 + 2);
				const auto get_face_point = [&](const std::uint32_t corner)
				{
					return get_point(read_raw<std::uint8_t>(source, indices.offset + first_index + corner));
				};

				if (num_indices == 4)
				{
					auto& primitive = result.emplace_back();
					primitive.is_quad = true;
					primitive.shape_tag = shape_tag;
					for (auto corner = 0u; corner < 4; corner++)
					{
						primitive.points[corner] = get_face_point(corner);
					}
					continue;
				}

				for (auto corner = 1u; corner + 1 < num_indices; corner++)
				{
					auto& primitive = result.emplace_back();
					primitive.is_quad = false;
					primitive.shape_tag = shape_tag;
					primitive.points = {get_face_point(0), get_face_point(corner), get_face_point(corner + 1), get_face_point(corner + 1)};
				}
			}

			return true;
		}

		std::vector<mesh_primitive> read_compressed_mesh(const tag::file& source, const tag_value& shape, const std::string_view asset_name)
		{
			const auto tree = shape["data"].deref()["meshTree"];
			vec3 domain_min{}, domain_max{};
			{
				float values[4]{};
				read_floats(tree["domain"]["min"], values, 4);
				domain_min = {values[0], values[1], values[2]};
				read_floats(tree["domain"]["max"], values, 4);
				domain_max = {values[0], values[1], values[2]};
			}

			const auto shared_vertices_index = read_integers<unsigned short>(tree["sharedVerticesIndex"]);
			const auto shared_vertices = read_integers<std::uint64_t>(tree["sharedVertices"]);
			const auto packed_vertices = read_integers<std::uint32_t>(tree["packedVertices"]);
			const auto primitives = tree["primitives"];
			const auto data_runs = tree["primitiveDataRuns"];

			std::vector<mesh_primitive> result;
			auto extern_shapes = 0u;

			const auto sections = tree["sections"];
			for (auto section_index = 0u; section_index < sections.size(); section_index++)
			{
				const auto section = sections[section_index];
				const auto num_packed = static_cast<std::uint32_t>(section["numPackedVertices"].as_int());
				const auto first_packed = static_cast<std::size_t>(section["firstPackedVertexIndex"].as_int());
				const auto first_shared = static_cast<std::size_t>(section["firstSharedVertexIndex"].as_int());
				const auto first_primitive = static_cast<std::size_t>(section["firstPrimitiveIndex"].as_int());
				const auto num_primitives = static_cast<std::uint32_t>(section["numPrimitives"].as_int());
				const auto first_run = static_cast<std::size_t>(section["firstDataRunIndex"].as_int());
				const auto num_runs = static_cast<std::size_t>(section["numDataRuns"].as_int());
				const auto page_start = static_cast<std::size_t>(section["page"].as_int()) * 0x10000;

				float codec_parms[6]{};
				read_floats(section["codecParms"], codec_parms, 6);

				const auto get_vertex = [&](const std::uint32_t index)
				{
					if (index < num_packed)
					{
						return decode_packed_vertex(packed_vertices.at(first_packed + index), codec_parms);
					}

					const auto shared = shared_vertices_index.at(first_shared + index - num_packed);
					return decode_shared_vertex(shared_vertices.at(page_start + shared), domain_min, domain_max);
				};

				const auto get_shape_tag = [&](const std::uint32_t primitive_index) -> unsigned short
				{
					for (auto run = first_run; run < first_run + num_runs; run++)
					{
						const auto index = static_cast<std::uint32_t>(data_runs[run]["index"].as_int());
						const auto count = static_cast<std::uint32_t>(data_runs[run]["count"].as_int());
						if (primitive_index >= index && primitive_index < index + count)
						{
							return static_cast<unsigned short>(data_runs[run]["value"].as_int());
						}
					}

					return 0;
				};

				for (auto primitive_index = 0u; primitive_index < num_primitives; primitive_index++)
				{
					const auto source_indices = primitives[first_primitive + primitive_index]["indices"];
					std::array<unsigned char, 4> indices{};
					for (auto k = 0; k < 4; k++)
					{
						indices[k] = static_cast<unsigned char>(source_indices[k].as_int());
					}

					if (is_extern_shape_primitive(indices))
					{
						extern_shapes++;
						continue;
					}

					mesh_primitive& primitive = result.emplace_back();
					primitive.is_quad = indices[2] != indices[3];
					primitive.shape_tag = get_shape_tag(primitive_index);
					for (auto k = 0; k < 4; k++)
					{
						primitive.points[k] = get_vertex(indices[k]);
					}
				}
			}

			const auto instances = shape["externShapes"];
			auto lost_shapes = 0u;
			for (auto i = 0u; i < instances.size(); i++)
			{
				if (!add_convex_instance(source, instances[i], result))
				{
					lost_shapes++;
				}
			}

			if (lost_shapes || extern_shapes != instances.size())
			{
				ZONETOOL_WARNING("havok data \"%s\": %u of %u convex shapes are not converted, %u extern primitives", asset_name.data(),
					lost_shapes, static_cast<unsigned int>(instances.size()), extern_shapes);
			}

			return result;
		}

		bounds primitive_bounds(const mesh_primitive& primitive)
		{
			bounds box;
			for (const auto& point : primitive.points)
			{
				box.add(point);
			}

			return box;
		}

		std::uint32_t count_unique_points(const std::vector<mesh_primitive>& primitives, const std::span<const std::uint32_t> items)
		{
			std::set<std::array<long long, 3>> points;
			for (const auto item : items)
			{
				for (const auto& point : primitives[item].points)
				{
					points.insert({std::llround(point[0] * bit_scale_16), std::llround(point[1] * bit_scale_16), std::llround(point[2] * bit_scale_16)});
				}
			}

			return static_cast<std::uint32_t>(points.size());
		}

		void split_sections(const std::vector<mesh_primitive>& primitives, const std::span<std::uint32_t> items,
			std::vector<std::vector<std::uint32_t>>& sections)
		{
			bounds box;
			for (const auto item : items)
			{
				box.add(primitive_bounds(primitives[item]));
			}

			const auto max_extent = 65000.0f / bit_scale_16;
			const auto fits = items.size() <= max_section_primitives && box.extent(0) < max_extent && box.extent(1) < max_extent
				&& box.extent(2) < max_extent && count_unique_points(primitives, items) <= 0x100;
			if (fits || items.size() == 1)
			{
				sections.emplace_back(items.begin(), items.end());
				return;
			}

			const auto axis = box.longest_axis();
			std::ranges::sort(items, [&](const std::uint32_t a, const std::uint32_t b)
			{
				const auto box_a = primitive_bounds(primitives[a]);
				const auto box_b = primitive_bounds(primitives[b]);
				return box_a.min[axis] + box_a.max[axis] < box_b.min[axis] + box_b.max[axis];
			});

			const auto half = items.size() / 2;
			split_sections(primitives, items.subspan(0, half), sections);
			split_sections(primitives, items.subspan(half), sections);
		}

		void quantize_aabb8_slot(target::hknpAabb8TreeNode& node, const int slot, const bounds& box, const target::hknpMeshShapeGeometrySection& header)
		{
			unsigned char* lows[3] = {node.lx, node.ly, node.lz};
			unsigned char* highs[3] = {node.hx, node.hy, node.hz};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto scale = header.bitScale8Inv[axis];
				const auto offset = header.bitOffset[axis];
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

				lows[axis][slot] = static_cast<unsigned char>(std::clamp(low, 0, 0xFF));
				highs[axis][slot] = static_cast<unsigned char>(std::clamp(high, 0, 0xFF));
			}
		}

		target::hknpAabb8TreeNode make_aabb8_node()
		{
			target::hknpAabb8TreeNode node{};
			for (auto slot = 0; slot < 4; slot++)
			{
				node.lx[slot] = node.ly[slot] = node.lz[slot] = 0xFF;
			}

			return node;
		}

		void set_leaf_data(target::hknpAabb8TreeNode& node, const std::vector<std::uint32_t>& primitives)
		{
			switch (primitives.size())
			{
			case 1:
				node.data[0] = static_cast<unsigned char>(primitives[0]);
				node.data[2] = 1;
				break;
			case 2:
				node.data[0] = static_cast<unsigned char>(primitives[0]);
				node.data[1] = static_cast<unsigned char>(primitives[1]);
				node.data[2] = 1;
				break;
			default:
				for (auto slot = 0u; slot < primitives.size(); slot++)
				{
					node.data[slot] = static_cast<unsigned char>(primitives[slot]);
				}
				break;
			}
		}

		void build_section_node(mesh_section& section, const std::uint32_t index, const std::vector<bounds>& boxes, const std::span<std::uint32_t> items)
		{
			bounds box;
			for (const auto item : items)
			{
				box.add(boxes[item]);
			}

			const auto axis = box.longest_axis();
			std::ranges::sort(items, [&](const std::uint32_t a, const std::uint32_t b)
			{
				return boxes[a].min[axis] + boxes[a].max[axis] < boxes[b].min[axis] + boxes[b].max[axis];
			});

			if (items.size() <= 4)
			{
				std::vector<std::uint32_t> leaf(items.begin(), items.end());
				if (leaf.size() == 3)
				{
					std::swap(*std::ranges::max_element(leaf), leaf[2]);
				}
				else if (leaf.size() == 4 && leaf[2] < leaf[3])
				{
					std::swap(leaf[2], leaf[3]);
				}

				for (auto slot = 0u; slot < leaf.size(); slot++)
				{
					quantize_aabb8_slot(section.nodes[index], slot, boxes[leaf[slot]], section.header);
				}

				set_leaf_data(section.nodes[index], leaf);
				return;
			}

			const auto group_count = std::min<std::size_t>(4, (items.size() + 3) / 4);
			const auto first_child = static_cast<std::uint32_t>(section.nodes.size());
			section.nodes.resize(section.nodes.size() + group_count, make_aabb8_node());

			for (auto group = 0u; group < 4; group++)
			{
				const auto child = first_child + static_cast<std::uint32_t>(std::min<std::size_t>(group, group_count - 1));
				section.nodes[index].data[group] = static_cast<unsigned char>(child);
			}

			for (auto group = 0u; group < group_count; group++)
			{
				const auto begin = items.size() * group / group_count;
				const auto end = items.size() * (group + 1) / group_count;
				const auto group_items = items.subspan(begin, end - begin);

				bounds group_box;
				for (const auto item : group_items)
				{
					group_box.add(boxes[item]);
				}

				quantize_aabb8_slot(section.nodes[index], group, group_box, section.header);
				build_section_node(section, first_child + group, boxes, group_items);
			}
		}

		mesh_section build_section(const std::vector<mesh_primitive>& primitives, const std::vector<std::uint32_t>& items)
		{
			mesh_section section{};

			bounds source_box;
			for (const auto item : items)
			{
				source_box.add(primitive_bounds(primitives[item]));
			}

			for (auto axis = 0; axis < 3; axis++)
			{
				section.header.sectionOffset[axis] = static_cast<int>(std::floor(source_box.min[axis] * bit_scale_16));
			}

			std::map<std::array<unsigned short, 3>, unsigned char> vertex_ids;
			std::vector<bounds> boxes;
			for (const auto item : items)
			{
				const auto& primitive = primitives[item];
				unsigned char ids[4]{};
				bounds box;
				for (auto k = 0; k < 4; k++)
				{
					std::array<unsigned short, 3> quantized{};
					vec3 stored{};
					for (auto axis = 0; axis < 3; axis++)
					{
						const auto value = std::llround(primitive.points[k][axis] * bit_scale_16) - section.header.sectionOffset[axis];
						quantized[axis] = static_cast<unsigned short>(std::clamp<long long>(value, 0, 0xFFFF));
						stored[axis] = static_cast<float>(section.header.sectionOffset[axis] + quantized[axis]) * (1.0f / bit_scale_16);
					}

					const auto [entry, inserted] = vertex_ids.try_emplace(quantized, static_cast<unsigned char>(section.vertices.size()));
					if (inserted)
					{
						section.vertices.push_back({quantized[0], quantized[1], quantized[2]});
					}

					ids[k] = entry->second;
					box.add(stored);
				}

				section.primitives.push_back({ids[0], ids[1], ids[2], primitive.is_quad ? ids[3] : ids[2]});
				section.shape_tags.push_back(primitive.shape_tag);
				section.box.add(box);
				boxes.push_back(box);
			}

			for (auto axis = 0; axis < 3; axis++)
			{
				const auto extent = section.box.extent(axis);
				const auto magnitude = std::max(std::abs(section.box.min[axis]), std::abs(section.box.max[axis]));
				const auto scale = std::max({extent / 250.0f, magnitude / 32000.0f, 1.0f / (bit_scale_16 * 16.0f)});
				section.header.bitScale8Inv[axis] = scale;
				section.header.bitOffset[axis] = static_cast<short>(std::floor(section.box.min[axis] / scale));
			}

			std::vector<std::uint32_t> local_items(items.size());
			std::iota(local_items.begin(), local_items.end(), 0u);
			section.nodes.push_back(make_aabb8_node());
			build_section_node(section, 0, boxes, local_items);

			section.interior.resize((section.primitives.size() + 7) / 8);
			return section;
		}

		target::hkcdSimdTreeNode make_tree_node(const bool leaf)
		{
			const auto max = std::bit_cast<float>(0x7F7FFFEEu);

			target::hkcdSimdTreeNode node{};
			for (auto slot = 0; slot < 4; slot++)
			{
				node.lx[slot] = node.ly[slot] = node.lz[slot] = max;
				node.hx[slot] = node.hy[slot] = node.hz[slot] = -max;
				node.data[slot] = leaf ? 0xFFFFFFFF : 0;
			}

			node.isLeaf = leaf;
			return node;
		}

		void set_tree_slot(target::hkcdSimdTreeNode& node, const std::uint32_t slot, const bounds& box, const std::uint32_t data)
		{
			node.lx[slot] = box.min[0];
			node.ly[slot] = box.min[1];
			node.lz[slot] = box.min[2];
			node.hx[slot] = box.max[0];
			node.hy[slot] = box.max[1];
			node.hz[slot] = box.max[2];
			node.data[slot] = data;
		}

		void build_tree_node(std::vector<target::hkcdSimdTreeNode>& nodes, const std::uint32_t index, const std::vector<mesh_section>& sections,
			const std::span<std::uint32_t> items)
		{
			if (items.size() <= 4)
			{
				for (auto slot = 0u; slot < items.size(); slot++)
				{
					set_tree_slot(nodes[index], slot, sections[items[slot]].box, items[slot]);
				}

				return;
			}

			bounds box;
			for (const auto item : items)
			{
				box.add(sections[item].box);
			}

			const auto axis = box.longest_axis();
			std::ranges::sort(items, [&](const std::uint32_t a, const std::uint32_t b)
			{
				return sections[a].box.min[axis] + sections[a].box.max[axis] < sections[b].box.min[axis] + sections[b].box.max[axis];
			});

			const auto group_count = std::min<std::size_t>(4, (items.size() + 3) / 4);
			const auto first_child = static_cast<std::uint32_t>(nodes.size());
			nodes.resize(nodes.size() + group_count);

			for (auto group = 0u; group < group_count; group++)
			{
				const auto begin = items.size() * group / group_count;
				const auto end = items.size() * (group + 1) / group_count;
				const auto group_items = items.subspan(begin, end - begin);
				const auto child = first_child + group;

				bounds group_box;
				for (const auto item : group_items)
				{
					group_box.add(sections[item].box);
				}

				set_tree_slot(nodes[index], group, group_box, child);
				nodes[child] = make_tree_node(group_items.size() <= 4);
				build_tree_node(nodes, child, sections, group_items);
			}
		}

		std::vector<target::hkcdSimdTreeNode> build_top_tree(const std::vector<mesh_section>& sections)
		{
			std::vector<target::hkcdSimdTreeNode> nodes{make_tree_node(false), make_tree_node(sections.size() <= 4)};
			std::vector<std::uint32_t> items(sections.size());
			std::iota(items.begin(), items.end(), 0u);
			build_tree_node(nodes, 1, sections, items);
			return nodes;
		}

		std::uint32_t convert_collision_filter(const std::uint32_t filter, bool& unknown)
		{
			switch (filter) // TODO: majority map of 356 mp_hideout and mp_fort pairs
			{
			case 0x0:
				return 0x0;
			case 0x1:
				return 0x2C73B6C0;
			case 0x2180:
			case 0x3180:
			case 0xB180:
			case 0xB182:
				return 0x50B980;
			default:
				unknown = true;
				return 0x50B980;
			}
		}

		std::uint32_t convert_world_collision_filter(std::uint32_t filter)
		{
			if (filter & 0x1u)
			{
				filter = (filter & ~0x04200001u) | 0x2C73B6C0u;
			}
			else if (filter & 0x10u)
			{
				filter |= 0x800u;
			}

			return filter;
		}

		class mesh_writer
		{
		public:
			mesh_writer(tag::writer& writer, const type_names& types)
				: writer_(writer)
				, types_(types)
			{
			}

			std::uint32_t write(const std::vector<mesh_primitive>& primitives)
			{
				std::vector<std::uint32_t> items(primitives.size());
				std::iota(items.begin(), items.end(), 0u);

				std::vector<std::vector<std::uint32_t>> section_items;
				split_sections(primitives, items, section_items);

				std::vector<mesh_section> sections;
				for (const auto& section : section_items)
				{
					sections.emplace_back(build_section(primitives, section));
				}

				const auto top_tree = build_top_tree(sections);
				const auto tag_table = this->build_tag_table(sections);

				target::hknpMeshShape shape{};
				shape.base.type = 8;
				shape.base.dispatchType = 3;
				shape.base.flags = 4;
				shape.base.numShapeKeyBits = static_cast<unsigned char>(9 + std::bit_width(sections.size() - 1));
				shape.shapeTagCodecInfo = 0xFFFFFFFF;
				shape.bitScale16[0] = shape.bitScale16[1] = shape.bitScale16[2] = bit_scale_16;
				shape.bitScale16Inv[0] = shape.bitScale16Inv[1] = shape.bitScale16Inv[2] = 1.0f / bit_scale_16;
				shape.shapeTagTable.size = static_cast<int>(tag_table.size());
				shape.topLevelTree.nodes.size = static_cast<int>(top_tree.size());
				shape.topLevelTree.isCompact = true;
				shape.geometrySections.size = static_cast<int>(sections.size());

				const auto object = this->writer_.add_object(this->types_("hknpMeshShape"), &shape);
				const auto shape_offset = object.offset;

				this->add_relative(shape_offset + offsetof(target::hknpMeshShape, shapeTagTable), 4, "hknpMeshShape::ShapeTagTableEntry", tag_table);
				this->add_relative(shape_offset + offsetof(target::hknpMeshShape, topLevelTree), 8, "hkcdSimdTree::Node", top_tree);

				std::vector<target::hknpMeshShapeGeometrySection> headers;
				for (const auto& section : sections)
				{
					auto header = section.header;
					header.sectionBvh.size = static_cast<int>(section.nodes.size());
					header.primitives.size = static_cast<int>(section.primitives.size());
					header.vertexBuffer.size = static_cast<int>(section.vertices.size());
					header.interiorPrimitiveBitField.size = static_cast<int>(section.interior.size());
					headers.emplace_back(header);
				}

				const auto headers_offset = this->add_relative(shape_offset + offsetof(target::hknpMeshShape, geometrySections), 4,
					"hknpMeshShape::GeometrySection", headers);

				const auto section_field = [&](const std::size_t index, const std::size_t field)
				{
					return headers_offset + index * sizeof(target::hknpMeshShapeGeometrySection) + field;
				};

				for (auto i = 0u; i < sections.size(); i++)
				{
					this->add_relative(section_field(i, offsetof(target::hknpMeshShapeGeometrySection, sectionBvh)), 4, "hknpAabb8TreeNode", sections[i].nodes);
				}
				for (auto i = 0u; i < sections.size(); i++)
				{
					this->add_relative(section_field(i, offsetof(target::hknpMeshShapeGeometrySection, primitives)), 4,
						"hknpMeshShape::GeometrySection::Primitive", sections[i].primitives);
				}
				for (auto i = 0u; i < sections.size(); i++)
				{
					this->add_relative(section_field(i, offsetof(target::hknpMeshShapeGeometrySection, vertexBuffer)), 4,
						"hknpMeshShape::GeometrySection::Vertex16_3", sections[i].vertices);
				}
				for (auto i = 0u; i < sections.size(); i++)
				{
					this->add_relative(section_field(i, offsetof(target::hknpMeshShapeGeometrySection, interiorPrimitiveBitField)), 4, "hkUint8",
						sections[i].interior);
				}

				return object.item;
			}

		private:
			std::vector<target::hknpMeshShapeShapeTagTableEntry> build_tag_table(const std::vector<mesh_section>& sections) const
			{
				std::vector<target::hknpMeshShapeShapeTagTableEntry> table;
				for (auto section = 0u; section < sections.size(); section++)
				{
					for (auto primitive = 0u; primitive < sections[section].shape_tags.size(); primitive++)
					{
						const auto shape_tag = sections[section].shape_tags[primitive];
						if (table.empty() || table.back().shapeTag != shape_tag)
						{
							table.push_back({(section << 9) | (primitive << 1), shape_tag});
						}
					}
				}

				table.push_back({(static_cast<unsigned int>(sections.size()) << 9) | 0x1FE, 0xFFFF});
				return table;
			}

			template <typename T>
			std::size_t add_relative(const std::size_t field_offset, const std::size_t field_size, const char* element_type, const std::vector<T>& values)
			{
				const auto array = this->writer_.add_array(this->types_(element_type), values.data(), values.size());
				this->writer_.set_relative(field_offset, field_size, array.offset);
				return array.offset;
			}

			tag::writer& writer_;
			const type_names& types_;
		};

		std::uint32_t convert_xmodel_lod(const tag::file& source, tag::writer& writer, const type_names& types, const std::string_view asset_name)
		{
			const auto root = source.root();
			if (root.type_name() != "HavokPhysicsXModelLOD")
			{
				throw std::runtime_error(std::format("root type {} is not converted", root.type_name()));
			}

			const auto shapes = root["shapes"];
			const auto body_names = root["bodyNames"];
			const auto bind_poses = root["bodyBindPoses"];
			const auto shape_tags = root["shapeTagData"];

			std::vector<std::vector<mesh_primitive>> meshes;
			for (auto i = 0u; i < shapes.size(); i++)
			{
				const auto shape = shapes[i].deref();
				if (shape.type_name() != "hknpCompressedMeshShape")
				{
					throw std::runtime_error(std::format("shape type {} is not converted", shape.type_name()));
				}

				meshes.emplace_back(read_compressed_mesh(source, shape, asset_name));
			}

			target::HavokPhysicsXModelLOD lod{};
			const auto lod_object = writer.add_object(types("HavokPhysicsXModelLOD"), &lod);

			const std::vector<std::uint64_t> shape_pointers(shapes.size());
			const auto shape_array = writer.add_array(types("T*<hknpShape>"), shape_pointers.data(), shape_pointers.size());
			writer.set_pointer(lod_object.offset + offsetof(target::HavokPhysicsXModelLOD, shapes),
				types("hkArray<T*<hknpShape>,hkBuiltinContainerAllocator<0,0>>"), shape_array.item);

			const std::vector<std::uint64_t> name_pointers(body_names.size());
			const auto name_array = writer.add_array(types("hkStringPtr"), name_pointers.data(), name_pointers.size());
			writer.set_pointer(lod_object.offset + offsetof(target::HavokPhysicsXModelLOD, bodyNames),
				types("hkArray<hkStringPtr,hkBuiltinContainerAllocator<0,0>>"), name_array.item);

			std::vector<float> poses(bind_poses.size() * 16);
			for (auto i = 0u; i < bind_poses.size(); i++)
			{
				std::memcpy(&poses[i * 16], source.data().data() + bind_poses[i].offset(), sizeof(float) * 16);
			}
			const auto pose_array = writer.add_array(types("hkTransform"), poses.data(), bind_poses.size());
			writer.set_pointer(lod_object.offset + offsetof(target::HavokPhysicsXModelLOD, bodyBindPoses),
				types("hkArray<hkTransform,hkBuiltinContainerAllocator<0,0>>"), pose_array.item);

			auto unknown_filter = false;
			std::vector<target::HavokPhysicsXModelCollisionTagData> tags(shape_tags.size());
			for (auto i = 0u; i < tags.size(); i++)
			{
				tags[i].surfaceFlags = static_cast<std::uint32_t>(shape_tags[i]["surfaceFlags"].as_int()); // TODO: copied, bits not proven
				tags[i].collisionFilterInfo = convert_collision_filter(static_cast<std::uint32_t>(shape_tags[i]["collisionFilterInfo"].as_int()), unknown_filter);
			}
			const auto tag_array = writer.add_array(types("HavokPhysicsXModelLOD::XModelCollisionTagData"), tags.data(), tags.size());
			writer.set_pointer(lod_object.offset + offsetof(target::HavokPhysicsXModelLOD, shapeTagData),
				types("hkArray<HavokPhysicsXModelLOD::XModelCollisionTagData,hkBuiltinContainerAllocator<0,0>>"), tag_array.item);

			if (unknown_filter)
			{
				ZONETOOL_WARNING("havok data \"%s\" has a collision filter without an IW9 value", asset_name.data());
			}

			for (auto i = 0u; i < body_names.size(); i++)
			{
				std::string name(body_names[i].string());
				const auto string = writer.add_array(types("char"), name.data(), name.size() + 1);
				writer.set_pointer(name_array.offset + i * sizeof(std::uint64_t), types("hkStringPtr"), string.item);
			}

			mesh_writer mesh(writer, types);
			for (auto i = 0u; i < meshes.size(); i++)
			{
				const auto shape_item = mesh.write(meshes[i]);
				writer.set_pointer(shape_array.offset + i * sizeof(std::uint64_t), types("T*<hknpShape>"), shape_item);
			}

			return lod_object.item;
		}

		std::uint32_t convert_shape_list(const tag::file& source, tag::writer& writer, const type_names& types, const std::string_view asset_name)
		{
			const auto root = source.root();
			const auto shapes = root["shapes"];

			std::vector<std::vector<mesh_primitive>> meshes;
			for (auto i = 0u; i < shapes.size(); i++)
			{
				const auto shape = shapes[i].deref();
				if (shape.type_name() != "hknpCompressedMeshShape")
				{
					throw std::runtime_error(std::format("shape type {} is not converted", shape.type_name()));
				}

				meshes.emplace_back(read_compressed_mesh(source, shape, asset_name));
			}

			target::HavokPhysicsShapeList list{};
			list.reserved = static_cast<int>(root["reserved"].as_int());
			const auto list_object = writer.add_object(types("HavokPhysicsShapeList"), &list);

			const std::vector<std::uint64_t> shape_pointers(shapes.size());
			const auto shape_array = writer.add_array(types("T*<hknpShape>"), shape_pointers.data(), shape_pointers.size());
			writer.set_pointer(list_object.offset + offsetof(target::HavokPhysicsShapeList, shapes),
				types("hkArray<T*<hknpShape>,hkBuiltinContainerAllocator<0,0>>"), shape_array.item);

			const auto copy_integers = [&](const char* member, const std::size_t field_offset)
			{
				const auto values = read_integers<int>(root[member]);
				const auto array = writer.add_array(types("int"), values.data(), values.size());
				writer.set_pointer(list_object.offset + field_offset, types("hkArray<int,hkBuiltinContainerAllocator<0,0>>"), array.item);
			};

			copy_integers("shapeIndices", offsetof(target::HavokPhysicsShapeList, shapeIndices));
			copy_integers("vertCounts", offsetof(target::HavokPhysicsShapeList, vertCounts));
			copy_integers("triCounts", offsetof(target::HavokPhysicsShapeList, triCounts));
			{
				auto contents = read_integers<int>(root["shapeContents"]);
				for (auto& value : contents)
				{
					value = static_cast<int>(convert_world_collision_filter(static_cast<std::uint32_t>(value)));
				}
				const auto array = writer.add_array(types("int"), contents.data(), contents.size());
				writer.set_pointer(list_object.offset + offsetof(target::HavokPhysicsShapeList, shapeContents),
					types("hkArray<int,hkBuiltinContainerAllocator<0,0>>"), array.item);
			}
			copy_integers("convexCounts", offsetof(target::HavokPhysicsShapeList, convexCounts));

			const auto source_names = root["shapeNames"];
			const std::vector<std::uint64_t> name_pointers(source_names.size());
			const auto name_array = writer.add_array(types("hkStringPtr"), name_pointers.data(), name_pointers.size());
			writer.set_pointer(list_object.offset + offsetof(target::HavokPhysicsShapeList, shapeNames),
				types("hkArray<hkStringPtr,hkBuiltinContainerAllocator<0,0>>"), name_array.item);

			const auto source_bounds = root["minMaxes"];
			std::vector<std::array<float, 4>> min_maxes(source_bounds.size());
			for (auto i = 0u; i < min_maxes.size(); i++)
			{
				min_maxes[i] = read_raw<std::array<float, 4>>(source, source_bounds[i].offset());
			}
			const auto bounds_array = writer.add_array(types("hkVector4"), min_maxes.data(), min_maxes.size());
			writer.set_pointer(list_object.offset + offsetof(target::HavokPhysicsShapeList, minMaxes),
				types("hkArray<hkVector4,hkBuiltinContainerAllocator<0,0>>"), bounds_array.item);

			const auto source_tags = root["shapeTagData"];
			std::vector<target::HavokPhysicsShapeTagData> tags(source_tags.size());
			for (auto i = 0u; i < tags.size(); i++)
			{
				tags[i].collisionFilterInfo = convert_world_collision_filter(static_cast<unsigned int>(source_tags[i]["collisionFilterInfo"].as_int()));
				tags[i].materialCRC = static_cast<int>(source_tags[i]["materialCRC"].as_int());
				tags[i].materialId = static_cast<unsigned short>(source_tags[i]["materialId"].as_int());
				tags[i].userData = static_cast<unsigned long long>(source_tags[i]["userData"].as_int());
			}
			const auto tag_array = writer.add_array(types("HavokPhysicsShapeList::ShapeTagData"), tags.data(), tags.size());
			writer.set_pointer(list_object.offset + offsetof(target::HavokPhysicsShapeList, shapeTagData),
				types("hkArray<HavokPhysicsShapeList::ShapeTagData,hkBuiltinContainerAllocator<0,0>>"), tag_array.item);

			for (auto i = 0u; i < source_names.size(); i++)
			{
				std::string name(source_names[i].string());
				const auto string = writer.add_array(types("char"), name.data(), name.size() + 1);
				writer.set_pointer(name_array.offset + i * sizeof(std::uint64_t), types("hkStringPtr"), string.item);
			}

			mesh_writer mesh(writer, types);
			for (auto i = 0u; i < meshes.size(); i++)
			{
				const auto shape_item = mesh.write(meshes[i]);
				writer.set_pointer(shape_array.offset + i * sizeof(std::uint64_t), types("T*<hknpShape>"), shape_item);
			}

			return list_object.item;
		}

		tag::writer target_writer(const type_storage storage)
		{
			const auto& types = target_compendium().types();
			tag::writer writer(types);
			if (storage == type_storage::compendium)
			{
				std::vector<std::uint32_t> type_map(types.size());
				std::iota(type_map.begin(), type_map.end(), 0u);
				writer.use_compendium(0x3B16A18389821F1A, std::move(type_map)); // physicsglobaltypecompendium
			}
			writer.set_sdk_version("20210100");
			return writer;
		}

		class physics_transcoder
		{
		public:
			physics_transcoder(const tag::file& source, const std::vector<tag::type_info>& target_types, const type_names& target_names,
				tag::writer& writer, const std::string_view asset_name, const bool remap_clutter_crcs)
				: source_(source)
				, source_types_(source.types())
				, target_types_(target_types)
				, target_names_(target_names)
				, writer_(writer)
				, asset_name_(asset_name)
				, remap_clutter_crcs_(remap_clutter_crcs)
			{
			}

			std::uint32_t convert_root()
			{
				const auto& root = this->source_.get_item(1);
				return this->convert_object({root.type, root.offset}).item;
			}

		private:
			struct source_object
			{
				std::uint32_t type;
				std::size_t offset;
			};

			struct source_range
			{
				std::uint32_t type;
				std::size_t offset;
				std::size_t count;
			};

			struct pointer_fixup
			{
				std::size_t offset;
				std::uint32_t type;
				bool is_relative;
				std::function<tag::writer::reference()> make;
			};

			static const tag::type_info& resolve(const std::vector<tag::type_info>& types, std::uint32_t type)
			{
				while ((types.at(type).format & tag::format_kind_mask) == tag::kind_void && types[type].parent)
				{
					type = types[type].parent;
				}

				return types[type];
			}

			static std::uint32_t kind_of(const std::vector<tag::type_info>& types, const std::uint32_t type)
			{
				return resolve(types, type).format & tag::format_kind_mask;
			}

			static std::uint32_t size_of(const std::vector<tag::type_info>& types, std::uint32_t type)
			{
				while (!types.at(type).size && types[type].parent)
				{
					type = types[type].parent;
				}

				return types[type].size;
			}

			static bool is_fixed_array(const std::vector<tag::type_info>& types, const std::uint32_t type)
			{
				const auto& info = resolve(types, type);
				return (info.format & tag::format_kind_mask) == tag::kind_array && (info.format & tag::format_fixed_size);
			}

			static std::optional<std::uint32_t> find_template(const std::vector<tag::type_info>& types, std::uint32_t type, const std::string_view name)
			{
				for (; type; type = types[type].parent)
				{
					for (const auto& [template_name, value] : types.at(type).templates)
					{
						if (template_name == name)
						{
							return value;
						}
					}
				}

				return {};
			}

			static std::uint32_t element_type(const std::vector<tag::type_info>& types, const std::uint32_t type)
			{
				const auto& info = resolve(types, type);
				return info.subtype ? info.subtype : find_template(types, type, "tT").value_or(0);
			}

			static std::uint32_t fixed_count(const std::vector<tag::type_info>& types, const std::uint32_t type)
			{
				return find_template(types, type, "vN").value_or(resolve(types, type).format >> 8);
			}

			static const tag::type_member* find_member(const std::vector<tag::type_info>& types, std::uint32_t type, const std::string_view name)
			{
				for (; type; type = types[type].parent)
				{
					for (const auto& member : types.at(type).members)
					{
						if (member.name == name)
						{
							return &member;
						}
					}
				}

				return nullptr;
			}

			static std::vector<const tag::type_member*> get_members(const std::vector<tag::type_info>& types, std::uint32_t type)
			{
				std::vector<const tag::type_member*> members;
				for (; type; type = types[type].parent)
				{
					for (const auto& member : types.at(type).members)
					{
						members.push_back(&member);
					}
				}

				return members;
			}

			static bool is_plain(const std::uint32_t kind)
			{
				return kind == tag::kind_bool || kind == tag::kind_int || kind == tag::kind_float || kind == tag::kind_opaque;
			}

			template <typename T>
			static void put(std::vector<std::byte>& out, const std::size_t offset, const T& value)
			{
				std::memcpy(out.data() + offset, &value, sizeof(T));
			}

			static void put_int(std::vector<std::byte>& out, const std::size_t offset, const std::uint32_t size, const std::uint64_t value)
			{
				switch (size)
				{
				case 1:
					put(out, offset, static_cast<std::uint8_t>(value));
					break;
				case 2:
					put(out, offset, static_cast<std::uint16_t>(value));
					break;
				case 4:
					put(out, offset, static_cast<std::uint32_t>(value));
					break;
				default:
					put(out, offset, value);
					break;
				}
			}

			template <typename T>
			T read(const std::size_t offset) const
			{
				const auto data = this->source_.data();
				if (offset + sizeof(T) > data.size())
				{
					throw std::runtime_error("havok: read out of range");
				}

				T value{};
				std::memcpy(&value, data.data() + offset, sizeof(T));
				return value;
			}

			std::int64_t read_int(const std::uint32_t type, const std::size_t offset) const
			{
				switch (size_of(this->source_types_, type))
				{
				case 1:
					return this->read<std::int8_t>(offset);
				case 2:
					return this->read<std::int16_t>(offset);
				case 4:
					return this->read<std::int32_t>(offset);
				default:
					return this->read<std::int64_t>(offset);
				}
			}

			std::optional<source_object> read_pointer(const std::uint32_t type, const std::size_t offset) const
			{
				if (resolve(this->source_types_, type).name == "hkRelPtr")
				{
					const auto relative = this->read<std::int64_t>(offset);
					if (!relative)
					{
						return {};
					}

					const auto target_offset = offset + relative;
					const auto* item = this->source_.find_item(target_offset);
					return source_object{item ? item->type : element_type(this->source_types_, type), target_offset};
				}

				const auto index = size_of(this->source_types_, type) == sizeof(std::uint32_t)
					? this->read<std::uint32_t>(offset)
					: this->read<std::uint64_t>(offset);
				if (!index)
				{
					return {};
				}

				const auto& item = this->source_.get_item(index);
				return source_object{item.type, item.offset};
			}

			source_range read_range(const std::uint32_t type, const std::size_t offset) const
			{
				if (is_fixed_array(this->source_types_, type))
				{
					return {element_type(this->source_types_, type), offset, fixed_count(this->source_types_, type)};
				}

				const auto index = size_of(this->source_types_, type) == sizeof(std::uint32_t)
					? this->read<std::uint32_t>(offset)
					: this->read<std::uint64_t>(offset);
				if (!index)
				{
					return {};
				}

				const auto& item = this->source_.get_item(index);
				return {item.type, item.offset, item.count};
			}

			std::optional<source_object> find_source_member(const std::uint32_t type, const std::size_t offset, const std::string_view name) const
			{
				if (const auto* member = find_member(this->source_types_, type, name))
				{
					return source_object{member->type, offset + member->offset};
				}

				return {};
			}

			std::optional<std::uint32_t> find_target_type(const std::string_view name) const
			{
				std::string mapped(name);
				if (name == "hknpConvexPolytopeShape")
				{
					mapped = "hknpConvexShape";
				}
				else if (name == "hknpPhysicsSystemData::bodyCinfoWithAttachment")
				{
					mapped = "hknpPhysicsSystemData::ExtendedBodyCinfo";
				}
				else if (name == "hkRefCountedProperties::Entry")
				{
					mapped = "hknpShapeProperties::Entry";
				}

				try
				{
					return this->target_names_(mapped);
				}
				catch (const std::exception&)
				{
					return {};
				}
			}

			std::size_t unpadded_vertex_count(const std::uint32_t source_type, const std::size_t source_offset) const
			{
				const auto vertices = this->find_source_member(source_type, source_offset, "vertices");
				if (!vertices)
				{
					return 0;
				}

				const auto range = this->read_range(vertices->type, vertices->offset);
				auto count = range.count;
				while (count > 1)
				{
					const auto w = this->read<std::uint32_t>(range.offset + (count - 1) * 16 + 12);
					if ((w & 0xFF000000u) == 0x3F000000u && (w & 0xFFFFFFu) < count - 1)
					{
						count--;
					}
					else
					{
						break;
					}
				}

				return count;
			}

			void attach_array(const std::uint32_t member_type, std::vector<std::byte>& out, const std::size_t base,
				std::vector<pointer_fixup>& fixups, const std::size_t count, std::function<tag::writer::reference()> make)
			{
				if (!count)
				{
					return;
				}

				const auto* offset_member = find_member(this->target_types_, member_type, "offset");
				const auto* size_member = find_member(this->target_types_, member_type, "size");
				if (offset_member && size_member)
				{
					put_int(out, base + size_member->offset, size_of(this->target_types_, size_member->type), count);
					fixups.push_back({base + offset_member->offset, offset_member->type, true, std::move(make)});
					return;
				}

				fixups.push_back({base, member_type, false, std::move(make)});
			}

			tag::writer::reference convert_object(const source_object& object)
			{
				if (const auto found = this->converted_.find(object.offset); found != this->converted_.end())
				{
					return found->second;
				}

				const auto name = full_name(this->source_types_, object.type);
				const auto target_type = this->find_target_type(name);
				if (!target_type)
				{
					ZONETOOL_WARNING("havok data \"%s\": IW9 has no type \"%s\", the object is dropped", this->asset_name_.data(), name.data());
					return {};
				}

				std::vector<std::byte> bytes(size_of(this->target_types_, *target_type), std::byte{0});
				std::vector<pointer_fixup> fixups;
				this->fill(object.type, object.offset, *target_type, bytes, 0, fixups);

				const auto reference = this->writer_.add_object(*target_type, bytes.data());
				this->converted_[object.offset] = reference;
				this->apply(reference.offset, fixups);
				return reference;
			}

			tag::writer::reference convert_array(const source_range& range, const std::uint32_t target_element)
			{
				const auto source_size = size_of(this->source_types_, range.type);
				const auto target_size = size_of(this->target_types_, target_element);
				if (!source_size || !target_size || !range.count)
				{
					return {};
				}

				std::vector<std::byte> bytes(target_size * range.count, std::byte{0});
				std::vector<pointer_fixup> fixups;
				if (source_size == target_size && is_plain(kind_of(this->source_types_, range.type)) && is_plain(kind_of(this->target_types_, target_element)))
				{
					std::memcpy(bytes.data(), this->source_.data().data() + range.offset, bytes.size());
				}
				else
				{
					for (auto i = 0u; i < range.count; i++)
					{
						this->fill(range.type, range.offset + i * source_size, target_element, bytes, i * target_size, fixups);
					}
				}

				const auto reference = this->writer_.add_array(target_element, bytes.data(), range.count);
				this->apply(reference.offset, fixups);
				return reference;
			}

			void fill(const std::uint32_t source_type, const std::size_t source_offset, const std::uint32_t target_type,
				std::vector<std::byte>& out, const std::size_t base, std::vector<pointer_fixup>& fixups)
			{
				const auto source_kind = kind_of(this->source_types_, source_type);
				const auto target_kind = kind_of(this->target_types_, target_type);

				if (target_kind == tag::kind_record)
				{
					this->fill_record(source_type, source_offset, target_type, out, base, fixups);
				}
				else if (target_kind == tag::kind_array)
				{
					this->fill_array(source_type, source_offset, target_type, out, base, fixups);
				}
				else if (target_kind == tag::kind_pointer)
				{
					if (source_kind != tag::kind_pointer)
					{
						return;
					}

					if (const auto object = this->read_pointer(source_type, source_offset))
					{
						const auto is_rel = resolve(this->target_types_, target_type).name == "hkRelPtr";
						fixups.push_back({base, target_type, is_rel, [this, object = *object] { return this->convert_object(object); }});
					}
				}
				else if (target_kind == tag::kind_string)
				{
					const auto index = source_kind == tag::kind_string ? this->read<std::uint64_t>(source_offset) : 0;
					if (!index)
					{
						return;
					}

					const auto& item = this->source_.get_item(index);
					fixups.push_back({base, target_type, false, [this, text = std::string(this->source_.data().substr(item.offset, item.count))]
					{
						return this->writer_.add_array(this->target_names_("char"), text.data(), text.size());
					}});
				}
				else if (source_kind == tag::kind_record)
				{
					const auto members = get_members(this->source_types_, source_type);
					if (members.size() == 1)
					{
						this->fill(members.front()->type, source_offset + members.front()->offset, target_type, out, base, fixups);
					}
				}
				else if (is_plain(source_kind) && is_plain(target_kind))
				{
					const auto size = std::min(size_of(this->source_types_, source_type), size_of(this->target_types_, target_type));
					std::memcpy(out.data() + base, this->source_.data().data() + source_offset, size);
				}
			}

			void fill_record(const std::uint32_t source_type, const std::size_t source_offset, const std::uint32_t target_type,
				std::vector<std::byte>& out, const std::size_t base, std::vector<pointer_fixup>& fixups)
			{
				const auto* offset_member = find_member(this->target_types_, target_type, "offset");
				const auto* size_member = find_member(this->target_types_, target_type, "size");
				if (offset_member && size_member && kind_of(this->source_types_, source_type) == tag::kind_array)
				{
					if (const auto range = this->read_range(source_type, source_offset); range.count)
					{
						const auto target_element = element_type(this->target_types_, target_type);
						this->attach_array(target_type, out, base, fixups, range.count,
							[this, range, target_element] { return this->convert_array(range, target_element); });
					}

					return;
				}

				if (kind_of(this->source_types_, source_type) != tag::kind_record)
				{
					const auto members = get_members(this->target_types_, target_type);
					if (members.size() == 1)
					{
						this->fill(source_type, source_offset, members.front()->type, out, base + members.front()->offset, fixups);
					}

					return;
				}

				for (auto type = target_type; type; type = this->target_types_[type].parent)
				{
					for (const auto& member : this->target_types_[type].members)
					{
						if (this->fill_changed_member(this->target_types_[type].name, target_type, member, source_type, source_offset, out, base + member.offset, fixups))
						{
							continue;
						}

						if (const auto source_member = this->find_source_member(source_type, source_offset, member.name))
						{
							this->fill(source_member->type, source_member->offset, member.type, out, base + member.offset, fixups);
						}
					}
				}
			}

			void fill_array(const std::uint32_t source_type, const std::size_t source_offset, const std::uint32_t target_type,
				std::vector<std::byte>& out, const std::size_t base, std::vector<pointer_fixup>& fixups)
			{
				const auto source_kind = kind_of(this->source_types_, source_type);
				const auto target_element = element_type(this->target_types_, target_type);

				if (!is_fixed_array(this->target_types_, target_type))
				{
					if (source_kind != tag::kind_array)
					{
						return;
					}

					if (const auto range = this->read_range(source_type, source_offset); range.count)
					{
						this->attach_array(target_type, out, base, fixups, range.count,
							[this, range, target_element] { return this->convert_array(range, target_element); });
					}

					return;
				}

				const auto target_size = size_of(this->target_types_, target_element);
				const auto target_count = fixed_count(this->target_types_, target_type);
				if (source_kind == tag::kind_array)
				{
					const auto range = this->read_range(source_type, source_offset);
					const auto source_size = size_of(this->source_types_, range.type);
					for (auto i = 0u; i < std::min<std::size_t>(range.count, target_count); i++)
					{
						this->fill(range.type, range.offset + i * source_size, target_element, out, base + i * target_size, fixups);
					}
				}
				else if (source_kind == tag::kind_record)
				{
					const auto members = get_members(this->source_types_, source_type);
					for (auto i = 0u; i < std::min<std::size_t>(members.size(), target_count); i++)
					{
						this->fill(members[i]->type, source_offset + members[i]->offset, target_element, out, base + i * target_size, fixups);
					}
				}
			}

			bool fill_changed_member(const std::string_view owner, const std::uint32_t target_type, const tag::type_member& member, const std::uint32_t source_type,
				const std::size_t source_offset, std::vector<std::byte>& out, const std::size_t base, std::vector<pointer_fixup>& fixups)
			{
				if (owner == "hkReferencedObject")
				{
					return true;
				}

				if (owner == "hknpShapePropertyBase" && member.name == "propertyKey")
				{
					for (auto t = target_type; t; t = this->target_types_[t].parent)
					{
						if (this->target_types_[t].name == "hknpShapeProperty" && !this->target_types_[t].templates.empty())
						{
							put_int(out, base, size_of(this->target_types_, member.type), this->target_types_[t].templates.front().second);
							break;
						}
					}

					return true;
				}

				if (owner == "hknpBodyCinfo" && member.name == "desiredBodyIndex")
				{
					const auto desired = this->find_source_member(source_type, source_offset, "desiredBodyId");
					const auto value = desired ? this->read<std::uint32_t>(desired->offset) : 0x00FFFFFFu;
					put(out, base, value);
					return true;
				}

				if (owner == "hknpBodyCinfo" && member.name == "collisionFilterInfo")
				{
					if (const auto filter = this->find_source_member(source_type, source_offset, "collisionFilterInfo"))
					{
						auto unknown = false;
						put(out, base, convert_collision_filter(this->read<std::uint32_t>(filter->offset), unknown));
						if (unknown)
						{
							ZONETOOL_WARNING("havok data \"%s\" has a collision filter without an IW9 value", this->asset_name_.data());
						}
					}

					return true;
				}

				if (owner == "hknpShape" && member.name == "type")
				{
					if (const auto type = this->find_source_member(source_type, source_offset, "type"))
					{
						const auto value = this->read<std::uint8_t>(type->offset);
						put(out, base, static_cast<std::uint8_t>(value > 0 ? value - 1 : 0)); // IW8 CONVEX_POLYTOPE(1) -> IW9 CONVEX(0)
					}

					return true;
				}

				if (owner == "hknpShape" && member.name == "properties")
				{
					const auto props = this->find_source_member(source_type, source_offset, "properties");
					const auto object = props ? this->read_pointer(props->type, props->offset) : std::nullopt;
					const auto entries = object ? this->find_source_member(object->type, object->offset, "entries") : std::nullopt;
					const auto* target_entries = find_member(this->target_types_, member.type, "properties");
					if (!target_entries)
					{
						target_entries = find_member(this->target_types_, member.type, "entries");
					}

					if (entries && target_entries)
					{
						if (const auto range = this->read_range(entries->type, entries->offset); range.count)
						{
							const auto target_element = element_type(this->target_types_, target_entries->type);
							this->attach_array(target_entries->type, out, base + target_entries->offset, fixups, range.count,
								[this, range, target_element] { return this->convert_array(range, target_element); });
						}
					}

					return true;
				}

				if (owner == "hknpConvexShape" && member.name == "hull")
				{
					this->fill_record(source_type, source_offset, member.type, out, base, fixups);
					return true;
				}

				if (owner == "hknpConvexHull" && member.name == "vertices")
				{
					const auto vertices = this->find_source_member(source_type, source_offset, "vertices");
					if (vertices)
					{
						auto range = this->read_range(vertices->type, vertices->offset);
						range.count = this->unpadded_vertex_count(source_type, source_offset);
						const auto target_element = element_type(this->target_types_, member.type);
						this->attach_array(member.type, out, base, fixups, range.count,
							[this, range, target_element] { return this->convert_array(range, target_element); });
					}

					return true;
				}

				if (owner == "hknpConvexHull" && (member.name == "vertexEdges" || member.name == "faceLinks"))
				{
					const auto conn = this->find_source_member(source_type, source_offset, "connectivity");
					const auto object = conn ? this->read_pointer(conn->type, conn->offset) : std::nullopt;
					const auto source_arr = object ? this->find_source_member(object->type, object->offset, member.name) : std::nullopt;
					if (source_arr)
					{
						auto range = this->read_range(source_arr->type, source_arr->offset);
						if (member.name == "vertexEdges")
						{
							range.count = std::min(range.count, this->unpadded_vertex_count(source_type, source_offset));
						}

						const auto target_element = element_type(this->target_types_, member.type);
						this->attach_array(member.type, out, base, fixups, range.count,
							[this, range, target_element] { return this->convert_array(range, target_element); });
					}

					return true;
				}

				if (this->remap_clutter_crcs_ && owner == "HavokPhysicsAsset")
				{
					std::optional<std::uint32_t> replacement;
					if (member.name == "materialNameCRCLookup")
					{
						replacement = 0xABEF8A33u;
					}
					else if (member.name == "motionPropertiesNameCRCLookup")
					{
						replacement = 0xD1B46964u;
					}
					else if (member.name == "bodyQualityNameCRCLookup")
					{
						replacement = 0xB8FC457Cu;
					}

					if (replacement)
					{
						if (const auto src = this->find_source_member(source_type, source_offset, member.name))
						{
							if (const auto range = this->read_range(src->type, src->offset); range.count)
							{
								std::vector<std::uint32_t> values(range.count, *replacement);
								const auto target_element = element_type(this->target_types_, member.type);
								this->attach_array(member.type, out, base, fixups, range.count,
									[this, values = std::move(values), target_element]
									{
										return this->writer_.add_array(target_element, values.data(), values.size());
									});
							}
						}

						return true;
					}
				}

				return false;
			}

			void apply(const std::size_t base, const std::vector<pointer_fixup>& fixups)
			{
				for (const auto& fixup : fixups)
				{
					const auto ref = fixup.make();
					if (!ref.item && !ref.offset)
					{
						continue;
					}

					if (fixup.is_relative)
					{
						this->writer_.set_relative(base + fixup.offset, size_of(this->target_types_, fixup.type), ref.offset);
					}
					else
					{
						this->writer_.set_pointer(base + fixup.offset, fixup.type, ref.item);
					}
				}
			}

			const tag::file& source_;
			const std::vector<tag::type_info>& source_types_;
			const std::vector<tag::type_info>& target_types_;
			const type_names& target_names_;
			tag::writer& writer_;
			std::string_view asset_name_;
			bool remap_clutter_crcs_{false};
			std::unordered_map<std::size_t, tag::writer::reference> converted_;
		};

		std::uint32_t convert_physics_asset(const tag::file& source, tag::writer& writer, const type_names& types,
			const std::string_view asset_name, const bool remap_clutter_crcs)
		{
			physics_transcoder converter(source, target_compendium().types(), types, writer, asset_name, remap_clutter_crcs);
			return converter.convert_root();
		}

		std::optional<std::string> convert_tagfile_internal(const std::string_view data, const std::string_view asset_name,
			const type_storage storage, const bool remap_clutter_crcs)
		{
			try
			{
				const type_names names(target_compendium().types());
				auto writer = target_writer(storage);

				const tag::file source(data, &source_compendium());
				const auto root_name = source.root().type_name();
				const auto root = root_name == "HavokPhysicsShapeList" ? convert_shape_list(source, writer, names, asset_name)
					: root_name == "HavokPhysicsAsset" ? convert_physics_asset(source, writer, names, asset_name, remap_clutter_crcs)
					: convert_xmodel_lod(source, writer, names, asset_name);
				return writer.finish(root);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("havok data \"%s\" is not converted: %s", asset_name.data(), e.what());
				return {};
			}
		}
	}

	std::optional<std::string> empty_shape_list(const std::string_view asset_name, const type_storage storage)
	{
		try
		{
			const type_names names(target_compendium().types());
			auto writer = target_writer(storage);

			target::HavokPhysicsShapeList list{};
			const auto list_object = writer.add_object(names("HavokPhysicsShapeList"), &list);
			return writer.finish(list_object.item);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("havok data \"%s\" is not written: %s", asset_name.data(), e.what());
			return {};
		}
	}

	std::optional<std::string> convert_tagfile(const std::string_view data, const std::string_view asset_name, const type_storage storage)
	{
		return convert_tagfile_internal(data, asset_name, storage, false);
	}

	void dump_physics_asset(PhysicsAsset* asset)
	{
		if (!asset || !asset->name || !asset->havokData || !asset->havokDataSize)
		{
			return;
		}

		const auto is_clutter = asset->useCategory == 3 && asset->containsDynamicBodies;
		const auto data = convert_tagfile_internal(std::string_view(asset->havokData, asset->havokDataSize),
			asset->name, type_storage::compendium, is_clutter);
		if (!data)
		{
			return;
		}

		static_assert(sizeof(target::PhysicsAssetSimulationCategory) == sizeof(PhysicsAssetSimulationCategory));
		std::string havok_data(*data);

		auto unknown = false;
		std::vector<unsigned int> body_contents(static_cast<std::size_t>(std::max(0, asset->numRigidBodies)));
		for (auto i = 0; asset->bodyContents && i < asset->numRigidBodies; i++)
		{
			body_contents[i] = convert_collision_filter(asset->bodyContents[i], unknown);
		}
		if (unknown)
		{
			ZONETOOL_WARNING("physicsasset \"%s\" has bodyContents without an IW9 value", asset->name);
		}

		const auto body_count = static_cast<std::size_t>(std::max(0, asset->numRigidBodies));
		const auto constraint_count = static_cast<std::size_t>(std::max(0, asset->numConstraints));
		std::vector<target::PhysicsAssetSimulationCategory> sim_cats(body_count);
		for (auto i = 0u; i < body_count; i++)
		{
			const auto cat = asset->simulationCategories ? static_cast<int>(asset->simulationCategories[i]) : 0;
			sim_cats[i] = static_cast<target::PhysicsAssetSimulationCategory>(is_clutter && cat == 4 ? 5 : cat);
		}

		std::vector<target::PhysicsSFXEventAsset*> sfx_events(body_count, nullptr);
		std::vector<target::PhysicsVFXEventAsset*> vfx_events(body_count, nullptr);
		std::vector<target::PhysicsSFXEventAsset*> sfx_events2(constraint_count, nullptr);
		std::vector<target::PhysicsVFXEventAsset*> vfx_events2(constraint_count, nullptr);
		std::vector<target::PhysicsAssetEffect> effects(body_count);

		target::PhysicsAsset converted{};
		converted.name = material::name(asset->name);
		converted.havokData = havok_data.data();
		converted.havokDataSize = static_cast<unsigned int>(havok_data.size());
		converted.useCategory = static_cast<target::PhysicsAssetUseCategory>(asset->useCategory);
		converted.numRigidBodies = asset->numRigidBodies;
		converted.numConstraints = asset->numConstraints;
		converted.simulationCategories = sim_cats.empty() ? nullptr : sim_cats.data();
		converted.bodyContents = body_contents.empty() ? nullptr : body_contents.data();
		converted.numSFXEventAssets = static_cast<char>(body_count);
		converted.numVFXEventAssets = static_cast<char>(body_count);
		converted.numSFXEventAssets2 = static_cast<char>(constraint_count);
		converted.numVFXEventAssets2 = static_cast<char>(constraint_count);
		converted.sfxEventAssets = sfx_events.empty() ? nullptr : sfx_events.data();
		converted.vfxEventAssets = vfx_events.empty() ? nullptr : vfx_events.data();
		converted.sfxEventAssets2 = sfx_events2.empty() ? nullptr : sfx_events2.data();
		converted.vfxEventAssets2 = vfx_events2.empty() ? nullptr : vfx_events2.data();
		converted.effectCount = static_cast<int>(body_count);
		converted.effects = effects.empty() ? nullptr : effects.data();
		converted.unknown68[12] = asset->containsDynamicBodies ? 1 : 0; // 0x74 = containsDynamicBodies (stock mp_fort)

		target::physics_asset::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_PHYSICSASSET), target::xhash_name(converted.name));
	}
}
