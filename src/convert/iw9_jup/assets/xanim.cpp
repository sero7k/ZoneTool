#include <std_include.hpp>

#include "../include.hpp"
#include "xanim.hpp"

namespace zonetool::iw9::converter::jup::xanim
{
	namespace
	{
		namespace target = zonetool::jup;

		target::XAnimParts* convert(XAnimParts* asset, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::XAnimParts) - offsetof(target::XAnimParts, names) == sizeof(XAnimParts) - offsetof(XAnimParts, names));

			const auto result = allocator.allocate<target::XAnimParts>();
			result->name.value = asset->name.value;
			std::memcpy(&result->names, &asset->names, sizeof(target::XAnimParts) - offsetof(target::XAnimParts, names));
			return result;
		}
	}

	void dump(XAnimParts* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::xanim_parts::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_XANIMPARTS), target::get_asset_name(target::ASSET_TYPE_XANIMPARTS, converted));
	}
}
