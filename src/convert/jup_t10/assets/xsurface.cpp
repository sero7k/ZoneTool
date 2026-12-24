#include <std_include.hpp>

#include "../include.hpp"
#include "xsurface.hpp"

#include <formats/xpak.hpp>
#include <jup/xpak.hpp>
#include <utils/io.hpp>

namespace zonetool::jup::converter::t10::xsurface
{
	namespace
	{
		namespace target = zonetool::t10;

		std::optional<std::string> read_shared_data(const XModelSurfs* asset)
		{
			const auto shared = asset->shared;
			if (!shared || !shared->dataSize)
			{
				return {};
			}

			if (shared->flags & XSURFACE_SHARED_STREAMED)
			{
				auto data = xpak::read(asset->streamKey);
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

		void align(std::string& data, const std::size_t alignment)
		{
			data.resize((data.size() + alignment - 1) & ~(alignment - 1));
		}

		unsigned int index_bits(const unsigned int vert_count)
		{
			return std::max(1u, static_cast<unsigned int>(std::bit_width(vert_count - 1)));
		}

		class bit_reader
		{
		public:
			bit_reader(const std::string& data, const std::size_t offset)
				: data_(data), bit_(offset * 8)
			{
			}

			std::optional<unsigned int> read(const unsigned int width)
			{
				if (this->bit_ + width > this->data_.size() * 8)
				{
					return {};
				}

				auto value = 0u;
				for (auto b = 0u; b < width; b++, this->bit_++)
				{
					if (static_cast<unsigned char>(this->data_[this->bit_ / 8]) & (1u << (this->bit_ % 8)))
					{
						value |= 1u << b;
					}
				}

				return value;
			}

		private:
			const std::string& data_;
			std::size_t bit_;
		};

		class bit_writer
		{
		public:
			void write(const unsigned int value, const unsigned int width)
			{
				for (auto b = 0u; b < width; b++, this->bit_++)
				{
					if (this->bit_ / 8 >= this->bytes_.size())
					{
						this->bytes_.push_back('\0');
					}

					if (value & (1u << b))
					{
						this->bytes_[this->bit_ / 8] |= static_cast<char>(1 << (this->bit_ % 8));
					}
				}
			}

			std::string finish()
			{
				this->bytes_.resize((this->bytes_.size() + 3) & ~std::size_t(3));
				return std::move(this->bytes_);
			}

		private:
			std::string bytes_;
			std::size_t bit_{};
		};

		int delta(const triangle& tri, const unsigned int corner)
		{
			return static_cast<int>(tri[corner]) - static_cast<int>(tri[0]);
		}

		triangle rotate_to_smallest_delta(const triangle& tri)
		{
			auto best = tri;
			auto best_delta = std::numeric_limits<int>::max();
			for (auto r = 0u; r < 3; r++)
			{
				const triangle rotated{tri[r], tri[(r + 1) % 3], tri[(r + 2) % 3]};
				const auto largest = std::max(std::abs(delta(rotated, 1)), std::abs(delta(rotated, 2)));
				if (largest < best_delta)
				{
					best = rotated;
					best_delta = largest;
				}
			}

			return best;
		}
	}

	std::optional<std::vector<triangle>> unpack_cluster(const std::string& data, const std::size_t offset, const unsigned int vert_count,
		const unsigned int tri_count)
	{
		const auto width = index_bits(vert_count);
		bit_reader reader(data, offset);

		std::vector<triangle> triangles(tri_count);
		for (auto& tri : triangles)
		{
			for (auto& index : tri)
			{
				const auto value = reader.read(width);
				if (!value || *value >= vert_count)
				{
					return {};
				}
				index = *value;
			}
		}

		return triangles;
	}

	std::string pack_cluster(std::vector<triangle> triangles, const unsigned int vert_count, unsigned int& delta_bits)
	{
		auto largest = 0;
		for (auto& tri : triangles)
		{
			tri = rotate_to_smallest_delta(tri);
			largest = std::max({largest, std::abs(delta(tri, 1)), std::abs(delta(tri, 2))});
		}

		const auto width = index_bits(vert_count);
		delta_bits = static_cast<unsigned int>(std::bit_width(static_cast<unsigned int>(largest))) + 1;

		bit_writer writer;
		if (delta_bits > width)
		{
			delta_bits = 16;
			for (const auto& tri : triangles)
			{
				for (const auto index : tri)
				{
					writer.write(index, width);
				}
			}

			return writer.finish();
		}

		const auto sign = 1u << (delta_bits - 1);
		for (const auto& tri : triangles)
		{
			writer.write(tri[0], width);
			for (auto corner = 1u; corner < 3; corner++)
			{
				const auto value = delta(tri, corner);
				writer.write(value < 0 ? sign | static_cast<unsigned int>(-value) : static_cast<unsigned int>(value), delta_bits);
			}
		}

		return writer.finish();
	}

	namespace
	{
		namespace target = zonetool::t10;

		unsigned short convert_flags(const unsigned short flags)
		{
			auto result = static_cast<unsigned short>(flags & ~SURF_FLAG_MAYHEM_SELFVIS);
			if (flags & SURF_FLAG_MAYHEM_SELFVIS)
			{
				result |= target::SURF_FLAG_UNKNOWN400;
			}
			return result;
		}

		void convert_head(const XSurface& surface, target::XSurface* result)
		{
			result->flags = convert_flags(surface.flags);
			result->vertCount = static_cast<unsigned short>(surface.vertCount);
			result->triCount = surface.triCount;
			result->triClusterCount = surface.triClusterCount;
			result->unknownC = surface.unknown10;
			result->rigidVertListCount = surface.rigidVertListCount;
			result->unknown10 = surface.unknown14;
			result->unknownVertCount = surface.unknownVertCount;
			result->unknownTriCount = surface.unknownTriCount;
			result->unknownTriClusterCount = surface.unknown6;
			result->hash = surface.hash;
			std::memcpy(result->blendVertCounts, surface.blendVertCounts, sizeof(result->blendVertCounts));
			result->blendVertSize = surface.blendVertSize;
			result->unknown38 = surface.unknown38;
			result->xyzScale = surface.xyzScale;
			result->sharedXyzDataOffset = surface.sharedXyzDataOffset;
			result->sharedTexCoordDataOffset = surface.sharedTexCoordDataOffset;
			result->sharedTangentFrameDataOffset = surface.sharedTangentFrameDataOffset;
			result->sharedVertListDataOffset = surface.sharedVertListDataOffset;
			result->unknown58 = surface.unknown58;
			result->sharedColorDataOffset = surface.sharedColorDataOffset;
			result->sharedSelfVisibilityDataOffset = surface.sharedSelfVisibilityDataOffset;
			result->unknown64 = surface.unknown64;
			result->sharedLmapCoordsDataOffset = surface.sharedLmapCoordsDataOffset;
			result->unknown6C = surface.unknown6C;
			result->unknown70 = surface.unknown70;
			result->unknown74 = surface.unknown74;
			std::memcpy(&result->partBits, &surface.partBits, sizeof(result->partBits));
			std::memcpy(&result->surfBounds, &surface.surfBounds, sizeof(result->surfBounds));
		}

		target::XSurfaceRigidVertList* convert_rigid_vert_lists(const XSurface& surface, utils::memory::allocator& allocator)
		{
			if (!surface.rigidVertLists || !surface.rigidVertListCount)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::XSurfaceRigidVertList>(surface.rigidVertListCount);
			auto vert_offset = 0u;
			for (auto i = 0u; i < surface.rigidVertListCount; i++)
			{
				const auto& list = surface.rigidVertLists[i];
				result[i].boneIndexOffset = list.boneIndexOffset;
				result[i].vertOffset = static_cast<unsigned short>(vert_offset);
				result[i].vertCount = list.vertCount;
				result[i].triOffset = list.triOffset;
				result[i].triCount = list.triCount;
				result[i].triClusterOffset = list.triClusterOffset;
				result[i].triClusterCount = list.triClusterCount;
				vert_offset += list.vertCount;
			}

			return result;
		}

		bool convert_surface(const std::string& name, const XSurface& surface, std::string& data, target::XSurface* result,
			utils::memory::allocator& allocator)
		{
			if (surface.subdivLevelCount || surface.unknownC8)
			{
				ZONETOOL_ERROR("xmodelsurfs \"%s\": subdivision and unknownC8 surfaces have no T10 conversion", name.data());
				return false;
			}

			const auto clusters = data_at<XSurfaceTriCluster>(data, surface.sharedTriClusterDataOffset, surface.triClusterCount);
			if (!clusters)
			{
				ZONETOOL_ERROR("xmodelsurfs \"%s\": a surface has no cluster data", name.data());
				return false;
			}

			std::vector<target::XSurfaceTriCluster> converted_clusters(surface.triClusterCount);
			std::string packed;
			for (auto i = 0u; i < surface.triClusterCount; i++)
			{
				const auto& cluster = clusters[i];
				const auto triangles = unpack_cluster(data, static_cast<std::size_t>(surface.sharedPackedIndexDataOffset) + cluster.packedIndexOffset,
					cluster.vertCount, cluster.triCount);
				if (!triangles || !cluster.triCount || !cluster.vertCount)
				{
					ZONETOOL_ERROR("xmodelsurfs \"%s\": cluster %u has bad packed indices", name.data(), i);
					return false;
				}

				auto& converted = converted_clusters[i];
				converted.mins = cluster.mins;
				converted.maxs = cluster.maxs;
				converted.triOffset = cluster.triOffset;
				converted.lastTri = cluster.triCount - 1u;
				converted.vertListOffset = cluster.vertListOffset;
				converted.lastVert = cluster.vertCount - 1u;
				converted.packedIndexOffset = static_cast<unsigned int>(packed.size());
				packed += pack_cluster(*triangles, cluster.vertCount, converted.indexDeltaBits);
			}

			convert_head(surface, result);

			align(data, 16);
			result->sharedTriClusterDataOffset = static_cast<unsigned int>(data.size());
			data.append(reinterpret_cast<const char*>(converted_clusters.data()), converted_clusters.size() * sizeof(target::XSurfaceTriCluster));
			align(data, 16);
			result->sharedPackedIndexDataOffset = static_cast<unsigned int>(data.size());
			result->packedIndexDataSize = static_cast<unsigned int>(packed.size());
			data.append(packed);

			result->rigidVertLists = convert_rigid_vert_lists(surface, allocator);
			if (surface.childBounds && surface.rigidVertListCount)
			{
				result->childBounds = allocator.allocate_array<target::XSurfaceChildBounds>(surface.rigidVertListCount);
				std::memcpy(result->childBounds, surface.childBounds, surface.rigidVertListCount * sizeof(target::XSurfaceChildBounds));
			}

			return true;
		}

		target::XSurfaceShared* convert_shared(const XModelSurfs* asset, const std::string& data, utils::memory::allocator& allocator)
		{
			const auto shared = allocator.allocate<target::XSurfaceShared>();
			shared->dataSize = static_cast<unsigned int>(data.size());

			const auto streamed = asset->shared->flags & XSURFACE_SHARED_STREAMED && asset->streamKey && !(asset->streamKey >> 63);
			if (!streamed)
			{
				shared->resident.size = shared->dataSize;
				shared->resident.flags = target::XSURFACE_SHARED_DATA_RESIDENT;
				shared->data.residentData = allocator.allocate_array<char>(data.size());
				std::memcpy(shared->data.residentData, data.data(), data.size());
				return shared;
			}

			const auto key = zonetool::xpak::make_key(data);
			const auto path = filesystem::get_dump_path() + zonetool::xpak::get_entry_name(key);
			if (!utils::io::write_file(path, data))
			{
				ZONETOOL_WARNING("Cannot write \"%s\"", path.data());
			}

			shared->streamKey = key;
			return shared;
		}
	}

	target::XModelSurfs* convert(XModelSurfs* asset, utils::memory::allocator& allocator)
	{
		const auto name = xhash_name(asset->name);
		auto data = read_shared_data(asset);
		if (!data)
		{
			ZONETOOL_ERROR("xmodelsurfs \"%s\": cannot read the vertex data", name.data());
			return nullptr;
		}

		const auto result = allocator.allocate<target::XModelSurfs>();
		result->name.value = asset->name.value;
		result->numsurfs = asset->numsurfs;
		std::memcpy(&result->partBits, &asset->partBits, sizeof(result->partBits));
		result->surfs = allocator.allocate_array<target::XSurface>(asset->numsurfs);

		for (auto i = 0; i < asset->numsurfs; i++)
		{
			if (!convert_surface(name, asset->surfs[i], *data, &result->surfs[i], allocator))
			{
				return nullptr;
			}
		}
		align(*data, 16);

		result->shared = convert_shared(asset, *data, allocator);
		for (auto i = 0; i < asset->numsurfs; i++)
		{
			result->surfs[i].shared = result->shared;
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
