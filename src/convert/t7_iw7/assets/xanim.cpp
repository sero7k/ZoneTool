#include <std_include.hpp>
#include "../include.hpp"
#include "xanim.hpp"

#include <iw7/assets/xanim.hpp>

#include <utils/string.hpp>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace xanim
		{
			namespace
			{
				struct key_blend
				{
					int key;
					float fraction;
				};

				key_blend key_at(const XAnimDynamicIndices& indices, const int last, const bool wide, const float frame)
				{
					const auto frame_of = [&](const int i)
					{
						return static_cast<float>(wide ? indices._2[i] : indices._1[i]);
					};
					auto key = 0;
					while (key + 1 < last && frame_of(key + 1) <= frame)
					{
						key++;
					}
					const auto length = frame_of(key + 1) - frame_of(key);
					return { key, length > 0.0f ? std::clamp((frame - frame_of(key)) / length, 0.0f, 1.0f) : 0.0f };
				}
			}

			zonetool::iw7::XAnimParts* convert(XAnimParts* asset, utils::memory::allocator& allocator, const bool force_loop)
			{
				const auto new_asset = allocator.allocate<zonetool::iw7::XAnimParts>();

				REINTERPRET_CAST_SAFE(name);

				new_asset->dataByteCount = static_cast<unsigned short>(asset->dataByteCount);
				new_asset->dataShortCount = static_cast<unsigned short>(asset->dataShortCount);
				new_asset->dataIntCount = static_cast<unsigned short>(asset->dataIntCount);
				new_asset->randomDataShortCount = asset->randomDataShortCount;
				new_asset->randomDataByteCount = asset->randomDataByteCount;
				new_asset->randomDataIntCount = static_cast<unsigned short>(asset->randomDataIntCount);
				new_asset->numframes = asset->numframes;

				new_asset->flags = 0;
				if (asset->bLoop || force_loop)
				{
					new_asset->flags |= zonetool::iw7::ANIM_LOOP;
				}
				if (asset->bDelta)
				{
					new_asset->flags |= zonetool::iw7::ANIM_DELTA;
				}
				if (asset->bDelta3D)
				{
					new_asset->flags |= zonetool::iw7::ANIM_DELTA_3D;
				}

				for (auto i = 0; i < 10; i++)
				{
					assert(asset->boneCount[i] <= std::numeric_limits<unsigned char>::max());
					new_asset->boneCount[i] = static_cast<unsigned char>(asset->boneCount[i]);
				}

				new_asset->notifyCount = asset->notifyCount;
				new_asset->assetType = 0;
				new_asset->indexCount = asset->indexCount;
				new_asset->framerate = asset->framerate;
				new_asset->frequency = asset->frequency;
				new_asset->names = allocator.allocate_array<zonetool::iw7::scr_string_t>(new_asset->boneCount[9]);
				for (auto i = 0; i < new_asset->boneCount[9]; i++)
				{
					new_asset->names[i] = static_cast<zonetool::iw7::scr_string_t>(asset->names[i]);
				}
				new_asset->dataByte = reinterpret_cast<char*>(asset->dataByte);
				new_asset->dataInt = reinterpret_cast<int*>(asset->dataInt);
				new_asset->randomDataByte = reinterpret_cast<char*>(asset->randomDataByte);
				new_asset->randomDataInt = reinterpret_cast<int*>(asset->randomDataInt);

				if (asset->dataShortCount)
				{
					new_asset->randomDataShort = allocator.allocate_array<short>(asset->randomDataShortCount);
					std::memcpy(new_asset->randomDataShort, asset->randomDataShort, sizeof(short) * asset->randomDataShortCount);

					short* newRandom = new_asset->randomDataShort;
					short* data = asset->dataShort;
					short* random = asset->randomDataShort;

					const short* const dataEnd = asset->dataShort + asset->dataShortCount;
					const short* const randomEnd = new_asset->randomDataShort + asset->randomDataShortCount;

					std::vector<short> out_data_short;
					out_data_short.reserve(asset->dataShortCount);
					std::vector<std::uint16_t> out_indices;

					auto overflowed = false;

					auto convert_random = [&](uint32_t count)
					{
						if (static_cast<uint32_t>(randomEnd - newRandom) < count)
						{
							overflowed = true;
							return;
						}
						for (uint32_t i = 0; i < count; ++i)
						{
							*newRandom++ = QuatInt16::ToInt16(half_float::half_to_float(*random++));
						}
					};

					const bool big_frames = asset->numframes >= 256;
					const bool repack_pool = big_frames && asset->indexCount == 0;
					constexpr uint32_t index_pool_threshold = 65;
					constexpr uint32_t index_checkpoint_stride = 256;

					auto process_animated = [&](int boneCountIndex, int rotSize)
					{
						for (int i = 0; i < asset->boneCount[boneCountIndex] && !overflowed; ++i)
						{
							if (data >= dataEnd)
							{
								overflowed = true;
								break;
							}

							const uint16_t table_size = static_cast<uint16_t>(*data++);
							const uint32_t key_count = static_cast<uint32_t>(table_size) + 1u;
							out_data_short.push_back(static_cast<short>(table_size));

							if (big_frames)
							{
								if (repack_pool)
								{
									if (static_cast<uint32_t>(dataEnd - data) < key_count)
									{
										overflowed = true;
										break;
									}
									if (key_count >= index_pool_threshold)
									{
										const uint32_t nchk = ((key_count - 2u) / index_checkpoint_stride) + 2u;
										for (uint32_t k = 0; k < nchk; ++k)
										{
											const uint32_t idx = std::min<uint32_t>(k * index_checkpoint_stride, key_count - 1u);
											out_data_short.push_back(data[idx]);
										}
										for (uint32_t k = 0; k < key_count; ++k)
										{
											out_indices.push_back(static_cast<uint16_t>(data[k]));
										}
									}
									else
									{
										for (uint32_t k = 0; k < key_count; ++k)
										{
											out_data_short.push_back(data[k]);
										}
									}
									data += key_count;
								}
								else
								{
									const uint32_t inline_count = key_count >= index_pool_threshold
										? (((key_count - 2u) / index_checkpoint_stride) + 2u)
										: key_count;
									if (static_cast<uint32_t>(dataEnd - data) < inline_count)
									{
										overflowed = true;
										break;
									}
									for (uint32_t k = 0; k < inline_count; ++k)
									{
										out_data_short.push_back(*data++);
									}
								}
							}

							if (rotSize > 0)
							{
								convert_random(key_count * static_cast<uint32_t>(rotSize));
							}
						}
					};

					process_animated(TwoDRotatedBoneCount, 2);
					process_animated(NormalRotatedBoneCount, 4);

					auto process_static = [&](int boneCountIndex, int rotSize)
					{
						const uint32_t total = static_cast<uint32_t>(asset->boneCount[boneCountIndex]) * static_cast<uint32_t>(rotSize);
						if (static_cast<uint32_t>(dataEnd - data) < total)
						{
							overflowed = true;
							return;
						}
						for (uint32_t i = 0; i < total; ++i)
						{
							out_data_short.push_back(QuatInt16::ToInt16(half_float::half_to_float(*data++)));
						}
					};

					process_static(TwoDStaticRotatedBoneCount, 2);
					process_static(NormalStaticRotatedBoneCount, 4);

					process_animated(NormalTranslatedBoneCount, 0);
					process_animated(PreciseTranslatedBoneCount, 0);

					if (!overflowed && data != dataEnd)
					{
						while (data < dataEnd)
						{
							out_data_short.push_back(*data++);
						}
					}

					if (overflowed)
					{
						ZONETOOL_WARNING("xanim \"%s\" has unexpected short data, dumping it unconverted", asset->name);

						new_asset->dataShort = allocator.allocate_array<short>(asset->dataShortCount);
						std::memcpy(new_asset->dataShort, asset->dataShort, sizeof(short) * asset->dataShortCount);
						std::memcpy(new_asset->randomDataShort, asset->randomDataShort, sizeof(short) * asset->randomDataShortCount);
						new_asset->indices.data = reinterpret_cast<void*>(asset->indices.data);
					}
					else
					{
						new_asset->dataShortCount = static_cast<unsigned short>(out_data_short.size());
						new_asset->dataShort = allocator.allocate_array<short>(out_data_short.size());
						std::memcpy(new_asset->dataShort, out_data_short.data(), sizeof(short) * out_data_short.size());
						if (!out_indices.empty())
						{
							new_asset->indexCount = static_cast<unsigned int>(out_indices.size());
							new_asset->indices._2 = allocator.allocate_array<unsigned short>(out_indices.size());
							std::memcpy(new_asset->indices._2, out_indices.data(), sizeof(unsigned short) * out_indices.size());
						}
						else
						{
							new_asset->indices.data = reinterpret_cast<void*>(asset->indices.data);
						}
					}
				}
				else
				{
					new_asset->indices.data = reinterpret_cast<void*>(asset->indices.data);
				}

				new_asset->notify = allocator.allocate_array<zonetool::iw7::XAnimNotifyInfo>(new_asset->notifyCount);
				for (auto i = 0; i < asset->notifyCount; i++)
				{
					new_asset->notify[i].name = static_cast<zonetool::iw7::scr_string_t>(asset->notify[i].param1);
					new_asset->notify[i].time = asset->notify[i].time;
				}

				static_assert(sizeof(XAnimPartTrans) == sizeof(zonetool::iw7::XAnimPartTrans));
				static_assert(sizeof(XAnimDeltaPartQuat2) == sizeof(zonetool::iw7::XAnimDeltaPartQuat2));
				static_assert(sizeof(XAnimDeltaPartQuat) == sizeof(zonetool::iw7::XAnimDeltaPartQuat));
				if (asset->deltaPart)
				{
					auto* delta = allocator.allocate<zonetool::iw7::XAnimDeltaPart>();
					delta->trans = reinterpret_cast<zonetool::iw7::XAnimPartTrans*>(asset->deltaPart->trans);
					const std::size_t idx_size = asset->numframes >= 256 ? sizeof(unsigned short) : sizeof(unsigned char);
					if (asset->deltaPart->quat2)
					{
						const auto* src_q = reinterpret_cast<const zonetool::iw7::XAnimDeltaPartQuat2*>(asset->deltaPart->quat2);
						const auto alloc_sz = src_q->size ? (sizeof(zonetool::iw7::XAnimDeltaPartQuat2) + (src_q->size + 1u) * idx_size) : sizeof(zonetool::iw7::XAnimDeltaPartQuat2);
						auto* dst_q = reinterpret_cast<zonetool::iw7::XAnimDeltaPartQuat2*>(allocator.allocate_array<char>(alloc_sz));
						std::memcpy(dst_q, src_q, alloc_sz);
						if (!dst_q->size)
						{
							for (auto c = 0; c < 2; ++c)
							{
								dst_q->u.frame0[c] = QuatInt16::ToInt16(half_float::half_to_float(src_q->u.frame0[c]));
							}
						}
						else if (src_q->u.frames.frames)
						{
							const auto count = src_q->size + 1u;
							auto* dst_frames = allocator.allocate_array<short[2]>(count);
							for (auto f = 0u; f < count; ++f)
							{
								for (auto c = 0; c < 2; ++c)
								{
									dst_frames[f][c] = QuatInt16::ToInt16(half_float::half_to_float(src_q->u.frames.frames[f][c]));
								}
							}
							dst_q->u.frames.frames = dst_frames;
						}
						delta->quat2 = dst_q;
					}
					if (asset->deltaPart->quat)
					{
						const auto* src_q = reinterpret_cast<const zonetool::iw7::XAnimDeltaPartQuat*>(asset->deltaPart->quat);
						const auto alloc_sz = src_q->size ? (sizeof(zonetool::iw7::XAnimDeltaPartQuat) + (src_q->size + 1u) * idx_size) : sizeof(zonetool::iw7::XAnimDeltaPartQuat);
						auto* dst_q = reinterpret_cast<zonetool::iw7::XAnimDeltaPartQuat*>(allocator.allocate_array<char>(alloc_sz));
						std::memcpy(dst_q, src_q, alloc_sz);
						if (!dst_q->size)
						{
							for (auto c = 0; c < 4; ++c)
							{
								dst_q->u.frame0[c] = QuatInt16::ToInt16(half_float::half_to_float(src_q->u.frame0[c]));
							}
						}
						else if (src_q->u.frames.frames)
						{
							const auto count = src_q->size + 1u;
							auto* dst_frames = allocator.allocate_array<short[4]>(count);
							for (auto f = 0u; f < count; ++f)
							{
								for (auto c = 0; c < 4; ++c)
								{
									dst_frames[f][c] = QuatInt16::ToInt16(half_float::half_to_float(src_q->u.frames.frames[f][c]));
								}
							}
							dst_q->u.frames.frames = dst_frames;
						}
						delta->quat = dst_q;
					}
					new_asset->deltaPart = delta;
				}

				return new_asset;
			}

			void dump(XAnimParts* asset, const bool force_loop)
			{
				utils::memory::allocator allocator;
				const auto converted_asset = convert(asset, allocator, force_loop);
				zonetool::iw7::xanim_parts::dump(converted_asset);
			}

			bool has_root_motion(const XAnimParts* asset)
			{
				const auto* delta = asset->deltaPart;
				return delta && ((delta->trans && delta->trans->size) || (delta->quat2 && delta->quat2->size) || (delta->quat && delta->quat->size));
			}

			root_pose root_at(const XAnimParts* asset, const float frame)
			{
				root_pose out{ {}, { 0.0f, 0.0f, 0.0f, 1.0f } };
				const auto* delta = asset->deltaPart;
				if (!delta)
				{
					return out;
				}
				const auto wide = asset->numframes >= 256;
				if (const auto* trans = delta->trans)
				{
					const auto& frames = trans->u.frames;
					const auto at = trans->size ? key_at(frames.indices, trans->size, wide, frame) : key_blend{};
					for (auto c = 0; c < 3; c++)
					{
						const auto value = [&](const int key)
						{
							const auto raw = trans->smallTrans ? frames.frames._1[key][c] : frames.frames._2[key][c];
							return frames.mins[c] + frames.size[c] * static_cast<float>(raw);
						};
						out.origin[c] = trans->size ? std::lerp(value(at.key), value(at.key + 1), at.fraction) : trans->u.frame0[c];
					}
				}
				const auto rotate = [&](const auto* quat, const int count)
				{
					const auto at = quat->size ? key_at(quat->u.frames.indices, quat->size, wide, frame) : key_blend{};
					auto length = 0.0f;
					for (auto c = 0; c < count; c++)
					{
						const auto value = [&](const int key)
						{
							return half_float::half_to_float(quat->u.frames.frames[key][c]);
						};
						auto& q = out.quat[4 - count + c];
						q = quat->size ? std::lerp(value(at.key), value(at.key + 1), at.fraction) : half_float::half_to_float(quat->u.frame0[c]);
						length += q * q;
					}
					for (auto& q : out.quat)
					{
						q /= std::max(std::sqrt(length), 1e-6f);
					}
				};
				if (delta->quat2)
				{
					rotate(delta->quat2, 2);
				}
				else if (delta->quat)
				{
					rotate(delta->quat, 4);
				}
				return out;
			}
		}
	}
}
