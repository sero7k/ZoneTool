#include <std_include.hpp>
#include "bone_names.hpp"
#include "fx.hpp"
#include "sound.hpp"
#include "xanim.hpp"

#include <t9/zone/loader.hpp>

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

		class bone_map // the kept bones of an animation
		{
		public:
			explicit bone_map(const std::size_t count)
				: kept_(count, true)
			{
			}

			void drop(const std::size_t bone)
			{
				this->kept_[bone] = false;
			}

			bool has(const std::size_t bone) const
			{
				return this->kept_.at(bone);
			}

			std::uint32_t count(const std::size_t first, const std::size_t last) const
			{
				return static_cast<std::uint32_t>(std::count(this->kept_.begin() + first, this->kept_.begin() + last, true));
			}

			std::uint8_t get(const std::size_t bone) const
			{
				return static_cast<std::uint8_t>(this->count(0, bone));
			}

		private:
			std::vector<bool> kept_;
		};

		void convert_rotations(source_streams& in, target_streams& out, const std::uint32_t frame_count, const bone_map& bones, const std::uint32_t first_bone,
			const std::uint32_t bone_count, const std::size_t stride)
		{
			for (auto i = 0u; i < bone_count; i++)
			{
				const auto table = read_frames(in, frame_count);
				const auto data = in.frame_shorts.take(table.source_count * stride);
				if (!bones.has(first_bone + i))
				{
					continue;
				}

				write_frames(out, table);
				for (const auto key : table.keys)
				{
					stride == 2 ? write_quat2(out.frame_shorts, data.subspan(key * stride, stride)) : write_quat(out.frame_shorts, data.subspan(key * stride, stride));
				}
			}
		}

		template <typename T>
		std::uint32_t convert_translations(source_streams& in, target_streams& out, const std::uint32_t frame_count, const bone_map& bones, const std::uint32_t bone_count,
			data_stream<T>& source_frames, auto& target_frames)
		{
			auto written = 0u;
			for (auto i = 0u; i < bone_count; i++)
			{
				const auto bone = in.bytes.take(1)[0];
				const auto table = read_frames(in, frame_count);
				const auto bounds = in.ints.take(6);
				const auto data = source_frames.take(table.source_count * 3);
				if (!bones.has(bone))
				{
					continue;
				}

				written++;
				out.bytes.push_back(bones.get(bone));
				write_frames(out, table);
				out.ints.insert(out.ints.end(), bounds.begin(), bounds.end());
				for (const auto key : table.keys)
				{
					target_frames.insert(target_frames.end(), data.begin() + key * 3, data.begin() + key * 3 + 3);
				}
			}

			return written;
		}

		template <typename T>
		T* copy(const std::vector<T>& values, utils::memory::allocator& allocator)
		{
			auto* data = allocator.allocate_array<T>(values.size());
			std::ranges::copy(values, data);
			return values.empty() ? nullptr : data;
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
			for (auto i = 0u; asset->notifies && i < asset->notifyCount; i++)
			{
				const auto& notify = asset->notifies[i];
				const auto* effect = notify.effect.value ? static_cast<const FxEffectDef*>(db_find_asset(ASSET_TYPE_FX, xhash_name(notify.effect))) : nullptr;
				const auto name = effect ? fx::dump(effect) : std::string{};
				if (name.empty())
				{
					continue;
				}

				notifies.push_back({zonetool::SL_GetString("play fx"), notify.time, zonetool::SL_GetString(name.data()),
					zonetool::SL_GetString(get_bone_name(static_cast<scr_string_t>(notify.boneName)).data())});
			}

			notifies.push_back({zonetool::SL_GetString("self notify"), 1.0f, zonetool::SL_GetString("loop_end"), zonetool::SL_GetString("")}); // sub_142342B50 reads a notify of every anim
			converted->notifyCount = static_cast<std::uint8_t>(std::min<std::size_t>(notifies.size(), 0xFF));
			converted->notify = copy(notifies, allocator);
		}
	}

	namespace
	{
		void convert_weapon_notifies(const XAnim* asset, target::XAnimParts* converted, utils::memory::allocator& allocator)
		{
			std::vector<target::XAnimNotifyInfo> notifies;
			const auto empty = zonetool::SL_GetString("");
			for (auto i = 0u; asset->notifies && i < asset->notifyCount; i++)
			{
				const auto& notify = asset->notifies[i];
				const auto name = notify.sound.value ? sound::add_alias(notify.sound) : std::string{};
				if (!name.empty())
				{
					notifies.push_back({zonetool::SL_GetString("sound"), notify.time, zonetool::SL_GetString(name.data()), empty});
				}
			}

			notifies.push_back({zonetool::SL_GetString("self notify"), 1.0f, zonetool::SL_GetString("end"), empty}); // TODO: rumble and notify names, T9 encrypts them
			converted->notifyCount = static_cast<std::uint8_t>(std::min<std::size_t>(notifies.size(), 0xFF));
			converted->notify = copy(notifies, allocator);
		}
	}

	std::string get_bone_name(const scr_string_t name)
	{
		if (const auto* known = bone_names::find(name))
		{
			return *known;
		}

		return std::format("prop_bone_{}", static_cast<std::uint32_t>(name));
	}

	bool dump(const XAnim* asset, const weapon_options* weapon)
	{
		const auto name = xhash_name(asset->name);
		if (asset->streamKey || has_root_motion(asset) || !asset->numframes || !asset->framerate || asset->boneNameCount > 0xFF)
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

		bone_map bones(asset->boneNameCount);
		for (auto i = 0u; weapon && i < asset->boneNameCount; i++)
		{
			if (!weapon->gun_bones.contains(asset->boneNames[i]) && !bone_names::is_target_bone(get_bone_name(asset->boneNames[i])))
			{
				bones.drop(i);
			}
		}

		std::uint32_t converted_counts[target::TotalBoneCount]{};
		std::uint32_t first_bones[target::NormalTranslatedBoneCount]{};
		for (auto i = 0u, bone = 0u; i < target::NormalTranslatedBoneCount; i++)
		{
			first_bones[i] = bone;
			converted_counts[i] = bones.count(bone, bone + counts[i]);
			bone += counts[i];
		}

		convert_rotations(in, out, frame_count, bones, first_bones[target::TwoDRotatedBoneCount], counts[target::TwoDRotatedBoneCount], 2);
		convert_rotations(in, out, frame_count, bones, first_bones[target::NormalRotatedBoneCount], counts[target::NormalRotatedBoneCount], 4);
		for (auto i = 0u; i < counts[target::TwoDStaticRotatedBoneCount]; i++)
		{
			const auto data = in.shorts.take(2);
			if (bones.has(first_bones[target::TwoDStaticRotatedBoneCount] + i))
			{
				write_quat2(out.shorts, data);
			}
		}

		for (auto i = 0u; i < counts[target::NormalStaticRotatedBoneCount]; i++)
		{
			const auto data = in.shorts.take(4);
			if (bones.has(first_bones[target::NormalStaticRotatedBoneCount] + i))
			{
				write_quat(out.shorts, data);
			}
		}

		converted_counts[target::NormalTranslatedBoneCount] = convert_translations(in, out, frame_count, bones, counts[target::NormalTranslatedBoneCount], in.frame_bytes, out.frame_bytes);
		converted_counts[target::PreciseTranslatedBoneCount] = convert_translations(in, out, frame_count, bones, counts[target::PreciseTranslatedBoneCount], in.frame_shorts, out.frame_shorts);
		for (auto i = 0u; i < counts[target::StaticTranslatedBoneCount]; i++)
		{
			const auto bone = in.bytes.take(1)[0];
			const auto value = in.ints.take(3);
			if (bones.has(bone))
			{
				converted_counts[target::StaticTranslatedBoneCount]++;
				out.bytes.push_back(bones.get(bone));
				out.ints.insert(out.ints.end(), value.begin(), value.end());
			}
		}

		for (const auto bone : in.bytes.take(counts[target::NoneTranslatedBoneCount]))
		{
			if (bones.has(bone))
			{
				converted_counts[target::NoneTranslatedBoneCount]++;
				out.bytes.push_back(bones.get(bone));
			}
		}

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
		converted->bLoop = !weapon || asset->looping;
		converted->assetType = weapon ? asset->assetType : 7;
		converted->numBones = static_cast<std::uint16_t>(bones.count(0, asset->boneNameCount));
		std::ranges::copy(converted_counts, converted->boneCount);
		converted->boneCount[target::TotalBoneCount] = converted->numBones;
		converted->names = allocator.allocate_array<target::ScrString_t>(converted->numBones);
		for (auto i = 0u; i < asset->boneNameCount; i++)
		{
			if (bones.has(i))
			{
				converted->names[bones.get(i)] = zonetool::SL_GetString(get_bone_name(static_cast<scr_string_t>(asset->boneNames[i])).data());
			}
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

		weapon ? convert_weapon_notifies(asset, converted, allocator) : convert_effects(asset, converted, allocator);
		write_asset(target::ASSET_TYPE_XANIMPARTS, converted, name);
		return true;
	}
}
