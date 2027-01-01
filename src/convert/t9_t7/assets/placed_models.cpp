#include <std_include.hpp>
#include "../include.hpp"
#include "destructibles.hpp"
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

		const VehicleAssembly* find_assembly(const mapents::placed_vehicle& vehicle)
		{
			return static_cast<const VehicleAssembly*>(db_find_asset(ASSET_TYPE_VEHICLEASSEMBLY, xhash_name(xhash(vehicle.assembly))));
		}
	}

	const VehicleAssemblyPart* find_vehicle_part(const mapents::placed_vehicle& vehicle)
	{
		const auto rate = [](const XHash& slot, const std::string& wanted)
		{
			return !wanted.empty() && slot.value == xhash(wanted).value ? 2 : !slot.value ? 1 : 0;
		};

		const auto* assembly = find_assembly(vehicle);
		const VehicleAssemblyPart* result = nullptr;
		auto best = -1;
		for (auto i = 0ull; assembly && assembly->destructibleParts && i < assembly->destructiblePartCount; i++)
		{
			const auto& part = assembly->destructibleParts[i];
			if (part.preset.value != xhash(vehicle.preset).value || !part.model)
			{
				continue;
			}

			const auto score = rate(part.envSlot, vehicle.env_slot) * 3 + rate(part.localeSlot, vehicle.locale_slot);
			if (score > best)
			{
				best = score;
				result = &part;
			}
		}

		return result;
	}

	const XModel* find_vehicle_wreck(const mapents::placed_vehicle& vehicle)
	{
		const auto* assembly = find_assembly(vehicle);
		const std::span wrecks(assembly ? assembly->wrecks : nullptr, assembly && assembly->wrecks ? assembly->wreckCount : 0);
		const auto found = std::ranges::find_if(wrecks, [&](const VehicleAssemblyPart& part) { return part.preset.value == xhash(vehicle.preset).value; });
		const auto* model = found != wrecks.end() && found->model ? xmodel::find_loaded_model(found->model) : nullptr;
		return model && !zonetool::t9::xmodel::is_placeholder(model) ? model : nullptr;
	}

	std::vector<attached_model> find_vehicle_plates(const mapents::placed_vehicle& vehicle)
	{
		std::vector<attached_model> plates;
		const auto* assembly = find_assembly(vehicle);
		const auto* part = find_vehicle_part(vehicle);
		for (auto i = 0ull; part && part->tagModels && i < part->tagModelCount; i++)
		{
			const auto& entry = part->tagModels[i];
			if (entry.tag >= assembly->tagCount || entry.modelList >= assembly->modelListCount || !assembly->modelLists[entry.modelList].modelCount)
			{
				continue;
			}

			const auto& tag = assembly->tags[entry.tag];
			const auto* model = xmodel::find_loaded_model(assembly->modelLists[entry.modelList].models[0]); // TODO: which plate of the list T9 takes
			const auto base = xmodel::find_tag(part->model, tag.name);
			if (!base || zonetool::t9::xmodel::is_placeholder(model))
			{
				ZONETOOL_WARNING("vehicle \"%s\": number plate %llu is not converted", vehicle.assembly.data(), i);
				continue;
			}

			plates.push_back(xmodel::attach(model, tag.name, base, tag.origin, tag.angles));
		}

		return plates;
	}

	DirectX::XMVECTOR make_rotation(const float* angles)
	{
		const auto radians = std::numbers::pi_v<float> / 180.0f;
		return DirectX::XMQuaternionMultiply(DirectX::XMQuaternionMultiply(
			DirectX::XMQuaternionRotationAxis(DirectX::XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f), angles[2] * radians),
			DirectX::XMQuaternionRotationAxis(DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f), angles[0] * radians)),
			DirectX::XMQuaternionRotationAxis(DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), angles[1] * radians));
	}

	const XModel* find_prop_model(const mapents::destructible_prop& prop)
	{
		return static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, prop.model));
	}

	std::vector<placed_model> find_vehicles(const EntityList* entities, const bool with_destructibles)
	{
		std::vector<placed_model> models;
		const auto vehicles = mapents::find_destructible_vehicles(entities);
		for (const auto& vehicle : vehicles)
		{
			const auto destructible = destructibles::dump(vehicle);
			if (destructible && !with_destructibles)
			{
				continue;
			}

			if (const auto* part = find_vehicle_part(vehicle))
			{
				models.emplace_back(part->model, make_placement(vehicle.origin.data(), vehicle.angles.data(), vehicle.scale), std::nullopt, destructible);
				continue;
			}

			ZONETOOL_WARNING("placed models: vehicle \"%s\" preset \"%s\" has no model", vehicle.assembly.data(), vehicle.preset.data());
		}

		ZONETOOL_INFO("placed models: %zu of %zu vehicles", models.size(), vehicles.size());
		for (const auto& prop : mapents::find_destructible_props(entities))
		{
			if (with_destructibles && prop.clips.empty() && destructibles::convert_prop(prop))
			{
				models.emplace_back(find_prop_model(prop), make_placement(prop.origin.data(), prop.angles.data(), prop.scale), std::nullopt, true);
			}
		}

		return models;
	}

	StaticModelPlacement place_child(const StaticModelPlacement& parent, const DirectX::FXMVECTOR rotation, const float* origin)
	{
		auto parent_rotation = DirectX::XMLoadFloat4(reinterpret_cast<const DirectX::XMFLOAT4*>(parent.quat));
		parent_rotation = DirectX::XMQuaternionEqual(parent_rotation, DirectX::XMVectorZero()) ? DirectX::XMQuaternionIdentity() : DirectX::XMQuaternionNormalize(parent_rotation);

		StaticModelPlacement result{};
		result.scale = parent.scale > 0.0f ? parent.scale : 1.0f;
		DirectX::XMStoreFloat4(reinterpret_cast<DirectX::XMFLOAT4*>(result.quat), DirectX::XMQuaternionMultiply(rotation, parent_rotation));
		DirectX::XMFLOAT3 offset{};
		DirectX::XMStoreFloat3(&offset, DirectX::XMVector3Rotate(DirectX::XMVectorSet(origin[0], origin[1], origin[2], 0.0f), parent_rotation));
		result.origin[0] = parent.origin[0] + result.scale * offset.x;
		result.origin[1] = parent.origin[1] + result.scale * offset.y;
		result.origin[2] = parent.origin[2] + result.scale * offset.z;
		return result;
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
					if (model && (!scene.plays || !scene_props::dump_object(list.objects[k], scene.waits)))
					{
						models.emplace_back(model, placement);
					}
				}
			}
		}

		ZONETOOL_INFO("placed models: %zu models of %zu scenes", models.size(), scenes.size());
		return models;
	}

	std::vector<placed_model> find_script_clips()
	{
		std::vector<placed_model> models;
		for (const auto& clip : map_rules::find_script_clips())
		{
			const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(xhash(clip.model))));
			if (!model || zonetool::t9::xmodel::is_placeholder(model))
			{
				ZONETOOL_WARNING("collision model \"%s\" of the map script is not loaded", clip.model.data());
				continue;
			}

			models.emplace_back(model, make_placement(clip.origin.data(), clip.angles.data(), 1.0f));
		}

		return models;
	}

	std::vector<placed_model> find_all(const Districts* asset, const EntityList* entities)
	{
		std::vector<placed_model> models;
		const auto* world = asset ? gfxworld::find_world(asset) : nullptr;
		for (const auto& instance : asset ? map_rules::read_static_models(asset) : std::vector<static_model_instance>{})
		{
			const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(instance.model)));
			if (!model || !world)
			{
				continue;
			}

			if (instance.deformation_index == 0xFFFFFFFF)
			{
				models.emplace_back(model, instance.placement, std::nullopt, false, map_rules::find_model_group(instance));
			}
			else if (spline::deformer bend(world, spline::find_model(world, instance.deformation_index)); bend)
			{
				models.emplace_back(model, instance.placement, std::move(bend));
			}
		}

		for (const auto& list : {find_vehicles(entities, true), find_scene_props(entities), find_script_clips()})
		{
			models.insert(models.end(), list.begin(), list.end());
		}

		return models;
	}
}
