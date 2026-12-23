#include <std_include.hpp>
#include "converter.hpp"

#include <t9/assets/xmodel.hpp>

#include <DirectXPackedVector.h>

#include "model_physics.hpp"
#include "xanim.hpp"

namespace zonetool::t9::converter::t7::xmodel
{
	namespace
	{
		namespace target = zonetool::t7;

		using position = float[3];

		std::unordered_set<std::string> converted_models;
		std::unordered_map<std::string, std::unique_ptr<model_variant>> variants;

		struct mesh_bounds
		{
			float mins[3]{FLT_MAX, FLT_MAX, FLT_MAX};
			float maxs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
			float radius{};
		};

		struct surface_part
		{
			std::uint32_t entry;
			std::uint32_t first_tri;
			std::uint32_t tri_count;
		};

		struct bone_groups
		{
			std::vector<std::array<float, 3>> positions;
			std::vector<XSurfaceVertex> vertices;
			std::vector<std::uint16_t> indices;
			std::vector<target::XRigidVertList> lists;
		};

		struct converted_mesh
		{
			target::XModelMesh* mesh;
			std::vector<const Material*> materials;
			std::vector<float> uv_densities;
			std::vector<std::uint16_t> indices;
			std::vector<float> positions;
			std::vector<XSurfaceVertex> vertices;
			std::vector<XSurfaceWeights> weights;
			float area;
			std::uint32_t triangle_count;
		};

		template <typename T>
		std::uint32_t append(std::string& data, const T* values, const std::size_t count)
		{
			data.resize((data.size() + 15) & ~15ull);
			const auto offset = static_cast<std::uint32_t>(data.size());
			data.append(reinterpret_cast<const char*>(values), count * sizeof(T));
			return offset;
		}

		void set_impostor_frame(XSurfaceVertex* vertices, const std::uint32_t count, const std::string& model_name) // TODO: BO3 has no impostor shader, one side view of the 6x6 atlas
		{
			const auto frames = 6.0f;
			const float frame[2] = {0.0f, 2.0f};
			float mins[2]{FLT_MAX, FLT_MAX};
			float maxs[2]{-FLT_MAX, -FLT_MAX};
			for (auto v = 0u; v < count; v++)
			{
				for (auto c = 0; c < 2; c++)
				{
					const auto value = DirectX::PackedVector::XMConvertHalfToFloat(vertices[v].texCoord[c]);
					mins[c] = std::min(mins[c], value);
					maxs[c] = std::max(maxs[c], value);
				}
			}

			for (auto v = 0u; v < count; v++)
			{
				for (auto c = 0; c < 2; c++)
				{
					const auto value = DirectX::PackedVector::XMConvertHalfToFloat(vertices[v].texCoord[c]);
					const auto local = maxs[c] > mins[c] ? (value - mins[c]) / (maxs[c] - mins[c]) : 0.5f;
					vertices[v].texCoord[c] = DirectX::PackedVector::XMConvertFloatToHalf((frame[c] + local) / frames);
				}
			}

			ZONETOOL_INFO("XModel \"%s\": impostor card of %u vertices, uv %g %g .. %g %g", model_name.data(), count, mins[0], mins[1], maxs[0], maxs[1]);
		}

		float triangle_area(const position& a, const position& b, const position& c)
		{
			const float u[3]{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
			const float v[3]{c[0] - a[0], c[1] - a[1], c[2] - a[2]};
			const float n[3]{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
			return 0.5f * std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
		}

		const XModelMesh* resolve_mesh(const XModelMesh* mesh)
		{
			if (!mesh || (mesh->entries && mesh->surface))
			{
				return mesh;
			}

			const auto* loaded = static_cast<const XModelMesh*>(db_find_asset(ASSET_TYPE_XMODELMESH, xhash_name(mesh->name)));
			return loaded ? loaded : mesh;
		}

		bool has_drawn_mesh(const XModelMesh* mesh)
		{
			return mesh && mesh->entries && mesh->surface;
		}

		const Material* resolve_material(const Material* material)
		{
			if (!material || material->techniqueSet || material->textureCount)
			{
				return material;
			}

			const auto* loaded = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, xhash_name(material->name)));
			return loaded ? loaded : material;
		}

		const Material* find_material(const XModel* asset, const std::size_t slot, const std::uint32_t index)
		{
			if (slot >= asset->numLods || !asset->lodMaterials)
			{
				return nullptr;
			}

			const auto& materials = asset->lodMaterials[slot];
			const auto* material = index < materials.count && materials.materials ? resolve_material(materials.materials[index]) : nullptr;
			return material && material::get_world_list(material) != material::world_list::hidden ? material : nullptr;
		}

		bool is_reachable_slot(const XModel* asset, const std::size_t slot)
		{
			for (auto above = slot + 1; above < std::min<std::size_t>(asset->numLods, std::size(asset->lodThresholds)); above++)
			{
				if (asset->lodThresholds[above] >= asset->lodThresholds[slot])
				{
					return false;
				}
			}

			return true;
		}

		std::vector<std::size_t> find_lod_slots(const XModel* asset)
		{
			std::vector<std::size_t> slots;
			for (auto slot = std::size(asset->meshes); slot-- > 0;)
			{
				if (has_drawn_mesh(resolve_mesh(asset->meshes[slot])) && (slots.empty() || is_reachable_slot(asset, slot)))
				{
					slots.emplace_back(slot);
				}
			}

			return slots;
		}

		void add_bones(target::XPartBits& bits, const std::uint32_t bone_count)
		{
			for (auto bone = 0u; bone < bone_count; bone++)
			{
				bits[bone / 32] |= static_cast<int>(0x80000000u >> (bone % 32));
			}
		}

		std::vector<XSurfaceWeights> read_weights(const XSurface* surface, const std::string& data, const XModelMeshEntry& entry, const std::uint32_t bone_count)
		{
			XSurfaceWeights root{};
			root.weights[0] = 0xFF;
			std::vector<XSurfaceWeights> weights(entry.vertCount, root);
			const auto start = surface->weightsOffset + entry.vertexStart * sizeof(XSurfaceWeights);
			if (!surface->weightsOffset || entry.vertexStart + entry.vertCount > surface->skinVertCount || start + entry.vertCount * sizeof(XSurfaceWeights) > data.size())
			{
				return weights;
			}

			std::memcpy(weights.data(), data.data() + start, weights.size() * sizeof(XSurfaceWeights));
			for (auto& weight : weights)
			{
				if (std::ranges::any_of(weight.bones, [&](const std::uint16_t bone) { return bone >= bone_count; }))
				{
					weight = root;
				}
			}

			return weights;
		}

		void scale_positions(const XModelMesh& mesh, std::string& data, const float scale)
		{
			auto vertex_count = 0u;
			for (auto i = 0u; i < mesh.entryCount; i++)
			{
				vertex_count = std::max<std::uint32_t>(vertex_count, mesh_entry_fits(mesh.surface, data, mesh.entries[i]) ? mesh.entries[i].vertexStart + mesh.entries[i].vertCount : 0);
			}

			auto* values = reinterpret_cast<float*>(data.data() + mesh.surface->positionOffset);
			std::for_each_n(values, vertex_count * 3, [&](float& value) { value *= scale; });
		}

		std::optional<bone_groups> group_by_bone(const position* positions, const XSurfaceVertex* vertices, const std::uint16_t* indices, const std::uint32_t triangle_count,
			const std::vector<XSurfaceWeights>& weights, const std::vector<std::uint32_t>& bone_map) // stock destructibles: a hidden bone drops its list
		{
			const auto get_bone = [&](const std::uint16_t vertex) -> std::uint32_t
			{
				const auto& weight = weights[vertex];
				const auto bone = weight.bones[std::ranges::max_element(weight.weights) - weight.weights];
				return bone < bone_map.size() ? bone_map[bone] : 0;
			};

			std::map<std::uint32_t, std::vector<std::uint32_t>> bones;
			for (auto i = 0u; i < triangle_count; i++)
			{
				bones[get_bone(indices[i * 3])].push_back(i);
			}

			if (bones.size() > 0xFF)
			{
				return {};
			}

			bone_groups result;
			for (const auto& [bone, triangles] : bones)
			{
				auto& list = result.lists.emplace_back();
				const auto first_vertex = result.vertices.size();
				list.boneOffset = static_cast<std::uint16_t>(bone);
				list.triOffset = static_cast<std::uint16_t>(result.indices.size() / 3);
				list.triCount = static_cast<std::uint16_t>(triangles.size());
				std::unordered_map<std::uint16_t, std::uint16_t> known;
				for (const auto triangle : triangles)
				{
					for (auto corner = 0u; corner < 3; corner++)
					{
						const auto vertex = indices[triangle * 3 + corner];
						const auto [found, added] = known.try_emplace(vertex, static_cast<std::uint16_t>(result.vertices.size()));
						if (added)
						{
							result.positions.push_back({positions[vertex][0], positions[vertex][1], positions[vertex][2]});
							result.vertices.push_back(vertices[vertex]);
						}

						result.indices.push_back(found->second);
					}
				}

				list.vertCount = static_cast<std::uint16_t>(result.vertices.size() - first_vertex);
			}

			return result.vertices.size() <= 0xFFFF ? std::optional(std::move(result)) : std::nullopt;
		}

		std::optional<converted_mesh> convert_mesh(const XModel* asset, const std::string& model_name, const std::size_t slot, const std::size_t lod, mesh_bounds& bounds,
			const std::uint32_t bone_count, const physical_options* physics, const std::uint32_t siege_parts, utils::memory::allocator& allocator)
		{
			const auto* mesh = resolve_mesh(asset->meshes[slot]);
			auto data = mesh && mesh->entries ? read_mesh_data(mesh) : std::nullopt;
			if (!data)
			{
				return {};
			}

			if (physics && physics->scale != 1.0f)
			{
				scale_positions(*mesh, *data, physics->scale);
			}

			auto has_plain_glass = false;
			for (auto i = 0u; !physics && i < mesh->entryCount; i++)
			{
				const auto* material = find_material(asset, slot, i);
				has_plain_glass |= material && material::get_glass_kind(material) == material::glass_kind::plain;
			}

			std::vector<surface_part> parts;
			converted_mesh result{};
			for (auto i = 0u; i < mesh->entryCount; i++)
			{
				const auto& entry = mesh->entries[i];
				const auto* material = find_material(asset, slot, i);
				if (!material || !entry.triCount || !entry.vertCount)
				{
					continue;
				}

				if (has_plain_glass && material::get_glass_kind(material) == material::glass_kind::reveal) // cracks over the whole pane, shown by the destructible
				{
					continue;
				}

				if (!mesh_entry_fits(mesh->surface, *data, entry))
				{
					ZONETOOL_WARNING("XModel \"%s\" slot %zu: mesh entry %u is out of bounds", model_name.data(), slot, i);
					continue;
				}

				for (auto first_tri = 0u; first_tri < entry.triCount; first_tri += 0xFFFF)
				{
					parts.push_back({i, first_tri, std::min(entry.triCount - first_tri, 0xFFFFu)});
					result.materials.emplace_back(material);
				}
			}

			if (parts.empty())
			{
				return {};
			}

			if (parts.size() > 0xFF)
			{
				ZONETOOL_WARNING("XModel \"%s\" slot %zu: %zu surfaces, keeping 255", model_name.data(), slot, parts.size());
				parts.resize(0xFF);
				result.materials.resize(0xFF);
			}

			auto& indices = result.indices;
			auto& positions = result.positions;
			auto& vertices = result.vertices;
			auto& weights = result.weights;

			auto* converted = allocator.allocate<target::XModelMesh>();
			converted->name = allocator.duplicate_string(std::format("{}_lod{}", model_name, lod));
			add_bones(converted->partBits, bone_count);
			converted->numSurfs = static_cast<std::uint8_t>(parts.size());
			converted->surfs = allocator.allocate_array<target::XSurface>(parts.size());
			converted->shared = allocator.allocate<target::XSurfaceShared>();

			auto total_area = 0.0f;
			auto total_tris = 0u;
			std::optional<std::uint32_t> last_entry;
			auto entry_base_vert = 0u;
			for (auto i = 0u; i < parts.size(); i++)
			{
				const auto& part = parts[i];
				const auto& entry = mesh->entries[part.entry];
				const auto* source_indices = reinterpret_cast<const std::uint16_t*>(data->data()) + entry.indexStart + part.first_tri * 3;
				const auto* source_positions = reinterpret_cast<const position*>(data->data() + mesh->surface->positionOffset) + entry.vertexStart;
				const auto* source_vertices = reinterpret_cast<const XSurfaceVertex*>(data->data() + mesh->surface->vertexOffset) + entry.vertexStart;
				std::uint32_t vertex_count = entry.vertCount;

				const auto groups = physics ? group_by_bone(source_positions, source_vertices, source_indices, part.tri_count,
					read_weights(mesh->surface, *data, entry, std::max(1u, count_bones(find_skeleton(asset)))), physics->bone_map) : std::nullopt;
				if (groups)
				{
					source_indices = groups->indices.data();
					source_positions = reinterpret_cast<const position*>(groups->positions.data());
					source_vertices = groups->vertices.data();
					vertex_count = static_cast<std::uint32_t>(groups->vertices.size());
				}

				if (last_entry != part.entry || groups)
				{
					last_entry = part.entry;
					entry_base_vert = static_cast<std::uint32_t>(vertices.size());
					if ((bone_count > 1 || siege_parts) && !groups)
					{
						const auto entry_weights = read_weights(mesh->surface, *data, entry, std::max(bone_count, siege_parts));
						weights.insert(weights.end(), entry_weights.begin(), entry_weights.end());
					}

					vertices.insert(vertices.end(), source_vertices, source_vertices + vertex_count);
					if (material::has_motion_colors(result.materials[i], siege_parts ? "mcs/" : "mc/"))
					{
						std::for_each(vertices.begin() + entry_base_vert, vertices.end(), [](XSurfaceVertex& vertex) { vertex.color |= 0xFFFFFF; });
					}

					if (material::is_impostor(result.materials[i]))
					{
						set_impostor_frame(vertices.data() + entry_base_vert, vertex_count, model_name);
					}

					for (auto v = 0u; v < vertex_count; v++)
					{
						auto length = 0.0f;
						for (auto axis = 0; axis < 3; axis++)
						{
							const auto value = source_positions[v][axis];
							positions.emplace_back(value);
							bounds.mins[axis] = std::min(bounds.mins[axis], value);
							bounds.maxs[axis] = std::max(bounds.maxs[axis], value);
							length += value * value;
						}

						bounds.radius = std::max(bounds.radius, std::sqrt(length));
					}
				}

				auto& surface = converted->surfs[i];
				surface.vertCount = static_cast<std::uint16_t>(vertex_count);
				surface.triCount = static_cast<std::uint16_t>(part.tri_count);
				surface.baseVertOffset = entry_base_vert;
				surface.baseIndexOffset = static_cast<std::uint32_t>(indices.size());
				surface.shared = converted->shared;
				surface.partBits[0] = static_cast<int>(0x80000000);
				if (groups)
				{
					surface.flags = bone_count > 1 ? target::XSURFACE_FLAG_SKINNED : target::XSurfaceFlags{};
					surface.vertListCount = static_cast<std::uint8_t>(groups->lists.size());
					surface.vertList = allocator.allocate_array<target::XRigidVertList>(groups->lists.size());
					std::ranges::copy(groups->lists, surface.vertList);
					surface.partBits[0] = 0;
					for (auto& list : std::span(surface.vertList, surface.vertListCount))
					{
						surface.partBits[list.boneOffset / 32] |= static_cast<int>(0x80000000u >> list.boneOffset % 32);
						list.collisionTree = model_physics::make_collision_tree(source_positions, reinterpret_cast<const std::uint16_t(*)[3]>(source_indices), list.triOffset, list.triCount, allocator);
						for (auto v = 0u; bone_count > 1 && v < list.vertCount; v++)
						{
							XSurfaceWeights weight{};
							weight.weights[0] = 0xFF;
							weight.bones[0] = list.boneOffset;
							weights.push_back(weight);
						}
					}
				}
				else if (weights.empty() || siege_parts)
				{
					surface.flags = static_cast<target::XSurfaceFlags>(siege_parts ? target::XSURFACE_FLAG_SKINNED | target::XSURFACE_FLAG_SIEGE : 0);
					surface.vertListCount = 1;
					surface.vertList = allocator.allocate<target::XRigidVertList>();
					surface.vertList->vertCount = entry.vertCount;
					surface.vertList->triCount = static_cast<std::uint16_t>(part.tri_count);
				}
				else
				{
					surface.flags = static_cast<target::XSurfaceFlags>(target::XSURFACE_FLAG_SKINNED | target::XSURFACE_FLAG_STREAMED | target::XSURFACE_FLAG_BLENDED);
					add_bones(surface.partBits, bone_count);
				}

				indices.insert(indices.end(), source_indices, source_indices + part.tri_count * 3);
				auto part_area = 0.0;
				auto part_uv_area = 0.0;
				for (auto t = 0u; t < part.tri_count; t++)
				{
					const auto* face = source_indices + t * 3;
					const auto area = triangle_area(source_positions[face[0]], source_positions[face[1]], source_positions[face[2]]);
					total_area += area;
					part_area += area;

					float uv[3][2]{};
					for (auto k = 0; k < 3; k++)
					{
						for (auto c = 0; c < 2; c++)
						{
							uv[k][c] = DirectX::PackedVector::XMConvertHalfToFloat(source_vertices[face[k]].texCoord[c]);
						}
					}

					part_uv_area += 0.5 * std::abs((uv[1][0] - uv[0][0]) * (uv[2][1] - uv[0][1]) - (uv[2][0] - uv[0][0]) * (uv[1][1] - uv[0][1]));
				}

				result.uv_densities.emplace_back(part_area > 0.0 ? static_cast<float>(part_uv_area / part_area) : 0.0f);

				total_tris += part.tri_count;
			}

			result.mesh = converted;
			result.area = total_area;
			result.triangle_count = total_tris;
			return result;
		}

		void append_mesh(converted_mesh& target_mesh, converted_mesh& other, utils::memory::allocator& allocator)
		{
			auto& mesh = *target_mesh.mesh;
			const auto count = std::min(mesh.numSurfs + other.mesh->numSurfs, 0xFF);
			auto* surfaces = allocator.allocate_array<target::XSurface>(count);
			std::copy_n(mesh.surfs, mesh.numSurfs, surfaces);
			for (auto i = static_cast<int>(mesh.numSurfs); i < count; i++)
			{
				auto& surface = surfaces[i];
				surface = other.mesh->surfs[i - mesh.numSurfs];
				surface.shared = mesh.shared;
				surface.baseVertOffset += static_cast<std::uint32_t>(target_mesh.vertices.size());
				surface.baseIndexOffset += static_cast<std::uint32_t>(target_mesh.indices.size());
			}

			mesh.numSurfs = static_cast<std::uint8_t>(count);
			mesh.surfs = surfaces;
			const auto move_all = [](auto& to, auto& from) { to.insert(to.end(), from.begin(), from.end()); };
			move_all(target_mesh.materials, other.materials);
			move_all(target_mesh.uv_densities, other.uv_densities);
			move_all(target_mesh.indices, other.indices);
			move_all(target_mesh.positions, other.positions);
			move_all(target_mesh.vertices, other.vertices);
			move_all(target_mesh.weights, other.weights);
			target_mesh.materials.resize(count);
			target_mesh.area += other.area;
			target_mesh.triangle_count += other.triangle_count;
		}

		void store_mesh(converted_mesh& source, utils::memory::allocator& allocator)
		{
			auto* converted = source.mesh;
			const auto& [mesh, materials, uv_densities, indices, positions, vertices, weights, total_area, total_tris] = source;
			std::string shared_data;
			auto* shared = converted->shared;
			shared->vertCount = static_cast<std::uint32_t>(vertices.size());
			shared->indexCount = static_cast<std::uint32_t>(indices.size());
			shared->indicesOffset = append(shared_data, indices.data(), indices.size());
			shared->posOffset = append(shared_data, positions.data(), positions.size());
			shared->vertsOffset = append(shared_data, vertices.data(), vertices.size());
			shared_data.resize((shared_data.size() + 15) & ~15ull);
			if (!weights.empty())
			{
				shared->skinVertCount = shared->vertCount;
				shared->skinWeightsOffset = append(shared_data, weights.data(), weights.size());
				shared_data.resize((shared_data.size() + 15) & ~15ull);
			}

			shared->dataSize = static_cast<std::uint32_t>(shared_data.size());
			shared->data = allocator.allocate_array<std::uint8_t>(shared_data.size());
			shared->flags = weights.empty() ? target::XSURFACE_SHARED_RIGID : 0;
			if (shared_data.size() >= 0x10000)
			{
				shared->flags |= target::XSURFACE_SHARED_STREAMED;
				converted->xpakEntry.key = zonetool::t7::xpak::make_key(converted->name);
				write_stream(converted->xpakEntry.key, shared_data);
			}
			else
			{
				shared->flags |= target::XSURFACE_SHARED_RESIDENT;
				std::memcpy(shared->data, shared_data.data(), shared_data.size());
			}

			const auto average_area = total_tris ? total_area / static_cast<float>(total_tris) : 0.0f;
			converted->avgRenderTriArea = average_area;
			converted->avgCollisionTriArea = average_area;
		}
	}

	namespace
	{
		void convert_skeleton(const XSkeleton* skeleton, target::XModel& converted, utils::memory::allocator& allocator)
		{
			const auto bone_count = count_bones(skeleton);
			converted.numRootBones = static_cast<std::uint8_t>(skeleton->numRootBones);
			converted.parentList = allocator.allocate_array<std::uint8_t>(bone_count);
			converted.tagAngles = allocator.allocate_array<target::XModelAngle>(bone_count);
			converted.tagPositions = allocator.allocate_array<target::XModelTagPos>(bone_count);
			for (auto i = 0u; i < bone_count; i++)
			{
				std::memcpy(&converted.baseMat[i], &skeleton->baseMat[i], sizeof(converted.baseMat[i]));
				if (i)
				{
					converted.boneNames[i] = zonetool::SL_GetString(xanim::get_bone_name(skeleton->boneNames[i]).data());
				}

				if (i < skeleton->numRootBones)
				{
					continue;
				}

				const auto child = i - skeleton->numRootBones;
				const auto& bone = skeleton->baseMat[i];
				const auto& parent = skeleton->baseMat[i - skeleton->parentList[child]];
				const auto inverse = DirectX::XMQuaternionConjugate(DirectX::XMLoadFloat4(reinterpret_cast<const DirectX::XMFLOAT4*>(parent.quat)));
				DirectX::XMFLOAT4 rotation{};
				DirectX::XMStoreFloat4(&rotation, DirectX::XMQuaternionMultiply(DirectX::XMLoadFloat4(reinterpret_cast<const DirectX::XMFLOAT4*>(bone.quat)), inverse));
				DirectX::XMFLOAT3 offset{bone.trans[0] - parent.trans[0], bone.trans[1] - parent.trans[1], bone.trans[2] - parent.trans[2]};
				DirectX::XMStoreFloat3(&offset, DirectX::XMVector3Rotate(DirectX::XMLoadFloat3(&offset), inverse));

				converted.parentList[child] = static_cast<std::uint8_t>(skeleton->parentList[child]);
				converted.tagPositions[child] = {offset.x, offset.y, offset.z};
				const auto pack = [](const float value) { return static_cast<short>(DirectX::PackedVector::XMConvertFloatToHalf(value)); };
				converted.tagAngles[child] = {pack(rotation.x), pack(rotation.y), pack(rotation.z), pack(rotation.w)};
			}
		}
	}

	namespace
	{
		void fill_kept_bones(const std::vector<kept_bone>& bones, target::XModel& converted, utils::memory::allocator& allocator)
		{
			converted.parentList = allocator.allocate_array<std::uint8_t>(bones.size());
			converted.tagAngles = allocator.allocate_array<target::XModelAngle>(bones.size());
			converted.tagPositions = allocator.allocate_array<target::XModelTagPos>(bones.size());
			for (auto i = 0u; i < bones.size(); i++)
			{
				auto& rest = converted.baseMat[i + 1];
				rest = converted.baseMat[0];
				if (bones[i].rest)
				{
					std::memcpy(&rest, bones[i].rest, sizeof(rest));
				}

				const auto pack = [](const float value) { return static_cast<short>(DirectX::PackedVector::XMConvertFloatToHalf(value)); };
				converted.boneNames[i + 1] = zonetool::SL_GetString(bones[i].name.data());
				converted.parentList[i] = static_cast<std::uint8_t>(i + 1);
				converted.tagPositions[i] = {rest.trans[0], rest.trans[1], rest.trans[2]};
				converted.tagAngles[i] = {pack(rest.quat[0]), pack(rest.quat[1]), pack(rest.quat[2]), pack(rest.quat[3])};
			}
		}
	}

	bool for_each_triangle(const XModel* source, const triangle_callback& callback)
	{
		const auto* asset = source;
		if (zonetool::t9::xmodel::is_placeholder(asset))
		{
			asset = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(source->name)));
		}

		if (!asset || zonetool::t9::xmodel::is_placeholder(asset))
		{
			return false;
		}

		const auto slots = find_lod_slots(asset);
		if (slots.empty())
		{
			return false;
		}

		const auto slot = slots.back();
		const auto* mesh = resolve_mesh(asset->meshes[slot]);
		const auto data = mesh && mesh->entries ? read_mesh_data(mesh) : std::nullopt;
		if (!data)
		{
			return false;
		}

		for (auto i = 0u; i < mesh->entryCount; i++)
		{
			const auto& entry = mesh->entries[i];
			const auto* material = find_material(asset, slot, i);
			if (!material || !entry.triCount || !mesh_entry_fits(mesh->surface, *data, entry))
			{
				continue;
			}

			const auto* indices = reinterpret_cast<const std::uint16_t*>(data->data()) + entry.indexStart;
			const auto* positions = reinterpret_cast<const position*>(data->data() + mesh->surface->positionOffset) + entry.vertexStart;
			const auto* vertices = reinterpret_cast<const XSurfaceVertex*>(data->data() + mesh->surface->vertexOffset) + entry.vertexStart;
			for (auto t = 0u; t < entry.triCount; t++)
			{
				triangle_uvs uvs;
				for (auto k = 0; k < 3; k++)
				{
					const auto& uv = vertices[indices[t * 3 + k]].texCoord;
					uvs[k] = {DirectX::PackedVector::XMConvertHalfToFloat(uv[0]), DirectX::PackedVector::XMConvertHalfToFloat(uv[1])};
				}

				callback(positions[indices[t * 3]], positions[indices[t * 3 + 1]], positions[indices[t * 3 + 2]], uvs, material);
			}
		}

		return true;
	}

	const XModel* apply_overrides(const XModel* asset, const material::override_list overrides)
	{
		if (!asset || overrides.empty() || !asset->lodMaterials)
		{
			return asset;
		}

		auto variant = std::make_unique<model_variant>();
		variant->model = *asset;
		variant->lod_materials.assign(asset->lodMaterials, asset->lodMaterials + asset->numLods);
		auto name = xhash_name(asset->name);
		auto changed = false;
		for (auto& list : variant->lod_materials)
		{
			auto& materials = variant->materials.emplace_back();
			for (auto i = 0u; list.materials && i < list.count; i++)
			{
				const auto* source = list.materials[i];
				const auto* material = material::apply_overrides(source, overrides);
				materials.push_back(const_cast<Material*>(material));
				name += material ? "_" + xhash_name(material->name) : "_";
				changed |= material != source;
			}

			list.materials = materials.empty() ? list.materials : materials.data();
		}

		if (!changed)
		{
			return asset;
		}

		auto& known = variants[name];
		if (!known)
		{
			variant->model.name = xhash(name);
			variant->model.lodMaterials = variant->lod_materials.data();
			known = std::move(variant);
		}

		return &known->model;
	}

	std::vector<model_surface> read_surfaces(const XModel* asset, const bool lowest_detail)
	{
		std::vector<model_surface> surfaces;
		const auto slots = find_lod_slots(asset);
		if (slots.empty())
		{
			return surfaces;
		}

		const auto slot = lowest_detail ? slots.back() : slots.front();
		const auto* mesh = resolve_mesh(asset->meshes[slot]);
		const auto data = mesh && mesh->entries ? read_mesh_data(mesh) : std::nullopt;
		for (auto i = 0u; data && i < mesh->entryCount; i++)
		{
			const auto& entry = mesh->entries[i];
			const auto* material = find_material(asset, slot, i);
			if (!material || !entry.triCount || !mesh_entry_fits(mesh->surface, *data, entry))
			{
				continue;
			}

			const auto* indices = reinterpret_cast<const std::uint16_t*>(data->data()) + entry.indexStart;
			const auto* positions = reinterpret_cast<const position*>(data->data() + mesh->surface->positionOffset) + entry.vertexStart;
			const auto* vertices = reinterpret_cast<const XSurfaceVertex*>(data->data() + mesh->surface->vertexOffset) + entry.vertexStart;
			auto& surface = surfaces.emplace_back(material);
			surface.vertices.assign(vertices, vertices + entry.vertCount);
			surface.indices.assign(indices, indices + entry.triCount * 3u);
			for (auto v = 0u; v < entry.vertCount; v++)
			{
				surface.positions.push_back({positions[v][0], positions[v][1], positions[v][2]});
			}
		}

		return surfaces;
	}

	bool dump(const XModel* asset)
	{
		return dump(asset, {}, {});
	}

	const XSkeleton* find_skeleton(const XModel* asset)
	{
		const auto* skeleton = asset->skeleton;
		if (skeleton && !count_bones(skeleton))
		{
			skeleton = static_cast<const XSkeleton*>(db_find_asset(ASSET_TYPE_XSKELETON, xhash_name(skeleton->name)));
		}

		return skeleton;
	}

	std::uint32_t count_bones(const XSkeleton* skeleton)
	{
		return skeleton ? skeleton->numBones + skeleton->numExtraBones : 0;
	}

	bool dump(const XModel* asset, const std::string& output_name, const std::string& material_name)
	{
		return dump(asset, output_name, material_name, nullptr);
	}

	bool dump_siege(const XModel* asset, const std::string& output_name, const std::uint32_t part_count)
	{
		return dump(asset, output_name, {}, nullptr, nullptr, part_count);
	}

	bool dump_animated(const XModel* asset, const std::string& output_name)
	{
		return dump(asset, output_name, {}, find_skeleton(asset));
	}

	bool dump_physical(const XModel* asset, const std::string& output_name, const physical_options& options)
	{
		return dump(asset, output_name, {}, nullptr, &options);
	}

	bool dump(const XModel* asset, const std::string& output_name, const std::string& material_name, const XSkeleton* skeleton, const physical_options* physics,
		const std::uint32_t siege_parts)
	{
		if (zonetool::t9::xmodel::is_placeholder(asset))
		{
			if (const auto* loaded = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(asset->name))))
			{
				asset = loaded;
			}
		}

		const auto name = output_name.empty() ? xhash_name(asset->name) : output_name;
		if (zonetool::t9::xmodel::is_placeholder(asset))
		{
			return false;
		}

		if (!mark_written(target::ASSET_TYPE_XMODEL, name))
		{
			return converted_models.contains(name);
		}

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::XModel>();
		converted->name = allocator.duplicate_string(name);

		const auto bone_count = skeleton ? count_bones(skeleton) : physics ? static_cast<std::uint32_t>(physics->bones.size() + 1) : 1;
		mesh_bounds bounds;
		std::vector<converted_mesh> meshes;
		for (const auto slot : find_lod_slots(asset) | std::views::reverse) // BO3 keeps the finest lod last (sub_142358DB0)
		{
			auto mesh = convert_mesh(asset, name, slot, meshes.size(), bounds, bone_count, physics, siege_parts, allocator);
			if (mesh)
			{
				meshes.emplace_back(std::move(*mesh));
			}
		}

		if (physics && physics->wreck)
		{
			const physical_options wreck{physics->scale, physics->bones, std::vector(std::max(1u, count_bones(find_skeleton(physics->wreck))), physics->wreck_bone)};
			auto slots = find_lod_slots(physics->wreck);
			for (auto i = 0u; !slots.empty() && i < meshes.size(); i++)
			{
				const auto detail = std::min(meshes.size() - 1 - i, slots.size() - 1);
				if (auto mesh = convert_mesh(physics->wreck, name, slots[detail], i, bounds, bone_count, &wreck, 0, allocator))
				{
					append_mesh(meshes[i], *mesh, allocator);
				}
			}
		}

		for (auto i = 0u; i < meshes.size(); i++)
		{
			store_mesh(meshes[i], allocator);
			converted->averageTriArea[i] = meshes[i].mesh->avgRenderTriArea;
		}

		if (meshes.empty())
		{
			ZONETOOL_WARNING("XModel \"%s\" has no drawn mesh", name.data());
			return false;
		}

		converted->numBones = static_cast<std::uint8_t>(bone_count);
		converted->numRootBones = 1;
		converted->boneNames = allocator.allocate_array<target::ScrString_t>(bone_count);
		converted->boneNames[0] = zonetool::SL_GetString("tag_origin");
		converted->partClassification = allocator.allocate_array<std::uint8_t>(bone_count);
		converted->baseMat = allocator.allocate_array<target::DObjAnimMat>(bone_count);
		converted->baseMat->quat[3] = 1.0f;
		if (skeleton)
		{
			convert_skeleton(skeleton, *converted, allocator);
		}
		else if (physics)
		{
			fill_kept_bones(physics->bones, *converted, allocator);
		}

		converted->numLods = static_cast<std::uint8_t>(meshes.size());
		converted->highestShadowLod = target::XMODEL_LOD_0;
		converted->highestRenderLod = target::XMODEL_LOD_0;
		converted->areaScale = 1.0f;
		for (auto i = 0; i < 3; i++)
		{
			converted->lodAreaScale[i] = 1.0f;
			converted->lodCullScale[i] = 1.0f;
		}

		const auto last_lod = static_cast<target::XModelLod>(meshes.size() - 1);
		converted->lodCap[0] = std::min(last_lod, target::XMODEL_LOD_4);
		converted->lodCap[1] = last_lod;

		converted->meshMaterials = allocator.allocate_array<target::XModelMeshMaterials>(meshes.size());
		for (auto lod = 0u; lod < meshes.size(); lod++)
		{
			const auto& mesh = meshes[lod];
			converted->meshes[lod] = mesh.mesh;
			write_asset(target::ASSET_TYPE_XMODELMESH, mesh.mesh, mesh.mesh->name);

			auto& materials = converted->meshMaterials[lod];
			materials.numMaterials = static_cast<std::uint16_t>(mesh.materials.size());
			materials.materials = allocator.allocate_array<target::Material*>(mesh.materials.size());
			materials.himipInvSqRadii = allocator.allocate_array<float>(mesh.materials.size());
			for (auto i = 0u; i < mesh.materials.size(); i++)
			{
				auto* reference = allocator.allocate<target::Material>();
				reference->info.name = allocator.duplicate_string(!material_name.empty() ? material_name : siege_parts ? material::dump_siege(mesh.materials[i]) : material::dump(mesh.materials[i]));
				materials.materials[i] = reference;
				materials.himipInvSqRadii[i] = i < mesh.uv_densities.size() ? mesh.uv_densities[i] : 0.0f;
			}
		}

		converted->boneInfo = allocator.allocate_array<target::XBoneInfo>(bone_count);
		for (auto axis = 0; axis < 3; axis++)
		{
			converted->mins[axis] = converted->boneInfo->bounds[0][axis] = bounds.mins[axis];
			converted->maxs[axis] = converted->boneInfo->bounds[1][axis] = bounds.maxs[axis];
		}

		converted->radius = bounds.radius;
		converted->boneInfo->radiusSquared = bounds.radius * bounds.radius;
		std::fill_n(converted->boneInfo, bone_count, *converted->boneInfo);
		converted->flags = skeleton ? 0x4000000 : siege_parts ? 0x14200000 : material_name.empty() ? 0x4200000 : 0x200004; // stock animated props, stock siege models, stock sky models
		if (!material_name.empty())
		{
			ZONETOOL_INFO("XModel \"%s\": %zu lods, radius %g, mins %g %g %g, maxs %g %g %g", name.data(), meshes.size(), bounds.radius, bounds.mins[0],
				bounds.mins[1], bounds.mins[2], bounds.maxs[0], bounds.maxs[1], bounds.maxs[2]);
		}
		add_bones(converted->combinedPartBits, bone_count);
		if (physics)
		{
			model_physics::add_collision(*converted, asset, *physics, allocator);
		}
		else if (!skeleton && material_name.empty())
		{
			model_physics::add_static_collision(*converted, asset, allocator);
		}

		write_asset(target::ASSET_TYPE_XMODEL, converted, name);
		converted_models.emplace(name);
		return true;
	}
}
