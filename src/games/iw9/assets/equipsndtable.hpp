#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class equipment_sound_table : public walked_asset<equipment_sound_table, EquipmentSoundTable, ASSET_TYPE_EQUIPMENT_SND_TABLE>
	{
	public:
		static constexpr auto folder = "equipmentsoundtable";
		static constexpr auto extension = ".equipmentsoundtableb";

		template <typename Walk>
		static void walk(Walk walk, EquipmentSoundTable& asset);
	};

	extern template class walked_asset<equipment_sound_table, EquipmentSoundTable, ASSET_TYPE_EQUIPMENT_SND_TABLE>;
}
