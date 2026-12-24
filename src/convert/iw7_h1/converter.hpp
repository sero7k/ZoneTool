#pragma once

#include "include.hpp"

#include "assets/aipaths.hpp"
#include "assets/clipmap.hpp"
#include "assets/comworld.hpp"
#include "assets/fxworld.hpp"
#include "assets/gfximage.hpp"
#include "assets/gfxworld.hpp"
#include "assets/material.hpp"
#include "assets/particle_system.hpp"
#include "assets/scriptfile.hpp"
#include "assets/sound.hpp"
#include "assets/techset.hpp"
#include "assets/weapon.hpp"
#include "assets/xmodel.hpp"
#include "assets/xsurface.hpp"

namespace zonetool::iw7::converter::h1
{
	struct csv_row
	{
		std::string type;
		std::string name;
		bool referenced;
	};

	void write_csv(const std::string& zone_name);
}
