#pragma once
#include "map_rules.hpp"
#include "mapents.hpp"
#include "spline.hpp"
#include "xmodel.hpp"

namespace zonetool::t9::converter::t7::placed_models
{
	using xmodel::attached_model;

	struct placed_model
	{
		const XModel* model;
		StaticModelPlacement placement;
		std::optional<spline::deformer> bend;
		bool destructible = false; // its entity stops the bullets
		const map_rules::prop_group* group = nullptr;
	};

	DirectX::XMVECTOR make_rotation(const float* angles);
	StaticModelPlacement place_child(const StaticModelPlacement& parent, DirectX::FXMVECTOR rotation, const float* origin);
	const VehicleAssemblyPart* find_vehicle_part(const mapents::placed_vehicle& vehicle);
	const XModel* find_vehicle_wreck(const mapents::placed_vehicle& vehicle);
	std::vector<attached_model> find_vehicle_plates(const mapents::placed_vehicle& vehicle);
	const XModel* find_prop_model(const mapents::destructible_prop& prop);
	std::vector<placed_model> find_vehicles(const EntityList* entities, bool with_destructibles);
	std::vector<placed_model> find_scene_props(const EntityList* entities);
	std::vector<placed_model> find_script_clips();
	std::vector<placed_model> find_all(const Districts* asset, const EntityList* entities);
}
