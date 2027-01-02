#include <std_include.hpp>
#include "dynents.hpp"
#include "material.hpp"
#include "xmodel.hpp"
#include "xmodel_collision.hpp"

#include <t7/collision_tree.hpp>
#include <t7/xpak.hpp>

namespace zonetool::h1::converter::t7::xmodel
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto lod_distance_per_edge = 572.0f; // 1080p, 80 degrees, 4 pixels for a triangle (sub_142358DB0)
		constexpr auto cull_distance_per_radius = 1144.0f;
		constexpr auto max_resident_size = 0xFFFFu; // stock
		constexpr auto static_model_flags = 0x4200000; // stock

		struct packed_vertex
		{
			std::uint32_t color;
			std::uint32_t tex_coord;
			std::uint32_t normal;
			std::uint32_t tangent;
		};

		struct converted_mesh
		{
			target::XModelMesh* mesh;
			std::vector<target::XSurface> surfaces;
			std::vector<const Material*> materials;
			std::vector<float> uv_densities;
			std::vector<std::uint16_t> indices;
			std::vector<geometry::vec3> positions;
			std::vector<packed_vertex> vertices;
			std::vector<target::GfxStreamWeight> weights; // of a rig
		};

		struct model_options
		{
			bool has_physics;
			bool is_thrown;
			std::set<std::uint32_t> hidden_bones;
			const rig* parts;
		};

		std::unordered_map<std::string, bool> converted_models;

		void show_bone(target::XPartBits& bits, const std::uint32_t bone)
		{
			bits[bone / 32] |= static_cast<int>(0x80000000u >> bone % 32);
		}

		template <typename Vertex>
		vertex convert_vertex(const Vertex& source, const std::uint32_t color, const float binormal_sign)
		{
			return {geometry::to_vec3(source.xyz), color, source.texCoord.packed, geometry::convert_normal(source.normal), geometry::convert_tangent(source.tangent, binormal_sign)};
		}

		std::array<float, 2> unpack_tex_coord(const std::uint32_t packed)
		{
			return {half_float::half_to_float(static_cast<std::uint16_t>(packed)), half_float::half_to_float(static_cast<std::uint16_t>(packed >> 16))};
		}

		float get_uv_density(const std::vector<vertex>& vertices, const std::span<const Face> faces) // himipInvSqRadii
		{
			auto world_area = 0.0;
			auto uv_area = 0.0;
			for (const auto& face : faces)
			{
				const auto& a = vertices[face.v1];
				const auto& b = vertices[face.v2];
				const auto& c = vertices[face.v3];
				world_area += geometry::triangle_area(a.position, b.position, c.position);
				uv_area += geometry::uv_area(unpack_tex_coord(a.tex_coord), unpack_tex_coord(b.tex_coord), unpack_tex_coord(c.tex_coord));
			}

			return world_area > 0.0 ? static_cast<float>(uv_area / world_area) : 0.0f;
		}

		std::vector<Face> get_shown_faces(const XSurface& source, const std::set<std::uint32_t>& hidden_bones)
		{
			const auto bones = read_triangle_bones(source);
			std::vector<Face> faces;
			for (auto i = 0u; i < source.triCount; i++)
			{
				if (!hidden_bones.contains(bones[i]))
				{
					faces.push_back(source.triIndices[i]);
				}
			}

			return faces;
		}

		target::XSurface& add_surface(converted_mesh& mesh, const std::vector<vertex>& vertices, const Material* material, const std::vector<Face>& faces, utils::memory::allocator& allocator)
		{
			auto& surface = mesh.surfaces.emplace_back();
			surface.vertCount = static_cast<std::uint16_t>(vertices.size());
			surface.triCount = static_cast<std::uint16_t>(faces.size());
			surface.baseVertOffset = static_cast<std::uint32_t>(mesh.vertices.size());
			surface.baseIndexOffset = static_cast<std::uint32_t>(mesh.indices.size());
			surface.shared = mesh.mesh->shared;
			surface.partBits[0] = static_cast<int>(0x80000000);
			surface.vertListCount = 1;
			surface.vertList = allocator.allocate<target::XRigidVertList>();
			surface.vertList->vertCount = surface.vertCount;
			surface.vertList->triCount = surface.triCount;

			mesh.materials.push_back(material);
			mesh.uv_densities.push_back(get_uv_density(vertices, faces));
			const auto hidden_color = material::has_constant_vertex_alpha(material) ? 0xFF000000 : 0u;
			for (const auto& vertex : vertices)
			{
				mesh.positions.push_back(vertex.position);
				mesh.vertices.push_back({vertex.color | hidden_color, vertex.tex_coord, vertex.normal, vertex.tangent});
			}

			for (const auto& face : faces)
			{
				mesh.indices.insert(mesh.indices.end(), {face.v1, face.v2, face.v3});
			}

			return surface;
		}

		void add_rigged_surface(converted_mesh& mesh, const XSurface& source, const Material* material, const std::vector<std::uint32_t>& bone_map, utils::memory::allocator& allocator) // one vertex list for each part
		{
			const auto source_vertices = read_vertices(source);
			const auto source_bones = read_triangle_bones(source);
			std::map<std::uint32_t, std::vector<Face>> parts;
			for (auto i = 0u; i < source.triCount; i++)
			{
				parts[source_bones[i] < bone_map.size() ? bone_map[source_bones[i]] : 0].push_back(source.triIndices[i]);
			}

			std::vector<vertex> vertices;
			std::vector<Face> faces;
			std::vector<target::XRigidVertList> lists;
			for (const auto& [bone, part_faces] : parts)
			{
				auto& list = lists.emplace_back();
				const auto first_vertex = vertices.size();
				list.boneOffset = static_cast<std::uint16_t>(bone);
				list.triOffset = static_cast<std::uint16_t>(faces.size());
				list.triCount = static_cast<std::uint16_t>(part_faces.size());
				std::unordered_map<std::uint16_t, std::uint16_t> known;
				const auto add_vertex = [&](const std::uint16_t index)
				{
					const auto [entry, added] = known.try_emplace(index, static_cast<std::uint16_t>(vertices.size()));
					if (added)
					{
						vertices.push_back(source_vertices[index]);
						mesh.weights.push_back({.WeightVal1 = 0xFF, .WeightID1 = list.boneOffset});
					}

					return entry->second;
				};

				for (const auto& face : part_faces)
				{
					const auto first = add_vertex(face.v1);
					const auto second = add_vertex(face.v2);
					faces.push_back({first, second, add_vertex(face.v3)});
				}

				list.vertCount = static_cast<std::uint16_t>(vertices.size() - first_vertex);
			}

			auto& surface = add_surface(mesh, vertices, material, faces, allocator);
			surface.flags = target::XSURFACE_FLAG_SKINNED;
			surface.partBits[0] = 0;
			for (auto& list : lists)
			{
				list.collisionTree = target::collision_tree::make(mesh.positions.data() + surface.baseVertOffset, mesh.indices.data() + surface.baseIndexOffset, list.triOffset, list.triCount, allocator);
				show_bone(surface.partBits, list.boneOffset);
				show_bone(mesh.mesh->partBits, list.boneOffset);
			}

			surface.vertListCount = static_cast<std::uint8_t>(lists.size());
			surface.vertList = geometry::copy_array(lists, allocator);
		}

		void add_rigged_lod(converted_mesh& mesh, const XModel* asset, const XModelLodInfo& lod, const std::vector<std::uint32_t>& bone_map, utils::memory::allocator& allocator)
		{
			const auto* surfaces = find_surfaces(lod);
			if (!surfaces)
			{
				ZONETOOL_WARNING("XModel \"%s\": the mesh \"%s\" is not in the loaded zones", asset->name, lod.modelSurfs ? lod.modelSurfs->name : "");
			}

			for (auto i = 0u; surfaces && i < lod.numsurfs; i++)
			{
				const auto* material = asset->materialHandles[lod.surfIndex + i];
				if (surfaces[i].triCount && material && material::get_world_list(material) != material::world_list::hidden)
				{
					add_rigged_surface(mesh, surfaces[i], material, bone_map, allocator);
				}
			}
		}

		converted_mesh make_mesh(const std::string& name, utils::memory::allocator& allocator)
		{
			converted_mesh result{allocator.allocate<target::XModelMesh>()};
			result.mesh->name = allocator.duplicate_string(name);
			result.mesh->shared = allocator.allocate<target::XSurfaceShared>();
			result.mesh->partBits[0] = static_cast<int>(0x80000000);
			return result;
		}

		std::optional<converted_mesh> convert_rigged_lod(const XModel* asset, const int lod_index, const std::string& name, const rig& parts, utils::memory::allocator& allocator)
		{
			auto result = make_mesh(name, allocator);
			add_rigged_lod(result, asset, asset->lodInfo[lod_index], parts.drawn_bones, allocator);
			if (parts.wreck && parts.wreck->numLods > 0)
			{
				const std::vector<std::uint32_t> bone_map(parts.wreck->numBones, parts.wreck_bone);
				add_rigged_lod(result, parts.wreck, parts.wreck->lodInfo[std::min<int>(lod_index, parts.wreck->numLods - 1)], bone_map, allocator);
			}

			if (result.surfaces.size() > 0xFF)
			{
				ZONETOOL_WARNING("XModel \"%s\": %zu surfaces do not fit in \"%s\"", asset->name, result.surfaces.size(), name.data());
				return {};
			}

			return result.surfaces.empty() ? std::nullopt : std::optional(std::move(result));
		}

		std::optional<converted_mesh> convert_lod(const XModel* asset, const XModelLodInfo& lod, const std::string& name, const std::set<std::uint32_t>& hidden_bones, utils::memory::allocator& allocator)
		{
			auto result = make_mesh(name, allocator);
			const auto* surfaces = find_surfaces(lod);
			if (!surfaces)
			{
				ZONETOOL_WARNING("XModel \"%s\": the mesh \"%s\" is not in the loaded zones", asset->name, lod.modelSurfs ? lod.modelSurfs->name : "");
			}

			for (auto i = 0u; surfaces && i < lod.numsurfs; i++)
			{
				const auto& surface = surfaces[i];
				const auto* material = asset->materialHandles[lod.surfIndex + i];
				const auto faces = get_shown_faces(surface, hidden_bones);
				if (!faces.empty() && material && material::get_world_list(material) != material::world_list::hidden)
				{
					add_surface(result, read_vertices(surface), material, faces, allocator);
				}
			}

			return result.surfaces.empty() ? std::nullopt : std::optional(std::move(result));
		}

		template <typename T>
		std::uint32_t append(std::string& data, const std::vector<T>& values)
		{
			const auto offset = static_cast<std::uint32_t>(data.size());
			data.append(reinterpret_cast<const char*>(values.data()), values.size() * sizeof(T));
			data.resize((data.size() + 15) & ~15ull);
			return offset;
		}

		void store_mesh(converted_mesh& source, const float triangle_area, utils::memory::allocator& allocator)
		{
			auto& mesh = *source.mesh;
			mesh.numSurfs = static_cast<std::uint8_t>(source.surfaces.size());
			mesh.surfs = geometry::copy_array(source.surfaces, allocator);
			mesh.avgRenderTriArea = mesh.avgCollisionTriArea = triangle_area;

			std::string data;
			auto& shared = *mesh.shared;
			shared.vertCount = static_cast<std::uint32_t>(source.vertices.size());
			shared.indexCount = static_cast<std::uint32_t>(source.indices.size());
			shared.indicesOffset = append(data, source.indices);
			shared.posOffset = append(data, source.positions);
			shared.vertsOffset = append(data, source.vertices);
			if (!source.weights.empty())
			{
				shared.skinVertCount = shared.vertCount;
				shared.skinWeightsOffset = append(data, source.weights);
			}

			shared.dataSize = static_cast<std::uint32_t>(data.size());
			shared.data = allocator.allocate_array<std::uint8_t>(data.size());
			shared.flags = source.weights.empty() ? target::XSURFACE_SHARED_RIGID : 0;
			if (data.size() > max_resident_size)
			{
				shared.flags |= target::XSURFACE_SHARED_STREAMED;
				mesh.xpakEntry.key = target::xpak::make_key(mesh.name);
				write_stream(mesh.xpakEntry.key, data);
			}
			else
			{
				shared.flags |= target::XSURFACE_SHARED_RESIDENT;
				std::memcpy(shared.data, data.data(), data.size());
			}
		}

		float get_triangle_area(const float lod_distance, const float radius) // the size that makes BO3 change the lod at the same distance
		{
			const auto edge = std::max(lod_distance - radius, 1.0f) / lod_distance_per_edge;
			return edge * edge;
		}

		void set_lods(target::XModel& converted, const std::vector<float>& distances, const float radius)
		{
			converted.highestShadowLod = converted.highestRenderLod = target::XMODEL_LOD_0;
			converted.areaScale = 1.0f;
			converted.cullOutRadius = 1.0f;
			std::ranges::fill(converted.lodAreaScale, 1.0f);
			std::ranges::fill(converted.lodCullScale, std::max(radius * cull_distance_per_radius / std::max(distances.front(), 1.0f), 1.0f));
			const auto last_lod = static_cast<target::XModelLod>(converted.numLods - 1);
			converted.lodCap[0] = std::min(last_lod, target::XMODEL_LOD_4);
			converted.lodCap[1] = last_lod;
		}

		void set_root_bone(target::XModel& converted, const geometry::box& bounds, const float radius, utils::memory::allocator& allocator)
		{
			converted.numBones = 1;
			converted.numRootBones = 1;
			converted.boneNames = allocator.allocate<target::ScrString_t>();
			converted.boneNames[0] = zonetool::SL_GetString("tag_origin");
			converted.partClassification = allocator.allocate<std::uint8_t>();
			converted.baseMat = allocator.allocate<target::DObjAnimMat>();
			converted.baseMat->quat[3] = 1.0f;
			converted.boneInfo = allocator.allocate<target::XBoneInfo>();
			for (auto axis = 0; axis < 3; axis++)
			{
				converted.mins[axis] = converted.boneInfo->bounds[0][axis] = bounds.min[axis];
				converted.maxs[axis] = converted.boneInfo->bounds[1][axis] = bounds.max[axis];
			}

			converted.radius = radius;
			converted.boneInfo->radiusSquared = radius * radius;
			converted.combinedPartBits[0] = static_cast<int>(0x80000000);
		}

		void add_bones(target::XModel& converted, const std::vector<rig_bone>& bones, utils::memory::allocator& allocator) // each on the root, in the space of the model
		{
			const auto count = bones.size() + 1;
			const auto* root_info = converted.boneInfo;
			const auto root_name = converted.boneNames[0];
			converted.numBones = static_cast<std::uint8_t>(count);
			converted.boneNames = allocator.allocate_array<target::ScrString_t>(count);
			converted.boneNames[0] = root_name;
			converted.partClassification = allocator.allocate_array<std::uint8_t>(count);
			converted.baseMat = allocator.allocate_array<target::DObjAnimMat>(count);
			converted.boneInfo = allocator.allocate_array<target::XBoneInfo>(count);
			std::fill_n(converted.boneInfo, count, *root_info);
			std::ranges::for_each(std::span(converted.boneInfo, count), [](target::XBoneInfo& info) { info.collmap = 0xFF; });
			converted.parentList = allocator.allocate_array<std::uint8_t>(bones.size());
			converted.tagAngles = allocator.allocate_array<target::XModelAngle>(bones.size());
			converted.tagPositions = allocator.allocate_array<target::XModelTagPos>(bones.size());
			for (auto i = 0u; i < count; i++)
			{
				auto& rest = converted.baseMat[i];
				rest.quat[3] = 1.0f;
				rest.transWeight = 2.0f;
				show_bone(converted.combinedPartBits, i);
				if (!i)
				{
					continue;
				}

				const auto& bone = bones[i - 1];
				if (bone.rest)
				{
					std::copy_n(bone.rest->quat, 4, rest.quat);
					std::copy_n(bone.rest->trans, 3, rest.trans);
					rest.transWeight = bone.rest->transWeight;
				}

				converted.boneNames[i] = zonetool::SL_GetString(bone.name.data());
				converted.parentList[i - 1] = static_cast<std::uint8_t>(i);
				std::copy_n(rest.trans, 3, reinterpret_cast<float*>(converted.tagPositions) + (i - 1) * 3ull); // packed, not one per XModelTagPos
				const auto pack = [](const float value) { return static_cast<short>(half_float::float_to_half(value)); };
				converted.tagAngles[i - 1] = {pack(rest.quat[0]), pack(rest.quat[1]), pack(rest.quat[2]), pack(rest.quat[3])};
			}
		}

		void set_materials(target::XModelMeshMaterials& converted, const converted_mesh& mesh, utils::memory::allocator& allocator)
		{
			converted.numMaterials = static_cast<std::uint16_t>(mesh.materials.size());
			converted.materials = allocator.allocate_array<target::Material*>(mesh.materials.size());
			converted.himipInvSqRadii = geometry::copy_array(mesh.uv_densities, allocator);
			for (auto i = 0u; i < mesh.materials.size(); i++)
			{
				converted.materials[i] = allocator.allocate<target::Material>();
				converted.materials[i]->info.name = allocator.duplicate_string(material::dump(mesh.materials[i]));
			}
		}

		bool write_model(const XModel* asset, const std::string& name, const model_options& options)
		{
			utils::memory::allocator allocator;
			auto* converted = allocator.allocate<target::XModel>();
			converted->name = allocator.duplicate_string(name);

			std::vector<converted_mesh> meshes;
			std::vector<float> distances;
			for (auto i = static_cast<int>(asset->numLods); i-- > 0;) // BO3 keeps the finest lod last
			{
				const auto& lod = asset->lodInfo[i];
				const auto mesh_name = std::format("{}_lod{}", name, meshes.size());
				if (auto mesh = options.parts ? convert_rigged_lod(asset, i, mesh_name, *options.parts, allocator) : convert_lod(asset, lod, mesh_name, options.hidden_bones, allocator))
				{
					distances.push_back(lod.dist);
					meshes.push_back(std::move(*mesh));
				}
			}

			if (meshes.empty())
			{
				ZONETOOL_WARNING("XModel \"%s\" has no drawn mesh", name.data());
				return false;
			}

			geometry::box bounds;
			auto radius = 0.0f;
			for (const auto& position : meshes | std::views::transform(&converted_mesh::positions) | std::views::join)
			{
				bounds.include(position);
				radius = std::max(radius, geometry::length(position));
			}

			const auto placed_radius = geometry::length(geometry::subtract(bounds.max, bounds.min)) * 0.5f;
			converted->numLods = static_cast<std::uint8_t>(meshes.size());
			converted->meshMaterials = allocator.allocate_array<target::XModelMeshMaterials>(meshes.size());
			for (auto i = 0u; i < meshes.size(); i++)
			{
				converted->averageTriArea[i] = get_triangle_area(distances[i], placed_radius);
				store_mesh(meshes[i], converted->averageTriArea[i], allocator);
				set_materials(converted->meshMaterials[i], meshes[i], allocator);
				converted->meshes[i] = meshes[i].mesh;
				write_asset(target::ASSET_TYPE_XMODELMESH, meshes[i].mesh, meshes[i].mesh->name);
			}

			set_lods(*converted, distances, placed_radius);
			set_root_bone(*converted, bounds, radius, allocator);
			converted->flags = static_model_flags;
			if (options.parts)
			{
				add_bones(*converted, options.parts->bones, allocator);
				xmodel_collision::add_rigged_trace(*converted, asset, *options.parts, allocator);
			}
			else
			{
				xmodel_collision::add_trace_surfaces(*converted, asset, allocator);
			}

			if (options.has_physics)
			{
				xmodel_collision::add_physics_shape(*converted, asset, allocator);
			}

			if (options.is_thrown)
			{
				converted->physPreset = dynents::convert_preset(asset->physPreset, allocator); // BO3 has no other for it, none crashes (0x14146FE90)
			}

			write_asset(target::ASSET_TYPE_XMODEL, converted, name);
			return true;
		}
	}

	namespace
	{
		std::string dump_once(const XModel* asset, const std::string& suffix, const model_options& options)
		{
			const auto* loaded = find_loaded(asset);
			const auto name = loaded->name + suffix;
			const auto [entry, added] = converted_models.try_emplace(name, false);
			if (added)
			{
				entry->second = write_model(loaded, name, options);
			}

			return entry->second ? name : std::string{};
		}
	}

	std::vector<vertex> read_vertices(const XSurface& surface)
	{
		std::vector<vertex> vertices;
		vertices.reserve(surface.vertCount);
		if (surface.flags & SURF_FLAG_REACTIVE_MOTION)
		{
			for (const auto& source : std::span(surface.verts0.packedMotionVerts0, surface.vertCount))
			{
				vertices.push_back(convert_vertex(source, 0xFFFFFFFF, source.binormalSignAndHeight));
			}
		}
		else
		{
			for (const auto& source : std::span(surface.verts0.packedVerts0, surface.vertCount))
			{
				vertices.push_back(convert_vertex(source, source.color.packed, source.binormalSign));
			}
		}

		return vertices;
	}

	const XSurface* find_surfaces(const XModelLodInfo& lod)
	{
		const auto* mesh = lod.modelSurfs;
		if (mesh && !mesh->surfs && mesh->name)
		{
			mesh = static_cast<const XModelSurfs*>(db_find_asset(ASSET_TYPE_XMODEL_SURFS, mesh->name + (mesh->name[0] == ',' ? 1 : 0)));
		}

		return mesh && mesh->numsurfs >= lod.numsurfs ? mesh->surfs : nullptr;
	}

	std::vector<std::uint32_t> read_triangle_bones(const XSurface& surface)
	{
		constexpr auto bone_size = 64u; // DObjSkelMat
		std::vector<std::uint32_t> bones(surface.triCount);
		for (const auto& list : std::span(surface.rigidVertLists, surface.rigidVertLists ? surface.rigidVertListCount : 0u))
		{
			for (auto i = 0u; i < list.triCount && list.triOffset + i < bones.size(); i++)
			{
				bones[list.triOffset + i] = list.boneOffset / bone_size;
			}
		}

		return bones;
	}

	const XModel* find_loaded(const XModel* asset)
	{
		const auto* loaded = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, asset->name + (asset->name[0] == ',' ? 1 : 0)));
		return loaded ? loaded : asset;
	}

	std::string dump(const XModel* asset)
	{
		return dump_once(asset, {}, {});
	}

	std::string dump_whole(const XModel* asset, const std::set<std::string>& hidden_bones)
	{
		const auto* loaded = find_loaded(asset);
		std::set<std::uint32_t> indices;
		for (auto i = 0u; loaded->boneNames && i < loaded->numBones; i++)
		{
			if (const auto* name = SL_ConvertToString(loaded->boneNames[i]); name && hidden_bones.contains(name))
			{
				indices.insert(i);
			}
		}

		return dump_once(asset, indices.empty() ? "" : "_whole", {.hidden_bones = indices});
	}

	std::string dump_physical(const XModel* asset)
	{
		return dump_once(asset, "_dyn", {.has_physics = true});
	}

	std::string dump_thrown(const XModel* asset)
	{
		const auto* loaded = find_loaded(asset);
		if (!loaded->physPreset)
		{
			ZONETOOL_WARNING("XModel \"%s\" has no physics preset, BO3 cannot throw it", loaded->name);
			return {};
		}

		return dump_once(loaded, "_thrown", {.has_physics = true, .is_thrown = true});
	}

	std::string dump_rigged(const XModel* asset, const rig& rig)
	{
		return dump_once(asset, "_dest", {.has_physics = true, .parts = &rig});
	}
}
