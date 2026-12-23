#pragma once
#include "spline.hpp"

namespace zonetool::t9::converter::t7::placed_models
{
	struct placed_model
	{
		const XModel* model;
		StaticModelPlacement placement;
		std::optional<spline::deformer> bend;
	};

	DirectX::XMVECTOR make_rotation(const float* angles);
	std::vector<placed_model> find_dyn_models(const ClipMap* clip_map);
	std::vector<placed_model> find_vehicles(const EntityList* entities);
	std::vector<placed_model> find_scene_props(const EntityList* entities);
	std::vector<placed_model> find_all(const Districts* asset, const ClipMap* clip_map, const EntityList* entities);
}
