#pragma once
#include "../geometry.hpp"

namespace zonetool::h1::converter::t7::navmesh
{
	std::vector<zonetool::t7::hkcdStaticTreeNode6> make_face_tree(const std::vector<geometry::box>& faces, const geometry::box& domain);
}
