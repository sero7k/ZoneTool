#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class keybinds : public walked_asset<keybinds, Keybinds, ASSET_TYPE_KEYBINDS>
	{
	public:
		static constexpr auto folder = "keybinds";
		static constexpr auto extension = ".keybindsb";

		template <typename Walk>
		static void walk(Walk walk, Keybinds& asset);
	};

	extern template class walked_asset<keybinds, Keybinds, ASSET_TYPE_KEYBINDS>;
}
