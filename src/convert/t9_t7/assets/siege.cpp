#include <std_include.hpp>
#include "converter.hpp"
#include "siege.hpp"
#include "xmodel.hpp"

#include <t7/xpak.hpp>

namespace zonetool::t9::converter::t7::siege // skinned static models with a baked animation, the frames have the same form in both games
{
	namespace
	{
		namespace target = zonetool::t7;

		std::uint32_t align_section(const std::uint32_t size)
		{
			return (size + 0xFF) & ~0xFFu;
		}

		bool is_playable(const SAnim* animation)
		{
			if (!animation || !animation->name || !animation->data || !animation->data->data || !animation->partCount || !animation->frameCount)
			{
				return false;
			}

			const auto rows = align_section(animation->partCount * animation->frameCount * 8);
			return animation->data->dataSize == align_section(animation->partCount * 16) + rows * 2;
		}

		void dump(const SAnim* asset)
		{
			if (!mark_written(target::ASSET_TYPE_SANIM, asset->name))
			{
				return;
			}

			utils::memory::allocator allocator;
			auto* converted = allocator.allocate<target::SAnim>();
			converted->name = allocator.duplicate_string(asset->name);
			std::ranges::copy(asset->mins, converted->mins);
			std::ranges::copy(asset->maxs, converted->maxs);
			std::ranges::copy(asset->center, converted->center);
			converted->radiusSquared = asset->radiusSquared;
			converted->partCount = asset->partCount;
			converted->frameCount = asset->frameCount;
			converted->rate = asset->rate;
			converted->flags = asset->flags;
			converted->shotCount = 1;
			converted->shots = allocator.allocate<target::GfxSiegeAnimShot>();
			converted->shots->startFrame = asset->shots && asset->shotCount ? asset->shots->startFrame : 0;
			converted->shots->endFrame = asset->shots && asset->shotCount ? asset->shots->endFrame : static_cast<std::uint16_t>(asset->frameCount);

			auto* data = converted->uncompressed = allocator.allocate<target::GfxSiegeAnimUncompressed>();
			data->pivotPitch = asset->partCount * 16;
			data->rotationPitch = data->translationPitch = asset->partCount * 8;
			data->rotationOffset = align_section(data->pivotPitch);
			data->translationOffset = data->rotationOffset + align_section(data->rotationPitch * asset->frameCount);
			data->partCount = asset->partCount;
			data->frameCount = asset->frameCount;
			data->dataSize = asset->data->dataSize;
			data->rotationFormat = data->translationFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;

			auto& stream = data->stream;
			stream.handle = -1;
			stream.name = converted->name;
			stream.type = target::SWT_UNCOMP_SIEGE;
			stream.mode = target::SWM_RESIDENT;
			stream.xpakEntry.key = target::xpak::make_key(asset->name);
			stream.dataSize = asset->data->dataSize;
			stream.data = allocator.allocate_array<target::byte>(asset->data->dataSize);
			std::memcpy(stream.data, asset->data->data, asset->data->dataSize);
			write_asset(target::ASSET_TYPE_SANIM, converted, asset->name);
		}
	}

	const GfxWorldAnimation* find_animation(const GfxWorld* world, const static_model_instance& instance)
	{
		for (auto i = 0ull; i < world->animations.count; i++)
		{
			const auto* animation = world->animations.values[i];
			if (animation && is_playable(animation->anim) && animation->modelIndex == instance.index)
			{
				return animation;
			}
		}

		return nullptr;
	}

	std::string dump_model(const XModel* model, const SAnim* animation)
	{
		const auto name = std::format("{}_{}_siege", xhash_name(model->name), animation->name); // one animation per instanced batch (sub_141C81040)
		return xmodel::dump_siege(model, name, animation->partCount) ? name : std::string{};
	}

	void build(const std::vector<playing_model>& models, target::GfxWorld& world, utils::memory::allocator& allocator)
	{
		const auto count = static_cast<std::uint32_t>(models.size());
		world.numSiegeAnims = world.numSiegeAnimsAutoPlay = count;
		world.siegeAnims = allocator.allocate_array<target::SAnim*>(count);
		world.siegeAnimsAutoPlay = allocator.allocate_array<target::SiegeAutoPlay>(count);
		for (auto i = 0u; i < count; i++)
		{
			const auto* animation = models[i].animation;
			dump(animation->anim);
			world.siegeAnims[i] = allocator.allocate<target::SAnim>(); // parallel to the auto play list (sub_141C8AEF0)
			world.siegeAnims[i]->name = allocator.duplicate_string(animation->anim->name);
			world.siegeAnimsAutoPlay[i].smid = models[i].smid;
			world.siegeAnimsAutoPlay[i].worldSanimIndex = i;
			world.siegeAnimsAutoPlay[i].timeOffset = animation->timeOffset;
		}

		ZONETOOL_INFO("gfxworld: %u static models play a baked animation", count);
	}
}
