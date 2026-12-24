#include <std_include.hpp>
#include "xanim.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_indices(zone_reader& reader, const std::size_t count, const bool byte_indices)
		{
			reader.read_bytes(byte_indices ? count : count * sizeof(std::uint16_t));
		}

		void read_trans(zone_reader& reader, XAnimPartTrans*& field, const bool byte_indices)
		{
			if (!reader.read_stream(field, 7, offsetof(XAnimPartTrans, u)))
			{
				return;
			}

			const auto trans = field;
			if (trans->size == 0)
			{
				reader.read_bytes(sizeof(trans->u.frame0));
				return;
			}

			reader.read_bytes(sizeof(trans->u.frames));
			read_indices(reader, trans->size + 1, byte_indices);

			if (trans->smallTrans)
			{
				reader.read_array(trans->u.frames.frames.byteFrames, 0, trans->size + 1);
			}
			else
			{
				reader.read_array(trans->u.frames.frames.shortFrames, 1, trans->size + 1);
			}
		}

		template <typename Quat>
		void read_quat(zone_reader& reader, Quat*& field, const bool byte_indices, const std::size_t frame_alignment)
		{
			if (!reader.read_stream(field, 7, offsetof(Quat, u)))
			{
				return;
			}

			const auto quat = field;
			if (quat->size == 0)
			{
				reader.read_bytes(sizeof(quat->u.frame0));
				return;
			}

			reader.read_bytes(sizeof(quat->u.frames));
			read_indices(reader, quat->size + 1, byte_indices);
			reader.read_array(quat->u.frames, frame_alignment, quat->size + 1);
		}

		void read_delta_part(zone_reader& reader, XAnimDeltaPart*& field, const bool byte_indices)
		{
			if (const auto part = reader.read_array(field, 7))
			{
				read_trans(reader, part->trans, byte_indices);
				read_quat(reader, part->quat2, byte_indices, 3);
				read_quat(reader, part->quat, byte_indices, 7);
			}
		}

		template <typename T>
		void read_memmapped(zone_reader& reader, T*& field, const std::size_t alignment, const std::size_t count)
		{
			reader.push_stream(XFILE_BLOCK_MEMMAPPED);
			reader.read_array(field, alignment, count);
			reader.pop_stream();
		}
	}

	void xanim::read(zone_reader& reader, XAnim* asset)
	{
		check_layout(reader, *asset, {&asset->boneNames, &asset->deltaPart, &asset->records1, &asset->values2, &asset->records3, &asset->notifies,
			&asset->records5, &asset->records6, &asset->dataByte, &asset->dataByte2, &asset->dataByte3, &asset->dataInt, &asset->dataInt2,
			&asset->dataShort, &asset->dataShort2, &asset->indices, &asset->motionTrack, &asset->blendFrames, &asset->blendTargets, &asset->streamKey});

		const auto byte_indices = asset->numframes < 0x100;

		reader.read_array(asset->boneNames, 3, asset->boneNameCount);
		reader.read_array(asset->notifies, 7, asset->notifyCount);
		reader.read_array(asset->records6, 7, asset->records6Count);
		reader.read_array(asset->records5, 7, asset->records5Count);
		reader.read_array(asset->records3, 3, asset->records3Count);
		read_delta_part(reader, asset->deltaPart, byte_indices);

		read_memmapped(reader, asset->dataByte, 0, asset->dataByteCount);
		read_memmapped(reader, asset->dataShort, 1, asset->dataShortCount);
		read_memmapped(reader, asset->dataInt, 3, asset->dataIntCount);
		read_memmapped(reader, asset->dataShort2, 1, asset->dataShort2Count);
		read_memmapped(reader, asset->dataByte3, 0, asset->dataByte3Count);
		read_memmapped(reader, asset->dataInt2, 3, asset->dataInt2Count);

		reader.read_array(asset->dataByte2, 0, asset->dataByte2Count);
		reader.read_stream(asset->indices, byte_indices ? 0 : 1, byte_indices ? 1 : sizeof(std::uint16_t), asset->indexCount);
		reader.read_array(asset->values2, 3, asset->values2Count);
		reader.read_array(asset->records1, 3, asset->records1Count);

		if (const auto track = reader.read_array(asset->motionTrack, 7))
		{
			reader.read_array(track->samples, 1, track->sampleCount);
		}

		const auto blend_frames = reader.read_array(asset->blendFrames, 7, asset->blendTargetCount);
		for (auto i = 0u; blend_frames && i < asset->blendTargetCount; i++)
		{
			reader.read_array(blend_frames[i].frames, 1, blend_frames[i].count);
			reader.read_array(blend_frames[i].values, 3, blend_frames[i].count);
		}

		reader.read_array(asset->blendTargets, 3, asset->blendTargetCount);
		reader.read_asset(ASSET_TYPE_STREAMKEY, asset->streamKey);
	}

	void xcam::read(zone_reader& reader, XCam* asset)
	{
		if (const auto unknown58 = reader.read_array(asset->unknown58, 7))
		{
			reader.read_array(unknown58->unknown8, 3, unknown58->unknown8Count);
		}

		const auto unknown60 = reader.read_array(asset->unknown60, 7, asset->unknown60Count);
		for (auto i = 0ull; unknown60 && i < asset->unknown60Count; i++)
		{
			reader.read_array(unknown60[i].unknown10, 3, unknown60[i].unknown10Count);
		}

		reader.read_array(asset->unknown68, 3, asset->unknown68Count);
		reader.read_array(asset->unknown70, 3, asset->unknown70Count);
		reader.read_array(asset->unknown78, 7, asset->unknown78Count);
		reader.read_array(asset->unknown88, 7, asset->unknown88Count);
		reader.read_array(asset->unknown98, 7, asset->unknown98Count);
	}
}
