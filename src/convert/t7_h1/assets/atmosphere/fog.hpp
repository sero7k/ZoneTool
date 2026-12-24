#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::atmosphere::fog
{
	std::string make_script(const map_source& source); // maps/createart/<map>_fog_hdr.gsc
	bool is_in_sky(const map_source& source); // the sky image holds the fog
}
