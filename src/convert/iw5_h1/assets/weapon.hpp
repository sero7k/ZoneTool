#pragma once
#include "../include.hpp"

namespace zonetool::iw5::converter::h1
{
	namespace weapon
	{
		void dump(zonetool::iw5::WeaponCompleteDef* asset);
	}

	namespace attachment
	{
		void dump(zonetool::iw5::WeaponAttachment* asset);
	}
}
