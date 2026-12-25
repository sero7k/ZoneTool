#pragma once

#include "../include.hpp"
#include "xmodel/skeleton.hpp"

namespace zonetool::t7::converter::h1::xmodel
{
	struct part
	{
		const XModel* model;
		std::string bone; // "" is the root
		skeleton::placement place;
		skeleton::shown state = skeleton::shown::always;
	};

	struct overlay // a second surface on the surfaces of a material
	{
		const Material* below;
		std::string material;
	};

	struct additions
	{
		float mesh_scale = 1.0f; // of the base
		std::vector<part> parts;
		std::vector<overlay> overlays;
		std::set<std::string> hidden_bones; // H1 hides whole surfaces (0x658D10)
		std::map<std::string, std::set<std::string>> tag_groups; // a new bone that hides the surfaces of these bones
		std::vector<std::pair<std::string, std::string>> second_names; // a bone, the name of its copy
		std::set<std::string> taken_bones; // H1 hides a name in all models of a gun (0x2BC0A0)
	};

	std::string use(const XModel* asset, float mesh_scale = 1.0f); // dumps it once, returns the H1 name
	std::string use_merged(const std::string& name, const XModel* base, const additions& added);
	std::string use_attached(const std::string& name, const std::string& root, const additions& added); // on a root bone without surfaces
	bool has_physics(const std::string& name); // a phys_collmap of that name
	void finish(const map_source& source);
	void clear();
}
