#include <std_include.hpp>
#include "prop_list.hpp"
#include "map_rules.hpp"
#include "mapents.hpp"
#include "placed_models.hpp"
#include "scene_props.hpp"
#include "siege.hpp"
#include "xmodel.hpp"
#include "gfxworld.hpp"

#include <io/filesystem.hpp>

namespace zonetool::t9::converter::t7::prop_list
{
	namespace
	{
		std::string get_kind(const GfxWorld* world, const static_model_instance& instance)
		{
			if (const auto* group = map_rules::find_model_group(instance); group && group->modes.empty())
			{
				return "rule";
			}

			const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(instance.model)));
			if (!model || zonetool::t9::xmodel::is_placeholder(model))
			{
				return "unloaded";
			}

			if (instance.deformation_index != 0xFFFFFFFF)
			{
				return "bent";
			}

			if (xmodel::is_water(model))
			{
				return "water";
			}

			if (siege::find_animation(world, instance))
			{
				return "siege";
			}

			return instance.group ? "group" : "static";
		}

		std::string make_row(const std::string_view kind, const std::string_view model, const float* origin, const std::string_view note = {})
		{
			return std::format("{},{},{:.2f},{:.2f},{:.2f},{}\n", kind, model, origin[0], origin[1], origin[2], note);
		}

		std::string make_scene_rows(const XModel* model, const StaticModelPlacement& placement) // a scene can hold an empty model that carries the drawn ones
		{
			auto text = scene_props::is_drawn(model) ? make_row("scene", xhash_name(model->name), placement.origin) : std::string();
			for (const auto& attachment : xmodel::find_attachments(model))
			{
				text += make_scene_rows(attachment.model, placed_models::place_child(placement, DirectX::XMLoadFloat4(&attachment.rotation), attachment.origin.data()));
			}

			return text;
		}
	}

	void dump(const Districts* asset, const EntityList* entities)
	{
		std::string text;
		const auto* world = gfxworld::find_world(asset);
		for (const auto& instance : zonetool::t9::read_static_models(asset))
		{
			text += make_row(get_kind(world, instance), xhash_name(instance.model), instance.placement.origin);
		}

		for (const auto& entity : mapents::find_models(entities))
		{
			const auto origin = mapents::parse_origin(mapents::find_value(entity, "origin"));
			text += make_row(mapents::find_value(entity, "classname"), mapents::find_value(entity, "model"), origin.data(), mapents::find_value(entity, "targetname"));
		}

		for (const auto& vehicle : mapents::find_destructible_vehicles(entities))
		{
			text += make_row("vehicle", vehicle.assembly, vehicle.origin.data(), vehicle.preset);
		}

		for (const auto& scene : mapents::find_scenes(entities))
		{
			text += scene_props::is_animated(scene) ? make_row("scene", scene.bundle, scene.origin.data(), "plays") : "";
		}

		for (const auto& placed : placed_models::find_scene_props(entities))
		{
			text += make_scene_rows(xmodel::find_loaded_model(placed.model), placed.placement);
		}

		filesystem::file file("props.csv");
		file.open("wb");
		file.write(text);
		file.close();
	}
}
