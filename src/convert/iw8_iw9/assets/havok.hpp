#pragma once

namespace zonetool::iw8::converter::iw9::havok
{
	enum class type_storage
	{
		compendium,
		inline_types,
	};

	std::optional<std::string> convert_tagfile(std::string_view data, std::string_view asset_name, type_storage storage);
	std::optional<std::string> empty_shape_list(std::string_view asset_name, type_storage storage);
	void dump_physics_asset(PhysicsAsset* asset);
}
