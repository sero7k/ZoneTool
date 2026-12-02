#include <std_include.hpp>

#include "../include.hpp"
#include "xsurface.hpp"

#include <iw9/xpak.hpp>

namespace zonetool::iw9::converter::jup::xsurface
{
	std::string pack_cluster(const std::vector<unsigned int>& indices, const std::size_t vert_count)
	{
		if (indices.empty())
		{
			return {};
		}

		const auto width = std::max(1, static_cast<int>(std::bit_width(vert_count - 1)));
		std::string bytes((indices.size() * width + 7) / 8, '\0');
		auto bit = 0ull;
		for (const auto index : indices)
		{
			for (auto b = 0; b < width; b++, bit++)
			{
				if (index & (1u << b))
				{
					bytes[bit / 8] |= static_cast<char>(1 << (bit % 8));
				}
			}
		}

		bytes.resize((bytes.size() + 3) & ~std::size_t(3));
		return bytes;
	}

	namespace
	{
		namespace target = zonetool::jup;

		struct packed_indices
		{
			std::vector<unsigned short> vert_list;
			std::vector<target::XSurfaceTriCluster> clusters;
			std::string stream;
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
				std::uint64_t key{};
				std::memcpy(&key, asset->unknown10, sizeof(key));
				auto data = xpak::read(key);
				if (data && data->size() > shared->dataSize)
				{
					data->resize(shared->dataSize);
				}
				return data;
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

		template <typename T, typename S>
		T* copy_array(const S* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(T) == sizeof(S));
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, count * sizeof(T));
			return result;
		}

		unsigned short convert_flags(const unsigned short flags)
		{
			auto result = static_cast<unsigned short>(flags & ~SURF_FLAG_MAYHEM_CUSTOM_CHANNELS);
			if (flags & SURF_FLAG_MAYHEM_CUSTOM_CHANNELS)
			{
				result |= target::SURF_FLAG_MAYHEM_SELFVIS; // TODO: survey only
			}
			return result;
		}

		std::optional<packed_indices> pack_indices(const std::string& name, const Face* faces, const unsigned int tri_count,
			const XSurfaceTriCluster* clusters, const unsigned int cluster_count)
		{
			packed_indices result;
			for (auto i = 0u; i < cluster_count; i++)
			{
				const auto& cluster = clusters[i];
				if (static_cast<unsigned int>(cluster.triOffset) + cluster.triCount > tri_count)
				{
					ZONETOOL_ERROR("xmodelsurfs \"%s\": cluster %u has triangles %u..%u of %u", name.data(), i,
						static_cast<unsigned int>(cluster.triOffset), static_cast<unsigned int>(cluster.triOffset + cluster.triCount), tri_count);
					return {};
				}

				std::vector<unsigned short> local;
				std::vector<unsigned int> indices;
				for (auto t = cluster.triOffset; t < cluster.triOffset + cluster.triCount; t++)
				{
					for (const auto vertex : {faces[t].v1, faces[t].v2, faces[t].v3})
					{
						auto found = std::ranges::find(local, vertex);
						if (found == local.end())
						{
							local.push_back(vertex);
							found = local.end() - 1;
						}
						indices.push_back(static_cast<unsigned int>(found - local.begin()));
					}
				}

				if (local.size() > 0xFF || cluster.triCount > 0xFF)
				{
					ZONETOOL_ERROR("xmodelsurfs \"%s\": cluster %u has %zu vertices and %u triangles", name.data(), i, local.size(),
						static_cast<unsigned int>(cluster.triCount));
					return {};
				}

				target::XSurfaceTriCluster converted{};
				converted.mins = cluster.mins;
				converted.maxs = cluster.maxs;
				std::memcpy(converted.cone, cluster.cone, sizeof(converted.cone));
				converted.vertListOffset = static_cast<unsigned int>(result.vert_list.size());
				converted.triOffset = cluster.triOffset;
				converted.vertCount = static_cast<unsigned char>(local.size());
				converted.triCount = static_cast<unsigned char>(cluster.triCount);
				converted.packedIndexOffset = static_cast<unsigned int>(result.stream.size());
				result.clusters.push_back(converted);

				result.vert_list.insert(result.vert_list.end(), local.begin(), local.end());
				result.stream += pack_cluster(indices, local.size());
			}

			return result;
		}

		void convert_head(const XSurface& surface, target::XSurface* result)
		{
			result->flags = convert_flags(surface.flags);
			result->triCount = surface.triCount;
			result->triClusterCount = surface.triClusterCount;
			result->unknown6 = surface.triClusterCount;
			result->vertCount = surface.unknownVertCount;
			result->rigidVertListCount = surface.rigidVertListCount;
			result->subdivLevelCount = surface.subdivLevelCount;
			result->unknownVertCount = surface.unknownVertCount;
			result->unknownTriCount = surface.unknownTriCount;
			result->hash = surface.hash; // TODO: JUP hash not proven
			std::memcpy(result->blendVertCounts, surface.blendVertCounts, sizeof(result->blendVertCounts));
			result->blendVertSize = surface.blendVertSize;
			result->unknown38 = surface.unknown34;
			result->xyzScale = surface.xyzScale;
			result->sharedXyzDataOffset = surface.sharedXyzDataOffset;
			result->sharedTexCoordDataOffset = surface.sharedTexCoordDataOffset;
			result->sharedTangentFrameDataOffset = surface.sharedTangentFrameDataOffset;
			result->unknown58 = surface.unknown50;
			result->sharedColorDataOffset = surface.sharedColorDataOffset;
			result->sharedSelfVisibilityDataOffset = surface.sharedSelfVisibilityDataOffset;
			result->unknown64 = surface.unknown5C;
			result->sharedLmapCoordsDataOffset = surface.sharedLmapCoordsDataOffset;
			result->unknown6C = surface.unknown64;
			result->unknown70 = surface.unknown68;
			result->unknown74 = surface.unknown6C;
			std::memcpy(&result->partBits, &surface.partBits, sizeof(result->partBits));
			std::memcpy(&result->surfBounds, &surface.surfBounds, sizeof(result->surfBounds));
		}

		bool convert_surface(const XModelSurfs* asset, const XSurface& surface, std::string& data, target::XSurface* result,
			utils::memory::allocator& allocator)
		{
			const auto faces = data_at<Face>(data, surface.sharedIndexDataOffset, surface.triCount);
			const auto clusters = data_at<XSurfaceTriCluster>(data, surface.sharedTriClusterDataOffset, surface.triClusterCount);
			if (!faces || !clusters)
			{
				ZONETOOL_ERROR("xmodelsurfs \"%s\": a surface has no index or cluster data", xhash_name(asset->name).data());
				return false;
			}

			const auto packed = pack_indices(xhash_name(asset->name), faces, surface.triCount, clusters, surface.triClusterCount);
			if (!packed)
			{
				return false;
			}

			convert_head(surface, result);

			align(data, 16);
			result->sharedVertListDataOffset = append(data, packed->vert_list.data(), packed->vert_list.size());
			align(data, 16);
			result->sharedTriClusterDataOffset = append(data, packed->clusters.data(), packed->clusters.size());
			align(data, 16);
			result->sharedPackedIndexDataOffset = append(data, packed->stream.data(), packed->stream.size());
			result->packedIndexDataSize = static_cast<unsigned int>(packed->stream.size());

			result->rigidVertLists = copy_array<target::XSurfaceRigidVertList>(surface.rigidVertLists, surface.rigidVertListCount, allocator);
			result->subdivLevels = copy_array<target::XSurfaceSubdivLevelData>(surface.subdivLevels, surface.subdivLevelCount, allocator);
			result->childBounds = copy_array<target::XSurfaceChildBounds>(surface.childBounds, surface.rigidVertListCount, allocator);
			result->unknownC8 = copy_array<target::XSurfaceUnknownC8>(surface.unknownC8, 1, allocator);
			return true;
		}
	}

	target::XModelSurfs* convert(XModelSurfs* asset, utils::memory::allocator& allocator)
	{
		auto data = read_shared_data(asset);
		if (!data)
		{
			ZONETOOL_ERROR("xmodelsurfs \"%s\": cannot read the vertex data", xhash_name(asset->name).data());
			return nullptr;
		}

		const auto result = allocator.allocate<target::XModelSurfs>();
		result->name.value = asset->name.value;
		result->numsurfs = asset->numsurfs;
		std::memcpy(&result->partBits, &asset->partBits, sizeof(result->partBits));
		result->surfs = allocator.allocate_array<target::XSurface>(asset->numsurfs);

		for (auto i = 0; i < asset->numsurfs; i++)
		{
			if (!convert_surface(asset, asset->surfs[i], *data, &result->surfs[i], allocator))
			{
				return nullptr;
			}
		}
		align(*data, 16);

		const auto shared = allocator.allocate<target::XSurfaceShared>();
		shared->dataSize = static_cast<unsigned int>(data->size());
		shared->flags = target::XSURFACE_SHARED_RESIDENT;
		shared->data.residentData = allocator.allocate_array<char>(data->size());
		std::memcpy(shared->data.residentData, data->data(), data->size());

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
