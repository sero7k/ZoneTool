#include <std_include.hpp>
#include "../converter.hpp"
#include "clipmap.hpp"
#include "model_physics.hpp"
#include <t9/assets/xcollision.hpp>

namespace zonetool::t9::converter::t7::model_physics
{
	namespace
	{
		namespace target = zonetool::t7;

		using clipmap::vec3;

		constexpr auto max_bones = 0x100u;
		constexpr auto contents_missile_clip_t9 = 0x100000u;
		constexpr auto contents_missile_clip_t7 = 0x400000u;
		constexpr auto contents_item_clip = 0x400u;
		constexpr auto contents_physics = 0x20000000u; // stock models set it with contents_item_clip
		constexpr auto min_half_size = 0.5f;

		vec3 subtract(const vec3& a, const vec3& b)
		{
			return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
		}

		vec3 cross(const vec3& a, const vec3& b)
		{
			return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		}

		float dot(const vec3& a, const vec3& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		const XCollision* find_collision(const XModel* model)
		{
			const auto* loaded = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(model->name)));
			const auto* collision = loaded ? loaded->collision : model->collision;
			const auto* asset = collision ? static_cast<const XCollision*>(db_find_asset(ASSET_TYPE_XCOLLISION, xhash_name(collision->name))) : nullptr;
			return asset ? asset : collision;
		}

		std::vector<triangle> read_strips(const XCollisionMesh& mesh)
		{
			std::vector<triangle> triangles;
			for (auto i = 0u; i < mesh.valueCount; i++)
			{
				const auto strip = mesh.values[i];
				const auto first = strip & 0x3FFF;
				const auto face_count = (strip >> 26 & 0xF) + 1;
				const auto is_list = (strip & 0x40000000) == 0;
				const auto count = is_list ? 3 * face_count : face_count + 2;
				const auto is_short = (strip & 0x80000000) != 0;
				if (first + count > (is_short ? mesh.triangleCount : mesh.indexCount))
				{
					continue;
				}

				const auto get_point = [&](const std::uint32_t index)
				{
					vec3 point{};
					for (auto axis = 0; axis < 3; axis++)
					{
						const auto lane = is_list ? (index % 3 * 3 + axis) * face_count + index / 3 : axis * count + index;
						const auto packed = is_short ? reinterpret_cast<const std::uint8_t*>(mesh.triangles + first)[lane]
							: reinterpret_cast<const std::uint16_t*>(mesh.indices + first)[lane];
						point[axis] = static_cast<float>(packed) * 0.125f + mesh.mins[axis];
					}

					return point;
				};

				for (auto k = 0u; k < face_count; k++)
				{
					const auto face = is_list ? triangle{get_point(3 * k), get_point(3 * k + 1), get_point(3 * k + 2)}
						: triangle{get_point(k + k % 2), get_point(k + 1 - k % 2), get_point(k + 2)};
					const auto normal = cross(subtract(face[1], face[0]), subtract(face[2], face[0]));
					if (dot(normal, normal) > 1e-8f)
					{
						triangles.push_back(face);
					}
				}
			}

			return triangles;
		}

		std::vector<bullet_shape> read_bullet_shapes(const XCollision* collision, const std::vector<std::uint32_t>& bone_map)
		{
			std::vector<bullet_shape> shapes;
			const auto data = read_model_collision(collision);
			for (const auto& mesh : data ? data->meshes : std::vector<XCollisionMesh>{})
			{
				if (!mesh.contents)
				{
					continue;
				}

				const auto bone = mesh.bone < bone_map.size() ? bone_map[mesh.bone] : 0u;
				auto triangles = read_strips(mesh);
				const auto same = std::ranges::find_if(shapes, [&](const bullet_shape& shape)
				{
					return shape.bone == bone && shape.contents == mesh.contents && shape.surface_flags == mesh.surfaceFlags;
				});
				if (same != shapes.end())
				{
					same->triangles.insert(same->triangles.end(), triangles.begin(), triangles.end());
				}
				else if (!triangles.empty())
				{
					shapes.push_back({bone, mesh.contents, mesh.surfaceFlags, std::move(triangles)});
				}
			}

			return shapes;
		}

		void store(target::vec4_t& plane, const vec3& normal, const float distance)
		{
			std::ranges::copy(normal, plane);
			plane[3] = distance;
		}

		target::XModelCollTri make_trace_triangle(const triangle& face)
		{
			const auto first = subtract(face[1], face[0]);
			const auto second = subtract(face[2], face[0]);
			auto normal = cross(second, first);
			const auto area = dot(normal, normal);
			const auto across_first = cross(normal, second);
			const auto across_second = cross(first, normal);
			target::XModelCollTri result{};
			const vec3 s{across_first[0] / area, across_first[1] / area, across_first[2] / area};
			const vec3 t{across_second[0] / area, across_second[1] / area, across_second[2] / area};
			const auto size = std::sqrt(area);
			normal = {normal[0] / size, normal[1] / size, normal[2] / size};
			store(result.plane, normal, dot(normal, face[0]));
			store(result.svec, s, dot(s, face[0]));
			store(result.tvec, t, dot(t, face[0]));
			return result;
		}

		void add_trace_surfaces(target::XModel& converted, const std::vector<bullet_shape>& shapes, utils::memory::allocator& allocator)
		{
			converted.numCollSurfs = static_cast<int>(shapes.size());
			converted.collSurfs = allocator.allocate_array<target::XModelCollSurf>(shapes.size());
			auto contents = 0u;
			for (auto i = 0u; i < shapes.size(); i++)
			{
				const auto& shape = shapes[i];
				auto& surface = converted.collSurfs[i];
				surface.numCollTris = static_cast<int>(shape.triangles.size());
				surface.collTris = allocator.allocate_array<target::XModelCollTri>(shape.triangles.size());
				std::ranges::transform(shape.triangles, surface.collTris, make_trace_triangle);
				surface.boneIdx = static_cast<target::BoneIndex>(shape.bone);
				surface.contents = static_cast<target::contents_t>(shape.contents);
				surface.surfFlags = static_cast<int>(shape.surface_flags);
				clipmap::box bounds;
				for (const auto& point : shape.triangles | std::views::join)
				{
					bounds.include(point);
				}

				for (auto axis = 0; axis < 3; axis++)
				{
					surface.mins[axis] = bounds.min[axis] - 0.001f;
					surface.maxs[axis] = bounds.max[axis] + 0.001f;
				}

				contents |= shape.contents;
			}

			converted.contents = static_cast<target::contents_t>(contents);
		}

		template <typename T>
		std::uint32_t append(std::string& data, const std::vector<T>& values)
		{
			data.resize((data.size() + 15) & ~15ull);
			const auto offset = static_cast<std::uint32_t>(data.size());
			data.append(reinterpret_cast<const char*>(values.data()), values.size() * sizeof(T));
			return offset;
		}

		void set_bone(target::XPartBits& bits, const std::uint32_t bone)
		{
			bits[bone / 32] |= static_cast<int>(0x80000000u >> bone % 32);
		}

		target::XModelMesh* make_trace_mesh(const std::vector<bullet_shape>& shapes, const std::string& name, utils::memory::allocator& allocator) // traced by sub_142356F80
		{
			std::vector<vec3> positions;
			std::vector<XSurfaceVertex> vertices;
			std::vector<XSurfaceWeights> weights;
			std::vector<std::array<std::uint16_t, 3>> triangles;
			auto* mesh = allocator.allocate<target::XModelMesh>();
			mesh->name = allocator.duplicate_string(name);
			mesh->numSurfs = 1;
			mesh->surfs = allocator.allocate<target::XSurface>();
			mesh->shared = allocator.allocate<target::XSurfaceShared>();
			auto& surface = *mesh->surfs;
			surface.shared = mesh->shared;
			surface.flags = target::XSURFACE_FLAG_SKINNED;
			surface.vertListCount = static_cast<std::uint8_t>(shapes.size());
			surface.vertList = allocator.allocate_array<target::XRigidVertList>(shapes.size());
			auto total_area = 0.0f;
			for (auto i = 0u; i < shapes.size(); i++)
			{
				const auto& shape = shapes[i];
				auto& list = surface.vertList[i];
				const auto first_vertex = positions.size();
				const auto first_triangle = triangles.size();
				std::map<vec3, std::uint16_t> known;
				for (const auto& face : shape.triangles)
				{
					auto& indices = triangles.emplace_back();
					for (auto corner = 0; corner < 3; corner++)
					{
						const auto [found, added] = known.try_emplace(face[corner], static_cast<std::uint16_t>(positions.size()));
						if (added)
						{
							positions.push_back(face[corner]);
							XSurfaceWeights weight{};
							weight.weights[0] = 0xFF;
							weight.bones[0] = static_cast<std::uint16_t>(shape.bone);
							weights.push_back(weight);
						}

						indices[corner] = found->second;
					}

					const auto normal = cross(subtract(face[1], face[0]), subtract(face[2], face[0]));
					total_area += 0.5f * std::sqrt(dot(normal, normal));
				}

				list.boneOffset = static_cast<std::uint16_t>(shape.bone);
				list.vertCount = static_cast<std::uint16_t>(positions.size() - first_vertex);
				list.triOffset = static_cast<std::uint16_t>(first_triangle);
				list.triCount = static_cast<std::uint16_t>(shape.triangles.size());
				set_bone(surface.partBits, shape.bone);
				set_bone(mesh->partBits, shape.bone);
			}

			vertices.resize(positions.size());
			surface.vertCount = static_cast<std::uint16_t>(positions.size());
			surface.triCount = static_cast<std::uint16_t>(triangles.size());
			for (auto i = 0u; i < shapes.size(); i++)
			{
				auto& list = surface.vertList[i];
				list.collisionTree = make_collision_tree(reinterpret_cast<const float(*)[3]>(positions.data()), reinterpret_cast<const std::uint16_t(*)[3]>(triangles.data()),
					list.triOffset, list.triCount, allocator);
			}

			std::string data;
			auto& shared = *mesh->shared;
			shared.flags = target::XSURFACE_SHARED_RESIDENT;
			shared.vertCount = shared.skinVertCount = static_cast<std::uint32_t>(positions.size());
			shared.indexCount = static_cast<std::uint32_t>(triangles.size() * 3);
			shared.indicesOffset = append(data, triangles);
			shared.posOffset = append(data, positions);
			shared.vertsOffset = append(data, vertices);
			shared.skinWeightsOffset = append(data, weights);
			data.resize((data.size() + 15) & ~15ull);
			shared.dataSize = static_cast<std::uint32_t>(data.size());
			shared.data = allocator.allocate_array<std::uint8_t>(data.size());
			std::memcpy(shared.data, data.data(), data.size());
			mesh->avgRenderTriArea = mesh->avgCollisionTriArea = total_area / static_cast<float>(triangles.size());
			return mesh;
		}

		target::BrushWrapper* make_brush(const clipmap::mesh_brush& source, const std::uint32_t contents, const float scale, utils::memory::allocator& allocator)
		{
			auto* brush = allocator.allocate<target::BrushWrapper>();
			brush->contents = static_cast<target::contents_t>(contents);
			for (auto axis = 0; axis < 3; axis++)
			{
				brush->mins[axis] = source.bounds.min[axis] * scale;
				brush->maxs[axis] = source.bounds.max[axis] * scale;
			}

			for (auto side = 0; side < 2; side++)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					vec3 normal{};
					normal[axis] = side ? 1.0f : -1.0f;
					brush->axial_cflags[side][axis] = static_cast<target::contents_t>(contents);
					brush->axial_sflags[side][axis] = static_cast<int>(source.get_surface_flags(normal));
				}
			}

			brush->numverts = static_cast<target::uint>(source.points.size());
			brush->verts = reinterpret_cast<target::vec3_t*>(allocator.allocate_array<vec3>(source.points.size()));
			for (auto i = 0u; i < source.points.size(); i++)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					brush->verts[i][axis] = source.points[i][axis] * scale;
				}
			}

			std::vector<clipmap::hull_plane> slopes;
			std::ranges::copy_if(source.planes, std::back_inserter(slopes), [](const clipmap::hull_plane& plane) { return !clipmap::is_axial(plane); });
			brush->numsides = static_cast<target::uint>(slopes.size());
			brush->sides = allocator.allocate_array<target::cbrushside_t>(slopes.size());
			for (auto i = 0u; i < slopes.size(); i++)
			{
				auto plane = slopes[i];
				plane.distance *= scale;
				auto& side = brush->sides[i];
				side.plane = allocator.allocate<target::cplane_t>();
				*side.plane = clipmap::make_plane(plane);
				side.cflags = static_cast<target::contents_t>(contents);
				side.sflags = static_cast<int>(source.get_surface_flags({static_cast<float>(plane.normal[0]), static_cast<float>(plane.normal[1]), static_cast<float>(plane.normal[2])}));
			}

			return brush;
		}

		clipmap::mesh_brush make_bounds_brush(const target::XModel& model, const float scale)
		{
			clipmap::mesh_brush brush{contents_item_clip};
			for (auto corner = 0u; corner < 8; corner++)
			{
				vec3 point{};
				for (auto axis = 0u; axis < 3; axis++)
				{
					const auto center = (model.mins[axis] + model.maxs[axis]) * 0.5f;
					const auto half_size = std::max((model.maxs[axis] - model.mins[axis]) * 0.5f, min_half_size);
					point[axis] = (center + (corner >> axis & 1 ? half_size : -half_size)) / scale;
				}

				brush.points.push_back(point);
				brush.bounds.include(point);
			}

			return brush;
		}

		void add_physics_shape(target::XModel& converted, const XModel* source, const float scale, utils::memory::allocator& allocator)
		{
			auto skipped = 0u;
			auto brushes = clipmap::read_model_brushes(source, skipped);
			if (brushes.empty())
			{
				brushes.push_back(make_bounds_brush(converted, scale));
			}

			auto* list = allocator.allocate<target::PhysGeomList>();
			list->count = static_cast<target::uint>(brushes.size());
			list->geoms = allocator.allocate_array<target::PhysGeomInfo>(brushes.size());
			auto contents = 0u;
			for (auto i = 0u; i < brushes.size(); i++)
			{
				const auto brush_contents = convert_contents(brushes[i].contents | (converted.physPreset ? contents_item_clip : 0u));
				list->geoms[i].type = 2;
				list->geoms[i].brush = make_brush(brushes[i], brush_contents, scale, allocator);
				contents |= brush_contents;
			}

			list->contents = static_cast<target::contents_t>(contents);
			converted.numCollmaps = 1;
			converted.collmaps = allocator.allocate<target::Collmap>();
			converted.collmaps->geomList = list;
			converted.collmaps->boneIndex = -1;
		}
	}

	std::vector<bullet_shape> read_bullet_shapes(const XModel* model)
	{
		return read_bullet_shapes(find_collision(model), {});
	}

	bool stops_bullets(const XModel* source)
	{
		return !read_bullet_shapes(source).empty();
	}

	void add_static_collision(target::XModel& converted, const XModel* source, utils::memory::allocator& allocator) // bullets, sub_142356F80
	{
		if (const auto shapes = read_bullet_shapes(source); !shapes.empty())
		{
			add_trace_surfaces(converted, shapes, allocator);
			converted.collLod = converted.meshes[converted.numLods - 1];
		}
	}

	std::uint32_t convert_contents(const std::uint32_t contents)
	{
		return (contents & ~contents_missile_clip_t9) | (contents & contents_missile_clip_t9 ? contents_missile_clip_t7 : 0u) | (contents & contents_item_clip ? contents_physics : 0u);
	}

	target::XSurfaceCollisionTree* make_collision_tree(const float (*positions)[3], const std::uint16_t (*triangles)[3], const std::uint32_t first_triangle,
		const std::uint32_t triangle_count, utils::memory::allocator& allocator)
	{
		constexpr auto max_leaf_triangles = 16u;
		struct entry
		{
			std::uint32_t triangle;
			clipmap::box bounds;
		};

		std::vector<entry> entries;
		clipmap::box bounds;
		for (auto i = first_triangle; i < first_triangle + triangle_count; i++)
		{
			entries.push_back({i, {}});
			auto& item = entries.back();
			for (auto corner = 0; corner < 3; corner++)
			{
				const auto* point = positions[triangles[i][corner]];
				item.bounds.include(vec3{point[0], point[1], point[2]});
			}

			bounds.include(item.bounds);
		}

		auto* tree = allocator.allocate<target::XSurfaceCollisionTree>();
		for (auto axis = 0; axis < 3; axis++)
		{
			tree->trans[axis] = -bounds.min[axis];
			tree->scale[axis] = 65535.0f / std::max(bounds.max[axis] - bounds.min[axis], 0.01f);
		}

		std::vector<target::XSurfaceCollisionNode> nodes(1);
		std::vector<std::pair<std::size_t, std::size_t>> ranges{{0, entries.size()}};
		for (auto index = 0u; index < nodes.size(); index++)
		{
			const auto [begin, end] = ranges[index];
			clipmap::box box;
			for (auto i = begin; i < end; i++)
			{
				box.include(entries[i].bounds);
			}

			auto& node = nodes[index];
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto pack = [&](const float value) { return std::clamp((value + tree->trans[axis]) * tree->scale[axis], 0.0f, 65535.0f); };
				node.aabb.mins[axis] = static_cast<std::uint16_t>(std::floor(pack(box.min[axis])));
				node.aabb.maxs[axis] = static_cast<std::uint16_t>(std::ceil(pack(box.max[axis])));
			}

			if (end - begin <= max_leaf_triangles)
			{
				node.childBeginIndex = static_cast<std::uint16_t>(begin);
				node.childCount = static_cast<std::uint16_t>(0x8000 | (end - begin));
				continue;
			}

			auto axis = 0;
			for (auto other = 1; other < 3; other++)
			{
				axis = box.max[other] - box.min[other] > box.max[axis] - box.min[axis] ? other : axis;
			}

			const auto middle = (begin + end) / 2;
			std::ranges::nth_element(entries.begin() + static_cast<std::ptrdiff_t>(begin), entries.begin() + static_cast<std::ptrdiff_t>(middle),
				entries.begin() + static_cast<std::ptrdiff_t>(end), {}, [&](const entry& item) { return item.bounds.min[axis] + item.bounds.max[axis]; });
			node.childBeginIndex = static_cast<std::uint16_t>(nodes.size());
			node.childCount = 2;
			nodes.resize(nodes.size() + 2);
			ranges.emplace_back(begin, middle);
			ranges.emplace_back(middle, end);
		}

		tree->nodeCount = static_cast<std::uint32_t>(nodes.size());
		tree->nodes = allocator.allocate_array<target::XSurfaceCollisionNode>(nodes.size());
		std::ranges::copy(nodes, tree->nodes);
		tree->leafCount = static_cast<std::uint32_t>(entries.size());
		tree->leafs = allocator.allocate_array<target::XSurfaceCollisionLeaf>(entries.size());
		std::ranges::transform(entries, tree->leafs, [](const entry& item) { return target::XSurfaceCollisionLeaf{static_cast<std::uint16_t>(0x8000 | item.triangle)}; });
		return tree;
	}

	void add_collision(target::XModel& converted, const std::vector<xmodel::model_part>& parts, const float scale, utils::memory::allocator& allocator)
	{
		std::vector<bullet_shape> shapes;
		for (const auto& part : parts)
		{
			auto part_shapes = read_bullet_shapes(find_collision(part.model), part.bone_map);
			for (auto& point : part_shapes | std::views::transform(&bullet_shape::triangles) | std::views::join | std::views::join)
			{
				DirectX::XMFLOAT3 rotated{point[0], point[1], point[2]};
				DirectX::XMStoreFloat3(&rotated, DirectX::XMVector3Rotate(DirectX::XMLoadFloat3(&rotated), DirectX::XMLoadFloat4(&part.rotation)));
				point = {(rotated.x + part.origin[0]) * scale, (rotated.y + part.origin[1]) * scale, (rotated.z + part.origin[2]) * scale};
			}

			std::ranges::move(part_shapes, std::back_inserter(shapes));
		}

		if (shapes.size() > 0xFF)
		{
			ZONETOOL_WARNING("XModel \"%s\": %zu bullet shapes, keeping 255", converted.name, shapes.size());
			shapes.resize(0xFF);
		}

		if (!shapes.empty())
		{
			add_trace_surfaces(converted, shapes, allocator);
			converted.collLod = make_trace_mesh(shapes, std::string(converted.name) + "_col", allocator);
			write_asset(target::ASSET_TYPE_XMODELMESH, converted.collLod, converted.collLod->name);
		}

		add_physics_shape(converted, parts.front().model, scale, allocator);
		for (auto i = 0u; i < converted.numBones; i++)
		{
			converted.boneInfo[i].collmap = 0xFF;
		}
	}

	const PhysPreset* find_preset(const XModel* model)
	{
		const auto* collision = model ? find_collision(model) : nullptr;
		return collision ? collision->physPreset : nullptr;
	}

	std::string dump(const PhysPreset* preset)
	{
		const auto* asset = preset ? static_cast<const PhysPreset*>(db_find_asset(ASSET_TYPE_PHYSPRESET, xhash_name(preset->name))) : nullptr;
		if (!asset)
		{
			return {};
		}

		const auto name = xhash_name(asset->name);
		if (mark_written(target::ASSET_TYPE_PHYSPRESET, name))
		{
			target::PhysPreset converted{};
			converted.name = name.data();
			converted.flags = asset->flags;
			converted.mass = asset->mass;
			converted.bounce = asset->bounce;
			converted.friction = asset->friction;
			converted.damping_linear = asset->damping_linear;
			converted.damping_angular = asset->damping_angular;
			converted.bulletForceScale = asset->bulletForceScale;
			converted.explosiveForceScale = asset->explosiveForceScale;
			converted.canFloat = asset->canFloat;
			converted.gravityScale = asset->gravityScale;
			std::ranges::copy(asset->centerOfMassOffset, converted.centerOfMassOffset);
			std::ranges::copy(asset->buoyancyBoxMin, converted.buoyancyBoxMin);
			std::ranges::copy(asset->buoyancyBoxMax, converted.buoyancyBoxMax);
			write_asset(target::ASSET_TYPE_PHYSPRESET, &converted, name);
		}

		return name;
	}
}
