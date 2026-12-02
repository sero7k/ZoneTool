#include <std_include.hpp>

#include "../include.hpp"
#include "xanim.hpp"

namespace zonetool::iw8::converter::iw9::xanim
{
	namespace
	{
		namespace target = zonetool::iw9;

		unsigned int hash_bone_name(const char* name)
		{
			auto hash = 0x811C9DC5u;
			for (; *name; name++)
			{
				hash ^= static_cast<std::uint8_t>(std::tolower(static_cast<unsigned char>(*name)));
				hash *= 0x1000193u;
			}

			return hash;
		}

		unsigned int* convert_names(const scr_string_t* names, const std::size_t count, utils::memory::allocator& allocator)
		{
			if (!names || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<unsigned int>(count);
			for (auto i = 0u; i < count; i++)
			{
				result[i] = hash_bone_name(SL_ConvertToString(names[i]));
			}

			return result;
		}

		template <typename T>
		T* copy_array(const T* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, count * sizeof(T));
			return result;
		}

		void convert_part_data(const XAnimParts* asset, std::vector<std::uint8_t>& bytes, std::vector<std::uint16_t>& shorts)
		{
			auto data_byte = reinterpret_cast<const std::uint8_t*>(asset->dataByte);
			auto data_short = reinterpret_cast<const std::uint16_t*>(asset->dataShort);

			const auto copy_shorts = [&](const std::size_t count)
			{
				shorts.insert(shorts.end(), data_short, data_short + count);
				data_short += count;
			};

			const auto copy_frame_table = [&]()
			{
				const auto size = *data_short;
				copy_shorts(1);

				if (asset->numframes >= 256)
				{
					copy_shorts(size < 0x40 ? size + 1 : ((size - 1) >> 8) + 2);
				}
				else
				{
					bytes.insert(bytes.end(), data_byte, data_byte + size + 1);
					data_byte += size + 1;
				}
			};

			const auto bone_count = asset->boneCount;
			for (auto i = 0; i < bone_count[PART_TYPE_HALF_QUAT] + bone_count[PART_TYPE_FULL_QUAT]; i++)
			{
				copy_frame_table();
			}

			copy_shorts(bone_count[PART_TYPE_HALF_QUAT_NO_SIZE] * 2 + bone_count[PART_TYPE_FULL_QUAT_NO_SIZE] * 4);

			for (auto i = 0; i < bone_count[PART_TYPE_SMALL_TRANS] + bone_count[PART_TYPE_TRANS]; i++)
			{
				shorts.push_back(*data_byte++); // bone index (0x3ED6890)
				copy_frame_table();
			}

			for (auto i = 0; i < bone_count[PART_TYPE_TRANS_NO_SIZE] + bone_count[PART_TYPE_NO_TRANS]; i++)
			{
				shorts.push_back(*data_byte++);
			}

			const auto bytes_read = static_cast<std::size_t>(data_byte - reinterpret_cast<const std::uint8_t*>(asset->dataByte));
			const auto shorts_read = static_cast<std::size_t>(data_short - reinterpret_cast<const std::uint16_t*>(asset->dataShort));
			if (bytes_read != asset->dataByteCount || shorts_read != asset->dataShortCount)
			{
				ZONETOOL_WARNING("Anim \"%s\" part data does not match its bone counts (%zu of %u bytes, %zu of %u shorts)",
					asset->name, bytes_read, asset->dataByteCount, shorts_read, asset->dataShortCount);
			}
		}

		unsigned int append_stream_data(std::vector<std::uint8_t>& stream, const void* data, const std::size_t size)
		{
			if (!data || !size)
			{
				return 0xFFFFFFFF;
			}

			stream.resize((stream.size() + 15) & ~15ull);
			const auto offset = static_cast<unsigned int>(stream.size());
			const auto bytes = static_cast<const std::uint8_t*>(data);
			stream.insert(stream.end(), bytes, bytes + size);
			return offset;
		}

		void convert_data(const XAnimParts* asset, target::XAnimParts* result, utils::memory::allocator& allocator)
		{
			std::vector<std::uint8_t> bytes;
			std::vector<std::uint16_t> shorts;
			convert_part_data(asset, bytes, shorts);

			result->dataByteCount = static_cast<unsigned int>(bytes.size());
			result->dataShortCount = static_cast<unsigned short>(shorts.size());
			result->dataIntCount = asset->dataIntCount;
			result->randomDataByteCount = asset->randomDataByteCount;
			result->randomDataShortCount = asset->randomDataShortCount;

			if (asset->randomDataIntCount)
			{
				ZONETOOL_WARNING("Anim \"%s\" drops %u random data ints", asset->name, asset->randomDataIntCount);
			}

			auto& data = result->data;
			data.streamCount = 1;
			data.randomDataShortOffsets = allocator.allocate_array<unsigned int>(data.streamCount);
			data.randomDataByteOffsets = allocator.allocate_array<unsigned int>(data.streamCount);

			std::vector<std::uint8_t> stream;
			data.dataByteOffset = append_stream_data(stream, bytes.data(), bytes.size());
			data.dataShortOffset = append_stream_data(stream, shorts.data(), shorts.size() * sizeof(std::uint16_t));
			data.dataIntOffset = append_stream_data(stream, asset->dataInt, asset->dataIntCount * sizeof(int));
			data.randomDataByteOffsets[0] = append_stream_data(stream, asset->randomDataByte, asset->randomDataByteCount);
			data.randomDataShortOffsets[0] = append_stream_data(stream, asset->randomDataShort, asset->randomDataShortCount * sizeof(short));
			stream.resize(((stream.size() + 15) & ~15ull) + 16);

			data.unknown20 = 0xFFFFFFFF;
			data.flags = 0x14; // TODO: resident stream 0 (0x3ED54DA, 0x3ED5636)
			data.streamSize = static_cast<unsigned int>(stream.size());
			data.streams = allocator.allocate_array<target::XAnimDataStream>(data.streamCount);
			data.streams[0].data = copy_array(stream.data(), stream.size(), allocator);
			data.streams[0].size = data.streamSize;
		}
	}

	target::XAnimParts* convert(XAnimParts* asset, utils::memory::allocator& allocator)
	{
		static_assert(sizeof(target::XAnimDeltaPart) == sizeof(XAnimDeltaPart));
		static_assert(sizeof(target::XAnimPartTrans) == sizeof(XAnimPartTrans));
		static_assert(sizeof(target::XAnimDeltaPartQuat2) == sizeof(XAnimDeltaPartQuat2));
		static_assert(sizeof(target::XAnimDeltaPartQuat) == sizeof(XAnimDeltaPartQuat));

		const auto result = allocator.allocate<target::XAnimParts>();
		result->name = target::xhash_named(asset->name);
		result->debugName = asset->name;
		result->names = convert_names(asset->names, asset->boneCount[PART_TYPE_ALL], allocator);
		result->indices.data = asset->indices.data;
		result->deltaPart = reinterpret_cast<target::XAnimDeltaPart*>(asset->deltaPart);
		result->indexCount = asset->indexCount;
		result->framerate = asset->framerate;
		result->frequency = asset->frequency;
		result->numframes = asset->numframes;
		result->flags = asset->flags;
		result->notifyCount = asset->notifyCount;
		result->assetType = asset->assetType;
		result->ikType = asset->ikType;
		result->fingerPoseType = asset->fingerPoseType;
		result->blendShapeWeightCount = asset->blendShapeWeightCount;
		result->blendShapeWeightNames = convert_names(asset->blendShapeWeightNames, asset->blendShapeWeightCount, allocator);
		result->blendShapeWeights = asset->blendShapeWeights;

		for (auto i = 0; i < 10; i++)
		{
			result->boneCount[i] = asset->boneCount[i];
		}

		if (asset->notify)
		{
			result->notify = allocator.allocate_array<target::XAnimPartsNotify>(asset->notifyCount);
			for (auto i = 0u; i < asset->notifyCount; i++)
			{
				result->notify[i].name = asset->notify[i].name;
				result->notify[i].time = asset->notify[i].time;
			}
		}

		convert_data(asset, result, allocator);
		return result;
	}

	void dump(XAnimParts* asset)
	{
		utils::memory::allocator allocator;
		target::xanim_parts::dump(convert(asset, allocator));
		add_csv_row(target::type_to_string(target::ASSET_TYPE_XANIMPARTS), asset->name);
	}
}
