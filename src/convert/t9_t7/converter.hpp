#pragma once

#include "include.hpp"

#include "assets/clipmap.hpp"
#include "assets/comworld.hpp"
#include "assets/destructibles.hpp"
#include "assets/dynents.hpp"
#include "assets/fx.hpp"
#include "assets/gfxworld.hpp"
#include "assets/light_effects.hpp"
#include "assets/scene_props.hpp"
#include "assets/script.hpp"
#include "assets/navmesh.hpp"
#include "assets/sea.hpp"
#include "assets/sound.hpp"
#include "assets/sun.hpp"
#include "assets/lens_flare.hpp"
#include "assets/glasses.hpp"
#include "assets/image.hpp"
#include "assets/mapents.hpp"
#include "assets/material.hpp"
#include "assets/minimap.hpp"
#include "assets/prop_list.hpp"
#include "assets/reference_map.hpp"
#include "assets/voice.hpp"
#include "assets/weapon.hpp"
#include "assets/xanim.hpp"
#include "assets/xcam.hpp"
#include "assets/xmodel.hpp"

namespace zonetool::t9::converter::t7
{
	struct native_collision // of a source whose clip map is not the one of T9
	{
		std::vector<ClipMapMesh> brush_models; // only their bounds, brush model 1 and up
		std::vector<mapents::brush_entity> brush_entities;
		std::vector<glasses::pane> panes;
		std::vector<clipmap::ladder> ladders;
		std::function<std::optional<clipmap::ground_query>(const std::string& map_name)> build;
	};

	void set_native_collision(native_collision collision);
	const native_collision& get_native_collision();
	void set_source_game(const std::string& name);
}
