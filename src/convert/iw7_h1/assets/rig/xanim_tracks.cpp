#include <std_include.hpp>

#include "../../include.hpp"
#include "xanim_tracks.hpp"

#include <assets/cast_dump.hpp>

namespace zonetool::iw7::converter::h1::xanim_tracks
{
	namespace
	{
		namespace cs = zonetool::cast;
		namespace detail = zonetool::cast_dump::detail;

		using part_type = detail::part_type;

		struct quat_part
		{
			part_type type = detail::no_quat;
			std::vector<std::uint16_t> indices;
			std::vector<std::array<std::int16_t, 4>> frames;
		};

		struct trans_part
		{
			part_type type = detail::no_trans;
			std::vector<std::uint16_t> indices;
			float mins[3]{};
			float size[3]{};
			std::vector<std::array<std::uint16_t, 3>> frames;
		};

		struct encoded_bone
		{
			std::string name;
			quat_part quat;
			trans_part trans;
		};

		struct streams
		{
			std::vector<char> data_byte;
			std::vector<short> data_short;
			std::vector<int> data_int;
			std::vector<short> random_data_short;
			std::vector<unsigned short> indices;
		};

		std::int16_t quantize(const float value)
		{
			return static_cast<std::int16_t>(std::lround(std::clamp(value, -1.0f, 1.0f) * detail::quat_scale));
		}

		quat_part encode_quat(const bone_track& track)
		{
			quat_part part;
			if (track.rotation.empty())
			{
				return part;
			}

			auto previous = track.rotation.front().second;
			for (const auto& [frame, rotation] : track.rotation)
			{
				auto value = cs::quat_normalize(rotation);
				if (cs::quat_dot(previous, value) < 0.0f)
				{
					for (auto& component : value.v)
					{
						component = -component;
					}
				}

				previous = value;
				part.indices.emplace_back(static_cast<std::uint16_t>(frame));
				part.frames.push_back({quantize(value.v[0]), quantize(value.v[1]), quantize(value.v[2]), quantize(value.v[3])});
			}

			const auto constant = std::ranges::all_of(part.frames, [&](const auto& frame) { return frame == part.frames.front(); });
			if (constant || part.frames.size() == 1)
			{
				part.type = detail::full_quat_no_size;
				part.frames.resize(1);
				part.indices.clear();
				return part;
			}

			part.type = detail::full_quat;
			return part;
		}

		trans_part encode_trans(const bone_track& track)
		{
			trans_part part;
			if (track.translation.empty())
			{
				return part;
			}

			float maxs[3]{};
			for (auto axis = 0; axis < 3; axis++)
			{
				part.mins[axis] = maxs[axis] = track.translation.front().second.v[axis];
				for (const auto& value : track.translation | std::views::values)
				{
					part.mins[axis] = std::min(part.mins[axis], value.v[axis]);
					maxs[axis] = std::max(maxs[axis], value.v[axis]);
				}
			}

			const auto constant = track.translation.size() == 1
				|| std::ranges::all_of(std::views::iota(0, 3), [&](const int axis) { return maxs[axis] - part.mins[axis] <= 0.000001f; });
			if (constant)
			{
				part.type = detail::trans_no_size;
				for (auto axis = 0; axis < 3; axis++)
				{
					part.size[axis] = track.translation.front().second.v[axis];
				}
				return part;
			}

			part.type = detail::trans;
			for (auto axis = 0; axis < 3; axis++)
			{
				part.size[axis] = (maxs[axis] - part.mins[axis]) / 65535.0f;
			}

			for (const auto& [frame, value] : track.translation)
			{
				std::array<std::uint16_t, 3> stored{};
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto extent = maxs[axis] - part.mins[axis];
					if (extent > 0.0f)
					{
						stored[axis] = static_cast<std::uint16_t>(std::clamp((value.v[axis] - part.mins[axis]) / extent, 0.0f, 1.0f) * 65535.0f + 0.5f);
					}
				}

				part.indices.emplace_back(static_cast<std::uint16_t>(frame));
				part.frames.emplace_back(stored);
			}

			return part;
		}

		void write_indices(streams& data, const std::vector<std::uint16_t>& indices, const bool big_frames)
		{
			data.data_short.emplace_back(static_cast<short>(indices.size() - 1));
			if (!big_frames)
			{
				for (const auto index : indices)
				{
					data.data_byte.emplace_back(static_cast<char>(index));
				}
				return;
			}

			if (indices.size() < detail::index_pool_threshold)
			{
				data.data_short.insert(data.data_short.end(), indices.begin(), indices.end());
				return;
			}

			const auto checkpoints = ((indices.size() - 2) / detail::index_checkpoint_stride) + 1;
			for (std::size_t i = 0; i < checkpoints; i++)
			{
				data.data_short.emplace_back(static_cast<short>(indices[detail::index_checkpoint_stride * i]));
			}
			data.data_short.emplace_back(static_cast<short>(indices.back()));
			data.indices.insert(data.indices.end(), indices.begin(), indices.end());
		}

		void write_float(streams& data, const float value)
		{
			data.data_int.emplace_back(std::bit_cast<int>(value));
		}

		template <typename T>
		T* copy_stream(const std::vector<T>& source, utils::memory::allocator& allocator)
		{
			if (source.empty())
			{
				return nullptr;
			}

			auto* result = allocator.allocate_array<T>(source.size());
			std::memcpy(result, source.data(), source.size() * sizeof(T));
			return result;
		}
	}

	std::vector<bone_track> decode(const XAnimParts* parts)
	{
		detail::part_reader reader(parts, false);
		const auto decoded = reader.decode();

		std::vector<bone_track> tracks(decoded.size());
		for (auto bone = 0u; bone < decoded.size(); bone++)
		{
			auto& track = tracks[bone];
			track.name = SL_ConvertToString(parts->names[bone]);
			for (const auto& key : decoded[bone].rotation)
			{
				track.rotation.emplace_back(key.frame, cs::quat_normalize({{key.value[0], key.value[1], key.value[2], key.value[3]}}));
			}

			for (const auto& key : decoded[bone].translation)
			{
				track.translation.emplace_back(key.frame, cs::vec3_t{{key.value[0], key.value[1], key.value[2]}});
			}
		}

		return tracks;
	}

	std::unordered_map<std::string, bone_rig::bone_keys> to_keys(const std::vector<bone_track>& tracks)
	{
		std::unordered_map<std::string, bone_rig::bone_keys> keys;
		for (const auto& track : tracks)
		{
			if (track.rotation.empty() && track.translation.empty())
			{
				continue;
			}

			auto& entry = keys[track.name];
			entry.rotation = track.rotation;
			entry.translation = track.translation;
		}

		return keys;
	}

	void encode(zonetool::h1::XAnimParts* parts, const std::vector<bone_track>& tracks, utils::memory::allocator& allocator)
	{
		if (tracks.size() > 255)
		{
			throw std::runtime_error(std::format("{} bones do not fit a byte bone index", tracks.size()));
		}

		std::vector<encoded_bone> bones;
		for (const auto& track : tracks)
		{
			bones.push_back({track.name, encode_quat(track), encode_trans(track)});
		}

		std::ranges::stable_sort(bones, {}, [](const encoded_bone& bone) { return bone.quat.type; });

		std::vector<std::size_t> trans_order(bones.size());
		std::iota(trans_order.begin(), trans_order.end(), 0u);
		std::ranges::stable_sort(trans_order, {}, [&](const std::size_t index) { return bones[index].trans.type; });

		const auto big_frames = parts->numframes >= 256;
		streams data;
		unsigned char bone_count[sizeof(parts->boneCount)]{};
		for (const auto& bone : bones)
		{
			bone_count[bone.quat.type]++;
			bone_count[bone.trans.type]++;
			switch (bone.quat.type)
			{
			case detail::full_quat:
				write_indices(data, bone.quat.indices, big_frames);
				for (const auto& frame : bone.quat.frames)
				{
					data.random_data_short.insert(data.random_data_short.end(), frame.begin(), frame.end());
				}
				break;
			case detail::full_quat_no_size:
				data.data_short.insert(data.data_short.end(), bone.quat.frames[0].begin(), bone.quat.frames[0].end());
				break;
			default:
				break;
			}
		}

		for (const auto index : trans_order)
		{
			const auto& trans = bones[index].trans;
			data.data_byte.emplace_back(static_cast<char>(index));
			switch (trans.type)
			{
			case detail::trans:
				write_indices(data, trans.indices, big_frames);
				for (const auto value : trans.mins)
				{
					write_float(data, value);
				}
				for (const auto value : trans.size)
				{
					write_float(data, value);
				}
				for (const auto& frame : trans.frames)
				{
					data.random_data_short.insert(data.random_data_short.end(), frame.begin(), frame.end());
				}
				break;
			case detail::trans_no_size:
				for (const auto value : trans.size)
				{
					write_float(data, value);
				}
				break;
			default:
				break;
			}
		}

		constexpr std::size_t max_count = std::numeric_limits<unsigned short>::max();
		if (data.data_byte.size() > max_count || data.data_short.size() > max_count || data.data_int.size() > max_count)
		{
			throw std::runtime_error("the key data does not fit the 16-bit stream counts");
		}

		std::vector<zonetool::h1::scr_string_t> names;
		for (const auto& bone : bones)
		{
			names.emplace_back(static_cast<zonetool::h1::scr_string_t>(SL_GetString(bone.name.data())));
		}

		bone_count[detail::all] = static_cast<unsigned char>(bones.size());
		std::memcpy(parts->boneCount, bone_count, sizeof(bone_count));
		parts->names = copy_stream(names, allocator);
		parts->dataByte = copy_stream(data.data_byte, allocator);
		parts->dataShort = copy_stream(data.data_short, allocator);
		parts->dataInt = copy_stream(data.data_int, allocator);
		parts->randomDataShort = copy_stream(data.random_data_short, allocator);
		parts->randomDataByte = nullptr;
		parts->randomDataInt = nullptr;
		parts->indices._2 = copy_stream(data.indices, allocator);
		parts->dataByteCount = static_cast<unsigned short>(data.data_byte.size());
		parts->dataShortCount = static_cast<unsigned short>(data.data_short.size());
		parts->dataIntCount = static_cast<unsigned short>(data.data_int.size());
		parts->randomDataShortCount = static_cast<unsigned int>(data.random_data_short.size());
		parts->randomDataByteCount = 0;
		parts->randomDataIntCount = 0;
		parts->indexCount = static_cast<unsigned int>(data.indices.size());
	}
}
