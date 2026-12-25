#include <std_include.hpp>

#include "../include.hpp"
#include "physicsasset.hpp"
#include "havok.hpp"

#include <iw7/assets/physics_asset.hpp>

namespace zonetool::iw8::converter::iw7::physicsasset
{
	namespace
	{
		namespace target = zonetool::iw7;
		using tag_value = ::havok::tagfile::value;
		using target::havok::binary::make_array;
		using edge = target::hknpConvexPolytopeShapeConnectivityEdge;

		target::hkVector4 read_vector(const tag_value& vector)
		{
			return
			{
				static_cast<float>(vector[0].as_float()),
				static_cast<float>(vector[1].as_float()),
				static_cast<float>(vector[2].as_float()),
				static_cast<float>(vector[3].as_float()),
			};
		}

		std::vector<target::hkVector4> read_vectors(const tag_value& array)
		{
			std::vector<target::hkVector4> result(array.size());
			for (auto i = 0u; i < result.size(); i++)
			{
				result[i] = read_vector(array[i]);
			}

			return result;
		}

		std::vector<int> read_ints(const tag_value& array)
		{
			std::vector<int> result(array.size());
			for (auto i = 0u; i < result.size(); i++)
			{
				result[i] = static_cast<int>(array[i].as_int());
			}

			return result;
		}

		std::vector<edge> read_edges(const tag_value& array)
		{
			std::vector<edge> result(array.size());
			for (auto i = 0u; i < result.size(); i++)
			{
				result[i].faceIndex = static_cast<unsigned short>(array[i]["faceIndex"].as_int());
				result[i].edgeIndex = static_cast<unsigned char>(array[i]["edgeIndex"].as_int());
			}

			return result;
		}

		polytope read_polytope(const tag_value& shape)
		{
			polytope hull{};
			hull.vertices = read_vectors(shape["vertices"]);
			hull.planes = read_vectors(shape["planes"]);

			const auto faces = shape["faces"];
			for (auto i = 0u; i < faces.size(); i++)
			{
				auto& face = hull.faces.emplace_back();
				face.firstIndex = static_cast<unsigned short>(faces[i]["firstIndex"].as_int());
				face.numIndices = static_cast<unsigned char>(faces[i]["numIndices"].as_int());
				face.minHalfAngle = static_cast<unsigned char>(faces[i]["minHalfAngle"].as_int());
			}

			const auto indices = shape["indices"];
			for (auto i = 0u; i < indices.size(); i++)
			{
				hull.indices.emplace_back(static_cast<unsigned char>(indices[i].as_int()));
			}

			const auto connectivity = shape["connectivity"].deref();
			hull.vertex_edges = read_edges(connectivity["vertexEdges"]);
			hull.face_links = read_edges(connectivity["faceLinks"]);
			return hull;
		}

		target::hkVector4 get_plane(const target::hkVector4& a, const target::hkVector4& b, const target::hkVector4& c)
		{
			const std::array<float, 3> u{b.x - a.x, b.y - a.y, b.z - a.z};
			const std::array<float, 3> v{c.x - a.x, c.y - a.y, c.z - a.z};
			target::hkVector4 plane{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0], 0.0f};
			const auto length = std::sqrt(plane.x * plane.x + plane.y * plane.y + plane.z * plane.z);
			plane.x /= length;
			plane.y /= length;
			plane.z /= length;
			plane.w = -(plane.x * a.x + plane.y * a.y + plane.z * a.z);
			return plane;
		}

		polytope make_polytope(std::vector<target::hkVector4> vertices, const std::vector<std::vector<unsigned char>>& faces, const unsigned char min_half_angle)
		{
			polytope hull{};
			hull.vertices = std::move(vertices);
			hull.vertex_edges.resize(hull.vertices.size());
			std::map<std::pair<unsigned char, unsigned char>, edge> edges;
			for (auto i = 0u; i < faces.size(); i++)
			{
				const auto& face = faces[i];
				hull.planes.emplace_back(get_plane(hull.vertices[face[0]], hull.vertices[face[1]], hull.vertices[face[2]]));
				hull.faces.push_back({static_cast<unsigned short>(hull.indices.size()), static_cast<unsigned char>(face.size()), min_half_angle});
				for (auto corner = 0u; corner < face.size(); corner++)
				{
					const edge current{static_cast<unsigned short>(i), static_cast<unsigned char>(corner), 0};
					hull.indices.emplace_back(face[corner]);
					hull.vertex_edges[face[corner]] = current;
					edges[{face[corner], face[(corner + 1) % face.size()]}] = current;
				}
			}

			for (const auto& face : faces)
			{
				for (auto corner = 0u; corner < face.size(); corner++)
				{
					hull.face_links.emplace_back(edges.at({face[(corner + 1) % face.size()], face[corner]}));
				}
			}

			return hull;
		}

		polytope make_box_polytope(const tag_value& shape)
		{
			auto vertices = read_vectors(shape["vertices"]);
			if (vertices.size() != 8)
			{
				throw std::runtime_error("box shape does not have 8 vertices");
			}

			return make_polytope(std::move(vertices), {{2, 6, 4, 0}, {1, 5, 7, 3}, {1, 0, 4, 5}, {7, 6, 2, 3}, {3, 2, 0, 1}, {7, 5, 4, 6}}, 0x7F); // 45 degrees
		}

		polytope make_cylinder_polytope(const tag_value& shape)
		{
			const auto bottom = read_vector(shape["a"]);
			const auto top = read_vector(shape["b"]);
			const auto radius = bottom.w;
			const std::array<float, 3> axis{top.x - bottom.x, top.y - bottom.y, top.z - bottom.z};
			const auto length = std::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
			if (!(length > 0.0f) || !(radius > 0.0f) || !std::isfinite(radius))
			{
				throw std::runtime_error(std::format("cylinder shape has length {} and radius {}, top radius {}", length, radius, top.w));
			}

			const auto smallest = std::ranges::min_element(axis, {}, [](const float value) { return std::abs(value); }) - axis.begin();
			std::array<float, 3> helper{};
			helper[smallest] = 1.0f;
			const auto get_cross = [](const std::array<float, 3>& a, const std::array<float, 3>& b)
			{
				std::array<float, 3> result{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
				const auto size = std::sqrt(result[0] * result[0] + result[1] * result[1] + result[2] * result[2]);
				for (auto& value : result)
				{
					value /= size;
				}

				return result;
			};

			const auto side = get_cross(axis, helper);
			const auto front = get_cross(axis, side);
			const auto side_count = 12u;
			std::vector<target::hkVector4> vertices(side_count * 2);
			std::vector<std::vector<unsigned char>> faces(side_count + 2);
			for (auto i = 0u; i < side_count; i++)
			{
				const auto angle = 2.0f * std::numbers::pi_v<float> * i / side_count;
				const auto get_offset = [&](const unsigned int component)
				{
					return radius * (std::cos(angle) * side[component] + std::sin(angle) * front[component]);
				};

				vertices[i] = {bottom.x + get_offset(0), bottom.y + get_offset(1), bottom.z + get_offset(2), 0.0f};
				vertices[side_count + i] = {vertices[i].x + axis[0], vertices[i].y + axis[1], vertices[i].z + axis[2], 0.0f};

				const auto next = (i + 1) % side_count;
				faces[i] = {static_cast<unsigned char>(i), static_cast<unsigned char>(next), static_cast<unsigned char>(side_count + next),
					static_cast<unsigned char>(side_count + i)};
				faces[side_count].emplace_back(static_cast<unsigned char>(side_count - 1 - i));
				faces[side_count + 1].emplace_back(static_cast<unsigned char>(side_count + i));
			}

			return make_polytope(std::move(vertices), faces, 0x2A); // 15 degrees
		}

		target::hkVector4 transform_point(const tag_value& instance, const target::hkVector4& point)
		{
			const auto transform = instance["transform"];
			const auto scale = instance["scale"];
			const std::array<float, 3> local{point.x, point.y, point.z};
			std::array<float, 3> result{};
			for (auto axis = 0u; axis < 3; axis++)
			{
				result[axis] = static_cast<float>(transform[12 + axis].as_float());
				for (auto column = 0u; column < 3; column++)
				{
					result[axis] += static_cast<float>(transform[column * 4 + axis].as_float() * scale[column].as_float()) * local[column];
				}
			}

			return {result[0], result[1], result[2], 0.0f};
		}

		target::hkAabb merge(const target::hkAabb& a, const target::hkAabb& b)
		{
			return
			{
				{std::min(a.min.x, b.min.x), std::min(a.min.y, b.min.y), std::min(a.min.z, b.min.z), 0.0f},
				{std::max(a.max.x, b.max.x), std::max(a.max.y, b.max.y), std::max(a.max.z, b.max.z), 0.0f},
			};
		}

		tag_value get_instances(const tag_value& compound)
		{
			return compound["instances"]["elements"];
		}

		std::vector<tag_value> get_used_instances(const tag_value& compound)
		{
			std::vector<tag_value> result;
			const auto instances = get_instances(compound);
			for (auto i = 0u; i < instances.size(); i++)
			{
				if (!instances[i]["shape"].is_null())
				{
					result.emplace_back(instances[i]);
				}
			}

			return result;
		}

		std::vector<target::hkVector4> collect_points(const tag_value& shape)
		{
			const auto type = shape.type_name();
			if (type == "hknpCylinderShape")
			{
				return make_cylinder_polytope(shape).vertices;
			}

			if (type != "hknpCompoundShape")
			{
				return read_vectors(shape["vertices"]);
			}

			std::vector<target::hkVector4> points;
			for (const auto& instance : get_used_instances(shape))
			{
				for (const auto& point : collect_points(instance["shape"].deref()))
				{
					points.emplace_back(transform_point(instance, point));
				}
			}

			return points;
		}

		target::hkAabb get_instance_bounds(const tag_value& instance)
		{
			const auto shape = instance["shape"].deref();
			const auto points = collect_points(shape);
			if (points.empty())
			{
				throw std::runtime_error(std::format("shape {} of a compound has no vertices", shape.type_name()));
			}

			const auto first = transform_point(instance, points.front());
			target::hkAabb bounds{first, first};
			for (const auto& point : points)
			{
				const auto position = transform_point(instance, point);
				bounds = merge(bounds, {position, position});
			}

			return bounds;
		}

		float get_center(const target::hkAabb& bounds, const int axis)
		{
			return (&bounds.min.x)[axis] + (&bounds.max.x)[axis];
		}

		unsigned short build_tree(std::vector<target::hkcdDynamicTreeNode>& nodes, const std::vector<target::hkAabb>& bounds,
			const std::span<unsigned short> order, const unsigned short parent)
		{
			auto merged = bounds[order[0]];
			for (const auto index : order)
			{
				merged = merge(merged, bounds[index]);
			}

			const auto self = static_cast<unsigned short>(nodes.size());
			auto& node = nodes.emplace_back();
			std::memcpy(node.min, &merged.min, sizeof(node.min));
			std::memcpy(node.max, &merged.max, sizeof(node.max));
			node.parent = parent;
			node.unknown14 = 0x3F000000u >> 16;
			if (order.size() == 1)
			{
				node.children[1] = order[0];
				return self;
			}

			const std::array<float, 3> extents{merged.max.x - merged.min.x, merged.max.y - merged.min.y, merged.max.z - merged.min.z};
			const auto axis = static_cast<int>(std::ranges::max_element(extents) - extents.begin());
			std::ranges::sort(order, {}, [&](const unsigned short index) { return get_center(bounds[index], axis); });

			const auto half = order.size() / 2;
			const auto left = build_tree(nodes, bounds, order.first(half), self);
			const auto right = build_tree(nodes, bounds, order.subspan(half), self);
			nodes[self].children[0] = left;
			nodes[self].children[1] = right;
			return self;
		}

		std::optional<tag_value> find_mass_properties(const tag_value& shape)
		{
			if (shape["properties"].is_null())
			{
				return {};
			}

			const auto entries = shape["properties"].deref()["entries"];
			for (auto i = 0u; i < entries.size(); i++)
			{
				if (entries[i]["key"].as_int() == 0xF100)
				{
					return entries[i]["object"].deref()["compressedMassProperties"];
				}
			}

			return {};
		}

		std::array<float, 3> unpack_vector(const tag_value& packed)
		{
			const auto scale = std::ldexp(1.0f, (static_cast<int>(packed["values"][3].as_int()) >> 7) - 111);
			std::array<float, 3> result{};
			for (auto i = 0u; i < 3; i++)
			{
				result[i] = static_cast<float>(packed["values"][i].as_int()) * scale;
			}

			return result;
		}

		target::hkVector4 unpack_rotation(const tag_value& packed)
		{
			std::array<float, 4> quat{};
			auto length = 0.0f;
			for (auto i = 0u; i < 4; i++)
			{
				quat[i] = static_cast<float>(static_cast<std::uint16_t>(packed[i].as_int())) - 32768.0f;
				length += quat[i] * quat[i];
			}

			length = std::sqrt(length);
			return {quat[0] / length, quat[1] / length, quat[2] / length, quat[3] / length};
		}

		target::hkVector4 multiply(const target::hkVector4& a, const target::hkVector4& b)
		{
			return
			{
				a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
				a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
				a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
				a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
			};
		}

		target::hkVector4 rotate(const target::hkVector4& rotation, const std::array<float, 3>& vector)
		{
			const target::hkVector4 conjugate{-rotation.x, -rotation.y, -rotation.z, rotation.w};
			return multiply(multiply(rotation, {vector[0], vector[1], vector[2], 0.0f}), conjugate);
		}

		target::hknpMotionCinfo make_motion(const tag_value& body)
		{
			target::hknpMotionCinfo motion{};
			motion.motionPropertiesId = 0xFFFF;
			motion.enableDeactivation = true;
			motion.maxLinearAccelerationDistancePerStep = std::bit_cast<float>(0x5F7FFFF0);
			motion.maxRotationPerStep = std::bit_cast<float>(0x5F7FFFF0);
			motion.inverseInertiaLocal.w = 1.0f;
			motion.orientation.w = 1.0f;
			if (body["motionType"].as_int() == 1)
			{
				return motion;
			}

			const auto mass_properties = find_mass_properties(body["shape"].deref());
			if (!mass_properties)
			{
				throw std::runtime_error("dynamic body has no mass properties");
			}

			const auto shape_mass = static_cast<float>((*mass_properties)["mass"].as_float());
			const auto body_mass = static_cast<float>(body["mass"].as_float());
			const auto mass = body_mass > 0.0f ? body_mass : shape_mass;
			const auto inertia = unpack_vector((*mass_properties)["inertia"]);
			const auto position = read_vector(body["position"]);
			const auto orientation = read_vector(body["orientation"]);
			const auto center = rotate(orientation, unpack_vector((*mass_properties)["centerOfMass"]));

			const auto get_inverse = [&](const float value)
			{
				return value > 0.0f ? shape_mass / (value * mass) : 0.0f;
			};

			motion.inverseMass = 1.0f / mass;
			motion.inverseInertiaLocal = {get_inverse(inertia[0]), get_inverse(inertia[1]), get_inverse(inertia[2]), 1.0f};
			motion.centerOfMassWorld = {position.x + center.x, position.y + center.y, position.z + center.z, 0.0f};
			motion.orientation = multiply(orientation, unpack_rotation((*mass_properties)["majorAxisSpace"]));
			return motion;
		}

		target::hknpBodyCinfo make_body(const tag_value& body)
		{
			target::hknpBodyCinfo result{};
			result.collisionFilterInfo = havok::convert_contents(static_cast<std::uint32_t>(body["collisionFilterInfo"].as_int()));
			result.materialId = 0xFFFF;
			result.qualityId = 0xFF;
			result.position = read_vector(body["position"]);
			result.position.w = 1.0f;
			result.orientation = read_vector(body["orientation"]);
			result.linearVelocity.w = 0.0f;
			result.mass = -1.0f;
			result.motionPropertiesId = 0xFFFF;
			result.reservedBodyId = 0x7FFFFFFFu;
			result.reservedMotionId = 0x7FFFFFFFu;
			return result;
		}

		std::string convert_data(const std::string_view tagfile)
		{
			const ::havok::tagfile::file file(tagfile, havok::find_type_compendium());
			const auto root = file.root();
			if (root.type_name() != "HavokPhysicsAsset")
			{
				throw std::runtime_error(std::format("root type is {}", root.type_name()));
			}

			const auto source_bodies = root["physicsSystemData"].deref()["bodyCinfos"];
			const auto count = source_bodies.size();
			const auto source_motion_names = read_ints(root["motionPropertiesNameCRCLookup"]);

			std::vector<target::hknpMotionCinfo> motions;
			std::vector<target::hknpBodyCinfo> bodies;
			std::vector<int> motion_names;
			for (auto i = 0u; i < count; i++)
			{
				const auto source = source_bodies[i];
				auto& body = bodies.emplace_back(make_body(source));
				if (source["motionType"].as_int() == 0)
				{
					continue;
				}

				body.motionType = source["motionType"].as_int() == 1 ? target::HKNP_MOTION_TYPE_KEYFRAMED : target::HKNP_MOTION_TYPE_DYNAMIC;
				body.reservedMotionId = static_cast<unsigned int>(motions.size());
				motions.emplace_back(make_motion(source));
				motion_names.emplace_back(source_motion_names.at(i));
			}

			target::havok::binary::packfile_writer writer;

			const auto quality_names = read_ints(root["bodyQualityNameCRCLookup"]);
			const auto material_names = read_ints(root["materialNameCRCLookup"]);
			const auto server_usage = read_ints(root["bodyServerUsage"]);
			const auto drivers = read_ints(root["bodyDrivers"]);

			using asset_t = target::HavokPhysicsAsset;
			asset_t asset{};
			asset.bodyQualityNameCRCLookup = make_array<int>(quality_names.size());
			asset.materialNameCRCLookup = make_array<int>(material_names.size());
			asset.motionPropertiesNameCRCLookup = make_array<int>(motion_names.size());
			asset.bodySFXAssetNames = make_array<const char*>(count);
			asset.bodyVFXAssetNames = make_array<const char*>(count);
			asset.bodyServerUsage = make_array<int>(server_usage.size());
			asset.constraintServerUsage = make_array<int>(0);
			asset.bodyDrivers = make_array<int>(drivers.size());

			const auto asset_offset = writer.add_object(asset, "HavokPhysicsAsset");
			writer.add_array(asset_offset + offsetof(asset_t, bodyQualityNameCRCLookup), quality_names);
			writer.add_array(asset_offset + offsetof(asset_t, materialNameCRCLookup), material_names);
			writer.add_array(asset_offset + offsetof(asset_t, motionPropertiesNameCRCLookup), motion_names);
			writer.add_array(asset_offset + offsetof(asset_t, bodySFXAssetNames), std::vector<const char*>(count));
			writer.add_array(asset_offset + offsetof(asset_t, bodyVFXAssetNames), std::vector<const char*>(count));
			writer.add_array(asset_offset + offsetof(asset_t, bodyServerUsage), server_usage);
			writer.add_array(asset_offset + offsetof(asset_t, bodyDrivers), drivers);

			using system_t = target::hknpPhysicsSystemData;
			system_t system{};
			system.materials = make_array<void>(0);
			system.motionProperties = make_array<void>(0);
			system.motionCinfos = make_array<target::hknpMotionCinfo>(motions.size());
			system.bodyCinfos = make_array<target::hknpBodyCinfo>(count);
			system.constraintCinfos = make_array<target::hknpConstraintCinfo>(0);
			system.referencedObjects = make_array<void*>(count);

			const auto system_offset = writer.add_object(system, "hknpPhysicsSystemData");
			writer.add_object_pointer(asset_offset + offsetof(asset_t, physicsSystemData), system_offset);
			writer.add_array(system_offset + offsetof(system_t, motionCinfos), motions);
			const auto bodies_offset = writer.add_array(system_offset + offsetof(system_t, bodyCinfos), bodies);
			for (auto i = 0u; i < count; i++)
			{
				writer.add_string(bodies_offset + i * sizeof(target::hknpBodyCinfo) + offsetof(target::hknpBodyCinfo, name),
					std::string(source_bodies[i]["name"].string()));
			}

			const auto references = writer.add_array(system_offset + offsetof(system_t, referencedObjects), std::vector<void*>(count));
			writer.add_string(system_offset + offsetof(system_t, name), "Default Physics System Data");

			shape_writer shapes(writer);
			for (auto i = 0u; i < count; i++)
			{
				const auto shape = shapes.write(source_bodies[i]["shape"].deref());
				writer.add_object_pointer(bodies_offset + i * sizeof(target::hknpBodyCinfo) + offsetof(target::hknpBodyCinfo, shape), shape);
				writer.add_object_pointer(references + i * sizeof(void*), shape);
			}

			return writer.finish("HavokPhysicsAsset");
		}

		std::string convert_detail_data(const std::string_view tagfile)
		{
			const ::havok::tagfile::file file(tagfile, havok::find_type_compendium());
			const auto root = file.root();
			const auto shapes = root["shapes"];
			const auto names = root["bodyNames"];
			const auto source_tags = root["shapeTagData"];

			std::vector<target::HavokPhysicsXModelCollisionTagData> tags(source_tags.size());
			for (auto i = 0u; i < tags.size(); i++)
			{
				const auto surface_flags = static_cast<std::uint32_t>(source_tags[i]["surfaceFlags"].as_int());
				tags[i].surfaceFlags = static_cast<unsigned int>(havok::convert_user_data(surface_flags));
				tags[i].collisionFilterInfo = havok::convert_contents(static_cast<std::uint32_t>(source_tags[i]["collisionFilterInfo"].as_int()));
			}

			target::havok::binary::packfile_writer writer;

			using lod_t = target::HavokPhysicsXModelLOD;
			lod_t lod{};
			lod.shapes = make_array<void*>(shapes.size());
			lod.bodyNames = make_array<const char*>(names.size());
			lod.shapeTagData = make_array<target::HavokPhysicsXModelCollisionTagData>(tags.size());

			const auto lod_offset = writer.add_object(lod, "HavokPhysicsXModelLOD");
			const auto shape_pointers = writer.add_array(lod_offset + offsetof(lod_t, shapes), std::vector<void*>(shapes.size()));
			const auto name_pointers = writer.add_array(lod_offset + offsetof(lod_t, bodyNames), std::vector<const char*>(names.size()));
			for (auto i = 0u; i < names.size(); i++)
			{
				writer.add_string(name_pointers + i * sizeof(const char*), std::string(names[i].string()));
			}

			writer.add_array(lod_offset + offsetof(lod_t, shapeTagData), tags);
			for (auto i = 0u; i < shapes.size(); i++)
			{
				writer.add_object_pointer(shape_pointers + i * sizeof(void*), havok::write_mesh_shape(writer, shapes[i].deref()));
			}

			return writer.finish("HavokPhysicsXModelLOD");
		}

		bool dump(const PhysicsAsset* asset)
		{
			std::string data;
			try
			{
				data = convert_data({asset->havokData, asset->havokDataSize});
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("Physics asset \"%s\" is not converted: %s", asset->name, e.what());
				return false;
			}

			if (asset->numConstraints)
			{
				ZONETOOL_WARNING("Physics asset \"%s\": %d constraints dropped", asset->name, asset->numConstraints);
			}

			target::PhysicsAsset converted{};
			converted.name = asset->name;
			converted.havokData = data.data();
			converted.havokDataSize = static_cast<unsigned int>(data.size());
			converted.numRigidBodies = asset->numRigidBodies;
			std::vector<target::PhysicsSFXEventAsset*> sfx_events(asset->numRigidBodies); // read without a null check (0x140573FEB)
			std::vector<target::PhysicsVFXEventAsset*> vfx_events(asset->numRigidBodies);
			converted.numSFXEventAssets = asset->numRigidBodies;
			converted.sfxEventAssets = sfx_events.data();
			converted.numVFXEventAssets = asset->numRigidBodies;
			converted.vfxEventAssets = vfx_events.data();
			target::physics_asset::dump(&converted);
			add_csv_row("physicsasset", asset->name);
			return true;
		}
	}

	shape_writer::shape_writer(target::havok::binary::packfile_writer& writer)
		: writer_(writer)
	{
	}

	std::size_t shape_writer::write(const tag_value& shape)
	{
		const auto type = shape.type_name();
		if (type == "hknpConvexPolytopeShape")
		{
			return this->write_polytope(shape, read_polytope(shape));
		}

		if (type == "hknpBoxShape")
		{
			return this->write_polytope(shape, make_box_polytope(shape));
		}

		if (type == "hknpCylinderShape")
		{
			return this->write_polytope(shape, make_cylinder_polytope(shape));
		}

		if (type == "hknpCompoundShape")
		{
			return this->write_compound(shape);
		}

		if (type == "hknpCompressedMeshShape")
		{
			return havok::write_mesh_shape(this->writer_, shape);
		}

		throw std::runtime_error(std::format("shape type {} is not supported", type));
	}

	std::size_t shape_writer::write_polytope(const tag_value& shape, const polytope& hull)
	{
		using shape_t = target::hknpConvexPolytopeShape;
		shape_t converted{};
		converted.flags = static_cast<target::hknpShapeFlags>(shape["flags"].as_int() & 0x1FF);
		converted.dispatchType = target::HKNP_SHAPE_DISPATCH_CONVEX;
		converted.convexRadius = static_cast<float>(shape["convexRadius"].as_float());
		converted.userData = havok::convert_user_data(static_cast<std::uint64_t>(shape["userData"].as_int()));

		const auto shape_offset = this->writer_.add_object(converted, "hknpConvexPolytopeShape");
		this->writer_.add_relative_array(shape_offset + offsetof(shape_t, vertices), hull.vertices);
		this->writer_.add_relative_array(shape_offset + offsetof(shape_t, planes), hull.planes);
		this->writer_.add_relative_array(shape_offset + offsetof(shape_t, faces), hull.faces);
		this->writer_.add_relative_array(shape_offset + offsetof(shape_t, indices), hull.indices);
		this->write_mass_properties(shape, shape_offset + offsetof(shape_t, properties));

		using connectivity_t = target::hknpConvexPolytopeShapeConnectivity;
		connectivity_t connectivity{};
		connectivity.vertexEdges = make_array<edge>(hull.vertex_edges.size());
		connectivity.faceLinks = make_array<edge>(hull.face_links.size());
		const auto connectivity_offset = this->writer_.add_object(connectivity, "hknpConvexPolytopeShapeConnectivity");
		this->writer_.add_object_pointer(shape_offset + offsetof(shape_t, connectivity), connectivity_offset);
		this->writer_.add_array(connectivity_offset + offsetof(connectivity_t, vertexEdges), hull.vertex_edges);
		this->writer_.add_array(connectivity_offset + offsetof(connectivity_t, faceLinks), hull.face_links);
		return shape_offset;
	}

	std::size_t shape_writer::write_compound(const tag_value& shape)
	{
		const auto source_instances = get_used_instances(shape);
		const auto count = source_instances.size();

		std::vector<target::hkAabb> bounds;
		std::vector<unsigned short> order;
		for (const auto& instance : source_instances)
		{
			order.emplace_back(static_cast<unsigned short>(bounds.size()));
			bounds.emplace_back(get_instance_bounds(instance));
		}

		std::vector<target::hkcdDynamicTreeNode> nodes(1);
		build_tree(nodes, bounds, order, 0);

		std::vector<target::hknpShapeInstance> instances(count);
		for (auto i = 0u; i < count; i++)
		{
			auto& instance = instances[i];
			const auto transform = source_instances[i]["transform"];
			auto* matrix = &instance.rotation[0].x;
			for (auto j = 0u; j < 16; j++)
			{
				matrix[j] = j % 4 == 3 ? 0.0f : static_cast<float>(transform[j].as_float());
			}

			instance.rotation[0].w = std::bit_cast<float>(0x3F000000u | 0x40);
			instance.scale = read_vector(source_instances[i]["scale"]);
			instance.shapeTag = 0xFFFF;
			instance.destructionTag = 0xFFFF;
		}

		for (auto i = 1u; i < nodes.size(); i++)
		{
			if (!nodes[i].children[0])
			{
				instances[nodes[i].children[1]].translation.w = std::bit_cast<float>(0x3F000000u | i);
			}
		}

		using shape_t = target::hknpDynamicCompoundShape;
		shape_t converted{};
		converted.flags = target::HKNP_SHAPE_FLAG_IS_COMPOSITE;
		converted.numShapeKeyBits = static_cast<unsigned char>(std::bit_width(count));
		converted.dispatchType = target::HKNP_SHAPE_DISPATCH_COMPOSITE;
		converted.edgeWeldingMap.secondaryKeyMask = 0xFFFFFFFF;
		converted.edgeWeldingMap.primaryKeyToIndex = make_array<unsigned short>(0);
		converted.edgeWeldingMap.valueAndSecondaryKeys = make_array<unsigned short>(0);
		converted.shapeTagCodecInfo = 0xFFFFFFFF;
		converted.instances = make_array<target::hknpShapeInstance>(count);
		converted.firstFreeInstance = -1;
		std::memcpy(&converted.aabb.min, nodes[1].min, sizeof(nodes[1].min));
		std::memcpy(&converted.aabb.max, nodes[1].max, sizeof(nodes[1].max));
		converted.aabb.min.w = std::bit_cast<float>(0x3F000000u | static_cast<std::uint32_t>(count - 1));
		converted.isMutable = true;

		const auto shape_offset = this->writer_.add_object(converted, "hknpDynamicCompoundShape");
		const auto instances_offset = this->writer_.add_array(shape_offset + offsetof(shape_t, instances), instances);
		this->write_mass_properties(shape, shape_offset + offsetof(shape_t, properties));
		for (auto i = 0u; i < count; i++)
		{
			this->writer_.add_object_pointer(instances_offset + i * sizeof(target::hknpShapeInstance) + offsetof(target::hknpShapeInstance, shape),
				this->write(source_instances[i]["shape"].deref()));
		}

		nodes.emplace_back();
		using data_t = target::hknpDynamicCompoundShapeData;
		data_t data{};
		data.nodes = make_array<target::hkcdDynamicTreeNode>(nodes.size());
		data.firstFreeNode = static_cast<int>(nodes.size() - 1);
		data.numLeaves = static_cast<int>(count);
		data.root = 1;
		const auto data_offset = this->writer_.add_object(data, "hknpDynamicCompoundShapeData");
		this->writer_.add_object_pointer(shape_offset + offsetof(shape_t, boundingVolumeData), data_offset);
		this->writer_.add_array(data_offset + offsetof(data_t, nodes), nodes);
		return shape_offset;
	}

	void shape_writer::write_mass_properties(const tag_value& shape, const std::size_t properties_field)
	{
		const auto source = find_mass_properties(shape);
		if (!source)
		{
			return;
		}

		target::hknpShapeMassProperties mass{};
		auto& compressed = mass.compressedMassProperties;
		for (auto i = 0u; i < 4; i++)
		{
			compressed.centerOfMass[i] = static_cast<short>((*source)["centerOfMass"]["values"][i].as_int());
			compressed.inertia[i] = static_cast<short>((*source)["inertia"]["values"][i].as_int());
			compressed.majorAxisSpace[i] = static_cast<short>((*source)["majorAxisSpace"][i].as_int());
		}
		compressed.mass = static_cast<float>((*source)["mass"].as_float());
		compressed.volume = static_cast<float>((*source)["volume"].as_float());

		std::vector<target::hkRefCountedPropertiesEntry> entries(1);
		entries[0].key = 0xF100;

		target::hkRefCountedProperties properties{};
		properties.entries = make_array<target::hkRefCountedPropertiesEntry>(entries.size());
		const auto properties_offset = this->writer_.add_object(properties, "hkRefCountedProperties");
		this->writer_.add_object_pointer(properties_field, properties_offset);
		const auto entries_offset = this->writer_.add_array(properties_offset, entries);
		this->writer_.add_object_pointer(entries_offset, this->writer_.add_object(mass, "hknpShapeMassProperties"));
	}

	target::PhysicsAsset* convert(const PhysicsAsset* asset, utils::memory::allocator& allocator)
	{
		static std::unordered_map<std::string, bool> converted_assets;
		if (!asset)
		{
			return nullptr;
		}

		const auto [entry, is_new] = converted_assets.try_emplace(asset->name, false);
		if (is_new)
		{
			entry->second = dump(asset);
		}

		if (!entry->second)
		{
			return nullptr;
		}

		const auto reference = allocator.allocate<target::PhysicsAsset>();
		reference->name = asset->name;
		return reference;
	}

	void convert_detail_collision(const XModelDetailCollision* collision, target::XModel* result, utils::memory::allocator& allocator)
	{
		if (!collision || !collision->physicsLODData)
		{
			return;
		}

		try
		{
			const auto data = convert_detail_data({collision->physicsLODData, collision->physicsLODDataSize});
			result->physicsLODData = allocator.allocate_array<char>(data.size());
			std::memcpy(result->physicsLODData, data.data(), data.size());
			result->physicsLODDataSize = static_cast<unsigned int>(data.size());
			result->physicsLODDataNameCount = collision->physicsLODDataNameCount;
			result->physicsLODDataNames = reinterpret_cast<target::scr_string_t*>(collision->physicsLODDataNames);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("Detail collision of xmodel \"%s\" is not converted: %s", result->name, e.what());
		}
	}
}
