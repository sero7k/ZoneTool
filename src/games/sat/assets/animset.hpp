#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class animset : public walked_asset<animset, Animset, ASSET_TYPE_XANIMSET>
	{
	public:
		static constexpr auto folder = "animset";
		static constexpr auto extension = ".animsetb";

		template <typename Walk>
		static void walk(Walk walk, Animset& asset);
	};

	class animset_state : public walked_asset<animset_state, XAnimSetState, ASSET_TYPE_XANIMSETSTATE>
	{
	public:
		static constexpr auto folder = "animsetstate";
		static constexpr auto extension = ".animsetstateb";

		template <typename Walk>
		static void walk(Walk walk, XAnimSetState& asset);
	};

	class animset_alias : public walked_asset<animset_alias, XAnimSetAlias, ASSET_TYPE_XANIMSETALIAS>
	{
	public:
		static constexpr auto folder = "animsetalias";
		static constexpr auto extension = ".animsetaliasb";

		template <typename Walk>
		static void walk(Walk walk, XAnimSetAlias& asset);
	};

	class ai_asm : public walked_asset<ai_asm, ASM, ASSET_TYPE_AI_ASM>
	{
	public:
		static constexpr auto folder = "aiasm";
		static constexpr auto extension = ".aiasmb";

		template <typename Walk>
		static void walk(Walk walk, ASM& asset);
	};

	class ai_anim_settings : public walked_asset<ai_anim_settings, AIAnimSettings, ASSET_TYPE_AIANIMSETTINGS>
	{
	public:
		static constexpr auto folder = "aianimsettings";
		static constexpr auto extension = ".aianimsettingsb";

		template <typename Walk>
		static void walk(Walk walk, AIAnimSettings& asset);
	};

	extern template class walked_asset<animset, Animset, ASSET_TYPE_XANIMSET>;
	extern template class walked_asset<animset_state, XAnimSetState, ASSET_TYPE_XANIMSETSTATE>;
	extern template class walked_asset<animset_alias, XAnimSetAlias, ASSET_TYPE_XANIMSETALIAS>;
	extern template class walked_asset<ai_anim_settings, AIAnimSettings, ASSET_TYPE_AIANIMSETTINGS>;
	extern template class walked_asset<ai_asm, ASM, ASSET_TYPE_AI_ASM>;
}
