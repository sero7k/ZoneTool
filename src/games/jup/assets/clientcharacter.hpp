#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class client_character : public walked_asset<client_character, ClientCharacter, ASSET_TYPE_CLIENT_CHARACTER>
	{
	public:
		static constexpr auto folder = "clientcharacter";
		static constexpr auto extension = ".clientcharacterb";

		template <typename Walk>
		static void walk(Walk walk, ClientCharacter& asset);
	};

	extern template class walked_asset<client_character, ClientCharacter, ASSET_TYPE_CLIENT_CHARACTER>;
}
