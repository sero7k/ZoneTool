#pragma once
#include "mapents.hpp"
#include "spline.hpp"

namespace zonetool::t9::converter::t7::placed_models
{
	struct placed_model
	{
		const XModel* model;
		StaticModelPlacement placement;
		std::optional<spline::deformer> bend;
		bool destructible = false; // its entity stops the bullets
	};

	DirectX::XMVECTOR make_rotation(const float* angles);
	const VehicleAssemblyPart* find_vehicle_part(const mapents::placed_vehicle& vehicle);
	std::vector<placed_model> find_vehicles(const EntityList* entities, bool with_destructibles);
	std::vector<placed_model> find_scene_props(const EntityList* entities);
	std::vector<placed_model> find_all(const Districts* asset, const EntityList* entities);
}
