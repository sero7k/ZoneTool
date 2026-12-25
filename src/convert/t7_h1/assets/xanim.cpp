#include <std_include.hpp>
#include "xanim.hpp"

#include <h1/assets/xanim.hpp>
#include <t7_iw7/assets/xanim.hpp>

namespace zonetool::t7::converter::h1::xanim
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;

		std::unordered_map<std::string, std::string> names;

		target::XAnimParts* convert(const XAnimParts* asset, const bool loop, utils::memory::allocator& allocator)
		{
			constexpr auto max_count = std::numeric_limits<unsigned short>::max();
			if (asset->dataByteCount > max_count || asset->dataShortCount > max_count || asset->dataIntCount > max_count)
			{
				throw std::runtime_error(std::format("{} bytes, {} shorts and {} ints of key data, H1 allows {}", asset->dataByteCount, asset->dataShortCount,
					asset->dataIntCount, max_count));
			}

			for (const auto count : asset->boneCount)
			{
				if (count > std::numeric_limits<unsigned char>::max())
				{
					throw std::runtime_error(std::format("{} bones", count));
				}
			}

			const auto* source = stage::xanim::convert(const_cast<XAnimParts*>(asset), allocator, loop); // same key data as H1
			auto* new_asset = allocator.allocate<target::XAnimParts>();
			new_asset->name = source->name;
			new_asset->dataByteCount = source->dataByteCount;
			new_asset->dataShortCount = source->dataShortCount;
			new_asset->dataIntCount = source->dataIntCount;
			new_asset->numframes = source->numframes;
			new_asset->flags = source->flags;
			std::ranges::copy(source->boneCount, new_asset->boneCount);
			new_asset->notifyCount = source->notifyCount;
			new_asset->assetType = source->assetType;
			new_asset->randomDataByteCount = source->randomDataByteCount;
			new_asset->randomDataShortCount = source->randomDataShortCount;
			new_asset->randomDataIntCount = source->randomDataIntCount;
			new_asset->indexCount = source->indexCount;
			new_asset->framerate = source->framerate;
			new_asset->frequency = source->frequency;
			new_asset->names = reinterpret_cast<target::scr_string_t*>(source->names);
			new_asset->dataByte = source->dataByte;
			new_asset->dataShort = source->dataShort;
			new_asset->dataInt = source->dataInt;
			new_asset->randomDataShort = source->randomDataShort;
			new_asset->randomDataByte = reinterpret_cast<unsigned char*>(source->randomDataByte);
			new_asset->randomDataInt = source->randomDataInt;
			new_asset->indices.data = source->indices.data;
			new_asset->notify = reinterpret_cast<target::XAnimNotifyInfo*>(source->notify);
			new_asset->deltaPart = reinterpret_cast<target::XAnimDeltaPart*>(source->deltaPart);
			return new_asset;
		}
	}

	std::string use(const XAnimParts* asset, const bool loop)
	{
		if (!asset || !asset->name)
		{
			return {};
		}

		const std::string name = asset->name[0] == ',' ? asset->name + 1 : asset->name;
		const auto [entry, inserted] = names.try_emplace(name, name);
		if (!inserted || !has_module("models"))
		{
			return entry->second;
		}

		try
		{
			const auto* anim = asset->name[0] == ',' ? stage::find_asset<XAnimParts>(ASSET_TYPE_XANIMPARTS, name.data()) : asset;
			if (!anim)
			{
				throw std::runtime_error("its zone is not loaded");
			}

			utils::memory::allocator allocator;
			target::xanim_parts::dump(convert(anim, loop, allocator));
			add_csv_row("xanim", name);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("XAnim \"%s\" is not converted: %s", name.data(), e.what());
			entry->second.clear();
		}

		return entry->second;
	}

	void clear()
	{
		names.clear();
	}
}
