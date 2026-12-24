#include <std_include.hpp>
#include "fx.hpp"
#include "xanim.hpp"

#include <DirectXPackedVector.h>

namespace zonetool::t9::converter::t7::xanim
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto max_byte_frame = 255u;

		using quaternion = std::array<float, 4>;

		template <typename T>
		class data_stream
		{
		public:
			data_stream(const T* values, const std::size_t count)
				: values_(values, values ? count : 0)
			{
			}

			std::span<const T> take(const std::size_t count)
			{
				if (count > this->values_.size() - this->position_)
				{
					throw std::runtime_error("the track data is too short");
				}

				this->position_ += count;
				return this->values_.subspan(this->position_ - count, count);
			}

		private:
			std::span<const T> values_;
			std::size_t position_{};
		};

		struct source_streams
		{
			data_stream<std::uint8_t> bytes;
			data_stream<std::uint16_t> shorts;
			data_stream<std::uint32_t> ints;
			data_stream<std::uint16_t> frame_shorts;
			data_stream<std::uint8_t> frame_bytes;
		};

		struct target_streams
		{
			std::vector<std::uint8_t> bytes;
			std::vector<std::int16_t> shorts;
			std::vector<std::int32_t> ints;
			std::vector<std::int16_t> frame_shorts;
			std::vector<std::uint8_t> frame_bytes;
		};

		struct frame_table
		{
			std::vector<std::uint8_t> frames;
			std::vector<std::uint32_t> keys;
			std::size_t source_count;
		};

		quaternion unpack_quat2(const std::uint32_t value)
		{
			const auto z = std::bit_cast<float>(value & ~0x40000000u);
			const auto w = std::sqrt(std::max(0.0f, 1.0f - z * z));
			return {0.0f, 0.0f, z, (value & 0x40000000u) ? -w : w};
		}

		quaternion unpack_quat(const std::uint64_t value)
		{
			const auto component = [value](const int shift)
			{
				const auto bits = static_cast<std::int32_t>((value >> shift) & 0xFFFFF);
				return static_cast<float>(bits >= 0x80000 ? bits - 0x100000 : bits) / 0x80000 * std::numbers::sqrt2_v<float> * 0.5f;
			};

			const auto largest = static_cast<std::uint32_t>(value & 3);
			quaternion stored{}; // x w z y
			stored[(largest + 1) & 3] = component(42);
			stored[(largest + 2) & 3] = component(22);
			stored[(largest + 3) & 3] = component(2);
			const auto rest = 1.0f - stored[0] * stored[0] - stored[1] * stored[1] - stored[2] * stored[2] - stored[3] * stored[3];
			stored[largest] = std::sqrt(std::max(0.0f, rest)) * ((value >> 63) ? -1.0f : 1.0f);
			return {stored[0], stored[3], stored[2], stored[1]};
		}

		void write_half(std::vector<std::int16_t>& out, const float value)
		{
			out.push_back(static_cast<std::int16_t>(DirectX::PackedVector::XMConvertFloatToHalf(value)));
		}

		void write_quat2(std::vector<std::int16_t>& out, const std::span<const std::uint16_t> data)
		{
			const auto quat = unpack_quat2(data[0] | data[1] << 16);
			write_half(out, quat[2]);
			write_half(out, quat[3]);
		}

		void write_quat(std::vector<std::int16_t>& out, const std::span<const std::uint16_t> data)
		{
			std::uint64_t value{};
			std::memcpy(&value, data.data(), sizeof(value));
			for (const auto component : unpack_quat(value))
			{
				write_half(out, component);
			}
		}

		frame_table read_frames(source_streams& in, const std::uint32_t frame_count)
		{
			const auto count = in.shorts.take(1)[0] + 1u;
			std::vector<std::uint32_t> source_frames;
			if (frame_count <= max_byte_frame)
			{
				const auto frames = in.bytes.take(count);
				source_frames.assign(frames.begin(), frames.end());
			}
			else
			{
				const auto frames = in.shorts.take(count);
				source_frames.assign(frames.begin(), frames.end());
			}

			frame_table table{};
			table.source_count = count;
			for (auto i = 0u; i < count; i++)
			{
				const auto frame = frame_count <= max_byte_frame ? source_frames[i] : (source_frames[i] * max_byte_frame + frame_count / 2) / frame_count;
				if (!table.frames.empty() && table.frames.back() == frame)
				{
					table.keys.back() = frame ? i : 0;
					continue;
				}

				table.frames.push_back(static_cast<std::uint8_t>(frame));
				table.keys.push_back(i);
			}

			return table;
		}

		void write_frames(target_streams& out, const frame_table& table)
		{
			out.shorts.push_back(static_cast<std::int16_t>(table.frames.size() - 1));
			out.bytes.insert(out.bytes.end(), table.frames.begin(), table.frames.end());
		}

		void convert_rotations(source_streams& in, target_streams& out, const std::uint32_t frame_count, const std::uint32_t bone_count, const std::size_t stride)
		{
			for (auto i = 0u; i < bone_count; i++)
			{
				const auto table = read_frames(in, frame_count);
				const auto data = in.frame_shorts.take(table.source_count * stride);
				write_frames(out, table);
				for (const auto key : table.keys)
				{
					stride == 2 ? write_quat2(out.frame_shorts, data.subspan(key * stride, stride)) : write_quat(out.frame_shorts, data.subspan(key * stride, stride));
				}
			}
		}

		template <typename T>
		void convert_translations(source_streams& in, target_streams& out, const std::uint32_t frame_count, const std::uint32_t bone_count,
			data_stream<T>& source_frames, auto& target_frames)
		{
			for (auto i = 0u; i < bone_count; i++)
			{
				out.bytes.push_back(in.bytes.take(1)[0]);
				const auto table = read_frames(in, frame_count);
				const auto bounds = in.ints.take(6);
				const auto data = source_frames.take(table.source_count * 3);
				write_frames(out, table);
				out.ints.insert(out.ints.end(), bounds.begin(), bounds.end());
				for (const auto key : table.keys)
				{
					target_frames.insert(target_frames.end(), data.begin() + key * 3, data.begin() + key * 3 + 3);
				}
			}
		}

		template <typename T>
		T* copy(const std::vector<T>& values, utils::memory::allocator& allocator)
		{
			auto* data = allocator.allocate_array<T>(values.size());
			std::ranges::copy(values, data);
			return values.empty() ? nullptr : data;
		}
	}

	namespace
	{
		template <typename T>
		std::vector<std::uint32_t> read_delta_frames(const T& frames, const std::size_t count, const std::uint32_t frame_count) // they follow the struct
		{
			std::vector<std::uint32_t> indices(count);
			for (auto i = 0ull; i < count; i++)
			{
				const auto* bytes = reinterpret_cast<const std::uint8_t*>(&frames + 1);
				indices[i] = frame_count <= max_byte_frame ? bytes[i] : reinterpret_cast<const std::uint16_t*>(bytes)[i];
			}

			return indices;
		}

		frame_table make_delta_table(const std::vector<std::uint32_t>& indices, const std::uint32_t frame_count)
		{
			frame_table table{};
			table.source_count = indices.size();
			for (auto i = 0u; i < indices.size(); i++)
			{
				const auto frame = frame_count <= max_byte_frame ? indices[i] : (indices[i] * max_byte_frame + frame_count / 2) / frame_count;
				if (!table.frames.empty() && table.frames.back() == frame)
				{
					table.keys.back() = frame ? i : 0;
					continue;
				}

				table.frames.push_back(static_cast<std::uint8_t>(frame));
				table.keys.push_back(i);
			}

			return table;
		}

		template <typename T>
		T* allocate_delta(const std::size_t frame_count, utils::memory::allocator& allocator)
		{
			return reinterpret_cast<T*>(allocator.allocate_array<std::uint8_t>(sizeof(T) + frame_count));
		}

		target::XAnimPartTrans* convert_delta_trans(const XAnimPartTrans* source, const std::uint32_t frame_count, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			if (!source->size)
			{
				auto* converted = allocate_delta<target::XAnimPartTrans>(0, allocator);
				std::copy_n(source->u.frame0, 3, converted->u.frame0);
				return converted;
			}

			const auto& data = source->u.frames;
			const auto table = make_delta_table(read_delta_frames(data, source->size + 1u, frame_count), frame_count);
			const auto count = table.frames.size();
			auto* converted = allocate_delta<target::XAnimPartTrans>(count, allocator);
			if (count == 1)
			{
				std::copy_n(data.mins, 3, converted->u.frame0);
				return converted;
			}

			converted->size = static_cast<std::uint16_t>(count - 1);
			converted->smallTrans = source->smallTrans;
			std::copy_n(data.mins, 3, converted->u.frames.mins);
			std::copy_n(data.size, 3, converted->u.frames.size);
			std::ranges::copy(table.frames, converted->u.frames.indices._1);
			if (source->smallTrans)
			{
				auto* frames = allocator.allocate_array<std::array<std::uint8_t, 3>>(count);
				for (auto i = 0ull; i < count; i++)
				{
					std::copy_n(data.frames.byteFrames[table.keys[i]], 3, frames[i].data());
				}

				converted->u.frames.frames._1 = reinterpret_cast<decltype(converted->u.frames.frames._1)>(frames);
				return converted;
			}

			auto* frames = allocator.allocate_array<std::array<std::uint16_t, 3>>(count);
			for (auto i = 0ull; i < count; i++)
			{
				std::copy_n(data.frames.shortFrames[table.keys[i]], 3, frames[i].data());
			}

			converted->u.frames.frames._2 = reinterpret_cast<decltype(converted->u.frames.frames._2)>(frames);
			return converted;
		}

		template <typename T, std::size_t N>
		std::array<std::int16_t, N> convert_delta_quat_key(const std::int16_t (&source)[N])
		{
			std::vector<std::int16_t> values;
			N == 2 ? write_quat2(values, {reinterpret_cast<const std::uint16_t*>(source), N}) : write_quat(values, {reinterpret_cast<const std::uint16_t*>(source), N});
			std::array<std::int16_t, N> key;
			std::copy_n(values.begin(), N, key.begin());
			return key;
		}

		template <typename T, std::size_t N>
		T* convert_delta_quat(const auto* source, const std::uint32_t frame_count, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			const auto table = source->size ? make_delta_table(read_delta_frames(source->u.frames, source->size + 1u, frame_count), frame_count) : frame_table{{0}, {0}, 1};
			const auto count = table.frames.size();
			auto* converted = allocate_delta<T>(count, allocator);
			if (count == 1)
			{
				std::ranges::copy(convert_delta_quat_key<T, N>(source->size ? source->u.frames[0] : source->u.frame0), converted->u.frame0);
				return converted;
			}

			converted->size = static_cast<std::uint16_t>(count - 1);
			auto* frames = allocator.allocate_array<std::array<std::int16_t, N>>(count);
			for (auto i = 0ull; i < count; i++)
			{
				frames[i] = convert_delta_quat_key<T, N>(source->u.frames[table.keys[i]]);
			}

			converted->u.frames.frames = reinterpret_cast<decltype(converted->u.frames.frames)>(frames);
			std::ranges::copy(table.frames, converted->u.frames.indices._1);
			return converted;
		}

		target::XAnimDeltaPart* convert_delta(const XAnim* asset, utils::memory::allocator& allocator)
		{
			if (!has_root_motion(asset))
			{
				return nullptr;
			}

			const auto frame_count = static_cast<std::uint32_t>(asset->numframes);
			auto* converted = allocator.allocate<target::XAnimDeltaPart>();
			converted->trans = convert_delta_trans(asset->deltaPart->trans, frame_count, allocator);
			converted->quat2 = convert_delta_quat<target::XAnimDeltaPartQuat2, 2>(asset->deltaPart->quat2, frame_count, allocator);
			converted->quat = convert_delta_quat<target::XAnimDeltaPartQuat, 4>(asset->deltaPart->quat, frame_count, allocator);
			if (!converted->quat2 && !converted->quat)
			{
				converted->quat2 = allocate_delta<target::XAnimDeltaPartQuat2>(0, allocator);
				converted->quat2->u.frame0[1] = static_cast<std::int16_t>(DirectX::PackedVector::XMConvertFloatToHalf(1.0f));
			}

			return converted;
		}
	}

	bool has_root_motion(const XAnim* asset)
	{
		const auto* part = asset->deltaPart;
		return part && ((part->trans && part->trans->size) || (part->quat2 && part->quat2->size) || (part->quat && part->quat->size));
	}

	namespace
	{
		void convert_effects(const XAnim* asset, target::XAnimParts* converted, utils::memory::allocator& allocator)
		{
			std::vector<target::XAnimNotifyInfo> notifies;
			std::set<std::pair<std::string, std::string>> playing;
			for (auto i = 0u; asset->notifies && i < asset->notifyCount; i++)
			{
				const auto& notify = asset->notifies[i];
				const auto* effect = notify.effect.value ? static_cast<const FxEffectDef*>(db_find_asset(ASSET_TYPE_FX, xhash_name(notify.effect))) : nullptr;
				const auto name = effect ? fx::dump(effect) : std::string{};
				if (name.empty())
				{
					continue;
				}

				const auto bone = get_bone_name(static_cast<scr_string_t>(notify.boneName));
				const auto starts = playing.emplace(name, bone).second; // the second notify of an effect stops it
				notifies.push_back({zonetool::SL_GetString(starts ? "play fx" : "stop fx"), notify.time, zonetool::SL_GetString(name.data()), zonetool::SL_GetString(bone.data())});
			}

			notifies.push_back({zonetool::SL_GetString("self notify"), 1.0f, zonetool::SL_GetString("loop_end"), zonetool::SL_GetString("")}); // sub_142342B50 reads a notify of every anim
			converted->notifyCount = static_cast<std::uint8_t>(std::min<std::size_t>(notifies.size(), 0xFF));
			converted->notify = copy(notifies, allocator);
		}

		target::XAnimNotifyInfo* convert_loop_sounds(const std::span<const XAnimNotify> source, const char* kind, utils::memory::allocator& allocator)
		{
			std::vector<target::XAnimNotifyInfo> notifies;
			for (const auto& notify : source)
			{
				notifies.push_back({zonetool::SL_GetString(kind), notify.time, zonetool::SL_GetString(xhash_name(notify.effect).data()),
					zonetool::SL_GetString(get_bone_name(static_cast<scr_string_t>(notify.boneName)).data())});
			}

			return copy(notifies, allocator);
		}

		void convert_sounds(const XAnim* asset, target::XAnimParts* converted, utils::memory::allocator& allocator)
		{
			converted->startupNotifyCount = asset->startupNotifyCount;
			converted->startupNotify = convert_loop_sounds({asset->startupNotifies, asset->startupNotifyCount}, "start looping sound", allocator);
			converted->shutdownNotifyCount = asset->shutdownNotifyCount;
			converted->shutdownNotify = convert_loop_sounds({asset->shutdownNotifies, asset->shutdownNotifyCount}, "stop looping sound", allocator);
		}
	}

	std::string get_bone_name(const scr_string_t name)
	{
		return std::format("prop_bone_{}", static_cast<std::uint32_t>(name));
	}

	bool dump(const XAnim* asset, const bool loops)
	{
		const auto name = xhash_name(asset->name);
		if (asset->streamKey || (loops && has_root_motion(asset)) || !asset->numframes || !asset->framerate || asset->boneNameCount > 0xFF)
		{
			ZONETOOL_WARNING("XAnim \"%s\" is not converted: %u bones, streamed %d, root motion %d", name.data(), asset->boneNameCount, asset->streamKey != nullptr,
				has_root_motion(asset));
			return false;
		}

		source_streams in
		{
			{asset->dataByte, asset->dataByteCount},
			{asset->dataShort, asset->dataShortCount},
			{asset->dataInt, asset->dataIntCount},
			{asset->dataShort2, asset->dataShort2Count},
			{asset->dataByte3, asset->dataByte3Count},
		};
		target_streams out;
		const auto frame_count = static_cast<std::uint32_t>(asset->numframes);
		const auto& counts = asset->boneCounts;

		convert_rotations(in, out, frame_count, counts[target::TwoDRotatedBoneCount], 2);
		convert_rotations(in, out, frame_count, counts[target::NormalRotatedBoneCount], 4);
		for (auto i = 0u; i < counts[target::TwoDStaticRotatedBoneCount]; i++)
		{
			write_quat2(out.shorts, in.shorts.take(2));
		}

		for (auto i = 0u; i < counts[target::NormalStaticRotatedBoneCount]; i++)
		{
			write_quat(out.shorts, in.shorts.take(4));
		}

		convert_translations(in, out, frame_count, counts[target::NormalTranslatedBoneCount], in.frame_bytes, out.frame_bytes);
		convert_translations(in, out, frame_count, counts[target::PreciseTranslatedBoneCount], in.frame_shorts, out.frame_shorts);
		for (auto i = 0u; i < counts[target::StaticTranslatedBoneCount]; i++)
		{
			out.bytes.push_back(in.bytes.take(1)[0]);
			const auto value = in.ints.take(3);
			out.ints.insert(out.ints.end(), value.begin(), value.end());
		}

		const auto unmoved = in.bytes.take(counts[target::NoneTranslatedBoneCount]);
		out.bytes.insert(out.bytes.end(), unmoved.begin(), unmoved.end());

		if (!mark_written(target::ASSET_TYPE_XANIMPARTS, name))
		{
			return true;
		}

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::XAnimParts>();
		converted->name = allocator.duplicate_string(name);
		converted->numframes = static_cast<std::uint16_t>(std::min(frame_count, max_byte_frame));
		converted->framerate = asset->framerate * converted->numframes / frame_count;
		converted->frequency = asset->framerate / frame_count;
		converted->bLoop = loops;
		converted->assetType = 7;
		converted->numBones = asset->boneNameCount;
		std::copy_n(counts, target::TotalBoneCount, converted->boneCount);
		converted->boneCount[target::TotalBoneCount] = asset->boneNameCount;
		converted->names = allocator.allocate_array<target::ScrString_t>(asset->boneNameCount);
		for (auto i = 0u; i < asset->boneNameCount; i++)
		{
			converted->names[i] = zonetool::SL_GetString(get_bone_name(static_cast<scr_string_t>(asset->boneNames[i])).data());
		}

		converted->dataByteCount = static_cast<std::uint32_t>(out.bytes.size());
		converted->dataByte = copy(out.bytes, allocator);
		converted->dataShortCount = static_cast<std::uint32_t>(out.shorts.size());
		converted->dataShort = copy(out.shorts, allocator);
		converted->dataIntCount = static_cast<std::uint32_t>(out.ints.size());
		converted->dataInt = copy(out.ints, allocator);
		converted->randomDataShortCount = static_cast<std::uint32_t>(out.frame_shorts.size());
		converted->randomDataShort = copy(out.frame_shorts, allocator);
		converted->randomDataByteCount = static_cast<std::uint32_t>(out.frame_bytes.size());
		converted->randomDataByte = copy(out.frame_bytes, allocator);

		converted->deltaPart = convert_delta(asset, allocator);
		converted->bDelta = converted->deltaPart && converted->deltaPart->quat2;
		converted->bDelta3D = converted->deltaPart && converted->deltaPart->quat;
		convert_effects(asset, converted, allocator);
		convert_sounds(asset, converted, allocator);
		write_asset(target::ASSET_TYPE_XANIMPARTS, converted, name);
		return true;
	}
}
