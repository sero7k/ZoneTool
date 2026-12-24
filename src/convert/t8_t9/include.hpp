#pragma once

#include <t8/t8.hpp>
#include <t9/t9.hpp>

namespace zonetool::t8::converter::t9
{
	struct converted_assets // T9 assets of a T8 zone, each one time
	{
		utils::memory::allocator allocator;
		std::unordered_map<const void*, void*> known;

		template <typename T>
		std::pair<T*, bool> add(const void* source)
		{
			auto& entry = this->known[source];
			const auto is_new = entry == nullptr;
			if (is_new)
			{
				entry = this->allocator.allocate<T>();
			}

			return {static_cast<T*>(entry), is_new};
		}
	};

	inline zonetool::t9::XHash convert_name(const XHash& name)
	{
		zonetool::t9::XHash converted{};
		converted.value = name.value;
		return converted;
	}

	template <typename T>
	const T* resolve(const std::int32_t type, const T* asset) // a reference holds the name only, bit 63 is set
	{
		if (!asset || !(asset->name.value >> 63))
		{
			return asset;
		}

		const auto* loaded = static_cast<const T*>(db_find_asset(type, xhash_name(asset->name)));
		return loaded ? loaded : asset;
	}
}
