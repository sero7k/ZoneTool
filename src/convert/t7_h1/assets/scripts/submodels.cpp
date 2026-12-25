#include <std_include.hpp>
#include "submodels.hpp"
#include "../mapents.hpp"
#include "../xmodel.hpp"
#include "../mapents/destructibles.hpp"

#include <t7_iw7/map_common.hpp>

namespace zonetool::t7::converter::h1::scripts::submodels
{
	namespace
	{
		constexpr auto script_functions = R"(
add_submodel( owner, model, tag, offset, angles )
{
    if ( !isdefined( level.submodels[owner] ) )
        level.submodels[owner] = [];

    part = spawnstruct();
    part.model = model;
    part.tag = tag;
    part.offset = offset;
    part.angles = angles;
    level.submodels[owner][level.submodels[owner].size] = part;
}

show_submodels()
{
    if ( !isdefined( level.submodels[self.model] ) )
        return;

    foreach ( part in level.submodels[self.model] )
    {
        if ( part.tag == "" )
        {
            self attach( part.model );
            continue;
        }

        ent = spawn( "script_model", self.origin );
        ent setmodel( part.model );
        ent.script_gameobjectname = self.script_gameobjectname;
        ent linkto( self, part.tag, part.offset, part.angles );
    }
}
)";

		std::vector<const XModel*> get_placed_models(const map_source& source)
		{
			std::vector<const XModel*> models;
			const auto add = [&](const XModel* model)
			{
				if (model && model->name && model->submodels && !std::ranges::contains(models, model))
				{
					models.push_back(model);
				}
			};

			for (const auto& ent : mapents::read_source(source))
			{
				for (const auto& spawn : iw7::map::auto_run_scene(ent))
				{
					add(spawn.model);
				}

				const auto* bundle = ent.is("auto-run", "init") ? ent.get("scriptbundlename") : nullptr;
				for (const auto& spawn : bundle ? iw7::map::resolve_scriptbundle_scene(*bundle) : std::vector<iw7::map::scene_spawn>{})
				{
					add(spawn.model);
				}

				const auto* name = ent.get("model");
				if (name && ent.is("classname", "script_model") && !mapents::destructibles::find(ent))
				{
					add(iw7::find_asset<XModel>(ASSET_TYPE_XMODEL, name->data()));
				}
			}

			return models;
		}
	}

	std::string functions()
	{
		return script_functions;
	}

	std::string make(const map_source& source)
	{
		std::string precaches;
		std::string parts;
		for (const auto* model : get_placed_models(source))
		{
			const auto owner = xmodel::use(model);
			for (const auto& part : std::span(model->submodels, model->numSubmodels)) // 0x14233DE00
			{
				const auto* bone = part.boneName ? SL_ConvertToString(part.boneName) : ""; // "" joins the bones by name
				const auto name = xmodel::use(part.model);
				if (owner.empty() || name.empty() || (*bone && iw7::map::bone_index(model, bone) < 0))
				{
					ZONETOOL_WARNING("XModel \"%s\": its part \"%s\" is left out", model->name, name.data());
					continue;
				}

				precaches += std::format("    precachemodel( \"{}\" );\n", name);
				parts += std::format("    add_submodel( \"{}\", \"{}\", \"{}\", ( {:.3f}, {:.3f}, {:.3f} ), ( {:.3f}, {:.3f}, {:.3f} ) );\n", owner, name, bone,
					part.trans[0], part.trans[1], part.trans[2], part.rot[0], part.rot[1], part.rot[2]);
			}
		}

		return precaches + parts;
	}
}
