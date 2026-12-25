#include <std_include.hpp>
#include "surfaces.hpp"

namespace zonetool::t7::converter::h1::xmodel::surfaces
{
	namespace
	{
		namespace source = zonetool::iw7;

		struct vertex_blend
		{
			const source::XBlendInfo* data;
			std::uint32_t bone_count;
		};

		struct surface_bones
		{
			std::vector<vertex_blend> blends;
			std::vector<int> rigid;
		};

		std::uint32_t rotate_packed(const std::uint32_t packed, const cast::quat_t& rotation)
		{
			cast::vec3_t direction{};
			for (auto axis = 0; axis < 3; axis++)
			{
				direction.v[axis] = static_cast<float>((packed >> (axis * 10)) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
			}

			direction = bone_rig::normalize(bone_rig::to_world({rotation, {}}, direction));
			auto result = packed & 0xC0000000;
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto value = std::clamp((direction.v[axis] + 1.0f) * 0.5f, 0.0f, 1.0f);
				result |= static_cast<std::uint32_t>(std::lround(value * 1023.0f)) << (axis * 10);
			}

			return result;
		}

		surface_bones get_bones(const source::XSurface& surface)
		{
			surface_bones bones;
			const auto* blend = surface.blendVerts;
			for (auto level = 0u; blend && level < std::size(surface.blendVertCounts); level++)
			{
				for (auto i = 0; i < surface.blendVertCounts[level]; i++)
				{
					bones.blends.push_back({blend, level + 1});
					blend += (level + 1) * 2;
				}
			}

			for (const auto& list : std::span(surface.rigidVertLists, surface.rigidVertListCount))
			{
				bones.rigid.insert(bones.rigid.end(), list.vertCount, list.boneOffsetIndex);
			}

			if ((!bones.blends.empty() && bones.blends.size() != surface.vertCount) || (!bones.rigid.empty() && bones.rigid.size() != surface.vertCount))
			{
				throw std::runtime_error("a surface has vertices without a bone");
			}

			if (bones.blends.empty() && bones.rigid.empty())
			{
				bones.rigid.resize(surface.vertCount);
			}

			return bones;
		}

		template <typename F>
		void for_each_bone(const surface_bones& bones, const std::uint32_t vertex, F&& callback)
		{
			if (bones.blends.empty())
			{
				callback(bones.rigid[vertex]);
				return;
			}

			const auto& [data, bone_count] = bones.blends[vertex];
			callback(data[0]);
			for (auto i = 1u; i < bone_count; i++)
			{
				if (data[i * 2])
				{
					callback(data[i * 2 - 1]);
				}
			}
		}

		int find_piece(const surface_bones& bones, const source::Face& face, const std::set<int>& split_bones)
		{
			auto piece = -1;
			for (const auto vertex : {face.v1, face.v2, face.v3})
			{
				for_each_bone(bones, vertex, [&](const int bone)
				{
					piece = piece < 0 && split_bones.contains(bone) ? bone : piece;
				});
			}

			return piece;
		}

		void copy_blends(const surface_bones& bones, const std::vector<std::uint32_t>& vertices, source::XSurface& surface, utils::memory::allocator& allocator)
		{
			std::ranges::fill(surface.blendVertCounts, static_cast<unsigned short>(0));
			std::vector<source::XBlendInfo> blends;
			for (const auto vertex : vertices)
			{
				const auto& [data, bone_count] = bones.blends[vertex];
				surface.blendVertCounts[bone_count - 1]++;
				blends.insert(blends.end(), data, data + bone_count * 2);
			}

			surface.blendVertSize = static_cast<unsigned int>(blends.size() * sizeof(source::XBlendInfo));
			surface.blendVerts = allocator.allocate_array<source::XBlendInfo>(blends.size());
			std::ranges::copy(blends, surface.blendVerts);
		}

		int find_single_bone(const surface_bones& bones, const source::Face& face)
		{
			auto single = -1;
			for (const auto vertex : {face.v1, face.v2, face.v3})
			{
				for_each_bone(bones, vertex, [&](const int bone)
				{
					single = single == -1 || single == bone ? bone : -2;
				});
			}

			return single;
		}

		void copy_rigid_lists(const surface_bones& bones, const std::vector<std::uint32_t>& vertices, source::XSurface& surface, utils::memory::allocator& allocator)
		{
			std::vector<source::XRigidVertList> lists;
			for (const auto vertex : vertices)
			{
				const auto bone = static_cast<unsigned short>(bones.rigid[vertex]);
				if (lists.empty() || lists.back().boneOffsetIndex != bone)
				{
					lists.push_back({.boneOffsetIndex = bone});
				}

				lists.back().vertCount++;
			}

			auto first_vertex = 0;
			auto triangle = 0;
			for (auto& list : lists)
			{
				const auto end = first_vertex + list.vertCount;
				list.triOffset = static_cast<unsigned short>(triangle);
				for (; triangle < surface.triCount && surface.triIndices[triangle].v1 < end; triangle++)
				{
					list.triCount++;
				}

				first_vertex = end;
			}

			surface.rigidVertListCount = static_cast<unsigned char>(lists.size());
			surface.rigidVertLists = allocator.allocate_array<source::XRigidVertList>(lists.size());
			std::ranges::copy(lists, surface.rigidVertLists);
		}

		source::XSurface copy_triangles(const source::XSurface& surface, const surface_bones& bones, const std::vector<source::Face>& faces, utils::memory::allocator& allocator)
		{
			std::vector<bool> is_used(surface.vertCount);
			for (const auto& face : faces)
			{
				is_used[face.v1] = is_used[face.v2] = is_used[face.v3] = true;
			}

			std::vector<std::uint32_t> vertices;
			std::vector<unsigned short> new_indices(surface.vertCount);
			for (auto i = 0u; i < surface.vertCount; i++)
			{
				if (is_used[i])
				{
					new_indices[i] = static_cast<unsigned short>(vertices.size());
					vertices.emplace_back(i);
				}
			}

			auto result = surface;
			result.vertCount = static_cast<unsigned short>(vertices.size());
			result.triCount = static_cast<unsigned short>(faces.size());
			result.verts0.packedVerts0 = allocator.allocate_array<source::GfxPackedVertex>(vertices.size());
			result.triIndices = allocator.allocate_array<source::Face>(faces.size());
			std::ranges::fill(result.partBits, 0);
			for (auto i = 0u; i < vertices.size(); i++)
			{
				result.verts0.packedVerts0[i] = surface.verts0.packedVerts0[vertices[i]];
				for_each_bone(bones, vertices[i], [&](const int bone)
				{
					result.partBits[bone / 32] |= static_cast<int>(0x80000000u >> (bone % 32));
				});
			}

			for (auto i = 0u; i < faces.size(); i++)
			{
				result.triIndices[i] = {new_indices[faces[i].v1], new_indices[faces[i].v2], new_indices[faces[i].v3]};
			}

			if (!bones.blends.empty())
			{
				copy_blends(bones, vertices, result, allocator);
			}

			if (!bones.rigid.empty())
			{
				copy_rigid_lists(bones, vertices, result, allocator);
			}

			return result;
		}
	}

	void move(source::XModelSurfs* surfs, const bone_rig::transform& place)
	{
		for (auto& surface : std::span(surfs->surfs, surfs->numsurfs))
		{
			for (auto& vertex : std::span(surface.verts0.packedVerts0, surface.vertCount))
			{
				const auto position = bone_rig::to_world(place, {vertex.xyz[0], vertex.xyz[1], vertex.xyz[2]});
				std::ranges::copy(position.v, vertex.xyz);
				vertex.normal.packed = rotate_packed(vertex.normal.packed, place.rotation);
				vertex.tangent.packed = rotate_packed(vertex.tangent.packed, place.rotation);
			}
		}
	}

	void add_part_bit(source::XSurface& surface, const std::vector<int>& bones, const int added)
	{
		const auto get_bit = [](const int bone) { return static_cast<int>(0x80000000u >> (bone % 32)); };
		if (std::ranges::any_of(bones, [&](const int bone) { return surface.partBits[bone / 32] & get_bit(bone); }))
		{
			surface.partBits[added / 32] |= get_bit(added);
		}
	}

	void make_rigid(source::XSurface& surface, utils::memory::allocator& allocator)
	{
		const auto bones = get_bones(surface);
		if (bones.blends.empty())
		{
			return;
		}

		std::map<int, std::vector<source::Face>> faces;
		for (const auto& face : std::span(surface.triIndices, surface.triCount))
		{
			faces[find_single_bone(bones, face)].emplace_back(face);
		}

		if (faces.empty() || faces.begin()->first < 0 || faces.size() > std::numeric_limits<unsigned char>::max())
		{
			return;
		}

		std::vector<source::GfxPackedVertex> vertices;
		std::vector<source::Face> triangles;
		std::vector<source::XRigidVertList> lists;
		for (const auto& [bone, bone_faces] : faces)
		{
			std::map<unsigned short, unsigned short> new_indices;
			auto& list = lists.emplace_back();
			list.boneOffsetIndex = static_cast<unsigned short>(bone);
			list.triOffset = static_cast<unsigned short>(triangles.size());
			list.triCount = static_cast<unsigned short>(bone_faces.size());
			const auto add = [&](const unsigned short vertex)
			{
				const auto [entry, is_new] = new_indices.try_emplace(vertex, static_cast<unsigned short>(vertices.size()));
				if (is_new)
				{
					vertices.emplace_back(surface.verts0.packedVerts0[vertex]);
				}

				return entry->second;
			};

			for (const auto& face : bone_faces)
			{
				const auto v1 = add(face.v1), v2 = add(face.v2), v3 = add(face.v3);
				triangles.push_back({v1, v2, v3});
			}

			list.vertCount = static_cast<unsigned short>(new_indices.size());
		}

		surface.flags &= ~source::SURF_FLAG_SKINNED;
		surface.vertCount = static_cast<unsigned short>(vertices.size());
		surface.verts0.packedVerts0 = allocator.allocate_array<source::GfxPackedVertex>(vertices.size());
		std::ranges::copy(vertices, surface.verts0.packedVerts0);
		surface.triIndices = allocator.allocate_array<source::Face>(triangles.size());
		std::ranges::copy(triangles, surface.triIndices);
		surface.rigidVertListCount = static_cast<unsigned char>(lists.size());
		surface.rigidVertLists = allocator.allocate_array<source::XRigidVertList>(lists.size());
		std::ranges::copy(lists, surface.rigidVertLists);
		std::ranges::fill(surface.blendVertCounts, static_cast<unsigned short>(0));
		surface.blendVertSize = 0;
		surface.blendVerts = nullptr;
	}

	std::vector<surface_piece> split(const source::XModelSurfs* surfs, const std::set<int>& bones, utils::memory::allocator& allocator)
	{
		std::vector<surface_piece> pieces;
		for (auto i = 0u; i < surfs->numsurfs; i++)
		{
			const auto& surface = surfs->surfs[i];
			const auto surface_bones = get_bones(surface);
			std::map<int, std::vector<source::Face>> faces;
			for (const auto& face : std::span(surface.triIndices, surface.triCount))
			{
				faces[find_piece(surface_bones, face, bones)].emplace_back(face);
			}

			if (faces.size() < 2)
			{
				pieces.push_back({surface, i});
				continue;
			}

			for (const auto& piece_faces : faces | std::views::values)
			{
				pieces.push_back({copy_triangles(surface, surface_bones, piece_faces, allocator), i});
			}
		}

		return pieces;
	}
}
