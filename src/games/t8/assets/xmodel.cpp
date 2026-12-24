#include <std_include.hpp>
#include "xmodel.hpp"
#include "../xpak.hpp"
#include "../zone/layout_check.hpp"

#include <assets/cast_dump.hpp>
#include <utils/flags.hpp>

namespace zonetool::t8
{
	namespace
	{
		void read_surface(zone_reader& reader, XSurface*& field)
		{
			const auto surface = reader.read_array(field, 15);
			if (!surface)
			{
				return;
			}

			reader.push_stream((surface->flags & XSURFACE_FLAG_STREAMED) ? XFILE_BLOCK_STREAMER : XFILE_BLOCK_PHYSICAL);
			reader.read_array(surface->meshData, 255, surface->meshDataSize);
			reader.pop_stream();

			reader.read_array(surface->boneNames, 3, surface->boneCount);
			reader.read_array(surface->boneRefs, 3, surface->boneCount);
		}

		void read_materials(zone_reader& reader, XModel* asset)
		{
			const auto materials = reader.read_array(asset->meshMaterials, 7, asset->lodCount);
			for (auto i = 0u; materials && i < asset->lodCount; i++)
			{
				check_layout(reader, materials[i], {&materials[i].materials, &materials[i].himipInvSqRadii});
				reader.read_asset_array(ASSET_TYPE_MATERIAL, materials[i].materials, materials[i].materialCount);
				reader.read_array(materials[i].himipInvSqRadii, 3, materials[i].materialCount);
			}
		}

		void read_havok_blob(zone_reader& reader, HavokBlobPointer*& field)
		{
			if (const auto blob = reader.read_array(field, 7))
			{
				reader.push_stream(XFILE_BLOCK_MEMMAPPED);
				reader.read_array(blob->data, 0, blob->size);
				reader.pop_stream();
			}
		}

		void read_collision_surfaces(zone_reader& reader, XModel* asset)
		{
			const auto surfaces = reader.read_array(asset->collisionSurfaces, 7, asset->collisionSurfaceCount);
			for (auto i = 0u; surfaces && i < asset->collisionSurfaceCount; i++)
			{
				check_layout(reader, surfaces[i], {&surfaces[i].triangles, &surfaces[i].blob});
				reader.push_stream(XFILE_BLOCK_MEMMAPPED);
				reader.read_array(surfaces[i].triangles, 3, surfaces[i].triangleCount);
				reader.pop_stream();
				read_havok_blob(reader, surfaces[i].blob);
			}
		}

		void read_collision_list(zone_reader& reader, XModelCollisionList*& field)
		{
			const auto list = reader.read_array(field, 7);
			if (!list)
			{
				return;
			}

			const auto entries = reader.read_array(list->entries, 7, list->entryCount);
			for (auto i = 0u; entries && i < list->entryCount; i++)
			{
				if (const auto geometry = reader.read_array(entries[i].geometry, 15))
				{
					reader.read_array(geometry->planes, 3, geometry->planeCount);
					reader.push_stream(XFILE_BLOCK_MEMMAPPED);
					reader.read_array(geometry->vertices, 3, geometry->vertexCount);
					reader.pop_stream();
				}
				reader.read_array(entries[i].transform, 15);
			}
			read_havok_blob(reader, list->blob);
		}
	}

	void xmodel_mesh::read(zone_reader& reader, XModelMesh* asset)
	{
		check_layout(reader, *asset, {&asset->entries, &asset->surface, &asset->extents});
		reader.read_array(asset->extents, 3);
		read_surface(reader, asset->surface);

		const auto entries = reader.read_array(asset->entries, 7, asset->entryCount);
		for (auto i = 0; entries && i < asset->entryCount; i++)
		{
			check_layout(reader, entries[i], {&entries[i].surface, &entries[i].vertLists, &entries[i].extents});
			read_surface(reader, entries[i].surface);
			reader.read_array(entries[i].extents, 3);
			reader.read_array(entries[i].vertLists, 1, entries[i].vertListCount);
		}
	}

	void xmodel::read(zone_reader& reader, XModel* asset)
	{
		check_layout(reader, *asset, {&asset->boneNames, &asset->extraBones, &asset->parentList, &asset->quats, &asset->trans,
			&asset->partClassification, &asset->baseMat, &asset->boneInfo, &asset->collisionSurfaces, &asset->physPreset, &asset->collisions,
			&asset->physConstraints, &asset->submodels, &asset->meshes[0], &asset->meshes[1], &asset->meshes[2], &asset->meshes[3],
			&asset->meshes[4], &asset->meshes[5], &asset->meshes[6], &asset->meshes[7], &asset->meshMaterials, &asset->extents});

		const auto bone_count = asset->boneCount + asset->cosmeticBoneCount;
		const auto child_count = bone_count - asset->rootBoneCount;
		reader.read_script_string_array(asset->boneNames, bone_count);
		reader.read_array(asset->extraBones, 3, asset->boneCount);
		reader.read_array(asset->parentList, 0, child_count);
		reader.read_array(asset->quats, 7, child_count);
		reader.read_array(asset->trans, 3, child_count);
		reader.read_array(asset->partClassification, 0, bone_count);
		reader.read_array(asset->baseMat, 15, bone_count);

		for (auto& mesh : asset->meshes)
		{
			reader.read_asset(ASSET_TYPE_XMODELMESH, mesh);
		}

		read_materials(reader, asset);
		read_collision_surfaces(reader, asset);
		reader.read_array(asset->boneInfo, 3, asset->boneCount);
		reader.read_array(asset->extents, 3);
		reader.read_asset(ASSET_TYPE_PHYSPRESET, asset->physPreset);

		const auto collisions = reader.read_array(asset->collisions, 7, asset->collisionCount);
		for (auto i = 0u; collisions && i < asset->collisionCount; i++)
		{
			check_layout(reader, collisions[i], {&collisions[i].list, &collisions[i].bones});
			read_collision_list(reader, collisions[i].list);
			reader.read_array(collisions[i].bones, 3, collisions[i].boneCount);
		}

		reader.read_asset(ASSET_TYPE_PHYSCONSTRAINTS, asset->physConstraints);

		const auto submodels = reader.read_array(asset->submodels, 7, asset->submodelCount);
		for (auto i = 0u; submodels && i < asset->submodelCount; i++)
		{
			check_layout(reader, submodels[i], {&submodels[i].model});
			reader.read_asset(ASSET_TYPE_XMODEL, submodels[i].model);
		}
	}

	std::optional<std::string> read_mesh_data(const XModelMesh* mesh)
	{
		const auto surface = mesh ? mesh->surface : nullptr;
		if (!surface)
		{
			return {};
		}

		if (!(surface->flags & XSURFACE_FLAG_STREAMED))
		{
			if (!surface->meshData)
			{
				return {};
			}

			return std::string(reinterpret_cast<const char*>(surface->meshData), surface->meshDataSize);
		}

		try
		{
			return xpak::read(mesh->streamKey, surface->meshDataSize);
		}
		catch (const std::exception& error)
		{
			ZONETOOL_WARNING("Mesh \"%s\" stream key 0x%llX: %s", xhash_name(mesh->name).data(), mesh->streamKey, error.what());
			return {};
		}
	}

	bool mesh_entry_fits(const XSurface* surface, const std::string& data, const XModelMeshEntry& entry)
	{
		const auto vertex_end = static_cast<std::uint64_t>(entry.vertexStart) + entry.vertCount;
		return (static_cast<std::uint64_t>(entry.indexStart) + entry.triCount * 3ull) * 2 <= surface->positionOffset
			&& surface->positionOffset + vertex_end * 12 <= data.size()
			&& surface->vertexOffset + vertex_end * sizeof(XSurfaceVertex) <= data.size();
	}

	namespace
	{
		namespace cs = zonetool::cast;

		void write_cast_mesh(cs::writer_node& model_node, const XSurface* surface, const std::string& data, const XModelMeshEntry& entry,
			const std::uint64_t material_hash, const std::string& name)
		{
			const auto indices = reinterpret_cast<const std::uint16_t*>(data.data()) + entry.indexStart;
			const auto positions = reinterpret_cast<const float(*)[3]>(data.data() + surface->positionOffset) + entry.vertexStart;
			const auto vertices = reinterpret_cast<const XSurfaceVertex*>(data.data() + surface->vertexOffset) + entry.vertexStart;

			std::vector<float> position_array, normal_array, tangent_array, uv_array;
			std::vector<std::uint32_t> color_array, face_array;
			for (auto i = 0u; i < entry.vertCount; i++)
			{
				position_array.insert(position_array.end(), positions[i], positions[i] + 3);

				float normal[3]{};
				float tangent[3]{};
				cast_dump::detail::unpack_unit_vec(vertices[i].normal, normal);
				cast_dump::detail::unpack_unit_vec(vertices[i].tangent, tangent);
				normal_array.insert(normal_array.end(), normal, normal + 3);
				tangent_array.insert(tangent_array.end(), tangent, tangent + 3);

				uv_array.push_back(half_float::half_to_float(vertices[i].texCoord[0]));
				uv_array.push_back(half_float::half_to_float(vertices[i].texCoord[1]));
				color_array.push_back(vertices[i].color);
			}

			for (auto i = 0u; i < entry.triCount; i++)
			{
				const auto face = indices + i * 3;
				face_array.insert(face_array.end(), {face[0], face[2], face[1]});
			}

			auto& mesh = model_node.add_child(cs::id_mesh);
			mesh.add_string("n", name);
			if (material_hash)
			{
				mesh.add_integer64("m", material_hash);
			}

			mesh.add_vector3_array("vp", position_array);
			mesh.add_vector3_array("vn", normal_array);
			mesh.add_vector3_array("vt", tangent_array);
			mesh.add_byte("ul", 1);
			mesh.add_vector2_array("u0", uv_array);
			mesh.add_byte("cl", 1);
			mesh.add_integer_array("c0", color_array);
			mesh.add_integer_array("f", face_array);
		}

		void dump_cast(const XModel* asset)
		{
			const auto name = xhash_name(asset->name);

			cs::writer writer;
			auto& root = writer.root();
			cast_dump::detail::add_metadata(root, name.data());

			auto lods_written = 0u;
			for (auto slot = std::size(asset->meshes); slot-- > 0;)
			{
				const auto mesh = asset->meshes[slot];
				if (!mesh || !mesh->entries || !mesh->surface)
				{
					continue;
				}

				const auto lod = lods_written;
				const auto data = read_mesh_data(mesh);
				if (!data)
				{
					ZONETOOL_WARNING("CAST XModel \"%s\": lod %u has no mesh data", name.data(), lod);
					continue;
				}

				const auto materials = slot < asset->lodCount ? &asset->meshMaterials[slot] : nullptr;

				auto& model_node = root.add_child(cs::id_model);
				model_node.add_string("n", std::format("{}_lod{}", name, lod));

				for (auto i = 0u; i < mesh->entryCount; i++)
				{
					const auto& entry = mesh->entries[i];
					if (!mesh_entry_fits(mesh->surface, *data, entry))
					{
						ZONETOOL_WARNING("CAST XModel \"%s\": lod %u entry %u is out of bounds", name.data(), lod, i);
						continue;
					}

					std::uint64_t material_hash{};
					if (materials && i < materials->materialCount && materials->materials && materials->materials[i])
					{
						auto& material_node = model_node.add_child(cs::id_material);
						material_node.add_string("n", xhash_name(materials->materials[i]->name));
						material_node.add_string("t", "pbr");
						material_hash = material_node.hash();
					}

					write_cast_mesh(model_node, mesh->surface, *data, entry, material_hash, std::format("{}_lod{}_surf{}", name, lod, i));
				}

				lods_written++;
			}

			if (!lods_written)
			{
				return;
			}

			const auto path = cast_dump::detail::cast_path("xmodel", name.data());
			if (!writer.write(path))
			{
				ZONETOOL_ERROR("CAST XModel \"%s\": cannot write \"%s\"", name.data(), path.data());
			}
		}
	}

	void xmodel::dump(XModel* asset)
	{
		if (utils::flags::has_flag("castdump"))
		{
			dump_cast(asset);
		}
	}

	void group_lod_model::read(zone_reader& reader, GroupLodModel* asset)
	{
		check_layout(reader, *asset, {&asset->model, &asset->meshes});
		reader.read_asset(ASSET_TYPE_XMODEL, asset->model);
		reader.read_asset_array(ASSET_TYPE_XMODELMESH, asset->meshes, asset->meshCount);
	}
}
