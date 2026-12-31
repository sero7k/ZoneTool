#include <std_include.hpp>
#include "bone_names.hpp"
#include "fx.hpp"
#include "xanim.hpp"

#include <DirectXPackedVector.h>

namespace zonetool::t9::converter::t7::xanim
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto max_byte_frame = 255u;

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
			std::vector<std::uint32_t> frames;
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

		void write_quat(std::vector<std::int16_t>& out, const quaternion& value)
		{
			for (const auto component : value)
			{
				write_half(out, component);
			}
		}

		quaternion read_quat(const std::span<const std::uint16_t> data)
		{
			std::uint64_t value{};
			std::memcpy(&value, data.data(), sizeof(value));
			return unpack_quat(value);
		}

		frame_table read_frames(source_streams& in, const std::uint32_t frame_count, const std::uint32_t last_frame)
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
				const auto frame = frame_count <= last_frame ? source_frames[i] : (source_frames[i] * last_frame + frame_count / 2) / frame_count;
				if (!table.frames.empty() && table.frames.back() == frame)
				{
					table.keys.back() = frame ? i : 0;
					continue;
				}

				table.frames.push_back(frame);
				table.keys.push_back(i);
			}

			return table;
		}

		void write_frames(target_streams& out, const frame_table& table, const std::uint32_t frame_count)
		{
			out.shorts.push_back(static_cast<std::int16_t>(table.frames.size() - 1));
			for (const auto frame : table.frames)
			{
				frame_count <= max_byte_frame ? out.bytes.push_back(static_cast<std::uint8_t>(frame)) : out.shorts.push_back(static_cast<std::int16_t>(frame));
			}
		}

		quaternion multiply(const quaternion& a, const quaternion& b)
		{
			return
			{
				a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1],
				a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
				a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3],
				a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2],
			};
		}

		vector rotate(const quaternion& rotation, const vector& value)
		{
			const auto turned = multiply(multiply(rotation, {value[0], value[1], value[2], 0.0f}), {-rotation[0], -rotation[1], -rotation[2], rotation[3]});
			return {turned[0], turned[1], turned[2]};
		}

		constexpr vector root_rest{-1.253f, 0.0f, 0.0f}; // j_mainroot of the BO3 bodies, the height does not turn

		struct body_turn
		{
			std::size_t bone;
			std::vector<quaternion> frames; // one for each frame, empty without a turn
			std::vector<vector> translations;

			bool turns(const std::size_t index) const
			{
				return !this->frames.empty() && index == this->bone;
			}
		};

		template <std::size_t N>
		std::vector<std::array<float, N>> sample_frames(const std::vector<std::uint32_t>& frames, const std::vector<std::array<float, N>>& values, const std::uint32_t frame_count)
		{
			std::vector<std::array<float, N>> samples;
			auto next = 0u;
			for (auto frame = 0u; frame <= frame_count; frame++)
			{
				while (next < frames.size() && frames[next] < frame)
				{
					next++;
				}

				if (!next || next == frames.size() || frames[next] == frame)
				{
					samples.push_back(values[std::min<std::size_t>(next, values.size() - 1)]);
					continue;
				}

				const auto& from = values[next - 1];
				const auto& to = values[next];
				const auto fraction = static_cast<float>(frame - frames[next - 1]) / (frames[next] - frames[next - 1]);
				const auto sign = N == 4 && std::inner_product(from.begin(), from.end(), to.begin(), 0.0f) < 0.0f ? -1.0f : 1.0f;
				std::array<float, N> sample{};
				for (auto i = 0u; i < N; i++)
				{
					sample[i] = from[i] + (sign * to[i] - from[i]) * fraction;
				}

				if constexpr (N == 4)
				{
					const auto length = std::sqrt(std::inner_product(sample.begin(), sample.end(), sample.begin(), 0.0f));
					std::ranges::for_each(sample, [length](auto& component) { component /= length; });
				}

				samples.push_back(sample);
			}

			return samples;
		}

		frame_table get_every_frame(const std::uint32_t frame_count)
		{
			frame_table table{};
			table.frames.resize(frame_count + 1);
			std::iota(table.frames.begin(), table.frames.end(), 0u);
			return table;
		}

		void write_turned_rotation(target_streams& out, const frame_table& table, const std::span<const std::uint16_t> data, const std::uint32_t frame_count, const body_turn& turn)
		{
			std::vector<quaternion> values;
			for (const auto key : table.keys)
			{
				values.push_back(read_quat(data.subspan(key * 4, 4)));
			}

			write_frames(out, get_every_frame(frame_count), frame_count);
			const auto samples = sample_frames(table.frames, values, frame_count);
			for (auto i = 0u; i < samples.size(); i++)
			{
				write_quat(out.frame_shorts, multiply(turn.frames[i], samples[i]));
			}
		}

		void write_turned_translation(target_streams& out, const std::uint32_t frame_count, const body_turn& turn)
		{
			std::vector<vector> values;
			for (auto i = 0u; i <= frame_count; i++)
			{
				auto value = turn.translations[i];
				std::ranges::transform(value, root_rest, value.begin(), std::plus{});
				value = rotate(turn.frames[i], value);
				std::ranges::transform(value, root_rest, value.begin(), std::minus{});
				values.push_back(value);
			}

			auto mins = values.front();
			auto maxs = values.front();
			for (const auto& value : values)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					mins[axis] = std::min(mins[axis], value[axis]);
					maxs[axis] = std::max(maxs[axis], value[axis]);
				}
			}

			vector step{};
			for (auto axis = 0; axis < 3; axis++)
			{
				step[axis] = (maxs[axis] - mins[axis]) / 0xFFFF;
			}

			out.bytes.push_back(static_cast<std::uint8_t>(turn.bone));
			write_frames(out, get_every_frame(frame_count), frame_count);
			std::ranges::transform(mins, std::back_inserter(out.ints), [](const float value) { return std::bit_cast<std::int32_t>(value); });
			std::ranges::transform(step, std::back_inserter(out.ints), [](const float value) { return std::bit_cast<std::int32_t>(value); });
			for (const auto& value : values)
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto offset = step[axis] > 0.0f ? std::lround((value[axis] - mins[axis]) / step[axis]) : 0;
					out.frame_shorts.push_back(static_cast<std::int16_t>(static_cast<std::uint16_t>(std::clamp(offset, 0l, 0xFFFFl))));
				}
			}
		}

		void convert_rotations(source_streams& in, target_streams& out, const std::uint32_t frame_count, const std::uint32_t last_frame, const std::span<const quaternion> bases, const std::size_t stride,
			const std::size_t first_bone, const body_turn& turn)
		{
			for (auto i = 0u; i < bases.size(); i++)
			{
				const auto& base = bases[i];
				const auto table = read_frames(in, frame_count, last_frame);
				const auto data = in.frame_shorts.take(table.source_count * stride);
				if (turn.turns(first_bone + i))
				{
					write_turned_rotation(out, table, data, frame_count, turn);
					continue;
				}

				write_frames(out, table, last_frame);
				for (const auto key : table.keys)
				{
					const auto value = data.subspan(key * stride, stride);
					stride == 2 ? write_quat2(out.frame_shorts, value) : write_quat(out.frame_shorts, multiply(base, read_quat(value)));
				}
			}
		}

		template <typename T>
		void convert_translations(source_streams& in, target_streams& out, const std::uint32_t frame_count, const std::uint32_t last_frame, const std::uint32_t bone_count,
			data_stream<T>& source_frames, auto& target_frames, body_turn& turn)
		{
			for (auto i = 0u; i < bone_count; i++)
			{
				const auto bone = in.bytes.take(1)[0];
				const auto table = read_frames(in, frame_count, last_frame);
				const auto bounds = in.ints.take(6);
				const auto data = source_frames.take(table.source_count * 3);
				if (turn.turns(bone))
				{
					std::vector<vector> values;
					for (const auto key : table.keys)
					{
						auto& value = values.emplace_back();
						for (auto axis = 0; axis < 3; axis++)
						{
							value[axis] = std::bit_cast<float>(bounds[axis]) + std::bit_cast<float>(bounds[axis + 3]) * data[key * 3 + axis];
						}
					}

					turn.translations = sample_frames(table.frames, values, frame_count);
					continue;
				}

				out.bytes.push_back(bone);
				write_frames(out, table, last_frame);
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

				table.frames.push_back(frame);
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
			std::ranges::transform(table.frames, converted->u.frames.indices._1, [](const std::uint32_t frame) { return static_cast<std::uint8_t>(frame); });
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
			N == 2 ? write_quat2(values, {reinterpret_cast<const std::uint16_t*>(source), N}) : write_quat(values, read_quat({reinterpret_cast<const std::uint16_t*>(source), N}));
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
			std::ranges::transform(table.frames, converted->u.frames.indices._1, [](const std::uint32_t frame) { return static_cast<std::uint8_t>(frame); });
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

		source_streams open_streams(const XAnim* asset)
		{
			return
			{
				{asset->dataByte, asset->dataByteCount},
				{asset->dataShort, asset->dataShortCount},
				{asset->dataInt, asset->dataIntCount},
				{asset->dataShort2, asset->dataShort2Count},
				{asset->dataByte3, asset->dataByte3Count},
			};
		}

		quaternion read_rotation(const std::span<const std::uint16_t> data)
		{
			if (data.size() == 2)
			{
				return unpack_quat2(data[0] | data[1] << 16);
			}

			return read_quat(data);
		}

		vector read_vector(const std::span<const std::uint32_t> data)
		{
			return {std::bit_cast<float>(data[0]), std::bit_cast<float>(data[1]), std::bit_cast<float>(data[2])};
		}

		void read_rotations(source_streams& in, const std::uint32_t frame_count, const std::span<bone_track> tracks, const std::size_t stride)
		{
			for (auto& track : tracks)
			{
				const auto table = read_frames(in, frame_count, max_byte_frame);
				const auto data = in.frame_shorts.take(table.source_count * stride);
				for (auto i = 0u; i < table.keys.size(); i++)
				{
					track.rotation.push_back({static_cast<float>(table.frames[i]), read_rotation(data.subspan(table.keys[i] * stride, stride))});
				}
			}
		}

		template <typename T>
		void read_translations(source_streams& in, const std::uint32_t frame_count, std::vector<bone_track>& tracks, const std::uint32_t bone_count, data_stream<T>& frames)
		{
			for (auto i = 0u; i < bone_count; i++)
			{
				auto& track = tracks.at(in.bytes.take(1)[0]);
				const auto table = read_frames(in, frame_count, max_byte_frame);
				const auto mins = read_vector(in.ints.take(3));
				const auto step = read_vector(in.ints.take(3));
				const auto data = frames.take(table.source_count * 3);
				for (auto k = 0u; k < table.keys.size(); k++)
				{
					auto value = mins;
					for (auto axis = 0; axis < 3; axis++)
					{
						value[axis] += step[axis] * data[table.keys[k] * 3 + axis];
					}

					track.translation.push_back({static_cast<float>(table.frames[k]), value});
				}
			}
		}
	}

	std::vector<bone_track> read_tracks(const XAnim* asset)
	{
		auto in = open_streams(asset);
		const auto frame_count = static_cast<std::uint32_t>(asset->numframes);
		const auto& counts = asset->boneCounts;
		std::vector<bone_track> tracks(asset->boneNameCount);
		auto rest = std::span(tracks);
		const auto take = [&](const target::BoneCountTypes kind)
		{
			const auto taken = rest.first(counts[kind]);
			rest = rest.subspan(counts[kind]);
			return taken;
		};

		for (auto& track : take(target::NoneRotatedBoneCount))
		{
			track.rotation.push_back({0.0f, {0.0f, 0.0f, 0.0f, 1.0f}});
		}

		read_rotations(in, frame_count, take(target::TwoDRotatedBoneCount), 2);
		read_rotations(in, frame_count, take(target::NormalRotatedBoneCount), 4);
		for (auto& track : take(target::TwoDStaticRotatedBoneCount))
		{
			track.rotation.push_back({0.0f, read_rotation(in.shorts.take(2))});
		}

		for (auto& track : take(target::NormalStaticRotatedBoneCount))
		{
			track.rotation.push_back({0.0f, read_rotation(in.shorts.take(4))});
		}

		read_translations(in, frame_count, tracks, counts[target::NormalTranslatedBoneCount], in.frame_bytes);
		read_translations(in, frame_count, tracks, counts[target::PreciseTranslatedBoneCount], in.frame_shorts);
		for (auto i = 0u; i < counts[target::StaticTranslatedBoneCount]; i++)
		{
			auto& track = tracks.at(in.bytes.take(1)[0]);
			track.translation.push_back({0.0f, read_vector(in.ints.take(3))});
		}

		return tracks;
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
		if (const auto* known = bone_names::find(name))
		{
			return *known;
		}

		return std::format("prop_bone_{}", static_cast<std::uint32_t>(name));
	}

	namespace
	{
		constexpr quaternion torso_rest{0.54f, 0.4565f, 0.4565f, 0.54f}; // torso_stabilizer of the BO3 bodies, T9 has none

		struct target_rig
		{
			std::vector<std::string> bones;
			std::vector<quaternion> bases; // turned into the space of another parent
			std::uint8_t asset_type;
			bool has_torso;
		};

		body_turn get_turn(const XAnim* asset, const target_rig& rig)
		{
			body_turn turn{};
			const auto* part = asset->deltaPart;
			if (!part || !part->quat2 || !part->quat2->size || (part->trans && part->trans->size) || (part->quat && part->quat->size))
			{
				return turn;
			}

			const auto root = std::ranges::find(rig.bones, "j_mainroot");
			const auto first = static_cast<std::size_t>(asset->boneCounts[target::NoneRotatedBoneCount] + asset->boneCounts[target::TwoDRotatedBoneCount]);
			turn.bone = root - rig.bones.begin();
			if (turn.bone < first || turn.bone >= first + asset->boneCounts[target::NormalRotatedBoneCount])
			{
				return turn;
			}

			const auto* indices = reinterpret_cast<const std::uint8_t*>(part->quat2 + 1);
			const auto frame_count = static_cast<std::uint32_t>(asset->numframes);
			std::vector<std::uint32_t> frames;
			std::vector<quaternion> values;
			for (auto i = 0u; i <= part->quat2->size; i++)
			{
				const auto* data = part->quat2->u.frames[i];
				frames.push_back(frame_count <= max_byte_frame ? indices[i] : reinterpret_cast<const std::uint16_t*>(indices)[i]);
				values.push_back(unpack_quat2(static_cast<std::uint16_t>(data[0]) | static_cast<std::uint16_t>(data[1]) << 16));
			}

			const auto& start = values.front();
			const quaternion back{-start[0], -start[1], -start[2], start[3]};
			for (const auto& value : sample_frames(frames, values, frame_count))
			{
				turn.frames.push_back(multiply(back, value));
			}

			return turn;
		}

		target_rig get_rig(const XAnim* asset, const bool is_body)
		{
			target_rig rig{.asset_type = is_body ? asset->assetType : std::uint8_t{7}};
			rig.bases.assign(asset->boneNameCount, {0.0f, 0.0f, 0.0f, 1.0f});
			for (auto i = 0u; i < asset->boneNameCount; i++)
			{
				rig.bones.emplace_back(get_bone_name(static_cast<scr_string_t>(asset->boneNames[i])));
			}

			const auto spine = std::ranges::find(rig.bones, "j_spinelower");
			rig.has_torso = is_body && spine != rig.bones.end();
			if (rig.has_torso)
			{
				rig.bases[spine - rig.bones.begin()] = {-torso_rest[0], -torso_rest[1], -torso_rest[2], torso_rest[3]};
				rig.bones.emplace_back("torso_stabilizer");
			}

			return rig;
		}

		bool convert(const XAnim* asset, const bool loops, const bool is_body, const std::uint32_t last_frame)
		{
			const auto name = xhash_name(asset->name);
			if (asset->streamKey || !asset->numframes || !asset->framerate || asset->boneNameCount + is_body > 0xFF)
			{
				ZONETOOL_WARNING("XAnim \"%s\" is not converted: %u bones, streamed %d", name.data(), asset->boneNameCount, asset->streamKey != nullptr);
				return false;
			}

			auto in = open_streams(asset);
			target_streams out;
			const auto frame_count = static_cast<std::uint32_t>(asset->numframes);
			const auto& counts = asset->boneCounts;
			const auto rig = get_rig(asset, is_body);
			auto turn = is_body ? get_turn(asset, rig) : body_turn{};
			if (is_body && has_root_motion(asset) && turn.frames.empty())
			{
				ZONETOOL_WARNING("XAnim \"%s\" is not converted: it moves its root", name.data());
				return false;
			}

			auto bases = std::span(rig.bases).subspan(counts[target::NoneRotatedBoneCount]);
			const auto take_bases = [&](const std::uint32_t count)
			{
				const auto taken = bases.first(count);
				bases = bases.subspan(count);
				return taken;
			};

			convert_rotations(in, out, frame_count, last_frame, take_bases(counts[target::TwoDRotatedBoneCount]), 2,
				counts[target::NoneRotatedBoneCount], turn);
			convert_rotations(in, out, frame_count, last_frame, take_bases(counts[target::NormalRotatedBoneCount]), 4,
				counts[target::NoneRotatedBoneCount] + counts[target::TwoDRotatedBoneCount], turn);
			take_bases(counts[target::TwoDStaticRotatedBoneCount]);
			for (auto i = 0u; i < counts[target::TwoDStaticRotatedBoneCount]; i++)
			{
				write_quat2(out.shorts, in.shorts.take(2));
			}

			for (const auto& base : take_bases(counts[target::NormalStaticRotatedBoneCount]))
			{
				write_quat(out.shorts, multiply(base, read_quat(in.shorts.take(4))));
			}

			if (rig.has_torso)
			{
				write_quat(out.shorts, torso_rest);
			}

			convert_translations(in, out, frame_count, last_frame, counts[target::NormalTranslatedBoneCount], in.frame_bytes, out.frame_bytes, turn);
			const auto small_count = static_cast<std::uint16_t>(counts[target::NormalTranslatedBoneCount] - !turn.translations.empty());
			convert_translations(in, out, frame_count, last_frame, counts[target::PreciseTranslatedBoneCount], in.frame_shorts, out.frame_shorts, turn);
			if (!turn.frames.empty() && turn.translations.empty())
			{
				ZONETOOL_WARNING("XAnim \"%s\" is not converted: it turns a body that does not move", name.data());
				return false;
			}

			if (!turn.translations.empty())
			{
				write_turned_translation(out, frame_count, turn);
			}

			for (auto i = 0u; i < counts[target::StaticTranslatedBoneCount]; i++)
			{
				out.bytes.push_back(in.bytes.take(1)[0]);
				const auto value = in.ints.take(3);
				out.ints.insert(out.ints.end(), value.begin(), value.end());
			}

			const auto unmoved = in.bytes.take(counts[target::NoneTranslatedBoneCount]);
			out.bytes.insert(out.bytes.end(), unmoved.begin(), unmoved.end());
			if (rig.has_torso)
			{
				out.bytes.push_back(static_cast<std::uint8_t>(asset->boneNameCount));
			}

			if (!mark_written(target::ASSET_TYPE_XANIMPARTS, name))
			{
				return true;
			}

			utils::memory::allocator allocator;
			auto* converted = allocator.allocate<target::XAnimParts>();
			converted->name = allocator.duplicate_string(name);
			converted->numframes = static_cast<std::uint16_t>(last_frame);
			converted->framerate = asset->framerate * last_frame / frame_count;
			converted->frequency = asset->framerate / frame_count;
			converted->bLoop = loops;
			converted->assetType = rig.asset_type;
			converted->numBones = static_cast<std::uint16_t>(rig.bones.size());
			std::copy_n(counts, target::TotalBoneCount, converted->boneCount);
			converted->boneCount[target::PreciseTranslatedBoneCount] += counts[target::NormalTranslatedBoneCount] - small_count;
			converted->boneCount[target::NormalTranslatedBoneCount] = small_count;
			converted->boneCount[target::NormalStaticRotatedBoneCount] += rig.has_torso;
			converted->boneCount[target::NoneTranslatedBoneCount] += rig.has_torso;
			converted->boneCount[target::TotalBoneCount] = converted->numBones;
			converted->names = allocator.allocate_array<target::ScrString_t>(rig.bones.size());
			for (auto i = 0u; i < rig.bones.size(); i++)
			{
				converted->names[i] = zonetool::SL_GetString(rig.bones[i].data());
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

			convert_effects(asset, converted, allocator);
			if (!is_body)
			{
				converted->deltaPart = convert_delta(asset, allocator);
				converted->bDelta = converted->deltaPart && converted->deltaPart->quat2;
				converted->bDelta3D = converted->deltaPart && converted->deltaPart->quat;
				convert_sounds(asset, converted, allocator);
			}

			write_asset(target::ASSET_TYPE_XANIMPARTS, converted, name);
			return true;
		}
	}

	bool dump(const XAnim* asset, const bool loops)
	{
		return convert(asset, loops, false, std::min<std::uint32_t>(asset->numframes, max_byte_frame));
	}

	void dump_body(const XAnim* asset) // a full body animation, other ones as they are
	{
		const auto is_body = asset->assetType == 2;
		if (is_body && asset->boneNames)
		{
			bone_names::resolve_body({asset->boneNames, asset->boneNames + asset->boneNameCount});
		}

		if (!is_body && has_root_motion(asset))
		{
			ZONETOOL_WARNING("XAnim \"%s\" is not converted: it moves its root", xhash_name(asset->name).data());
			return;
		}

		convert(asset, true, is_body, asset->numframes);
	}
}
