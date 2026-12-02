#include <std_include.hpp>

#include "../include.hpp"
#include "xsurface.hpp"
#include "material.hpp"

#include <iw8/xpak.hpp>

#include <utils/cryptography.hpp>

namespace zonetool::iw8::converter::iw9::xsurface
{
	namespace
	{
		namespace target = zonetool::iw9;

		struct triangle_range
		{
			unsigned int tri_offset;
			unsigned int tri_count;
		};

		std::optional<std::string> read_shared_data(const XModelSurfs* asset)
		{
			const auto shared = asset->shared;
			if (!shared || !shared->dataSize)
			{
				return {};
			}

			if (shared->flags & XSURFACE_SHARED_STREAMED)
			{
				return xpak::read(asset->xpakEntry.key, shared->dataSize);
			}

			if (!shared->data.residentData)
			{
				return {};
			}

			return std::string(shared->data.residentData, shared->dataSize);
		}

		template <typename T>
		const T* data_at(const std::string& data, const unsigned int offset, const std::size_t count)
		{
			if (offset == 0xFFFFFFFF || offset > data.size() || count * sizeof(T) > data.size() - offset)
			{
				return nullptr;
			}

			return reinterpret_cast<const T*>(data.data() + offset);
		}

		template <typename T>
		unsigned int append(std::string& data, const T* values, const std::size_t count)
		{
			const auto offset = static_cast<unsigned int>(data.size());
			data.append(reinterpret_cast<const char*>(values), count * sizeof(T));
			return offset;
		}

		void align(std::string& data, const std::size_t alignment)
		{
			data.resize((data.size() + alignment - 1) & ~(alignment - 1));
		}

		float get_position_scale(const Bounds& bounds)
		{
			return std::max({ bounds.halfSize[0], bounds.halfSize[1], bounds.halfSize[2] });
		}

		std::array<float, 3> unpack_position(const std::uint64_t packed, const Bounds& bounds)
		{
			const auto scale = get_position_scale(bounds);

			std::array<float, 3> position{};
			for (auto i = 0; i < 3; i++)
			{
				const auto value = static_cast<float>((packed >> (21 * i)) & 0x1FFFFF);
				position[i] = (value / 2097151.0f * 2.0f - 1.0f) * scale + bounds.midPoint[i];
			}

			return position;
		}

		std::uint64_t pack_position(const std::array<float, 3>& position, const Bounds& bounds)
		{
			const auto scale = get_position_scale(bounds);

			std::uint64_t result{};
			for (auto i = 0; i < 3; i++)
			{
				const auto normalized = scale > 0.0f ? (position[i] - bounds.midPoint[i]) / scale : 0.0f;
				const auto value = std::clamp(std::round((normalized + 1.0f) * 0.5f * 2097151.0f), 0.0f, 2097151.0f);
				result |= static_cast<std::uint64_t>(value) << (21 * i);
			}

			return result;
		}

		std::vector<triangle_range> get_triangle_ranges(const XSurface& surface)
		{
			std::vector<triangle_range> ranges;
			if (surface.rigidVertLists && surface.rigidVertListCount)
			{
				for (auto i = 0; i < surface.rigidVertListCount; i++)
				{
					ranges.push_back({ surface.rigidVertLists[i].triOffset, surface.rigidVertLists[i].triCount });
				}
			}
			else
			{
				ranges.push_back({ 0, surface.triCount });
			}

			return ranges;
		}

		target::XSurfaceTriCluster make_tri_cluster(const Face* faces, const std::vector<std::uint64_t>& positions, const Bounds& bounds,
			const unsigned int tri_offset, const unsigned int tri_count)
		{
			std::array<float, 3> mins{ FLT_MAX, FLT_MAX, FLT_MAX };
			std::array<float, 3> maxs{ -FLT_MAX, -FLT_MAX, -FLT_MAX };
			for (auto i = tri_offset; i < tri_offset + tri_count; i++)
			{
				for (const auto index : { faces[i].v1, faces[i].v2, faces[i].v3 })
				{
					if (index >= positions.size())
					{
						continue;
					}

					const auto position = unpack_position(positions[index], bounds);
					for (auto j = 0; j < 3; j++)
					{
						mins[j] = std::min(mins[j], position[j]);
						maxs[j] = std::max(maxs[j], position[j]);
					}
				}
			}

			target::XSurfaceTriCluster result{};
			result.mins = pack_position(mins, bounds);
			result.maxs = pack_position(maxs, bounds);
			const unsigned char cone[12] = { 0x00, 0x02, 0x08, 0xE0, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x7F, 0xFF }; // TODO: most common stock value
			std::memcpy(result.cone, cone, sizeof(result.cone));
			result.triOffset = static_cast<unsigned short>(tri_offset);
			result.triCount = static_cast<unsigned short>(tri_count);
			return result;
		}

		target::XSurfaceChildBounds convert_child_bounds(const Bounds& bounds)
		{
			target::XSurfaceChildBounds result{};
			for (auto i = 0; i < 3; i++)
			{
				result.midPoint[i] = half_float::float_to_half(bounds.midPoint[i]);
				result.halfSize[i] = half_float::float_to_half(bounds.halfSize[i]);
			}

			return result;
		}

		void warn_dropped_data(const XModelSurfs* asset)
		{
			auto skinned = false;
			auto subdiv = false;
			auto dropped_flags = 0;
			for (auto i = 0; i < asset->numsurfs; i++)
			{
				const auto& surface = asset->surfs[i];
				skinned |= surface.blendVertSize || (surface.flags & SURF_FLAG_SKINNED);
				subdiv |= surface.subdiv || surface.subdivLevelCount || (surface.flags & SURF_FLAG_SUBDIV);
				dropped_flags |= surface.flags & (SURF_FLAG_REACTIVE_MOTION | SURF_FLAG_TENSION | SURF_FLAG_SELF_VISIBILITY |
					SURF_FLAG_SECONDUV | SURF_FLAG_MAYHEM_CUSTOM_CHANNELS | SURF_FLAG_MAYHEM_SELFVIS);
			}

			if (skinned)
			{
				ZONETOOL_WARNING("xmodelsurfs \"%s\": skinning data is not converted", asset->name);
			}

			if (subdiv)
			{
				ZONETOOL_WARNING("xmodelsurfs \"%s\": subdivision data is not converted", asset->name);
			}

			if (dropped_flags)
			{
				ZONETOOL_WARNING("xmodelsurfs \"%s\": surface flags 0x%X are not converted", asset->name, dropped_flags);
			}
		}

		void convert_rigid_lists(const XSurface& surface, const std::vector<std::size_t>& cluster_offsets, const std::size_t cluster_count,
			target::XSurface* result, utils::memory::allocator& allocator)
		{
			if (!surface.rigidVertLists || !surface.rigidVertListCount)
			{
				return;
			}

			result->rigidVertListCount = surface.rigidVertListCount;
			result->rigidVertLists = allocator.allocate_array<target::XSurfaceRigidVertList>(surface.rigidVertListCount);
			result->childBounds = allocator.allocate_array<target::XSurfaceChildBounds>(surface.rigidVertListCount);

			for (auto i = 0; i < surface.rigidVertListCount; i++)
			{
				const auto& list = surface.rigidVertLists[i];
				const auto next_offset = i + 1 < surface.rigidVertListCount ? cluster_offsets[i + 1] : cluster_count;

				auto& new_list = result->rigidVertLists[i];
				new_list.boneIndexOffset = list.boneIndexOffset;
				new_list.vertCount = list.vertCount;
				new_list.triOffset = list.triOffset;
				new_list.triCount = list.triCount;
				new_list.triClusterOffset = static_cast<unsigned short>(cluster_offsets[i]);
				new_list.triClusterCount = static_cast<unsigned short>(next_offset - cluster_offsets[i]);

				result->childBounds[i] = convert_child_bounds(surface.childBounds ? surface.childBounds[i] : surface.surfBounds);
			}
		}

		bool write_streams(const XModelSurfs* asset, const XSurface& surface, const std::string& source, target::XSurface* result,
			std::string& data, utils::memory::allocator& allocator)
		{
			const auto faces = data_at<Face>(source, surface.sharedIndexDataOffset, surface.triCount);
			const auto verts = data_at<GfxPackedVertex>(source, surface.sharedVertDataOffset, surface.vertCount);
			if (!faces || !verts)
			{
				ZONETOOL_ERROR("xmodelsurfs \"%s\": a surface has no vertex or index data", asset->name);
				return false;
			}

			const auto start = data.size();
			result->sharedIndexDataOffset = append(data, faces, surface.triCount);
			align(data, 4);

			std::vector<std::uint64_t> positions(surface.vertCount);
			std::vector<std::uint32_t> tex_coords(surface.vertCount);
			std::vector<std::uint32_t> tangent_frames(surface.vertCount);
			for (auto i = 0; i < surface.vertCount; i++)
			{
				positions[i] = verts[i].xyz;
				tex_coords[i] = verts[i].texCoord;
				tangent_frames[i] = verts[i].tangentFrame;
			}

			result->sharedXyzDataOffset = append(data, positions.data(), positions.size());
			result->sharedTexCoordDataOffset = append(data, tex_coords.data(), tex_coords.size());
			result->sharedTangentFrameDataOffset = append(data, tangent_frames.data(), tangent_frames.size());

			std::vector<target::XSurfaceTriCluster> clusters;
			std::vector<std::size_t> cluster_offsets;
			for (const auto& range : get_triangle_ranges(surface))
			{
				cluster_offsets.push_back(clusters.size());
				for (auto offset = 0u; offset < range.tri_count; offset += 64)
				{
					const auto count = std::min(64u, range.tri_count - offset);
					clusters.push_back(make_tri_cluster(faces, positions, surface.surfBounds, range.tri_offset + offset, count));
				}
			}

			convert_rigid_lists(surface, cluster_offsets, clusters.size(), result, allocator);

			result->triClusterCount = static_cast<unsigned short>(clusters.size());
			result->unknown8 = result->triClusterCount;
			result->sharedTriClusterDataOffset = append(data, clusters.data(), clusters.size());

			const auto colors = data_at<std::uint32_t>(source, surface.sharedColorDataOffset, surface.vertCount);
			if ((surface.flags & SURF_FLAG_VERTCOL) && colors)
			{
				result->flags |= target::SURF_FLAG_VERTCOL;
				auto rgb_white = true;
				auto alpha_varies = false;
				const auto first_alpha = colors[0] >> 24;
				for (auto i = 0; i < surface.vertCount; i++)
				{
					if ((colors[i] & 0x00FFFFFFu) != 0x00FFFFFFu)
					{
						rgb_white = false;
						break;
					}
					if ((colors[i] >> 24) != first_alpha)
					{
						alpha_varies = true;
					}
				}

				if (rgb_white && (alpha_varies || first_alpha != 0xFFu))
				{
					std::vector<std::uint32_t> converted_colors(surface.vertCount);
					for (auto i = 0; i < surface.vertCount; i++)
					{
						converted_colors[i] = (colors[i] & 0xFFFFFF00u) | (colors[i] >> 24);
					}
					result->sharedColorDataOffset = append(data, converted_colors.data(), converted_colors.size());
				}
				else
				{
					result->sharedColorDataOffset = append(data, colors, surface.vertCount);
				}
			}

			if ((surface.flags & SURF_FLAG_LIGHTMAP_COORDS) && surface.lmapCoords)
			{
				result->flags |= target::SURF_FLAG_LIGHTMAP_COORDS;
				result->sharedLmapCoordsDataOffset = append(data, surface.lmapCoords, surface.vertCount);
			}

			result->hash = utils::cryptography::crc32::compute(reinterpret_cast<const std::uint8_t*>(data.data() + start), data.size() - start);
			align(data, 16);
			return true;
		}

		bool convert_surface(const XModelSurfs* asset, const XSurface& surface, const std::string& source, target::XSurface* result,
			std::string& data, utils::memory::allocator& allocator)
		{
			result->vertCount = surface.vertCount;
			result->triCount = surface.triCount;
			result->unknownVertCount = surface.vertCount;
			result->unknownTriCount = surface.triCount;
			result->xyzScale = -1.0f;
			result->sharedXyzDataOffset = 0xFFFFFFFF;
			result->sharedTexCoordDataOffset = 0xFFFFFFFF;
			result->sharedTangentFrameDataOffset = 0xFFFFFFFF;
			result->sharedIndexDataOffset = 0xFFFFFFFF;
			result->sharedTriClusterDataOffset = 0xFFFFFFFF;
			result->unknown50 = 0xFFFFFFFF;
			result->sharedColorDataOffset = 0xFFFFFFFF;
			result->sharedSelfVisibilityDataOffset = 0xFFFFFFFF;
			result->unknown5C = 0xFFFFFFFF;
			result->sharedLmapCoordsDataOffset = 0xFFFFFFFF;
			result->unknown64 = 0xFFFFFFFF;
			result->unknown68 = 0xFFFFFFFF;
			std::memcpy(&result->partBits, &surface.partBits, sizeof(result->partBits));
			std::memcpy(&result->surfBounds, &surface.surfBounds, sizeof(result->surfBounds));
			return write_streams(asset, surface, source, result, data, allocator);
		}
	}

	target::XModelSurfs* reference(const XModelSurfs* asset, utils::memory::allocator& allocator)
	{
		if (!asset)
		{
			return nullptr;
		}

		const auto result = allocator.allocate<target::XModelSurfs>();
		result->name = material::name(asset->name);
		return result;
	}

	target::XModelSurfs* convert(const XModelSurfs* asset, utils::memory::allocator& allocator)
	{
		const auto source = read_shared_data(asset);
		if (!source)
		{
			ZONETOOL_ERROR("xmodelsurfs \"%s\": cannot read the vertex data", asset->name);
			return nullptr;
		}

		warn_dropped_data(asset);

		const auto result = allocator.allocate<target::XModelSurfs>();
		result->name = material::name(asset->name);
		result->numsurfs = asset->numsurfs;
		std::memcpy(&result->partBits, &asset->partBits, sizeof(result->partBits));
		result->surfs = allocator.allocate_array<target::XSurface>(asset->numsurfs);

		std::string data;
		for (auto i = 0; i < asset->numsurfs; i++)
		{
			if (!convert_surface(asset, asset->surfs[i], *source, &result->surfs[i], data, allocator))
			{
				return nullptr;
			}
		}

		const auto shared = allocator.allocate<target::XSurfaceShared>();
		shared->dataSize = static_cast<unsigned int>(data.size());
		shared->flags = target::XSURFACE_SHARED_RESIDENT;
		shared->data.residentData = allocator.allocate_array<char>(data.size());
		std::memcpy(shared->data.residentData, data.data(), data.size());

		result->shared = shared;
		for (auto i = 0; i < asset->numsurfs; i++)
		{
			result->surfs[i].shared = shared;
		}

		return result;
	}

	void dump(XModelSurfs* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		if (!converted)
		{
			return;
		}

		target::xmodel_surfs::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_XMODEL_SURFS), target::xhash_name(converted->name));
	}
}
