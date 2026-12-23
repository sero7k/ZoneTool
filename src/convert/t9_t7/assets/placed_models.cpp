#include <std_include.hpp>
#include "../include.hpp"
#include "placed_models.hpp"
#include "gfxworld.hpp"
#include "mapents.hpp"
#include "scene_props.hpp"
#include <t9/assets/gfxworld.hpp>

namespace zonetool::t9::converter::t7::placed_models
{
	namespace
	{
		StaticModelPlacement make_placement(const float* origin, const float* angles, const float scale)
		{
			StaticModelPlacement placement{};
			DirectX::XMStoreFloat4(reinterpret_cast<DirectX::XMFLOAT4*>(placement.quat), make_rotation(angles));
			std::copy_n(origin, 3, placement.origin);
			placement.scale = scale;
			return placement;
		}

		const XModel* find_vehicle_model(const mapents::placed_vehicle& vehicle)
		{
			const auto* assembly = static_cast<const VehicleAssembly*>(db_find_asset(ASSET_TYPE_VEHICLEASSEMBLY, xhash_name(xhash(vehicle.assembly))));
			const XModel* model = nullptr;
			auto best = -1;
			for (auto i = 0ull; assembly && assembly->destructibleParts && i < assembly->destructiblePartCount; i++)
			{
				const auto& part = assembly->destructibleParts[i];
				if (part.preset.value != xhash(vehicle.preset).value || part.variant.value || !part.model)
				{
					continue;
				}

				const auto score = !vehicle.locale_slot.empty() && part.localeSlot.value == xhash(vehicle.locale_slot).value ? 2 : !part.localeSlot.value ? 1 : 0;
				if (score > best)
				{
					best = score;
					model = part.model;
				}
			}

			return model;
		}
	}

	DirectX::XMVECTOR make_rotation(const float* angles)
	{
		const auto radians = std::numbers::pi_v<float> / 180.0f;
		return DirectX::XMQuaternionMultiply(DirectX::XMQuaternionMultiply(
			DirectX::XMQuaternionRotationAxis(DirectX::XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f), angles[2] * radians),
			DirectX::XMQuaternionRotationAxis(DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f), angles[0] * radians)),
			DirectX::XMQuaternionRotationAxis(DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), angles[1] * radians));
	}

	std::vector<placed_model> find_dyn_models(const ClipMap* clip_map) // TODO: BO3 dynents, drawn as static models
	{
		std::vector<placed_model> models;
		auto unknown = 0u;
		auto without_model = 0u;
		for (auto i = 0u; clip_map && clip_map->dynModels && i < clip_map->dynModelCount; i++)
		{
			const auto& source = clip_map->dynModels[i];
			const auto* dyn_model = source.dynModel;
			if (dyn_model && !dyn_model->model1)
			{
				dyn_model = static_cast<const DynModel*>(db_find_asset(ASSET_TYPE_DYNMODEL, xhash_name(dyn_model->name)));
			}

			if (!dyn_model)
			{
				unknown++;
				continue;
			}

			if (!dyn_model->model1)
			{
				without_model++;
				continue;
			}

			auto& placed = models.emplace_back(dyn_model->model1);
			std::ranges::copy(source.quat, placed.placement.quat);
			std::ranges::copy(source.origin, placed.placement.origin);
			placed.placement.scale = source.scale;
		}

		ZONETOOL_INFO("placed models: %zu of %u dyn models, %u not in a loaded zone, %u without a model", models.size(), clip_map ? clip_map->dynModelCount : 0u, unknown, without_model);
		return models;
	}

	std::vector<placed_model> find_vehicles(const EntityList* entities) // TODO: BO3 destructibles, drawn as static models
	{
		std::vector<placed_model> models;
		const auto vehicles = mapents::find_destructible_vehicles(entities);
		for (const auto& vehicle : vehicles)
		{
			if (const auto* model = find_vehicle_model(vehicle))
			{
				models.emplace_back(model, make_placement(vehicle.origin.data(), vehicle.angles.data(), vehicle.scale));
				continue;
			}

			ZONETOOL_WARNING("placed models: vehicle \"%s\" preset \"%s\" has no model", vehicle.assembly.data(), vehicle.preset.data());
		}

		ZONETOOL_INFO("placed models: %zu of %zu destructible vehicles", models.size(), vehicles.size());
		return models;
	}

	std::vector<placed_model> find_scene_props(const EntityList* entities) // the animated ones are in the client script
	{
		std::vector<placed_model> models;
		const auto scenes = mapents::find_scenes(entities);
		for (const auto& scene : scenes)
		{
			const auto* bundle = static_cast<const ScriptBundle*>(db_find_asset(ASSET_TYPE_SCRIPTBUNDLE, scene.bundle));
			if (!bundle)
			{
				ZONETOOL_WARNING("placed models: scene \"%s\" is in no loaded zone", scene.bundle.data());
				continue;
			}

			const auto placement = make_placement(scene.origin.data(), scene.angles.data(), scene.scale);
			for (auto i = 0ull; bundle->object.lists && i < bundle->object.listCount; i++)
			{
				const auto& list = bundle->object.lists[i];
				for (auto k = 0ull; list.objects && k < list.objectCount; k++)
				{
					const auto* model = scene_props::find_model(list.objects[k]);
					if (model && !scene_props::find_animation(list.objects[k], model))
					{
						models.emplace_back(model, placement);
					}
				}
			}
		}

		ZONETOOL_INFO("placed models: %zu models of %zu scenes", models.size(), scenes.size());
		return models;
	}

	std::vector<placed_model> find_all(const Districts* asset, const ClipMap* clip_map, const EntityList* entities)
	{
		std::vector<placed_model> models;
		const auto* world = asset ? gfxworld::find_world(asset) : nullptr;
		for (const auto& instance : asset ? zonetool::t9::read_static_models(asset) : std::vector<static_model_instance>{})
		{
			const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(instance.model)));
			if (!model || !world)
			{
				continue;
			}

			if (instance.deformation_index == 0xFFFFFFFF)
			{
				models.emplace_back(model, instance.placement);
			}
			else if (spline::deformer bend(world, spline::find_model(world, instance.deformation_index)); bend)
			{
				models.emplace_back(model, instance.placement, std::move(bend));
			}
		}

		for (const auto& list : {find_dyn_models(clip_map), find_vehicles(entities), find_scene_props(entities)})
		{
			models.insert(models.end(), list.begin(), list.end());
		}

		return models;
	}
}
