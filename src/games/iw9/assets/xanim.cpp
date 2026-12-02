#include <std_include.hpp>
#include "xanim.hpp"

namespace zonetool::iw9
{
	namespace
	{
		std::size_t frame_index_size(const XAnimParts& asset)
		{
			return asset.numframes >= 256 ? sizeof(unsigned short) : sizeof(unsigned char);
		}

		template <typename Walk>
		void walk_delta_trans(Walk& walk, XAnimPartTrans*& field, const std::size_t index_size)
		{
			const auto trans_size = [index_size](const XAnimPartTrans* trans)
			{
				const auto data_size = trans->size ? offsetof(XAnimPartTransFrames, indices) + index_size * (trans->size + 1) : sizeof(trans->u.frame0);
				return offsetof(XAnimPartTrans, u) + data_size;
			};

			const auto trans = walk.sized(field, offsetof(XAnimPartTrans, u), trans_size, 7);
			if (!trans || !trans->size)
			{
				return;
			}

			if (trans->smallTrans)
			{
				walk_bytes(walk, trans->u.frames.frames._1, sizeof(*trans->u.frames.frames._1) * (trans->size + 1), 0);
			}
			else
			{
				walk_bytes(walk, trans->u.frames.frames._2, sizeof(*trans->u.frames.frames._2) * (trans->size + 1), 1);
			}
		}

		template <typename Walk, typename T>
		void walk_delta_quat(Walk& walk, T*& field, const std::size_t index_size)
		{
			const auto quat_size = [index_size](const T* quat)
			{
				const auto data_size = quat->size ? sizeof(quat->u.frames.frames) + index_size * (quat->size + 1) : sizeof(quat->u.frame0);
				return offsetof(T, u) + data_size;
			};

			const auto quat = walk.sized(field, offsetof(T, u), quat_size, 7);
			if (quat && quat->size)
			{
				walk_bytes(walk, quat->u.frames.frames, sizeof(*quat->u.frames.frames) * (quat->size + 1), 1);
			}
		}

		template <typename Walk>
		void walk_notify(Walk& walk, XAnimPartsNotify& notify)
		{
			walk.script_string(notify.name);
			if (const auto params = walk.array(notify.params, notify.paramCount, 3))
			{
				for (auto i = 0u; i < notify.paramCount; i++)
				{
					if (params[i].type == 1)
					{
						walk.script_string(params[i].value);
					}
				}
			}
		}

		template <typename Walk>
		void walk_data(Walk& walk, XAnimData& data)
		{
			walk.array(data.randomDataShortOffsets, data.streamCount, 3);
			walk.array(data.randomDataByteOffsets, data.streamCount, 3);
			walk.array(data.unknown28, data.unknown28Count, 3);
			if (const auto streams = walk.array(data.streams, data.streamCount, 7))
			{
				if (!(data.flags & 1))
				{
					for (auto i = 0u; i < data.streamCount; i++)
					{
						walk.array(streams[i].data, streams[i].size, 15);
					}
				}
			}
		}
	}

	template <typename Walk>
	void xanim_parts::walk(Walk walk, XAnimParts& asset)
	{
		walk.string(asset.debugName);
		walk.array(asset.names, asset.boneCount[PART_TYPE_ALL], 3);
		if (const auto notify = walk.array(asset.notify, asset.notifyCount, 7))
		{
			for (auto i = 0u; i < asset.notifyCount; i++)
			{
				walk_notify(walk, notify[i]);
			}
		}

		const auto index_size = frame_index_size(asset);
		if (const auto delta_part = walk.array(asset.deltaPart, 1, 7))
		{
			walk_delta_trans(walk, delta_part->trans, index_size);
			walk_delta_quat(walk, delta_part->quat2, index_size);
			walk_delta_quat(walk, delta_part->quat, index_size);
		}

		if (const auto unknown = walk.array(asset.unknown30, 1, 7))
		{
			walk.array(unknown->unknown0, unknown->unknown0Count, 3);
			walk.array(unknown->unknown8, unknown->unknown8Count, 3);
			walk.array(unknown->unknown10, (asset.numframes + 1) * unknown->unknown10Count, 0);
		}

		walk.array(asset.unknown38, asset.unknown60 * asset.unknown62, 1);
		walk_bytes(walk, asset.indices.data, index_size * asset.indexCount, static_cast<std::uint32_t>(index_size - 1));
		walk.array(asset.blendShapeWeightNames, asset.blendShapeWeightCount, 3);
		walk.array(asset.blendShapeWeights, asset.blendShapeWeightCount * (asset.numframes + 1), 1);
		walk_data(walk, asset.data);
	}

	template class walked_asset<xanim_parts, XAnimParts, ASSET_TYPE_XANIMPARTS>;
}
