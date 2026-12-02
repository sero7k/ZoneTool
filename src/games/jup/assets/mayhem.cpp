#include <std_include.hpp>
#include "mayhem.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_frames(Walk& walk, MayhemAnim* anim)
		{
			const auto trans_bounds_count = anim->quantizeTrans * anim->numBones;
			if (anim->isSplineCompressed)
			{
				if (const auto frames = walk.array(anim->frames.splineCompressedFrames, 1, 7))
				{
					walk.array(frames->diskQuat, frames->totalCompressedQuatFrames * frames->quatStride, 63);
					walk.array(frames->diskPos, frames->totalCompressedPosFrames * frames->posStride, 63);
					walk.array(frames->diskQuatFrames, frames->totalCompressedQuatFrames / 3, 1);
					walk.array(frames->diskPosFrames, frames->totalCompressedPosFrames / 3, 1);
					walk.array(frames->numDiskQuatFrames, anim->numBones, 1);
					walk.array(frames->numDiskPosFrames, anim->numBones, 1);
					walk.array(frames->transBounds, trans_bounds_count, 3);
				}
			}
			else if (const auto frames = walk.array(anim->frames.uncompressedFrames, 1, 7))
			{
				walk.array(frames->diskQuat, frames->quatStride * anim->numFrames, 63);
				walk.array(frames->diskPos, frames->posStride * anim->numFrames, 63);
				walk.array(frames->transBounds, trans_bounds_count, 3);
			}
		}

		template <typename Walk>
		void walk_data_channels(Walk& walk, MayhemAnim* anim)
		{
			if (anim->isSplineCompressed)
			{
				if (const auto keys = walk.array(anim->dataChannels.splineCompressedKeys, 1, 7))
				{
					walk.array(keys->keys, keys->keyStride * keys->totalCompressedKeyFrames, 63);
					walk.array(keys->numKeys, keys->numStreams, 1);
					walk.array(keys->keyFrames, keys->totalCompressedKeyFrames / 3, 1);
				}
			}
			else if (const auto keys = walk.array(anim->dataChannels.uncompressedKeys, 1, 7))
			{
				walk.array(keys->keys, anim->numFrames * keys->keyStride * keys->numStreams, 63);
			}
		}

		template <typename Walk>
		void walk_anim(Walk& walk, MayhemAnim* anim)
		{
			walk_frames(walk, anim);
			if (const auto notifies = walk.array(anim->notify, anim->notifyCount, 7))
			{
				for (auto i = 0u; i < anim->notifyCount; i++)
				{
					walk_xanim_notify(walk, notifies[i]);
				}
			}

			walk_data_channels(walk, anim);
		}
	}

	template <typename Walk>
	void mayhem::walk(Walk walk, MayhemData& asset)
	{
		walk.asset(ASSET_TYPE_XMODEL, asset.preModel);
		walk.asset(ASSET_TYPE_XMODEL, asset.postModel);
		if (const auto models = walk.array(asset.models, asset.numModels, 7))
		{
			for (auto i = 0u; i < asset.numModels; i++)
			{
				walk.asset(ASSET_TYPE_XMODEL, models[i].model);
			}
		}

		if (const auto anims = walk.array(asset.anims, asset.numAnims, 7))
		{
			for (auto i = 0u; i < asset.numAnims; i++)
			{
				walk_anim(walk, &anims[i]);
			}
		}

		walk.array(asset.objects, asset.numObjects, 3);
	}

	template class walked_asset<mayhem, MayhemData, ASSET_TYPE_MAYHEM>;
}
