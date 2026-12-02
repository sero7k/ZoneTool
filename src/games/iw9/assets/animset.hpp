#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class animset : public walked_asset<animset, Animset, ASSET_TYPE_AI_ANIM_SET>
	{
	public:
		static constexpr auto folder = "animset";
		static constexpr auto extension = ".animsetb";

		template <typename Walk>
		static void walk(Walk walk, Animset& asset);
	};

	class ai_asm : public walked_asset<ai_asm, ASM, ASSET_TYPE_AI_ASM>
	{
	public:
		static constexpr auto folder = "aiasm";
		static constexpr auto extension = ".aiasmb";

		template <typename Walk>
		static void walk(Walk walk, ASM& asset);
	};

	extern template class walked_asset<animset, Animset, ASSET_TYPE_AI_ANIM_SET>;
	extern template class walked_asset<ai_asm, ASM, ASSET_TYPE_AI_ASM>;
}
