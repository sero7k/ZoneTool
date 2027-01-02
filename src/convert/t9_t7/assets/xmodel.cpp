#include <std_include.hpp>
#include "converter.hpp"

#include <t9/assets/xmodel.hpp>
#include <t9/zone/loader.hpp>

#include <DirectXPackedVector.h>
#include <utils/flags.hpp>

#include "model_physics.hpp"
#include "placed_models.hpp"
#include "sound_mix.hpp"
#include "xanim.hpp"

namespace zonetool::t9::converter::t7::xmodel
{
	namespace
	{
		namespace target = zonetool::t7;

		using position = float[3];

		std::unordered_set<std::string> converted_models;
		collision_reader read_collision;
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
			std::vector<target::XSurface> surfaces;
			std::vector<float> surface_areas;
			std::vector<std::uint8_t> are_extra;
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

		const Material* find_material(const XModel* asset, const std::size_t slot, const std::uint32_t index, const sight_view view = sight_view::hip)
		{
			if (slot >= asset->numLods || !asset->lodMaterials)
			{
				return nullptr;
			}

			const auto& materials = asset->lodMaterials[slot];
			const auto* material = index < materials.count && materials.materials ? resolve_material(materials.materials[index]) : nullptr;
			const auto is_drawn = material && material::get_world_list(material) != material::world_list::hidden && (view != sight_view::hip || !material::is_lens_distortion(material))
				&& !material::is_sticker_place(material); // empty without a sticker
			return is_drawn ? material : nullptr;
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

		auto lod_step = 1.0f; // most triangles of a kept lod against the next finer one

		std::uint32_t count_triangles(const XModel* asset, const std::size_t slot)
		{
			const auto* mesh = resolve_mesh(asset->meshes[slot]);
			auto count = 0u;
			for (const auto& entry : std::span(mesh->entries, mesh->entryCount))
			{
				count += entry.triCount;
			}

			return count;
		}

		void drop_similar_lods(const XModel* asset, std::vector<std::size_t>& slots) // coarsest first, BO3 draws the next finer one instead
		{
			if (lod_step >= 1.0f || slots.size() < 3)
			{
				return;
			}

			auto finer = count_triangles(asset, slots.back());
			for (auto i = slots.size() - 1; i-- > 1;)
			{
				const auto count = count_triangles(asset, slots[i]);
				if (static_cast<float>(count) > static_cast<float>(finer) * lod_step)
				{
					slots.erase(slots.begin() + static_cast<std::ptrdiff_t>(i));
					continue;
				}

				finer = count;
			}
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

			drop_similar_lods(asset, slots);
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

		void add_used_bones(target::XPartBits& bits, const std::span<const XSurfaceWeights> weights, const std::span<const std::uint16_t> indices)
		{
			for (const auto index : indices)
			{
				for (auto i = 0u; index < weights.size() && i < std::size(weights[index].weights); i++)
				{
					if (weights[index].weights[i])
					{
						bits[weights[index].bones[i] / 32] |= static_cast<int>(0x80000000u >> (weights[index].bones[i] % 32));
					}
				}
			}
		}

		std::vector<bool> find_hidden_bones(const XSkeleton* skeleton) // the parts that a weapon or an attachment hides
		{
			constexpr auto tag_count = 0x40u;
			std::unordered_set<std::uint32_t> tags;
			const auto add = [&](const scr_string_t* hidden)
			{
				if (hidden)
				{
					tags.insert(hidden, hidden + tag_count);
				}
			};

			for (const auto* header : sound_mix::find_source_assets(ASSET_TYPE_ATTACHMENTUNIQUE))
			{
				add(static_cast<const AttachmentUnique*>(header)->hideTags);
			}

			for (const auto* header : sound_mix::find_source_assets(ASSET_TYPE_WEAPON))
			{
				add(static_cast<const Weapon*>(header)->hideTags);
			}

			std::vector<bool> hidden(count_bones(skeleton));
			for (auto i = 0u; i < hidden.size(); i++)
			{
				hidden[i] = skeleton->boneNames[i] && tags.contains(skeleton->boneNames[i]);
			}

			return hidden;
		}

		std::vector<surface_part> split_at_bones(const std::uint32_t entry_index, const XModelMeshEntry& entry, std::string& data, const std::vector<XSurfaceWeights>& weights, const std::vector<bool>& hidden)
		{
			using triangle = std::array<std::uint16_t, 3>;
			auto* triangles = reinterpret_cast<triangle*>(reinterpret_cast<std::uint16_t*>(data.data()) + entry.indexStart);
			const auto find_part = [&](const triangle& tri)
			{
				const auto bone = tri[0] < weights.size() ? weights[tri[0]].bones[0] : 0u;
				return bone < hidden.size() && hidden[bone] ? bone + 1u : 0u;
			};

			std::stable_sort(triangles, triangles + entry.triCount, [&](const triangle& a, const triangle& b) { return find_part(a) < find_part(b); });
			std::vector<surface_part> parts;
			for (auto i = 0u; i < entry.triCount; i++)
			{
				if (!i || find_part(triangles[i]) != find_part(triangles[i - 1]))
				{
					parts.push_back({entry_index, i, 0});
				}

				parts.back().tri_count++;
			}

			return parts;
		}

		void place_vertices(const XModelMesh& mesh, std::string& data, const model_part& part, const float scale)
		{
			auto vertex_count = 0u;
			for (auto i = 0u; i < mesh.entryCount; i++)
			{
				vertex_count = std::max<std::uint32_t>(vertex_count, mesh_entry_fits(mesh.surface, data, mesh.entries[i]) ? mesh.entries[i].vertexStart + mesh.entries[i].vertCount : 0);
			}

			const auto rotation = DirectX::XMLoadFloat4(&part.rotation);
			const auto rotate = [&](const float* v)
			{
				std::array<float, 3> result{};
				DirectX::XMStoreFloat3(reinterpret_cast<DirectX::XMFLOAT3*>(result.data()), DirectX::XMVector3Rotate(DirectX::XMVectorSet(v[0], v[1], v[2], 0.0f), rotation));
				return result;
			};

			auto* positions = reinterpret_cast<position*>(data.data() + mesh.surface->positionOffset);
			auto* vertices = reinterpret_cast<XSurfaceVertex*>(data.data() + mesh.surface->vertexOffset);
			const auto is_rotated = part.rotation.w < 1.0f;
			for (auto v = 0u; v < vertex_count; v++)
			{
				const auto rotated = is_rotated ? rotate(positions[v]) : std::array{positions[v][0], positions[v][1], positions[v][2]};
				for (auto axis = 0; axis < 3; axis++)
				{
					positions[v][axis] = (rotated[axis] + part.origin[axis]) * scale;
				}

				if (is_rotated)
				{
					vertices[v].normal = pack_unit(rotate(unpack_unit(vertices[v].normal).data())) | (vertices[v].normal & 0xC0000000);
					vertices[v].tangent = pack_unit(rotate(unpack_unit(vertices[v].tangent).data())) | (vertices[v].tangent & 0xC0000000);
				}
			}
		}

		bool has_valid_parents(const XSkeleton* skeleton) // a walk to the root has an end
		{
			static std::unordered_map<const XSkeleton*, bool> known;
			const auto [entry, added] = known.try_emplace(skeleton, true);
			for (auto i = 0u; added && skeleton->parentList && i < count_bones(skeleton); i++)
			{
				entry->second &= get_parent(skeleton, i).value_or(0) < std::max(i, 1u);
			}

			return entry->second;
		}

		struct bone_name
		{
			scr_string_t id;
			std::size_t length;
			std::string plain;
		};

		bone_name read_bone_name(const scr_string_t id) // most are encrypted: method, unknown, length + 1, text
		{
			constexpr std::size_t header_size = 3;
			const auto* data = get_script_string(id);
			const std::string_view text = data ? data : "";
			if (text.empty() || static_cast<std::uint8_t>(text[0]) < 0x80)
			{
				return {id, text.size(), std::string(text)};
			}

			if (text.size() < header_size)
			{
				return {id, 0, {}};
			}

			const auto stored = text.substr(header_size);
			const auto length = static_cast<std::size_t>(static_cast<std::uint8_t>(text[2])) - 1;
			const auto is_plain = stored.size() == length && std::ranges::all_of(stored, [](const unsigned char c) { return c < 0x80 && (std::isalnum(c) || c == '_'); });
			return {id, length, is_plain ? std::string(stored) : std::string{}};
		}

		std::vector<scr_string_t> find_name_candidates(const std::vector<bone_name>& bones, const std::string& name) // the ids of a zone are in alphabetical order
		{
			std::vector<scr_string_t> candidates;
			for (auto i = bones.begin(); i != bones.end(); ++i)
			{
				if (i->plain == name)
				{
					return {i->id};
				}

				const auto is_plain = [](const bone_name& bone) { return !bone.plain.empty(); };
				const auto before = std::find_if(std::make_reverse_iterator(i), bones.rend(), is_plain);
				const auto after = std::find_if(i, bones.end(), is_plain);
				if (i->plain.empty() && i->length == name.size() && (before == bones.rend() || before->plain < name) && (after == bones.end() || name < after->plain))
				{
					candidates.push_back(i->id);
				}
			}

			return candidates;
		}

		const bone_turn* find_turn(const XSkeleton* skeleton, const model_pose& pose, const std::uint32_t bone)
		{
			for (std::optional<std::uint32_t> i = bone; i; i = get_parent(skeleton, *i))
			{
				if (const auto found = pose.find(skeleton->boneNames[*i]); found != pose.end())
				{
					return &found->second;
				}
			}

			return nullptr;
		}

		void pose_vertices(const XModel* model, const XModelMesh& mesh, std::string& data, const model_pose& pose)
		{
			const auto* skeleton = pose.empty() ? nullptr : find_skeleton(model);
			const auto bone_count = count_bones(skeleton);
			std::vector<const bone_turn*> turns;
			for (auto i = 0u; i < bone_count; i++)
			{
				turns.emplace_back(find_turn(skeleton, pose, i));
			}

			if (std::ranges::all_of(turns, [](const bone_turn* turn) { return !turn; }))
			{
				return;
			}

			auto* positions = reinterpret_cast<position*>(data.data() + mesh.surface->positionOffset);
			auto* vertices = reinterpret_cast<XSurfaceVertex*>(data.data() + mesh.surface->vertexOffset);
			std::unordered_set<std::uint32_t> done;
			for (const auto& entry : std::span(mesh.entries, mesh.entryCount))
			{
				if (!mesh_entry_fits(mesh.surface, data, entry))
				{
					continue;
				}

				const auto weights = read_weights(mesh.surface, data, entry, bone_count);
				for (auto v = 0u; v < entry.vertCount; v++)
				{
					const auto index = entry.vertexStart + v;
					const auto is_turned = std::ranges::any_of(weights[v].bones, [&](const std::uint16_t bone) { return turns[bone] != nullptr; });
					if (!is_turned || !done.emplace(index).second)
					{
						continue;
					}

					const auto turn = [&](const std::array<float, 3>& source, const bool is_point)
					{
						const auto vector = DirectX::XMVectorSet(source[0], source[1], source[2], 0.0f);
						auto sum = DirectX::XMVectorZero();
						for (auto i = 0; i < 4; i++)
						{
							const auto* part = turns[weights[v].bones[i]];
							auto moved = part ? DirectX::XMVector3Rotate(vector, DirectX::XMLoadFloat4(&part->rotation)) : vector;
							moved = part && is_point ? DirectX::XMVectorAdd(moved, DirectX::XMLoadFloat3(&part->origin)) : moved;
							sum = DirectX::XMVectorAdd(sum, DirectX::XMVectorScale(moved, static_cast<float>(weights[v].weights[i]) / 255.0f));
						}

						std::array<float, 3> result{};
						DirectX::XMStoreFloat3(reinterpret_cast<DirectX::XMFLOAT3*>(result.data()), is_point ? sum : DirectX::XMVector3Normalize(sum));
						return result;
					};

					const auto moved = turn({positions[index][0], positions[index][1], positions[index][2]}, true);
					std::ranges::copy(moved, positions[index]);
					vertices[index].normal = pack_unit(turn(unpack_unit(vertices[index].normal), false)) | (vertices[index].normal & 0xC0000000);
					vertices[index].tangent = pack_unit(turn(unpack_unit(vertices[index].tangent), false)) | (vertices[index].tangent & 0xC0000000);
				}
			}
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

		bool is_extra(const model_part* part, const physical_options* physics)
		{
			return part && physics && std::ranges::any_of(physics->attachments, [&](const attached_model& extra) { return extra.model == part->model; });
		}

		void place_sea(converted_mesh& mesh, mesh_bounds& bounds)
		{
			const auto width = sea::get_width(mesh.positions);
			const auto tile = sea::get_tile_size();
			for (const auto* material : mesh.materials)
			{
				if (material::is_sea(material))
				{
					sea::clear_plane(material);
					sea::find_ship(material, mesh.positions, mesh.vertices);
				}
			}

			for (auto i = 0u; i < mesh.surfaces.size(); i++)
			{
				if (!material::is_sea(mesh.materials[i]))
				{
					continue;
				}

				const auto& surface = mesh.surfaces[i];
				const auto base = static_cast<std::size_t>(surface.baseVertOffset);
				sea::place(mesh.materials[i], std::span(mesh.positions).subspan(base * 3, surface.vertCount * 3u), std::span(mesh.vertices).subspan(base, surface.vertCount),
					std::span(mesh.indices).subspan(surface.baseIndexOffset, surface.triCount * 3u), width);
				mesh.uv_densities[i] = 1.0f / (tile * tile);
			}

			bounds = {};
			for (auto i = 0u; i + 2 < mesh.positions.size(); i += 3)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					bounds.mins[axis] = std::min(bounds.mins[axis], mesh.positions[i + axis]);
					bounds.maxs[axis] = std::max(bounds.maxs[axis], mesh.positions[i + axis]);
				}

				bounds.radius = std::max(bounds.radius, std::hypot(mesh.positions[i], mesh.positions[i + 1], mesh.positions[i + 2]));
			}
		}

		struct aimed_lens
		{
			std::array<float, 3> center;
			float radius;
		};

		float get_middle_depth(const std::span<const position> positions)
		{
			const auto [rear, front] = std::ranges::minmax(positions | std::views::transform([](const position& value) { return value[0]; }));
			return (rear + front) * 0.5f;
		}

		std::optional<aimed_lens> find_aimed_lens(const XModel* asset, const std::size_t slot, const XModelMesh& mesh, const std::string& data, const sight_view view)
		{
			const auto& materials = asset->lodMaterials[slot];
			for (auto i = 0u; i < std::min<std::uint32_t>(mesh.entryCount, materials.count); i++)
			{
				const auto& entry = mesh.entries[i];
				const auto* material = resolve_material(materials.materials[i]);
				const auto is_lens = material && (view == sight_view::thermal ? material::is_thermal_screen(material) : material::is_lens_distortion(material));
				if (!is_lens || !entry.vertCount || !mesh_entry_fits(mesh.surface, data, entry))
				{
					continue;
				}

				const auto positions = std::span(reinterpret_cast<const position*>(data.data() + mesh.surface->positionOffset) + entry.vertexStart, entry.vertCount);
				const auto middle = get_middle_depth(positions);
				auto rear = positions | std::views::filter([&](const position& value) { return view != sight_view::thermal || value[0] <= middle; });
				aimed_lens lens{};
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto [lowest, highest] = std::ranges::minmax(rear | std::views::transform([&](const position& value) { return value[axis]; }));
					lens.center[axis] = (lowest + highest) * 0.5f;
					lens.radius = std::max(lens.radius, (highest - lowest) * 0.5f);
				}

				return lens;
			}

			return {};
		}

		std::uint16_t cut_behind_lens(const XModelMesh& mesh, const XModelMeshEntry& entry, std::string& data, const aimed_lens& lens) // the T9 lens draws the scene without the gun
		{
			using triangle = std::array<std::uint16_t, 3>;
			constexpr auto eye_distance = 8.0f; // in lens radii, the Pelington has 10
			const auto* positions = reinterpret_cast<const position*>(data.data() + mesh.surface->positionOffset) + entry.vertexStart;
			auto* triangles = reinterpret_cast<triangle*>(reinterpret_cast<std::uint16_t*>(data.data()) + entry.indexStart);
			const auto is_seen = [&](const std::uint16_t index)
			{
				const auto& vertex = positions[index];
				const auto depth = vertex[0] - lens.center[0];
				return depth > 0.0f && std::hypot(vertex[1] - lens.center[1], vertex[2] - lens.center[2]) < lens.radius + depth / eye_distance;
			};

			const auto* end = std::stable_partition(triangles, triangles + entry.triCount, [&](const triangle& tri) { return std::ranges::none_of(tri, is_seen); });
			return static_cast<std::uint16_t>(end - triangles);
		}

		std::uint16_t keep_rear_glass(const XModelMesh& mesh, const XModelMeshEntry& entry, std::string& data)
		{
			using triangle = std::array<std::uint16_t, 3>;
			const auto positions = std::span(reinterpret_cast<const position*>(data.data() + mesh.surface->positionOffset) + entry.vertexStart, entry.vertCount);
			auto* triangles = reinterpret_cast<triangle*>(reinterpret_cast<std::uint16_t*>(data.data()) + entry.indexStart);
			const auto middle = get_middle_depth(positions);
			const auto* end = std::stable_partition(triangles, triangles + entry.triCount, [&](const triangle& tri)
			{
				return std::ranges::all_of(tri, [&](const std::uint16_t index) { return positions[index][0] <= middle; });
			});
			return static_cast<std::uint16_t>(end - triangles);
		}

		std::optional<converted_mesh> convert_mesh(const XModel* asset, const std::string& model_name, const std::size_t slot, const std::size_t lod, mesh_bounds& bounds,
			const std::uint32_t bone_count, const physical_options* physics, const model_part* source, const std::uint32_t siege_parts, const model_pose& pose,
			const std::vector<bool>& hidden_bones, const sight_view view, utils::memory::allocator& allocator)
		{
			const auto* mesh = resolve_mesh(asset->meshes[slot]);
			auto data = mesh && mesh->entries ? read_mesh_data(mesh) : std::nullopt;
			if (!data)
			{
				return {};
			}

			pose_vertices(asset, *mesh, *data, pose);
			if (source)
			{
				place_vertices(*mesh, *data, *source, physics->scale);
			}

			auto has_plain_glass = false;
			for (auto i = 0u; !physics && i < mesh->entryCount; i++)
			{
				const auto* material = find_material(asset, slot, i);
				has_plain_glass |= material && material::get_glass_kind(material) == material::glass_kind::plain;
			}

			const auto lens = view != sight_view::hip ? find_aimed_lens(asset, slot, *mesh, *data, view) : std::nullopt;
			std::vector<surface_part> parts;
			converted_mesh result{};
			for (auto i = 0u; i < mesh->entryCount; i++)
			{
				auto entry = mesh->entries[i];
				const auto* material = find_material(asset, slot, i, view);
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

				if (lens && material::get_world_list(material) == material::world_list::opaque)
				{
					const auto count = cut_behind_lens(*mesh, entry, *data, *lens);
					ZONETOOL_INFO("XModel \"%s\": %u of %u triangles are behind the lens", model_name.data(), entry.triCount - count, entry.triCount);
					entry.triCount = count;
					if (!count)
					{
						continue;
					}
				}

				if (view == sight_view::thermal && material::is_thermal_screen(material))
				{
					entry.triCount = keep_rear_glass(*mesh, entry, *data);
				}

				if (!hidden_bones.empty())
				{
					const auto split = split_at_bones(i, entry, *data, read_weights(mesh->surface, *data, entry, bone_count), hidden_bones);
					parts.insert(parts.end(), split.begin(), split.end());
					result.materials.insert(result.materials.end(), split.size(), material);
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
			result.surfaces.resize(parts.size());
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

				const auto groups = source ? group_by_bone(source_positions, source_vertices, source_indices, part.tri_count,
					read_weights(mesh->surface, *data, entry, std::max(1u, count_bones(find_skeleton(asset)))), source->bone_map) : std::nullopt;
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
					if (material::has_unused_colors(result.materials[i], siege_parts ? "mcs/" : "mc/"))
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

				auto& surface = result.surfaces[i];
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
					surface.partBits[0] = 0;
					add_used_bones(surface.partBits, std::span(weights).subspan(entry_base_vert), {source_indices, part.tri_count * 3ull});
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

				result.surface_areas.emplace_back(static_cast<float>(part_area));
				result.uv_densities.emplace_back(part_area > 0.0 ? static_cast<float>(part_uv_area / part_area) : 0.0f);

				total_tris += part.tri_count;
			}

			if (std::ranges::any_of(result.materials, material::is_sea))
			{
				place_sea(result, bounds);
			}

			result.are_extra.assign(parts.size(), is_extra(source, physics));
			result.mesh = converted;
			result.area = total_area;
			result.triangle_count = total_tris;
			return result;
		}

		void append_mesh(converted_mesh& target_mesh, converted_mesh& other)
		{
			for (auto& surface : other.surfaces)
			{
				surface.shared = target_mesh.mesh->shared;
				surface.baseVertOffset += static_cast<std::uint32_t>(target_mesh.vertices.size());
				surface.baseIndexOffset += static_cast<std::uint32_t>(target_mesh.indices.size());
			}

			const auto move_all = [](auto& to, auto& from) { to.insert(to.end(), from.begin(), from.end()); };
			move_all(target_mesh.surfaces, other.surfaces);
			move_all(target_mesh.surface_areas, other.surface_areas);
			move_all(target_mesh.are_extra, other.are_extra);
			move_all(target_mesh.materials, other.materials);
			move_all(target_mesh.uv_densities, other.uv_densities);
			move_all(target_mesh.indices, other.indices);
			move_all(target_mesh.positions, other.positions);
			move_all(target_mesh.vertices, other.vertices);
			move_all(target_mesh.weights, other.weights);
			target_mesh.area += other.area;
			target_mesh.triangle_count += other.triangle_count;
		}

		void repeat_mesh(converted_mesh& mesh, const std::uint32_t copies, utils::memory::allocator& allocator) // one bone for each copy
		{
			converted_mesh result{mesh.mesh};
			add_bones(result.mesh->partBits, copies);
			for (auto i = 0u; i < mesh.surfaces.size(); i++)
			{
				const auto& source = mesh.surfaces[i];
				const auto vertices = std::span(mesh.vertices).subspan(source.baseVertOffset, source.vertCount);
				const auto positions = std::span(mesh.positions).subspan(source.baseVertOffset * 3ull, source.vertCount * 3ull);
				const auto indices = std::span(mesh.indices).subspan(source.baseIndexOffset, source.triCount * 3ull);
				const auto max_copies = std::max(0xFFFFu / std::max<std::uint32_t>({source.vertCount, source.triCount, 1u}), 1u);
				for (auto first = 0u; first < copies; first += max_copies)
				{
					const auto count = std::min(max_copies, copies - first);
					auto& surface = result.surfaces.emplace_back(source);
					surface.flags = static_cast<target::XSurfaceFlags>(target::XSURFACE_FLAG_SKINNED | target::XSURFACE_FLAG_STREAMED | target::XSURFACE_FLAG_BLENDED);
					surface.vertListCount = 0;
					surface.vertList = nullptr;
					surface.vertCount = static_cast<std::uint16_t>(source.vertCount * count);
					surface.triCount = static_cast<std::uint16_t>(source.triCount * count);
					surface.baseVertOffset = static_cast<std::uint32_t>(result.vertices.size());
					surface.baseIndexOffset = static_cast<std::uint32_t>(result.indices.size());
					std::ranges::fill(surface.partBits, 0);
					for (auto copy = 0u; copy < count; copy++)
					{
						const auto bone = first + copy;
						surface.partBits[bone / 32] |= static_cast<int>(0x80000000u >> bone % 32);
						XSurfaceWeights weight{};
						weight.weights[0] = 0xFF;
						weight.bones[0] = static_cast<std::uint16_t>(bone);
						result.weights.insert(result.weights.end(), vertices.size(), weight);
						result.vertices.insert(result.vertices.end(), vertices.begin(), vertices.end());
						result.positions.insert(result.positions.end(), positions.begin(), positions.end());
						std::ranges::transform(indices, std::back_inserter(result.indices), [&](const std::uint16_t index) { return static_cast<std::uint16_t>(index + copy * source.vertCount); });
					}

					result.materials.emplace_back(mesh.materials[i]);
					result.are_extra.emplace_back(std::uint8_t{});
					result.surface_areas.emplace_back(mesh.surface_areas[i] * static_cast<float>(count));
					result.uv_densities.emplace_back(mesh.uv_densities[i]);
				}
			}

			result.area = mesh.area * static_cast<float>(copies);
			result.triangle_count = mesh.triangle_count * copies;
			mesh = std::move(result);
		}

		void drop_smallest_surfaces(converted_mesh& mesh) // numSurfs has 8 bits
		{
			constexpr auto max_surfaces = 0xFFu;
			const auto count = mesh.surfaces.size();
			if (count <= max_surfaces)
			{
				return;
			}

			std::vector<std::size_t> order(count);
			std::iota(order.begin(), order.end(), 0);
			std::ranges::stable_sort(order, std::ranges::greater{}, [&](const std::size_t i) { return std::pair(mesh.are_extra[i], mesh.surface_areas[i]); }); // number plate letters
			auto dropped_area = 0.0f;
			std::for_each(order.begin() + max_surfaces, order.end(), [&](const std::size_t i) { dropped_area += mesh.surface_areas[i]; });
			order.resize(max_surfaces);
			std::ranges::sort(order);
			const auto keep = [&](auto& values)
			{
				auto kept = std::remove_reference_t<decltype(values)>{};
				std::ranges::transform(order, std::back_inserter(kept), [&](const std::size_t i) { return values[i]; });
				values = std::move(kept);
			};

			keep(mesh.surfaces);
			keep(mesh.surface_areas);
			keep(mesh.are_extra);
			keep(mesh.materials);
			keep(mesh.uv_densities);
			ZONETOOL_WARNING("XModelMesh \"%s\": the %zu smallest of %zu surfaces are dropped, %g %% of the area", mesh.mesh->name, count - max_surfaces, count, 100.0f * dropped_area / mesh.area);
		}

		void store_mesh(converted_mesh& source, const std::size_t max_resident_size, utils::memory::allocator& allocator)
		{
			auto* converted = source.mesh;
			drop_smallest_surfaces(source);
			converted->numSurfs = static_cast<std::uint8_t>(source.surfaces.size());
			converted->surfs = allocator.allocate_array<target::XSurface>(source.surfaces.size());
			std::ranges::copy(source.surfaces, converted->surfs);
			const auto& [mesh, surfaces, surface_areas, are_extra, materials, uv_densities, indices, positions, vertices, weights, total_area, total_tris] = source;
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
			if (shared_data.size() > max_resident_size)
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
		void set_tag_position(target::XModel& converted, const std::uint32_t child, const DirectX::XMFLOAT3& offset)
		{
			std::memcpy(reinterpret_cast<float*>(converted.tagPositions) + child * 3ull, &offset, sizeof(offset)); // packed, not one per XModelTagPos
		}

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
				const auto parent_bone = *get_parent(skeleton, i);
				const auto& parent = skeleton->baseMat[parent_bone];
				const auto inverse = DirectX::XMQuaternionConjugate(DirectX::XMLoadFloat4(reinterpret_cast<const DirectX::XMFLOAT4*>(parent.quat)));
				DirectX::XMFLOAT4 rotation{};
				DirectX::XMStoreFloat4(&rotation, DirectX::XMQuaternionMultiply(DirectX::XMLoadFloat4(reinterpret_cast<const DirectX::XMFLOAT4*>(bone.quat)), inverse));
				DirectX::XMFLOAT3 offset{bone.trans[0] - parent.trans[0], bone.trans[1] - parent.trans[1], bone.trans[2] - parent.trans[2]};
				DirectX::XMStoreFloat3(&offset, DirectX::XMVector3Rotate(DirectX::XMLoadFloat3(&offset), inverse));

				converted.parentList[child] = static_cast<std::uint8_t>(i - parent_bone);
				set_tag_position(converted, child, offset);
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
				set_tag_position(converted, i, {rest.trans[0], rest.trans[1], rest.trans[2]});
				converted.tagAngles[i] = {pack(rest.quat[0]), pack(rest.quat[1]), pack(rest.quat[2]), pack(rest.quat[3])};
			}
		}
	}

	namespace
	{
		bool is_broken_glass(const XModel* model) // thousands of shards, the vehicles hold their whole panes too
		{
			static std::unordered_map<const XModel*, bool> known;
			const auto [entry, added] = known.try_emplace(model, false);
			if (added)
			{
				entry->second = std::ranges::any_of(xmodel::read_surfaces(model, false), [](const xmodel::model_surface& surface)
				{
					return surface.indices.size() > 2000 * 3 && surface.material && material::get_glass_kind(surface.material) == material::glass_kind::plain
						&& !material::get_average_color(surface.material);
				});
			}

			return entry->second;
		}

		std::optional<std::uint32_t> find_bone(const model_part& part, const std::uint32_t name)
		{
			const auto* skeleton = find_skeleton(part.model);
			const auto count = std::min<std::size_t>(count_bones(skeleton), part.bone_map.size());
			for (auto i = 0u; name && i < count; i++)
			{
				if (skeleton->boneNames[i] == name)
				{
					return part.bone_map[i];
				}
			}

			return {};
		}

		std::vector<std::uint32_t> map_bones(const model_part& part, const attached_model& attachment, const std::map<std::uint32_t, std::uint32_t>& attached_bones) // a bone follows the bone of the same name
		{
			const auto* skeleton = find_skeleton(attachment.model);
			const auto fallback = find_bone(part, static_cast<std::uint32_t>(attachment.tag)).value_or(part.bone_map.empty() ? 0 : part.bone_map.front());
			std::vector map(std::max(1u, count_bones(skeleton)), fallback);
			for (auto i = 0u; i < count_bones(skeleton); i++)
			{
				for (std::optional<std::uint32_t> bone = i; bone; bone = get_parent(skeleton, *bone))
				{
					if (const auto attached = attached_bones.find(skeleton->boneNames[*bone]); attached != attached_bones.end())
					{
						map[i] = attached->second;
						break;
					}

					if (const auto found = attachment.tag ? std::nullopt : find_bone(part, skeleton->boneNames[*bone]))
					{
						map[i] = *found;
						break;
					}
				}
			}

			return map;
		}

		std::vector<std::uint32_t> get_shape(const XModel* model)
		{
			std::vector<std::uint32_t> shape;
			const auto slots = find_lod_slots(model);
			const auto* mesh = slots.empty() ? nullptr : resolve_mesh(model->meshes[slots.front()]);
			for (auto i = 0u; mesh && i < mesh->entryCount; i++)
			{
				shape.push_back(mesh->entries[i].triCount);
			}

			return shape;
		}

		void add_parts(std::vector<model_part>& parts, const model_part& part, const std::vector<attached_model>& extra = {}, const std::map<std::uint32_t, std::uint32_t>& attached_bones = {})
		{
			std::vector<attached_model> attachments;
			for (const auto& list : {find_attachments(part.model), extra})
			{
				for (const auto& candidate : list)
				{
					const auto is_same = [&](const attached_model& known) { return known.tag == candidate.tag && get_shape(known.model) == get_shape(candidate.model); };
					if (std::ranges::none_of(attachments, is_same)) // painted wrecks hold some parts in the default paint too
					{
						attachments.push_back(candidate);
					}
				}
			}

			parts.push_back(part);
			for (const auto& attachment : attachments)
			{
				const auto rotation = DirectX::XMLoadFloat4(&part.rotation);
				model_part child{attachment.model, map_bones(part, attachment, attached_bones)};
				DirectX::XMStoreFloat4(&child.rotation, DirectX::XMQuaternionMultiply(DirectX::XMLoadFloat4(&attachment.rotation), rotation));
				DirectX::XMFLOAT3 offset{attachment.origin[0], attachment.origin[1], attachment.origin[2]};
				DirectX::XMStoreFloat3(&offset, DirectX::XMVector3Rotate(DirectX::XMLoadFloat3(&offset), rotation));
				child.origin = {part.origin[0] + offset.x, part.origin[1] + offset.y, part.origin[2] + offset.z};
				add_parts(parts, child, {}, attached_bones);
			}
		}

		std::vector<model_part> find_parts(const XModel* model, const physical_options& options)
		{
			std::vector<model_part> parts;
			add_parts(parts, {model, options.bone_map}, options.attachments, options.attached_bones);
			if (options.wreck)
			{
				add_parts(parts, {options.wreck, std::vector(std::max(1u, count_bones(find_skeleton(options.wreck))), options.wreck_bone)}, options.wreck_attachments);
			}

			return parts;
		}
	}

	std::vector<model_part> find_parts(const XModel* model)
	{
		return find_parts(model, {});
	}

	std::uint32_t pack_unit(const std::array<float, 3>& v)
	{
		auto packed = 0u;
		for (auto axis = 0; axis < 3; axis++)
		{
			const auto value = static_cast<std::uint32_t>(std::lround(std::clamp((v[axis] + 1.0f) * 0.5f, 0.0f, 1.0f) * 1023.0f));
			packed |= value << (10 * axis);
		}

		return packed;
	}

	std::array<float, 3> unpack_unit(const std::uint32_t packed)
	{
		std::array<float, 3> result{};
		for (auto axis = 0; axis < 3; axis++)
		{
			result[axis] = (packed >> (10 * axis) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
		}

		return result;
	}

	const XModel* find_loaded_model(const XModel* model)
	{
		const auto* loaded = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(model->name)));
		return loaded ? loaded : model;
	}

	const DObjAnimMat* find_tag(const XModel* model, const scr_string_t tag)
	{
		const auto* skeleton = model->skeleton;
		if (skeleton && !skeleton->boneNames)
		{
			skeleton = static_cast<const XSkeleton*>(db_find_asset(ASSET_TYPE_XSKELETON, xhash_name(skeleton->name)));
		}

		for (auto i = 0; skeleton && skeleton->boneNames && skeleton->baseMat && i < static_cast<int>(count_bones(skeleton)); i++)
		{
			if (skeleton->boneNames[i] == tag)
			{
				return &skeleton->baseMat[i];
			}
		}

		return nullptr;
	}

	attached_model attach(const XModel* model, const scr_string_t tag, const DObjAnimMat* rest, const float* origin, const float* angles)
	{
		const auto base = rest ? DirectX::XMLoadFloat4(reinterpret_cast<const DirectX::XMFLOAT4*>(rest->quat)) : DirectX::XMQuaternionIdentity();
		DirectX::XMFLOAT3 offset{};
		DirectX::XMStoreFloat3(&offset, DirectX::XMVector3Rotate(DirectX::XMVectorSet(origin[0], origin[1], origin[2], 0.0f), base));
		attached_model result{model, tag, {offset.x, offset.y, offset.z}};
		DirectX::XMStoreFloat4(&result.rotation, DirectX::XMQuaternionMultiply(placed_models::make_rotation(angles), base));
		for (auto axis = 0; rest && axis < 3; axis++)
		{
			result.origin[axis] += rest->trans[axis];
		}

		return result;
	}

	std::vector<attached_model> find_attachments(const XModel* model)
	{
		std::vector<attached_model> result;
		model = find_loaded_model(model);
		for (auto i = 0; model->attachments && i < model->attachmentCount; i++)
		{
			const auto& attachment = model->attachments[i];
			const auto* child = attachment.model ? find_loaded_model(attachment.model) : nullptr;
			if (!child || is_broken_glass(child))
			{
				continue;
			}

			const auto* tag = attachment.tag ? find_tag(model, attachment.tag) : nullptr;
			if (attachment.tag && !tag)
			{
				ZONETOOL_WARNING("XModel \"%s\" has no tag for attachment %d", xhash_name(model->name).data(), i);
			}

			result.push_back(attach(child, attachment.tag, tag, attachment.origin, attachment.angles));
		}

		return result;
	}

	bone_turns find_turned_bones(const std::span<const XModel* const> models, const std::map<std::string, std::array<float, 3>>& turns)
	{
		std::set<scr_string_t> ids;
		for (const auto* model : models)
		{
			const auto* skeleton = find_skeleton(model);
			for (auto i = 0u; i < count_bones(skeleton) && skeleton->boneNames; i++)
			{
				ids.insert(skeleton->boneNames[i]);
			}
		}

		std::vector<bone_name> bones;
		std::ranges::transform(ids, std::back_inserter(bones), read_bone_name);

		struct turned_bone
		{
			const std::string* name;
			const std::array<float, 3>* angles;
			std::vector<scr_string_t> candidates;
			std::optional<scr_string_t> first;
			std::optional<scr_string_t> last;
		};

		std::vector<turned_bone> turned;
		for (const auto& [name, angles] : turns)
		{
			turned.push_back({&name, &angles, find_name_candidates(bones, name)});
		}

		std::optional<scr_string_t> previous;
		for (auto& bone : turned)
		{
			const auto found = std::ranges::find_if(bone.candidates, [&](const scr_string_t id) { return !previous || id > *previous; });
			bone.first = found == bone.candidates.end() ? std::nullopt : std::optional(*found);
			previous = bone.first ? bone.first : previous;
		}

		previous.reset();
		for (auto& bone : std::views::reverse(turned))
		{
			const auto found = std::find_if(bone.candidates.rbegin(), bone.candidates.rend(), [&](const scr_string_t id) { return !previous || id < *previous; });
			bone.last = found == bone.candidates.rend() ? std::nullopt : std::optional(*found);
			previous = bone.last ? bone.last : previous;
		}

		bone_turns result;
		for (const auto& bone : turned)
		{
			if (bone.first && bone.first == bone.last)
			{
				result.emplace(*bone.first, *bone.angles);
				continue;
			}

			ZONETOOL_WARNING("XModel \"%s\": bone \"%s\" is not posed, %zu bones fit its name", models.empty() ? "" : xhash_name(models.front()->name).data(), bone.name->data(),
				bone.candidates.size());
		}

		return result;
	}

	model_pose make_pose(const XModel* model, const bone_turns& turns)
	{
		const auto* skeleton = find_skeleton(find_loaded_model(model));
		std::vector<bone_turn> posed;
		model_pose pose;
		for (auto i = 0u; i < count_bones(skeleton) && skeleton->boneNames && skeleton->baseMat; i++)
		{
			const auto name = skeleton->boneNames[i];
			const auto rotation = DirectX::XMLoadFloat4(reinterpret_cast<const DirectX::XMFLOAT4*>(skeleton->baseMat[i].quat));
			const auto origin = DirectX::XMLoadFloat3(reinterpret_cast<const DirectX::XMFLOAT3*>(skeleton->baseMat[i].trans));
			const auto parent = get_parent(skeleton, i);
			const auto parent_turn = parent && *parent < i ? posed[*parent] : bone_turn{{0.0f, 0.0f, 0.0f, 1.0f}, {}};
			const auto parent_rotation = DirectX::XMLoadFloat4(&parent_turn.rotation);
			const auto found = turns.find(name);
			const auto own_turn = found != turns.end() ? placed_models::make_rotation(found->second.data()) : DirectX::XMQuaternionIdentity();
			const auto turn = DirectX::XMQuaternionMultiply(DirectX::XMQuaternionMultiply(DirectX::XMQuaternionConjugate(rotation), DirectX::XMQuaternionMultiply(own_turn, rotation)), parent_rotation);
			const auto moved = DirectX::XMVectorAdd(DirectX::XMVector3Rotate(origin, parent_rotation), DirectX::XMLoadFloat3(&parent_turn.origin));
			auto& result = posed.emplace_back();
			DirectX::XMStoreFloat4(&result.rotation, turn);
			DirectX::XMStoreFloat3(&result.origin, DirectX::XMVectorSubtract(moved, DirectX::XMVector3Rotate(origin, turn)));
			if (std::abs(result.rotation.w) < 0.99999f)
			{
				pose.emplace(name, result);
			}
		}

		return pose;
	}

	bool follows_pose(const XModel* model, const model_pose& pose)
	{
		const auto* skeleton = pose.empty() ? nullptr : find_skeleton(model);
		return std::ranges::any_of(std::views::iota(0u, count_bones(skeleton)), [&](const std::uint32_t bone) { return find_turn(skeleton, pose, bone) != nullptr; });
	}

	namespace
	{
		bool is_impostor_slot(const XModel* asset, const std::size_t slot)
		{
			const auto* mesh = resolve_mesh(asset->meshes[slot]);
			auto found = false;
			for (auto i = 0u; mesh && mesh->entries && i < mesh->entryCount; i++)
			{
				const auto* material = mesh->entries[i].triCount ? find_material(asset, slot, i) : nullptr;
				if (material && !material::is_impostor(material))
				{
					return false;
				}

				found |= material != nullptr;
			}

			return found;
		}
	}

	bool for_each_triangle(const XModel* source, const triangle_callback& callback, const model_pose& pose)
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

		const auto drawn = std::ranges::find_if(slots | std::views::reverse, [&](const std::size_t slot) { return !is_impostor_slot(asset, slot); });
		const auto slot = drawn != slots.rend() ? *drawn : slots.back();
		const auto* mesh = resolve_mesh(asset->meshes[slot]);
		auto data = mesh && mesh->entries ? read_mesh_data(mesh) : std::nullopt;
		if (!data)
		{
			return false;
		}

		pose_vertices(asset, *mesh, *data, pose);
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

	namespace
	{
		const XModel* replace_materials(const XModel* asset, const std::function<const Material*(const Material*)>& replace)
		{
			if (!asset || !asset->lodMaterials)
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
					const auto* material = replace(source);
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
	}

	const XModel* apply_overrides(const XModel* asset, const material::override_list overrides)
	{
		return overrides.empty() ? asset : replace_materials(asset, [&](const Material* source) { return material::apply_overrides(source, overrides); });
	}

	const XModel* apply_place_tint(const XModel* asset, const float* origin)
	{
		return replace_materials(asset, [&](const Material* source) { return material::apply_place_tint(source, origin); });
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

	bool has_sea(const XModel* asset)
	{
		const auto slots = asset ? find_lod_slots(asset) : std::vector<std::size_t>{};
		const auto* mesh = slots.empty() ? nullptr : resolve_mesh(asset->meshes[slots.front()]);
		for (auto i = 0u; mesh && i < mesh->entryCount; i++)
		{
			const auto* material = find_material(asset, slots.front(), i);
			if (material && material::is_sea(material))
			{
				return true;
			}
		}

		return false;
	}

	bool is_water(const XModel* asset)
	{
		const auto slots = asset ? find_lod_slots(asset) : std::vector<std::size_t>{};
		const auto* mesh = slots.empty() ? nullptr : resolve_mesh(asset->meshes[slots.front()]);
		auto found = false;
		for (auto i = 0u; mesh && i < mesh->entryCount; i++)
		{
			const auto* material = find_material(asset, slots.front(), i);
			const auto list = material ? material::get_world_list(material) : material::world_list::hidden;
			if (list != material::world_list::water && list != material::world_list::hidden)
			{
				return false;
			}

			found |= list == material::world_list::water;
		}

		return found;
	}

	void scale_collision(target::XModel& model, const float scale, utils::memory::allocator& allocator)
	{
		for (auto i = 0; scale != 1.0f && i < model.numCollSurfs; i++)
		{
			auto& surface = model.collSurfs[i];
			const auto* source = surface.collTris;
			surface.collTris = allocator.allocate_array<target::XModelCollTri>(surface.numCollTris);
			for (auto k = 0; k < surface.numCollTris; k++)
			{
				auto& triangle = surface.collTris[k] = source[k];
				triangle.plane[3] *= scale;
				for (auto axis = 0; axis < 3; axis++)
				{
					triangle.svec[axis] /= scale;
					triangle.tvec[axis] /= scale;
				}
			}

			for (auto axis = 0; axis < 3; axis++)
			{
				surface.mins[axis] *= scale;
				surface.maxs[axis] *= scale;
			}
		}
	}

	void limit_lods(const std::vector<const XModel*>& models)
	{
		const auto limit = utils::flags::get_flag("max_meshes");
		const auto max_meshes = limit ? std::stoul(*limit) : std::numeric_limits<unsigned long>::max();
		const auto count_meshes = [&]
		{
			std::size_t count = 0;
			for (const auto* model : models)
			{
				count += model ? find_lod_slots(model).size() : 0;
			}

			return count;
		};

		lod_step = 1.0f;
		const auto total = count_meshes();
		auto count = total;
		while (count > max_meshes && lod_step > 0.0f)
		{
			lod_step = std::max(0.0f, lod_step - 0.05f);
			count = count_meshes();
		}

		ZONETOOL_INFO("%zu models: %zu of %zu lods kept, step %g", models.size(), count, total, lod_step);
	}

	void set_collision_reader(collision_reader reader)
	{
		read_collision = std::move(reader);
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

		if (skeleton && !has_valid_parents(skeleton))
		{
			throw std::runtime_error(std::format("XModel \"{}\": skeleton \"{}\" has a bone that stands before its parent", xhash_name(asset->name), xhash_name(skeleton->name)));
		}

		return skeleton;
	}

	void check_skeletons(const std::vector<const XModel*>& models)
	{
		std::ranges::for_each(models, [](const XModel* model) { model ? find_skeleton(model) : nullptr; });
	}

	std::uint32_t count_bones(const XSkeleton* skeleton)
	{
		return skeleton ? skeleton->numBones + skeleton->numCosmeticBones : 0;
	}

	std::optional<std::uint32_t> get_parent(const XSkeleton* skeleton, const std::uint32_t bone)
	{
		if (bone < skeleton->numRootBones || bone >= count_bones(skeleton))
		{
			return std::nullopt;
		}

		const std::uint32_t parent = skeleton->parentList[bone - skeleton->numRootBones];
		return bone < skeleton->numBones ? bone - parent : parent;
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

	bool dump_posed(const XModel* asset, const std::string& output_name, const model_pose& pose)
	{
		return dump(asset, output_name, {}, nullptr, nullptr, 0, pose);
	}

	bool dump_repeated(const XModel* asset, const std::string& output_name, const std::uint32_t copies, const float cull_scale)
	{
		return dump(asset, output_name, {}, nullptr, nullptr, 0, {}, false, sight_view::hip, copies, cull_scale);
	}

	bool dump_weapon(const XModel* asset, const std::string& output_name, const sight_view view)
	{
		return dump(asset, output_name, {}, find_skeleton(asset), nullptr, 0, {}, true, view);
	}

	bool dump_physical(const XModel* asset, const std::string& output_name, const physical_options& options)
	{
		return dump(asset, output_name, {}, nullptr, &options);
	}

	bool dump(const XModel* asset, const std::string& output_name, const std::string& material_name, const XSkeleton* skeleton, const physical_options* physics,
		const std::uint32_t siege_parts, const model_pose& pose, const bool is_weapon, const sight_view view, const std::uint32_t copies, const float cull_scale)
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

		const auto bone_count = skeleton ? count_bones(skeleton) : physics ? static_cast<std::uint32_t>(physics->bones.size() + 1) : copies;
		mesh_bounds bounds;
		std::vector<converted_mesh> meshes;
		const auto parts = physics ? find_parts(asset, *physics) : std::vector<model_part>{};
		std::optional<converted_mesh> impostor;
		const auto hidden_bones = is_weapon && bone_count > 1 ? find_hidden_bones(skeleton) : std::vector<bool>{};
		for (const auto slot : find_lod_slots(asset) | std::views::reverse) // BO3 keeps the finest lod last (sub_142358DB0)
		{
			auto mesh = convert_mesh(asset, name, slot, meshes.size(), bounds, copies > 1 ? 1 : bone_count, physics, parts.empty() ? nullptr : parts.data(), siege_parts, pose, hidden_bones, view, allocator);
			if (mesh && meshes.empty() && std::ranges::all_of(mesh->materials, material::is_impostor)) // BO3 has no impostor shader
			{
				impostor = std::move(mesh);
			}
			else if (mesh)
			{
				meshes.emplace_back(std::move(*mesh));
			}
		}

		if (impostor && meshes.empty())
		{
			meshes.emplace_back(std::move(*impostor));
			impostor.reset();
		}

		for (const auto& part : parts | std::views::drop(1))
		{
			const auto slots = find_lod_slots(part.model);
			for (auto i = 0u; !slots.empty() && i < meshes.size(); i++)
			{
				const auto detail = std::min(meshes.size() - 1 - i, slots.size() - 1);
				if (auto mesh = convert_mesh(part.model, name, slots[detail], i, bounds, bone_count, physics, &part, 0, pose, {}, sight_view::hip, allocator))
				{
					append_mesh(meshes[i], *mesh);
				}
			}
		}

		for (auto i = 0u; copies > 1 && i < meshes.size(); i++)
		{
			repeat_mesh(meshes[i], copies, allocator);
		}

		const auto max_resident_size = is_weapon ? 0x1000 : 0xFFFF; // stock size, a static model can trace its drawn mesh
		for (auto i = 0u; i < meshes.size(); i++)
		{
			store_mesh(meshes[i], max_resident_size, allocator);
			if (!i && impostor && impostor->triangle_count) // draw range of the impostor
			{
				meshes[i].mesh->avgRenderTriArea = std::max(meshes[i].mesh->avgRenderTriArea, impostor->area / static_cast<float>(impostor->triangle_count));
			}

			converted->averageTriArea[i] = meshes[i].mesh->avgRenderTriArea;
		}

		if (meshes.empty())
		{
			std::set<std::string> reasons;
			for (auto i = 0u; asset->lodMaterials && asset->lodMaterials[0].materials && i < asset->lodMaterials[0].count; i++)
			{
				const auto* material = asset->lodMaterials[0].materials[i];
				reasons.emplace(!material ? "no material" : material::get_world_list(material) == material::world_list::hidden ? "hidden material" : material::is_lens_distortion(material)
					? "bends the picture behind it" : "material " + xhash_name(material->name));
			}

			std::string text;
			for (const auto& reason : reasons)
			{
				text += ", " + reason;
			}

			ZONETOOL_WARNING("XModel \"%s\" has no drawn mesh: %u lods%s", name.data(), asset->numLods, text.data());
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
			if (is_weapon)
			{
				converted->boneNames[0] = zonetool::SL_GetString(xanim::get_bone_name(skeleton->boneNames[0]).data());
			}
		}
		else if (physics)
		{
			fill_kept_bones(physics->bones, *converted, allocator);
		}
		else if (copies > 1)
		{
			std::vector<kept_bone> bones;
			for (auto i = 1u; i < copies; i++)
			{
				bones.push_back({std::format("tag_copy{}", i), nullptr});
			}

			fill_kept_bones(bones, *converted, allocator);
		}

		converted->numLods = static_cast<std::uint8_t>(meshes.size());
		converted->highestShadowLod = target::XMODEL_LOD_0;
		converted->highestRenderLod = target::XMODEL_LOD_0;
		converted->areaScale = 1.0f;
		converted->cullOutRadius = std::max(asset->cullOutRadius, 1.0f);
		for (auto i = 0; i < 3; i++)
		{
			converted->lodAreaScale[i] = 1.0f;
			converted->lodCullScale[i] = cull_scale * std::max(asset->cullOutRadius * asset->cullOutRadiusScaleBias[i], 1.0f) / converted->cullOutRadius; // both games hide at the product, at least 1 (T9 cs 780f14d444f43c6f)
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
				const auto is_screen = view == sight_view::thermal && material::is_thermal_screen(mesh.materials[i]);
				reference->info.name = allocator.duplicate_string(!material_name.empty() ? material_name : siege_parts ? material::dump_siege(mesh.materials[i])
					: is_screen ? material::dump_thermal_screen(mesh.materials[i]) : material::dump(mesh.materials[i]));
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
		converted->flags = is_weapon ? 0x4600000 : copies > 1 ? 0x14000000 : skeleton ? 0x4000000 : siege_parts ? 0x14200000 : material_name.empty() ? 0x4200000 : 0x200004; // stock weapons, stock posed static models, stock animated props, stock siege models, stock sky models
		if (!material_name.empty())
		{
			ZONETOOL_INFO("XModel \"%s\": %zu lods, radius %g, mins %g %g %g, maxs %g %g %g", name.data(), meshes.size(), bounds.radius, bounds.mins[0],
				bounds.mins[1], bounds.mins[2], bounds.maxs[0], bounds.maxs[1], bounds.maxs[2]);
		}
		add_bones(converted->combinedPartBits, bone_count);
		if (physics)
		{
			if (!physics->preset.empty())
			{
				converted->physPreset = allocator.allocate<target::PhysPreset>();
				converted->physPreset->name = allocator.duplicate_string(physics->preset);
			}

			model_physics::add_collision(*converted, parts, physics->scale, allocator);
			if (read_collision && !converted->numCollSurfs)
			{
				read_collision(*converted, asset, allocator);
				scale_collision(*converted, physics->scale, allocator);
			}
		}
		else if (!skeleton && material_name.empty())
		{
			read_collision ? read_collision(*converted, asset, allocator) : model_physics::add_static_collision(*converted, asset, allocator);
		}

		write_asset(target::ASSET_TYPE_XMODEL, converted, name);
		converted_models.emplace(name);
		return true;
	}
}
