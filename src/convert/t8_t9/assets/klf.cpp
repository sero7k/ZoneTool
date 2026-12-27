#include <std_include.hpp>
#include "klf.hpp"

namespace zonetool::t8::converter::t9::klf
{
	namespace
	{
		namespace target = zonetool::t9;

		target::GfxBuffer* convert_buffer(const GfxBuffer& source, utils::memory::allocator& allocator)
		{
			auto* converted = allocator.allocate<target::GfxBuffer>();
			converted->data = source.data;
			converted->stride = source.stride;
			converted->count = source.count;
			return converted;
		}
	}

	const char* get_name(const Klf* asset, utils::memory::allocator& allocator)
	{
		return asset->name ? asset->name : allocator.duplicate_string(xhash_name(asset->nameHash));
	}

	const Klf* resolve(const Klf* asset)
	{
		if (!asset || !(asset->nameHash.value >> 63))
		{
			return asset;
		}

		const auto* loaded = static_cast<const Klf*>(db_find_asset(ASSET_TYPE_KLF, xhash_name(asset->nameHash)));
		return loaded ? loaded : asset;
	}

	zonetool::t9::Klf* convert(const Klf* source, converted_assets& assets)
	{
		if (!source)
		{
			return nullptr;
		}

		const auto [converted, is_new] = assets.add<target::Klf>(source);
		if (!is_new)
		{
			return converted;
		}

		auto& allocator = assets.allocator;
		converted->name = get_name(source, allocator);
		converted->values = source->values;
		converted->valueCount = source->valueCount;
		converted->buffer1 = convert_buffer(source->valueBuffer, allocator);
		converted->buffer2 = convert_buffer(source->recordBuffer, allocator);
		converted->image = image::convert(source->image, assets);
		if (!source->entries || !source->records)
		{
			return converted;
		}

		converted->entryCount = source->entryCount;
		converted->entries = allocator.allocate_array<target::KlfEntry>(source->entryCount);
		converted->records = allocator.allocate_array<target::KlfRecord>(source->entryCount);
		for (auto i = 0u; i < source->entryCount; i++)
		{
			static_assert(offsetof(KlfEntry, buffer) == offsetof(target::KlfEntry, buffer));
			static_assert(sizeof(KlfRecord) - offsetof(KlfRecord, tilt) == sizeof(target::KlfRecord) - offsetof(target::KlfRecord, tilt));
			const auto& entry = source->entries[i];
			auto& target_entry = converted->entries[i];
			std::memcpy(&target_entry, &entry, offsetof(KlfEntry, buffer));
			target_entry.buffer = convert_buffer(entry.buffer, allocator);
			target_entry.image = image::convert(entry.image, assets);

			const auto& record = source->records[i];
			auto& target_record = converted->records[i];
			target_record.flags = record.flags;
			target_record.scale = record.scale;
			target_record.pictureShare = record.pictureShare;
			std::memcpy(&target_record.tilt, &record.tilt, sizeof(KlfRecord) - offsetof(KlfRecord, tilt));
		}

		return converted;
	}
}
