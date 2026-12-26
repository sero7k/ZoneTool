#include <std_include.hpp>

#include "../include.hpp"
#include "xsurface.hpp"

#include <h1/assets/xsurface.hpp>

namespace zonetool::s2::converter::h1::xsurface
{
	namespace
	{
		constexpr std::uint32_t h1_bone_offset_scale = 64;

		std::unordered_set<std::string> dumped_surfs;

		std::optional<vertex_streams> map_vertex_streams(const XSurface* surface, const std::string& data, const std::size_t alignment,
			const bool uv2_after_skin, std::size_t& offset)
		{
			const auto vert_count = static_cast<std::size_t>(surface->vertCount);
			offset = 0;

			const auto take = [&](const std::size_t size) -> const char*
			{
				offset = (offset + alignment - 1) & ~(alignment - 1);
				const auto start = offset;
				offset += size;
				return data.data() + start;
			};

			vertex_streams streams{};
			streams.indices = reinterpret_cast<const std::uint16_t*>(take(surface->triCount * 6ull));
			streams.positions = reinterpret_cast<const float*>(take(vert_count * 12));
			take(vert_count * 4);
			streams.colors = reinterpret_cast<const std::uint32_t*>(take(vert_count * 4));
			streams.tex_coords = reinterpret_cast<const std::uint32_t*>(take(vert_count * 4));
			streams.normals = reinterpret_cast<const std::uint32_t*>(take(vert_count * 4));
			streams.tangents = reinterpret_cast<const std::uint32_t*>(take(vert_count * 4));

			if ((surface->flags & XSURFACE_FLAG_LIGHTMAP_UV) && !uv2_after_skin)
			{
				take(vert_count * 4);
			}

			if (surface->flags & XSURFACE_FLAG_EXTRA_STREAM)
			{
				take(vert_count * 4);
			}

			if (surface->flags & XSURFACE_FLAG_SKINNED)
			{
				streams.skin = reinterpret_cast<const XSurfaceSkinVertex*>(take(vert_count * sizeof(XSurfaceSkinVertex)));
			}

			if ((surface->flags & XSURFACE_FLAG_LIGHTMAP_UV) && uv2_after_skin)
			{
				take(vert_count * 4);
			}

			if (offset > data.size())
			{
				return {};
			}

			return streams;
		}

		bool valid_skin(const XSurface* surface, const vertex_streams& streams)
		{
			if (!streams.skin)
			{
				return true;
			}

			for (auto i = 0; i < surface->vertCount; i++)
			{
				if (streams.skin[i].count < 1 || streams.skin[i].count > 4)
				{
					return false;
				}
			}

			return true;
		}

		std::optional<vertex_streams> map_vertex_streams(const XSurface* surface, const std::string& data)
		{
			std::optional<vertex_streams> fallback;
			for (const auto uv2_after_skin : {false, true})
			{
				for (const auto alignment : {8ull, 4ull})
				{
					std::size_t size{};
					const auto streams = map_vertex_streams(surface, data, alignment, uv2_after_skin, size);
					if (streams && size == data.size() && valid_skin(surface, *streams))
					{
						return streams;
					}

					if (streams && !fallback)
					{
						fallback = streams;
					}
				}
			}

			if (!fallback)
			{
				ZONETOOL_WARNING("vertex streams: flags 0x%X, %u verts, %u tris, %u uv sets do not fit %zu bytes",
					surface->flags, surface->vertCount, surface->triCount, surface->uvSetCount, data.size());
			}

			return fallback;
		}

		std::optional<std::string> read_vertex_data(const XSurfaceShared* shared)
		{
			if (!shared)
			{
				return {};
			}

			if (shared->flags & XSURFACE_SHARED_STREAMED)
			{
				return read_shared_stream(shared);
			}

			if (!shared->data)
			{
				return {};
			}

			return std::string(shared->data, shared->dataSize);
		}

		float binormal_sign(const std::uint32_t tangent)
		{
			return (tangent >> 30) >= 2 ? -1.0f : 1.0f;
		}

		void convert_vertices(const XSurface* surface, const vertex_streams& streams, zonetool::h1::XSurface* new_surface,
			const bool keep_colors, const std::uint32_t forced_color_bits, utils::memory::allocator& allocator)
		{
			const auto use_colors = keep_colors && (surface->flags & XSURFACE_FLAG_VERTCOL_NONE) == 0;
			new_surface->verts0.packedVerts0 = allocator.allocate_array<zonetool::h1::GfxPackedVertex>(surface->vertCount);
			new_surface->unknown0 = allocator.allocate_array<zonetool::h1::UnknownXSurface0>(surface->vertCount);

			for (auto i = 0; i < surface->vertCount; i++)
			{
				auto& vertex = new_surface->verts0.packedVerts0[i];
				std::memcpy(vertex.xyz, &streams.positions[i * 3], sizeof(vertex.xyz));
				vertex.binormalSign = binormal_sign(streams.tangents[i]);
				vertex.color.packed = use_colors ? streams.colors[i] | forced_color_bits : 0xFFFFFFFF;
				vertex.texCoord.packed = streams.tex_coords[i];
				vertex.normal.packed = streams.normals[i];
				vertex.tangent.packed = streams.tangents[i];

				auto& position = new_surface->unknown0[i];
				std::memcpy(position.xyz, vertex.xyz, sizeof(position.xyz));
				position.normal = vertex.normal;
			}
		}

		std::uint32_t find_root(std::vector<std::uint32_t>& parents, std::uint32_t index)
		{
			while (parents[index] != index)
			{
				parents[index] = parents[parents[index]];
				index = parents[index];
			}

			return index;
		}

		std::vector<std::uint32_t> get_vertex_clusters(const zonetool::h1::XSurface* surface, const reactive_parts& parts)
		{
			std::vector<std::uint32_t> clusters(surface->vertCount, 0u);
			if (parts.size() < 2)
			{
				return clusters;
			}

			std::vector<std::uint32_t> parents(surface->vertCount);
			std::iota(parents.begin(), parents.end(), 0u);
			for (auto i = 0; i < surface->triCount; i++)
			{
				const auto& face = surface->triIndices[i];
				const std::uint32_t indices[3]{face.v1, face.v2, face.v3};
				for (auto k = 1; k < 3; k++)
				{
					parents[find_root(parents, indices[k])] = find_root(parents, indices[0]);
				}
			}

			std::unordered_map<std::uint32_t, std::array<float, 3>> sums;
			for (auto i = 0u; i < surface->vertCount; i++)
			{
				auto& sum = sums[find_root(parents, i)];
				sum[0] += surface->verts0.packedVerts0[i].xyz[0];
				sum[1] += surface->verts0.packedVerts0[i].xyz[1];
				sum[2] += 1.0f;
			}

			std::unordered_map<std::uint32_t, std::uint32_t> piece_clusters;
			for (const auto& [root, sum] : sums)
			{
				const auto x = sum[0] / sum[2];
				const auto y = sum[1] / sum[2];
				auto best = 0u;
				auto best_distance = std::numeric_limits<float>::max();
				for (auto p = 0u; p < parts.size(); p++)
				{
					const auto distance = (parts[p][0] - x) * (parts[p][0] - x) + (parts[p][1] - y) * (parts[p][1] - y);
					if (distance < best_distance)
					{
						best = p;
						best_distance = distance;
					}
				}

				piece_clusters[root] = best;
			}

			for (auto i = 0u; i < surface->vertCount; i++)
			{
				clusters[i] = piece_clusters[find_root(parents, i)];
			}

			return clusters;
		}

		void set_reactive_weights(zonetool::h1::XSurface* surface, const reactive_parts& parts)
		{
			const auto max_weight = 0.5f / std::sqrt(static_cast<float>(std::max<std::size_t>(parts.size(), 1)));
			const auto clusters = get_vertex_clusters(surface, parts);

			auto top = 0.0f;
			for (auto i = 0; i < surface->vertCount; i++)
			{
				top = std::max(top, surface->verts0.packedVerts0[i].xyz[2]);
			}

			for (auto i = 0; i < surface->vertCount; i++)
			{
				auto& vertex = surface->verts0.packedVerts0[i];
				const auto height = top > 0.0f ? std::clamp(vertex.xyz[2] / top, 0.0f, 1.0f) : 0.0f;
				vertex.binormalSign = std::copysign(std::max(0.001f, max_weight * height * height), vertex.binormalSign);
				vertex.color.packed = 0xFFFFF0FFu | (clusters[i] << 8); // stock green 0 draws magenta
			}

			surface->flags = static_cast<unsigned short>((surface->flags & ~zonetool::h1::SURF_FLAG_VERTCOL_GREY)
				| zonetool::h1::SURF_FLAG_VERTCOL_NONE | zonetool::h1::SURF_FLAG_REACTIVE_MOTION);
		}

		void generate_blend_verts_table(zonetool::h1::XSurface* surface)
		{
			auto blend_index = 0u;
			auto table_index = 0u;
			for (auto bone_count = 1u; bone_count <= 4; bone_count++)
			{
				for (auto i = 0; i < surface->blendVertCounts[bone_count - 1]; i++)
				{
					auto& entry = surface->blendVertsTable[table_index++];
					const auto* blend = &surface->blendVerts[blend_index];

					entry.b[0] = blend[0] / h1_bone_offset_scale;
					for (auto bone = 1u; bone < bone_count; bone++)
					{
						entry.b[bone] = blend[bone * 2 - 1] / h1_bone_offset_scale;
						entry.b[7 + bone] = blend[bone * 2];
					}

					entry.blendVertCountIndex = static_cast<unsigned short>(bone_count);
					blend_index += bone_count * 2 - 1;
				}
			}
		}

		bool convert_skin(const XSurface* surface, const vertex_streams& streams, zonetool::h1::XSurface* new_surface,
			utils::memory::allocator& allocator)
		{
			std::size_t blend_size = 0;
			for (auto i = 0; i < surface->vertCount; i++)
			{
				const auto count = streams.skin[i].count;
				if (count < 1 || count > 4 || (i && count < streams.skin[i - 1].count))
				{
					ZONETOOL_WARNING("skin vertex %d of %u: %u weights after %u, %u rigid lists", i, surface->vertCount, count,
						i ? streams.skin[i - 1].count : 0u, surface->rigidVertListCount);
					return false;
				}

				new_surface->blendVertCounts[count - 1]++;
				blend_size += count * 2 - 1;
			}

			new_surface->blendVerts = allocator.allocate_array<unsigned short>(blend_size);
			auto* out = new_surface->blendVerts;
			for (auto i = 0; i < surface->vertCount; i++)
			{
				const auto& skin = streams.skin[i];
				*out++ = static_cast<unsigned short>(skin.bones[0] * h1_bone_offset_scale);
				for (auto bone = 1; bone < skin.count; bone++)
				{
					*out++ = static_cast<unsigned short>(skin.bones[bone] * h1_bone_offset_scale);
					*out++ = skin.weights[bone - 1];
				}
			}

			new_surface->blendVertsTable = allocator.allocate_array<zonetool::h1::BlendVertsUnknown>(surface->vertCount);
			generate_blend_verts_table(new_surface);
			return true;
		}

		zonetool::h1::XSurfaceCollisionTree* convert_collision_tree(const XSurfaceCollisionLeaf* tree, utils::memory::allocator& allocator)
		{
			if (!tree)
			{
				return nullptr;
			}

			const auto new_tree = allocator.allocate<zonetool::h1::XSurfaceCollisionTree>();
			std::memcpy(new_tree->trans, tree->trans, sizeof(new_tree->trans));
			std::memcpy(new_tree->scale, tree->scale, sizeof(new_tree->scale));
			new_tree->nodeCount = tree->nodeCount;
			new_tree->nodes = reinterpret_cast<zonetool::h1::XSurfaceCollisionNode*>(tree->nodes);
			new_tree->leafCount = tree->leafCount;
			new_tree->leafs = reinterpret_cast<zonetool::h1::XSurfaceCollisionLeaf*>(tree->leafs);
			return new_tree;
		}

		void convert_rigid_vert_lists(const XSurface* surface, zonetool::h1::XSurface* new_surface, utils::memory::allocator& allocator)
		{
			if (!surface->rigidVertLists || !surface->rigidVertListCount)
			{
				return;
			}

			new_surface->rigidVertListCount = surface->rigidVertListCount;
			new_surface->rigidVertLists = allocator.allocate_array<zonetool::h1::XRigidVertList>(surface->rigidVertListCount);
			for (auto i = 0; i < surface->rigidVertListCount; i++)
			{
				const auto& list = surface->rigidVertLists[i];
				auto& new_list = new_surface->rigidVertLists[i];
				new_list.boneOffset = list.boneOffset;
				new_list.vertCount = list.vertCount;
				new_list.triOffset = list.triOffset;
				new_list.triCount = list.triCount;
				new_list.collisionTree = convert_collision_tree(list.collisionTree, allocator);
			}
		}

		struct sorted_skin
		{
			std::vector<std::uint16_t> new_index;
			std::vector<float> positions;
			std::vector<std::uint32_t> colors;
			std::vector<std::uint32_t> tex_coords;
			std::vector<std::uint32_t> normals;
			std::vector<std::uint32_t> tangents;
			std::vector<XSurfaceSkinVertex> skin;
		};

		void sort_skin_vertices(const XSurface* surface, vertex_streams& streams, sorted_skin& sorted)
		{
			const auto count = static_cast<std::size_t>(surface->vertCount);
			std::vector<std::uint16_t> order(count);
			std::iota(order.begin(), order.end(), static_cast<std::uint16_t>(0));
			std::ranges::stable_sort(order, [&](const std::uint16_t a, const std::uint16_t b)
			{
				return streams.skin[a].count < streams.skin[b].count;
			});

			if (std::ranges::is_sorted(order))
			{
				return;
			}

			sorted.new_index.resize(count);
			sorted.positions.resize(count * 3);
			sorted.colors.resize(count);
			sorted.tex_coords.resize(count);
			sorted.normals.resize(count);
			sorted.tangents.resize(count);
			sorted.skin.resize(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto source = order[i];
				sorted.new_index[source] = static_cast<std::uint16_t>(i);
				std::memcpy(&sorted.positions[i * 3], &streams.positions[source * 3], sizeof(float) * 3);
				sorted.colors[i] = streams.colors[source];
				sorted.tex_coords[i] = streams.tex_coords[source];
				sorted.normals[i] = streams.normals[source];
				sorted.tangents[i] = streams.tangents[source];
				sorted.skin[i] = streams.skin[source];
			}

			streams.positions = sorted.positions.data();
			streams.colors = sorted.colors.data();
			streams.tex_coords = sorted.tex_coords.data();
			streams.normals = sorted.normals.data();
			streams.tangents = sorted.tangents.data();
			streams.skin = sorted.skin.data();
		}

		bool convert_surface(const char* name, const XSurface* surface, const bool keep_colors, const std::uint32_t forced_color_bits,
			const bool reactive, const reactive_parts& parts, zonetool::h1::XSurface* new_surface, utils::memory::allocator& allocator)
		{
			const auto data = read_vertex_data(surface->shared);
			if (!data)
			{
				ZONETOOL_WARNING("XModelSurfs \"%s\" has no vertex data", name);
				return false;
			}

			auto streams = map_vertex_streams(surface, *data);
			if (!streams)
			{
				ZONETOOL_WARNING("XModelSurfs \"%s\" has vertex data with flags 0x%X that does not fit", name, surface->flags);
				return false;
			}

			sorted_skin sorted;
			if (streams->skin && !surface->rigidVertListCount)
			{
				sort_skin_vertices(surface, *streams, sorted);
			}

			const auto vertex_color_flags = zonetool::h1::SURF_FLAG_VERTCOL_GREY | zonetool::h1::SURF_FLAG_VERTCOL_NONE;
			new_surface->flags = (keep_colors ? surface->flags & vertex_color_flags : zonetool::h1::SURF_FLAG_VERTCOL_NONE)
				| (surface->flags & zonetool::h1::SURF_FLAG_SKINNED);
			new_surface->vertCount = surface->vertCount;
			new_surface->triCount = surface->triCount;

			const auto tri_indices = surface->triIndices ? surface->triIndices : streams->indices;
			new_surface->triIndices = allocator.allocate_array<zonetool::h1::Face>(surface->triCount);
			new_surface->triIndices2 = allocator.allocate_array<zonetool::h1::Face>(surface->triCount);
			std::memcpy(new_surface->triIndices, tri_indices, surface->triCount * sizeof(zonetool::h1::Face));
			if (!sorted.new_index.empty())
			{
				auto* indices = reinterpret_cast<std::uint16_t*>(new_surface->triIndices);
				for (auto i = 0u; i < surface->triCount * 3u; i++)
				{
					indices[i] = sorted.new_index[indices[i]];
				}
			}

			std::memcpy(new_surface->triIndices2, new_surface->triIndices, surface->triCount * sizeof(zonetool::h1::Face));

			convert_vertices(surface, *streams, new_surface, keep_colors, forced_color_bits, allocator);
			if (reactive && !streams->skin)
			{
				set_reactive_weights(new_surface, parts);
			}

			convert_rigid_vert_lists(surface, new_surface, allocator);

			if (streams->skin)
			{
				if (!convert_skin(surface, *streams, new_surface, allocator))
				{
					ZONETOOL_WARNING("XModelSurfs \"%s\" has skin data that is not valid", name);
					return false;
				}
			}
			else
			{
				new_surface->blendVertsTable = allocator.allocate_array<zonetool::h1::BlendVertsUnknown>(surface->vertCount);
			}

			std::memcpy(new_surface->partBits, surface->partBits, sizeof(new_surface->partBits));
			return true;
		}

		float distance_to_origin(const std::array<float, 2>& a, const std::array<float, 2>& b)
		{
			const float edge[2]{b[0] - a[0], b[1] - a[1]};
			const auto length = edge[0] * edge[0] + edge[1] * edge[1];
			const auto t = length > 0.0f ? std::clamp(-(a[0] * edge[0] + a[1] * edge[1]) / length, 0.0f, 1.0f) : 0.0f;
			return std::hypot(a[0] + edge[0] * t, a[1] + edge[1] * t);
		}

		bool contains_origin(const std::array<std::array<float, 2>, 3>& points)
		{
			auto positive = 0;
			for (auto i = 0; i < 3; i++)
			{
				const auto& a = points[i];
				const auto& b = points[(i + 1) % 3];
				positive += a[0] * b[1] - a[1] * b[0] > 0.0f ? 1 : 0;
			}

			return positive == 0 || positive == 3;
		}

		// S2 draws the scene in the lens, H1 looks through the model
		void open_tubes(zonetool::h1::XModelSurfs* asset, const aiming_scope& scope)
		{
			constexpr auto eye_distance = 4.0f;

			const auto& lens = asset->surfs[scope.lens];
			std::array mins{FLT_MAX, FLT_MAX, FLT_MAX};
			std::array maxs{-FLT_MAX, -FLT_MAX, -FLT_MAX};
			for (auto i = 0; i < lens.vertCount; i++)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					mins[axis] = std::min(mins[axis], lens.verts0.packedVerts0[i].xyz[axis]);
					maxs[axis] = std::max(maxs[axis], lens.verts0.packedVerts0[i].xyz[axis]);
				}
			}

			const auto radius = (maxs[1] - mins[1] + maxs[2] - mins[2]) * 0.25f;
			for (const auto index : scope.tubes)
			{
				auto& tube = asset->surfs[index];
				auto* faces = reinterpret_cast<std::array<std::uint16_t, 3>*>(tube.triIndices);
				auto removed = 0;
				for (auto i = 0; i < tube.triCount; i++)
				{
					auto in_front = false;
					std::array<std::array<float, 2>, 3> seen{};
					for (auto corner = 0; corner < 3; corner++)
					{
						const auto* position = tube.verts0.packedVerts0[faces[i][corner]].xyz;
						const auto depth = std::max(position[0] - maxs[0], 0.0f);
						const auto scale = eye_distance / (eye_distance + depth);
						in_front |= depth > 0.0f;
						seen[corner] = {(position[1] - (mins[1] + maxs[1]) * 0.5f) * scale, (position[2] - (mins[2] + maxs[2]) * 0.5f) * scale};
					}

					const auto distance = std::min({distance_to_origin(seen[0], seen[1]), distance_to_origin(seen[1], seen[2]), distance_to_origin(seen[2], seen[0])});
					if (in_front && (distance < radius || contains_origin(seen)))
					{
						faces[i] = {faces[i][0], faces[i][0], faces[i][0]};
						removed++;
					}
				}

				std::memcpy(tube.triIndices2, tube.triIndices, tube.triCount * sizeof(zonetool::h1::Face));
				ZONETOOL_INFO("XModelSurfs \"%s\": %d of %d faces of the aiming scope removed behind the lens", asset->name, removed, tube.triCount);
			}
		}
	}

	zonetool::h1::XModelSurfs* convert(const XModelSurfs* asset, const std::unordered_map<int, std::uint32_t>& vertex_color_surfs,
		const std::unordered_set<int>& reactive_surfs, const reactive_parts& parts, unsigned int vertex_lighting_index, const aiming_scope& scope,
		utils::memory::allocator& allocator)
	{
		const auto new_asset = allocator.allocate<zonetool::h1::XModelSurfs>();
		new_asset->name = asset->name;
		new_asset->numsurfs = asset->numsurfs;
		new_asset->surfs = allocator.allocate_array<zonetool::h1::XSurface>(asset->numsurfs);
		std::memcpy(new_asset->partBits, asset->partBits, sizeof(new_asset->partBits));

		for (auto i = 0; i < asset->numsurfs; i++)
		{
			if (!convert_surface(asset->name, &asset->surfs[i], vertex_color_surfs.contains(i), vertex_color_surfs.contains(i) ? vertex_color_surfs.at(i) : 0u,
				reactive_surfs.contains(i), parts, &new_asset->surfs[i], allocator))
			{
				return nullptr;
			}

			new_asset->surfs[i].vertexLightingIndex = vertex_lighting_index;
			vertex_lighting_index += asset->surfs[i].vertCount;
		}

		if (scope.lens >= 0 && !scope.tubes.empty())
		{
			open_tubes(new_asset, scope);
		}

		return new_asset;
	}

	void dump(XModelSurfs* asset, const std::unordered_map<int, std::uint32_t>& vertex_color_surfs, const std::unordered_set<int>& reactive_surfs,
		const reactive_parts& parts, const unsigned int vertex_lighting_index, const aiming_scope& scope)
	{
		utils::memory::allocator allocator;
		if (const auto converted = convert(asset, vertex_color_surfs, reactive_surfs, parts, vertex_lighting_index, scope, allocator))
		{
			zonetool::h1::xsurface::dump(converted);
			dumped_surfs.insert(asset->name);
		}
	}

	bool is_dumped(const std::string& name)
	{
		return dumped_surfs.contains(name);
	}
}
