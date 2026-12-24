#include <std_include.hpp>
#include "scene.hpp"

namespace zonetool::t8::converter::t9::scene
{
	namespace
	{
		namespace target = zonetool::t9;

		void convert_animation(const XAnim* source, converted_assets& assets)
		{
			const auto [converted, is_new] = assets.add<target::XAnim>(source);
			if (!is_new)
			{
				return;
			}

			static_assert(sizeof(XAnimNotify) - sizeof(XHash) == sizeof(target::XAnimNotify) - sizeof(target::XHash) && sizeof(XAnimDeltaPart) == sizeof(target::XAnimDeltaPart));
			converted->name = convert_name(source->name);
			converted->boneNames = reinterpret_cast<std::uint32_t*>(source->boneNames);
			converted->deltaPart = reinterpret_cast<target::XAnimDeltaPart*>(source->deltaPart);
			converted->dataByte = source->dataByte;
			converted->dataByte2 = source->dataByte2;
			converted->dataByte3 = source->dataByte3;
			converted->dataInt = source->dataInt;
			converted->dataInt2 = source->dataInt2;
			converted->dataShort = source->dataShort;
			converted->dataShort2 = source->dataShort2;
			converted->indices = source->indices;
			converted->streamKey = reinterpret_cast<target::StreamKey*>(source->streamKey); // only tested
			converted->framerate = source->framerate;
			converted->frequency = source->frequency;
			converted->indexCount = source->indexCount;
			converted->dataShort2Count = source->dataShort2Count;
			converted->dataByteCount = source->dataByteCount;
			converted->dataIntCount = source->dataIntCount;
			converted->dataShortCount = source->dataShortCount;
			converted->dataByte2Count = source->dataByte2Count;
			converted->dataByte3Count = source->dataByte3Count;
			converted->dataInt2Count = source->dataInt2Count;
			std::ranges::copy(source->boneCounts, converted->boneCounts);
			converted->boneNameCount = source->boneNameCount;
			converted->numframes = source->numframes;
			converted->notifyCount = source->notifies ? source->notifyCount : 0;
			converted->notifies = assets.allocator.allocate_array<target::XAnimNotify>(converted->notifyCount);
			for (auto i = 0u; i < converted->notifyCount; i++)
			{
				converted->notifies[i].effect = convert_name(source->notifies[i].effect);
				converted->notifies[i].boneName = source->notifies[i].boneName;
				converted->notifies[i].time = source->notifies[i].time;
			}
		}

		void convert_object(const ScriptBundleObject& source, target::ScriptBundleObject& converted, converted_assets& assets)
		{
			converted.keyValueCount = source.keyValues ? source.keyValueCount : 0;
			converted.keyValues = assets.allocator.allocate_array<target::ScriptBundleKeyValue>(converted.keyValueCount);
			for (auto i = 0ull; i < converted.keyValueCount; i++)
			{
				const auto& value = source.keyValues[i];
				converted.keyValues[i].key = value.key.value;
				converted.keyValues[i].hashValue = convert_name(value.hashValue);
				converted.keyValues[i].stringValue = value.stringValue;
				if (!value.hashValue.value)
				{
					continue;
				}

				const auto name = xhash_name(value.hashValue);
				if (const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, name)))
				{
					xmodel::convert(model, assets);
				}
				else if (const auto* animation = static_cast<const XAnim*>(db_find_asset(ASSET_TYPE_XANIM, name)))
				{
					convert_animation(animation, assets);
				}
			}

			converted.listCount = source.lists ? source.listCount : 0;
			converted.lists = assets.allocator.allocate_array<target::ScriptBundleObjectList>(converted.listCount);
			for (auto i = 0ull; i < converted.listCount; i++)
			{
				const auto& list = source.lists[i];
				converted.lists[i].objectCount = list.objects ? list.objectCount : 0;
				converted.lists[i].objects = assets.allocator.allocate_array<target::ScriptBundleObject>(converted.lists[i].objectCount);
				for (auto k = 0ull; k < converted.lists[i].objectCount; k++)
				{
					convert_object(list.objects[k], converted.lists[i].objects[k], assets);
				}
			}
		}
	}

	void convert_placed(const EntityList* entities, converted_assets& assets)
	{
		for (auto i = 0ull; entities && i < entities->groupCount; i++)
		{
			for (const auto& entry : std::span(entities->groups[i].entries, entities->groups[i].entryCount))
			{
				const auto* bundle = std::string_view(entry.key) == "scriptbundlename" && entry.type == TRIGGER_ENTRY_TYPE_HASH
					? static_cast<const ScriptBundle*>(db_find_asset(ASSET_TYPE_SCRIPTBUNDLE, xhash_name(entry.value.hash))) : nullptr;
				if (!bundle)
				{
					continue;
				}

				if (const auto [converted, is_new] = assets.add<target::ScriptBundle>(bundle); is_new)
				{
					converted->name = convert_name(bundle->name);
					convert_object(bundle->object, converted->object, assets);
				}
			}
		}
	}
}
