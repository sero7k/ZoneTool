#include <std_include.hpp>
#include "havok_shapes.hpp"
#include "havok_hull.hpp"

namespace zonetool::t10::converter::sat::havok
{
	namespace
	{
		float real_at(const node& vector, const std::size_t index)
		{
			return static_cast<float>(vector.elements.at(index).real);
		}

		vec3 read_float3(const node& value)
		{
			if (value.kind == node_kind::record)
			{
				return {static_cast<float>(value["x"].real), static_cast<float>(value["y"].real), static_cast<float>(value["z"].real)};
			}

			return {real_at(value, 0), real_at(value, 1), real_at(value, 2)};
		}

		vec3 transform_point(const node& instance, const vec3& point)
		{
			const auto& rotation = instance["rotation"];
			const vec3 axis{real_at(rotation, 0), real_at(rotation, 1), real_at(rotation, 2)};
			const auto w = real_at(rotation, 3);
			const auto cross = [](const vec3& a, const vec3& b) -> vec3
			{
				return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
			};

			const auto scale = read_float3(instance["scale"]);
			const auto translation = read_float3(instance["translation"]);
			const vec3 scaled{point[0] * scale[0], point[1] * scale[1], point[2] * scale[2]};
			const auto first = cross(axis, scaled);
			const auto second = cross(axis, first);
			vec3 result{};
			for (auto i = 0u; i < 3; i++)
			{
				result[i] = scaled[i] + 2.0f * (w * first[i] + second[i]) + translation[i];
			}

			return result;
		}

		std::vector<vec3> read_hull_points(const node& instance, const tree_reader& source)
		{
			auto vertices = (*instance["shape"].target)["hull"]["vertices"];
			source.unpack(vertices);
			std::vector<vec3> result;
			for (const auto& vertex : vertices.elements)
			{
				result.push_back(transform_point(instance, read_float3(vertex)));
			}

			return result;
		}

		std::optional<double> find_bounding_radius(const node& instances, const bounds& box, const tree_reader& source)
		{
			auto result = 0.0;
			for (const auto& instance : instances.elements)
			{
				const auto& child = instance["shape"].target;
				if (!child)
				{
					continue;
				}

				if (!child->has("hull"))
				{
					return {};
				}

				for (const auto& point : read_hull_points(instance, source))
				{
					const auto distance = std::hypot(point[0] - (box.min[0] + box.max[0]) * 0.5, point[1] - (box.min[1] + box.max[1]) * 0.5,
						point[2] - (box.min[2] + box.max[2]) * 0.5);
					result = std::max(result, distance + (*child)["convexRadius"].real);
				}
			}

			return result;
		}

		void convert_instances(node& instances, const node& tree, const bool use_leaf_ids)
		{
			std::unordered_map<std::int64_t, std::size_t> leaf_ids;
			const auto& nodes = tree["nodes"].elements;
			for (std::size_t i = 0; i < nodes.size(); i++)
			{
				if (use_leaf_ids && nodes[i]["flags"].integer)
				{
					for (const auto& data : nodes[i]["data"].elements)
					{
						leaf_ids.emplace(data.integer, i);
					}
				}
			}

			for (std::size_t i = 0; i < instances.elements.size(); i++)
			{
				auto& instance = instances.elements[i];
				instance.take("leafIndex");
				instance.take("padding1");
				instance.take("destructionTag");
				const auto flags = instance.take("flags").integer;
				const auto leaf = leaf_ids.find(static_cast<std::int64_t>(i));
				instance.set("leafIdAndFlags", node::make_integer((leaf == leaf_ids.end() ? 0 : static_cast<std::int64_t>(leaf->second) << 8) | flags));
				instance.set("padding2", node::make_integer(0xFFFF));
				instance.set("userData", node::make_integer(0));
			}
		}

		node make_instance(node shape)
		{
			const auto make_vector = [](const float value)
			{
				return node::make_record("hkFloat3", {{"x", node::make_real(value)}, {"y", node::make_real(value)}, {"z", node::make_real(value)}});
			};

			return node::make_record("hknpShapeInstance",
			{
				{"rotation", node::make_array({node::make_real(0.0), node::make_real(0.0), node::make_real(0.0), node::make_real(1.0)})},
				{"translation", make_vector(0.0f)},
				{"leafIndex", node::make_integer(0)},
				{"flags", node::make_integer(0x40)},
				{"padding1", node::make_integer(0)},
				{"scale", make_vector(1.0f)},
				{"shapeTag", node::make_integer(0xFFFF)},
				{"destructionTag", node::make_integer(0xFFFF)},
				{"shape", node::make_pointer(std::move(shape))},
			});
		}

		node make_box(const bounds& box)
		{
			return node::make_record("hkAabbFloat3",
			{
				{"minMax", node::make_record("hkFloat3Pair",
				{
					{"secX", node::make_real(box.max[0])},
					{"secY", node::make_real(box.max[1])},
					{"secZ", node::make_real(box.max[2])},
					{"firstZ", node::make_real(box.min[2])},
					{"firstX", node::make_real(box.min[0])},
					{"firstY", node::make_real(box.min[1])},
				})},
			});
		}

		float half_radius(const double radius)
		{
			const auto padded = static_cast<float>(radius * (1.0 + 1.0 / 256.0));
			return std::bit_cast<float>(std::bit_cast<std::uint32_t>(padded) & 0xFFFF0000);
		}

		node make_stiffness(node& atom)
		{
			const auto convert_factor = [&](const std::string_view member)
			{
				const auto value = atom.take(member).real;
				return node::make_real(value < 0.0 ? 1.0 : value);
			};

			auto strength = convert_factor(atom.has("tauFactor") ? "tauFactor" : "angularLimitsTauFactor");
			auto damping = convert_factor(atom.has("dampingFactor") ? "dampingFactor" : "angularLimitsDampFactor");
			return node::make_record("hknpConstraintAtomStiffness",
			{
				{"strength", std::move(strength)},
				{"damping", std::move(damping)},
				{"type", node::make_integer(0)},
				{"paddings", {}},
			});
		}

		void convert_factors(node& atom)
		{
			for (const auto* member : {"tauFactor", "dampingFactor"})
			{
				atom[member].real = atom[member].real < 0.0 ? 1.0 : atom[member].real;
			}
		}

		void convert_constraint_atom(node& atom)
		{
			const auto is_type = [&](const std::initializer_list<std::string_view> names)
			{
				return std::ranges::find(names, atom.type) != names.end();
			};

			if (is_type({"hknpAngLimitConstraintAtom", "hknpTwistLimitConstraintAtom", "hknpConeLimitConstraintAtom", "hknpLinLimitConstraintAtom"}))
			{
				atom.set("stiffness", make_stiffness(atom));
			}
			else if (atom.has("tauFactor"))
			{
				convert_factors(atom);
			}

			if (is_type({"hknpAngMotorConstraintAtom", "hknpLinMotorConstraintAtom", "hknpAngLimitConstraintAtom", "hknpTwistLimitConstraintAtom",
				"hknp2dAngConstraintAtom", "hknpLinConstraintAtom", "hknpLinLimitConstraintAtom", "hknpRagdollMotorConstraintAtom"}))
			{
				atom.set("bodySpaceIndex", node::make_integer(1));
			}

			if (is_type({"hknpStiffSpringConstraintAtom"}))
			{
				atom.set("projectionAxes", node::make_integer(0));
				atom.set("isEnabled", node::make_integer(1));
				atom.set("padding", {});
			}
		}

		void convert_constraint_data(node& constraint)
		{
			constraint.set("violationAccelerationThreshold", node::make_real(100.0));
			constraint.set("bitfieldSolverResultsForComputingAcceleration", node::make_integer(0));
		}

		void convert_constraint_info(node& constraint)
		{
			constraint.type = "hknpRelConstraintCinfo";
			constraint.take("constraintGroupId");
			constraint.take("desiredConstraintIndex");
			if (constraint.take("flags").integer)
			{
				throw std::runtime_error("havok: BO7 has no constraint flags");
			}
		}

		node make_motion_properties()
		{
			return node::make_record("hknpMotionProperties",
			{
				{"maxLinearSpeed", node::make_real(200.0)},
				{"maxAngularSpeed", node::make_real(100.0)},
				{"linearDamping", node::make_real(0.0)},
				{"angularDamping", node::make_real(0.0)},
				{"gravityFactor", node::make_real(1.0)},
				{"sharedMotionPropertiesId", node::make_integer(0xFFFF)},
				{"motionFlags", node::make_integer(0)},
			});
		}

		node make_mutable_table(node lookup, const node& names)
		{
			auto items = lookup.take("items");
			std::vector<std::tuple<std::uint64_t, std::int64_t, std::size_t>> entries;
			for (std::size_t i = 0; i < items.elements.size(); i++)
			{
				entries.emplace_back(static_cast<std::uint64_t>(items.elements[i]["0"].integer), items.elements[i]["1"].integer, i);
			}
			std::ranges::sort(entries);

			std::vector<node> sorted_names;
			std::vector<node> keys;
			std::vector<node> values;
			for (const auto& [key, value, index] : entries)
			{
				sorted_names.push_back(names.elements.at(index));
				keys.push_back(node::make_integer(static_cast<std::int64_t>(key)));
				values.push_back(node::make_integer(value));
			}

			return node::make_record("HavokPhysicsAsset::MutableShapeTable",
			{
				{"names", node::make_array(std::move(sorted_names))},
				{"keys", node::make_array(std::move(keys))},
				{"values", node::make_array(std::move(values))},
			});
		}
	}

	shape_converter::shape_converter(const tree_reader& source, const bool is_physics_asset)
		: source_(source), is_physics_asset_(is_physics_asset)
	{
	}

	void shape_converter::convert(node& value)
	{
		if (value.target && this->visited_.insert(value.target.get()).second)
		{
			this->convert(*value.target);
		}

		for (auto& element : value.elements)
		{
			this->convert(element);
		}

		for (auto& [name, member] : value.members)
		{
			this->convert(member);
		}

		if (value.kind == node_kind::record)
		{
			this->convert_record(value);
		}
	}

	void shape_converter::convert_record(node& record)
	{
		if (record.has("hull"))
		{
			this->convert_convex_shape(record);
		}
		else if (record.type == "hknpMeshShape")
		{
			this->convert_mesh_shape(record);
		}
		else if (record.type == "hknpCompoundShape")
		{
			this->convert_compound_shape(record);
		}
		else if (record.type == "hknpCompressedMeshShape")
		{
			this->convert_compressed_mesh(record);
		}
		else if (record.type == "HavokPhysicsAsset")
		{
			this->convert_physics_asset(record);
		}
		else if (record.type == "hknpPhysicsSystemData")
		{
			this->convert_system_data(record);
		}
		else if (record.type == "hknpPhysicsSystemData::ExtendedBodyCinfo")
		{
			this->convert_body(record);
		}
		else if (record.type == "hknpConstraintCinfo")
		{
			convert_constraint_info(record);
		}
		else if (record.type.ends_with("ConstraintData"))
		{
			convert_constraint_data(record);
		}
		else if (record.type.ends_with("ConstraintAtom"))
		{
			convert_constraint_atom(record);
		}
		else if (record.type.ends_with("ConstraintMotor"))
		{
			record.set("padding", {});
		}
	}

	void shape_converter::convert_convex_shape(node& shape) const
	{
		shape["dispatchType"].integer = 1;
		auto& properties = shape["properties"]["properties"].elements;
		if (this->is_physics_asset_ && properties.size() == 1 && !(shape["flags"].integer & 0x100))
		{
			properties.push_back(node::make_record("hknpShapeProperties::Entry", {{"object", {}}}));
		}

		shape["flags"].integer &= ~0x100;
		shape.set("convexRadiusFactorForAabb", node::make_real(1.0));
		shape.set("mutationSignals", {});
	}

	void shape_converter::convert_simd_tree(node& tree) const
	{
		auto& nodes = tree["nodes"];
		this->source_.unpack(nodes);
		std::vector<tree_node> layout(nodes.elements.size());
		for (std::size_t i = 0; i < nodes.elements.size(); i++)
		{
			auto& entry = nodes.elements[i];
			layout[i].is_leaf = entry.take("isLeaf").integer != 0;
			entry.take("isActive");
			for (const auto& data : entry["data"].elements)
			{
				const auto child = static_cast<std::uint32_t>(data.integer);
				if (layout[i].is_leaf ? child != 0xFFFFFFFF : child != 0)
				{
					layout[i].children.push_back({{}, child});
				}
			}
		}

		auto converted = make_simd_tree(layout);
		for (std::size_t i = 0; i < nodes.elements.size(); i++)
		{
			for (const auto* member : {"lx", "hx", "ly", "hy", "lz", "hz", "data"})
			{
				converted["nodes"].elements[i].set(member, nodes.elements[i].take(member));
			}
		}

		converted["isCompact"] = tree["isCompact"];
		converted["workaroundOnInvalidData"] = tree["workaroundOnInvalidData"];
		tree = std::move(converted);
	}

	void shape_converter::convert_mesh_shape(node& shape) const
	{
		shape["type"].integer = 7;
		shape["dispatchType"].integer = 2;
		shape["flags"].integer = 0x4000;
		shape.take("convexRadius");
		shape.set("primitiveMapping", {});
		this->convert_simd_tree(shape["topLevelTree"]);

		auto& sections = shape["geometrySections"].elements;
		for (auto& section : sections)
		{
			auto vertices = section.take("quantizedVertices");
			vertices.bytes.resize(vertices.bytes.size() + (&section == &sections.back() ? 2 : 0));
			section.set("vertexBuffer", this->source_.make_bytes(std::move(vertices.bytes)));

			auto primitives = section["primitives"];
			this->source_.unpack(primitives);
			auto& interior = section["interiorPrimitiveBitField"];
			std::string converted((primitives.elements.size() * 2 + 7) / 8, '\0');
			for (std::size_t i = 0; i < primitives.elements.size(); i++)
			{
				if (static_cast<std::uint8_t>(interior.bytes.at(i / 8)) >> (i % 8) & 1)
				{
					const auto& primitive = primitives.elements[i];
					const auto triangles = primitive["cId"].integer == primitive["dId"].integer ? 1 : 3;
					converted[i / 4] = static_cast<char>(converted[i / 4] | triangles << (i % 4 * 2));
				}
			}
			interior.bytes = std::move(converted);
		}
	}

	void shape_converter::convert_compound_shape(node& shape) const
	{
		shape["type"].integer = 9;
		shape["dispatchType"].integer = 2;
		shape["flags"].integer = 0;
		shape.take("convexRadius");

		auto volume = shape.take("boundingVolumeData");
		if (!volume["aabbTree"]["nodes"].elements.empty() || !volume["aabbTree"]["nodes"].bytes.empty())
		{
			throw std::runtime_error("havok: compound shape with a dynamic tree");
		}

		auto tree = volume.take("simdTree");
		this->convert_simd_tree(tree);
		const auto use_leaf_ids = volume["enableSAH3"].integer != 0;
		auto& instances = shape["instances"]["elements"];
		convert_instances(instances, tree, use_leaf_ids);

		const auto aabb = shape.take("aabb");
		const bounds box{read_float3(aabb["min"]), read_float3(aabb["max"])};
		const auto source_radius = shape["boundingRadius"].real;
		shape["boundingRadius"] = node::make_real(half_radius(find_bounding_radius(instances, box, this->source_).value_or(source_radius)));
		shape.set("simdTree", std::move(tree));
		shape.set("enableSAH3", node::make_integer(use_leaf_ids));
		shape.set("aabb", make_box(box));
		shape.set("mutationSignals", {});
		shape.set("padding", node::make_integer(0));
	}

	void shape_converter::convert_compressed_mesh(node& shape) const
	{
		if (!shape["numConvexShapes"].integer)
		{
			shape = make_mesh_shape(read_compressed_mesh(shape, this->source_), shape.take("properties"));
			return;
		}

		if (shape["numTriangles"].integer)
		{
			throw std::runtime_error("havok: compressed mesh with triangles and convex shapes");
		}

		auto instances = shape.take("externShapes");
		for (const auto& convex : read_compressed_convexes(shape, this->source_))
		{
			instances.elements.push_back(make_instance(make_convex_shape(convex.points, convex.precision * 2.0f, convex.radius)));
		}

		bounds box;
		std::vector<bounds> instance_boxes;
		for (const auto& instance : instances.elements)
		{
			const auto& child = instance["shape"].target;
			const auto radius = static_cast<float>((*child)["convexRadius"].real);
			(*child)["userData"] = shape["userData"];
			auto& instance_box = instance_boxes.emplace_back();
			for (const auto& point : read_hull_points(instance, this->source_))
			{
				instance_box.add(vec3{point[0] - radius, point[1] - radius, point[2] - radius});
				instance_box.add(vec3{point[0] + radius, point[1] + radius, point[2] + radius});
			}
			box.add(instance_box);
		}

		auto tree = make_simd_tree(make_box_tree(instance_boxes));
		convert_instances(instances, tree, true);
		const auto count = static_cast<std::int64_t>(instances.elements.size());
		const auto radius = find_bounding_radius(instances, box, this->source_).value();
		shape = node::make_record("hknpCompoundShape",
		{
			{"sizeAndFlags", {}},
			{"refCount", {}},
			{"type", node::make_integer(9)},
			{"dispatchType", node::make_integer(2)},
			{"flags", node::make_integer(0)},
			{"numShapeKeyBits", node::make_integer(std::bit_width(static_cast<std::uint64_t>(count)))},
			{"properties", shape.take("properties")},
			{"userData", node::make_integer(0)},
			{"instances", node::make_record("hkFreeListRelArray",
			{
				{"elements", std::move(instances)},
				{"firstFree", node::make_integer(-1)},
				{"numAllocated", node::make_integer(count)},
			})},
			{"simdTree", std::move(tree)},
			{"estimatedNumShapeKeys", node::make_integer(count)},
			{"isMutable", node::make_integer(0)},
			{"enableSAH3", node::make_integer(1)},
			{"boundingRadius", node::make_real(half_radius(radius))},
			{"aabb", make_box(box)},
			{"instanceVelocities", node::make_array({})},
			{"mutationSignals", {}},
			{"shapeTagCodecInfo", node::make_integer(0xFFFFFFFF)},
			{"padding", node::make_integer(0)},
		});
	}

	void shape_converter::convert_physics_asset(node& asset) const
	{
		const auto names = asset.take("mutableShapeNames");
		asset.set("mutableShapeLookup", make_mutable_table(asset.take("mutableShapeLookup"), names));
	}

	void shape_converter::convert_system_data(node& system) const
	{
		system.type = "hknpRelPhysicsSystemData";
		system.take("name");
		system.take("constraintGroupCInfo");
		for (const auto* member : {"materials", "motionProperties"})
		{
			if (this->source_.count(system.take(member)))
			{
				throw std::runtime_error(std::format("havok: BO7 has no system {}", member));
			}
		}
	}

	void shape_converter::convert_body(node& body) const
	{
		body.type = "hknpRelBodyCinfo";
		for (const auto* member : {"collisionCntrl", "linearVelocity", "angularVelocity", "dragProperties", "motionPropertiesId", "desiredBodyIndex",
			"motionId", "collisionLookAheadDistance", "localFrame", "activationPriority", "extraFlags", "attachedBody"})
		{
			body.take(member);
		}

		if (auto& distribution = body["massDistribution"]; distribution.target)
		{
			distribution = node::make_pointer((*distribution.target)["massDistribution"]);
		}
		body.set("motionProperties", make_motion_properties());
	}
}
