#include <std_include.hpp>
#include "streamed_data.hpp"
#include "xsurface.hpp"

namespace zonetool::t10::converter::sat::xsurface
{
	namespace
	{
		constexpr auto no_offset = 0xFFFFFFFFu;

		bool is_resident(const XSurfaceShared& shared)
		{
			return shared.resident.flags & XSURFACE_SHARED_DATA_RESIDENT;
		}

		std::optional<std::string> read_shared(const XSurfaceShared& shared)
		{
			if (is_resident(shared))
			{
				return std::string(shared.data.residentData, shared.resident.size);
			}

			return streamed_data::read(shared.streamKey);
		}

		void align(std::string& data)
		{
			data.resize((data.size() + 15) & ~static_cast<std::size_t>(15));
		}

		void add_stream(std::map<unsigned int, unsigned int>& streams, const unsigned int offset, const unsigned int size)
		{
			if (offset != no_offset)
			{
				auto& stream = streams[offset];
				stream = std::max(stream, size);
			}
		}

		shared_streams get_streams(const XModelSurfs& asset)
		{
			shared_streams streams;
			for (auto i = 0u; i < asset.numsurfs; i++)
			{
				const auto& surface = asset.surfs[i];
				streams.list_starts.emplace(surface.sharedVertListDataOffset);
				add_stream(streams.sizes, surface.sharedVertListDataOffset, no_offset);
				add_stream(streams.sizes, surface.sharedXyzDataOffset, surface.vertCount * 8u);
				add_stream(streams.sizes, surface.sharedTexCoordDataOffset, surface.vertCount * 4u);
				add_stream(streams.sizes, surface.sharedTangentFrameDataOffset, surface.vertCount * 4u);
				add_stream(streams.sizes, surface.sharedTriClusterDataOffset, surface.triClusterCount * 32u);
				add_stream(streams.sizes, surface.sharedPackedIndexDataOffset, surface.packedIndexDataSize);
				add_stream(streams.sizes, surface.sharedColorDataOffset, surface.vertCount * 4u);
				add_stream(streams.sizes, surface.sharedSelfVisibilityDataOffset, surface.vertCount * 4u);
				add_stream(streams.sizes, surface.unknown64, surface.vertCount * 4u);
				add_stream(streams.sizes, surface.unknown6C, no_offset);
				add_stream(streams.sizes, surface.unknown70, no_offset);
				add_stream(streams.second_sizes, surface.unknown58, surface.vertCount * 4u);
				add_stream(streams.second_sizes, surface.sharedLmapCoordsDataOffset, surface.vertCount * 4u);
			}

			return streams;
		}

		std::vector<unsigned int> get_boundaries(const shared_streams& streams, const std::size_t data_size)
		{
			std::set<unsigned int> boundaries{static_cast<unsigned int>(data_size)};
			for (const auto& stream : streams.sizes)
			{
				boundaries.emplace(stream.first);
			}

			for (const auto& stream : streams.second_sizes)
			{
				boundaries.emplace(stream.first);
			}

			return {boundaries.begin(), boundaries.end()};
		}

		shared_split split_shared(const XModelSurfs& asset, const shared_streams& streams, const std::string& data)
		{
			shared_split split;
			std::uint64_t used_end{};
			const auto boundaries = get_boundaries(streams, data.size());
			for (std::size_t i = 0; i + 1 < boundaries.size(); i++)
			{
				const auto offset = boundaries[i];
				const auto next = boundaries[i + 1];
				if (const auto stream = streams.sizes.find(offset); stream != streams.sizes.end())
				{
					used_end = std::max(used_end, stream->second == no_offset ? next : static_cast<std::uint64_t>(offset) + stream->second);
				}

				if (streams.list_starts.contains(offset))
				{
					align(split.data);
				}

				split.offsets[offset] = static_cast<unsigned int>(split.data.size());
				if (used_end > offset)
				{
					split.data.append(data, offset, std::min<std::uint64_t>(next, used_end) - offset);
				}
			}

			for (auto i = 0u; i < asset.numsurfs; i++)
			{
				for (const auto offset : {asset.surfs[i].unknown58, asset.surfs[i].sharedLmapCoordsDataOffset})
				{
					if (offset != no_offset && split.second_offsets.try_emplace(offset, static_cast<unsigned int>(split.second_data.size())).second)
					{
						split.second_data.append(data, offset, streams.second_sizes.at(offset));
					}
				}
			}

			align(split.data);
			align(split.second_data);
			return split;
		}

		target::XSurfaceShared* convert_shared(const XSurfaceShared& source, const std::string& data, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate<target::XSurfaceShared>();
			result->dataSize = static_cast<unsigned int>(data.size());
			copy_field(result->unknown14, source.unknown14);
			if (is_resident(source))
			{
				result->resident.size = result->dataSize;
				copy_field(result->resident.flags, source.resident.flags);
				result->data.residentData = allocator.allocate_array<char>(data.size());
				std::ranges::copy(data, result->data.residentData);
			}
			else
			{
				result->streamKey = streamed_data::dump(data);
			}

			return result;
		}

		void convert_surface(const XSurface& source, target::XSurface& result)
		{
			result.flags = source.flags;
			result.vertCount = source.vertCount;
			result.triCount = source.triCount;
			result.triClusterCount = source.triClusterCount;
			result.packedIndexDataSize = source.packedIndexDataSize;
			result.rigidVertListCount = source.rigidVertListCount;
			result.subdivLevelCount = source.subdivLevelCount;
			result.unknownE = source.unknownC;
			result.unknown10 = source.unknown10;
			result.unknownVertCount = source.unknownVertCount;
			result.unknownTriCount = source.unknownTriCount;
			result.unknownTriClusterCount = source.unknownTriClusterCount;
			result.hash = source.hash;
			copy_field(result.blendVertCounts, source.blendVertCounts);
			result.blendVertSize = source.blendVertSize;
			result.unknown38 = source.unknown38;
			result.xyzScale = source.xyzScale;
			result.sharedXyzDataOffset = source.sharedXyzDataOffset;
			result.sharedTexCoordDataOffset = source.sharedTexCoordDataOffset;
			result.sharedTangentFrameDataOffset = source.sharedTangentFrameDataOffset;
			result.sharedVertListDataOffset = source.sharedVertListDataOffset;
			result.sharedTriClusterDataOffset = source.sharedTriClusterDataOffset;
			result.sharedPackedIndexDataOffset = source.sharedPackedIndexDataOffset;
			result.unknown58 = source.unknown58;
			result.sharedColorDataOffset = source.sharedColorDataOffset;
			result.sharedSelfVisibilityDataOffset = source.sharedSelfVisibilityDataOffset;
			result.unknown64 = source.unknown64;
			result.sharedLmapCoordsDataOffset = source.sharedLmapCoordsDataOffset;
			result.sharedBlendVertsDataOffset = source.unknown6C;
			result.unknown7C = source.unknown70;
			result.rigidVertLists = same_layout<target::XSurfaceRigidVertList>(source.rigidVertLists);
			result.subdivLevels = same_layout<target::XSurfaceSubdivLevelData>(source.subdivLevels);
			copy_field(result.partBits, source.partBits);
			copy_field(result.surfBounds, source.surfBounds);
			result.childBounds = same_layout<target::XSurfaceChildBounds>(source.childBounds);
			result.unknownE0 = source.unknownD8;
		}

		void move_offset(unsigned int& offset, const std::map<unsigned int, unsigned int>& offsets)
		{
			if (offset != no_offset)
			{
				offset = offsets.at(offset);
			}
		}

		void move_offsets(target::XSurface& surface, const shared_split& split)
		{
			for (auto* offset : {&surface.sharedXyzDataOffset, &surface.sharedTexCoordDataOffset, &surface.sharedTangentFrameDataOffset,
				&surface.sharedVertListDataOffset, &surface.sharedTriClusterDataOffset, &surface.sharedPackedIndexDataOffset,
				&surface.sharedColorDataOffset, &surface.sharedSelfVisibilityDataOffset, &surface.unknown64, &surface.sharedBlendVertsDataOffset,
				&surface.unknown7C})
			{
				move_offset(*offset, split.offsets);
			}

			move_offset(surface.unknown58, split.second_offsets);
			move_offset(surface.sharedLmapCoordsDataOffset, split.second_offsets);
		}

		bool convert_data(const XModelSurfs& asset, target::XModelSurfs& result, utils::memory::allocator& allocator)
		{
			const auto streams = get_streams(asset);
			if (streams.second_sizes.empty())
			{
				result.shared = same_layout<target::XSurfaceShared>(asset.shared);
				for (auto i = 0u; i < asset.numsurfs; i++)
				{
					result.surfs[i].shared = result.shared;
				}

				return !asset.shared || is_resident(*asset.shared) || streamed_data::dump_entry(asset.shared->streamKey);
			}

			const auto data = read_shared(*asset.shared);
			if (!data)
			{
				return false;
			}

			const auto split = split_shared(asset, streams, *data);
			result.shared = convert_shared(*asset.shared, split.data, allocator);
			result.sharedLmap = convert_shared(*asset.shared, split.second_data, allocator);
			for (auto i = 0u; i < asset.numsurfs; i++)
			{
				auto& surface = result.surfs[i];
				move_offsets(surface, split);
				surface.shared = result.shared;
				surface.sharedLmap = surface.unknown58 != no_offset || surface.sharedLmapCoordsDataOffset != no_offset ? result.sharedLmap : nullptr;
			}

			return true;
		}
	}

	void dump(XModelSurfs* asset)
	{
		utils::memory::allocator allocator;
		target::XModelSurfs result{};
		copy_field(result.name, asset->name);
		result.numsurfs = asset->numsurfs;
		copy_field(result.unknown22, asset->unknown1A);
		copy_field(result.partBits, asset->partBits);
		copy_field(result.unknown44, asset->unknown3C);
		result.surfs = convert_array<target::XSurface>(asset->surfs, asset->numsurfs, allocator, convert_surface);

		const auto name = xhash_name(asset->name);
		if (std::any_of(asset->surfs, asset->surfs + asset->numsurfs, [](const XSurface& surface) { return surface.unknownC8 != nullptr; }))
		{
			ZONETOOL_WARNING("Model surfaces \"%s\": BO7 has no unknownC8 surface data", name.data());
		}

		if (!convert_data(*asset, result, allocator))
		{
			ZONETOOL_WARNING("Model surfaces \"%s\": the streamed data is not on disk", name.data());
			return;
		}

		dump_target<target::xmodel_surfs>(target::ASSET_TYPE_XMODEL_SURFS, &result);
	}
}
