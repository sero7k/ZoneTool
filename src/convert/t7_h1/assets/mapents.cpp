#include <std_include.hpp>
#include "mapents.hpp"
#include "clipmap.hpp"
#include "mapents/client_triggers.hpp"
#include "mapents/destructibles.hpp"
#include "mapents/entities.hpp"
#include "scripts/destructible_script.hpp"
#include "scripts/map_module.hpp"

#include <h1/assets/mapents.hpp>
#include <h1/assets/netconststrings.hpp>

#include <utils/string.hpp>

#include <xsk/gsc/engine/h1.hpp>

namespace zonetool::t7::converter::h1::mapents
{
	namespace
	{
		std::optional<std::vector<entity>> converted_entities;

		constexpr const char* net_const_string_tags[target::NETCONSTSTRINGTYPE_ASSET_COUNT]
		{
			"mdl", "mat", "rmb", "veh", "vfx", "loc", "snd", "sbx", "snl", "shk", "mnu", "tag",
			"hic", "nps", "mic", "sel", "wep", "att", "hnt", "anm", "fxt", "acl", "lui", "lsr",
		};

		constexpr const char* gametype_models[] // of common_mp, in every stock map
		{
			"com_bomb_objective",
			"com_bomb_objective_d",
			"com_cellphone_on",
			"com_plasticcase_beige_big",
			"h1_flag_mp_ctf_arab_blue",
			"h1_flag_mp_ctf_arab_red",
			"laptop_toughbook_01_open",
		};

		std::string write_token_entities(const std::vector<entity>& entities)
		{
			auto context = std::make_unique<xsk::gsc::h1::context>(xsk::gsc::instance::server);
			context->init(xsk::gsc::build::prod, {});
			std::string result;
			for (const auto& ent : entities)
			{
				result += "{\n";
				for (const auto& pair : ent.keys)
				{
					result += std::format("{} \"{}\"\n", context->token_id(utils::string::to_lower(pair.key)), pair.value);
				}

				result += "}\n";
			}

			return result;
		}

		void dump_net_const_strings(const map_source& source, const std::vector<entity>& entities)
		{
			std::set<std::string> models(std::begin(gametype_models), std::end(gametype_models));
			for (const auto& ent : entities)
			{
				const auto* model = ent.get("model");
				if (model && !model->empty() && !model->starts_with('*') && !model->starts_with('?'))
				{
					models.insert(*model);
				}
			}

			for (const auto& model : scripts::destructible_script::models())
			{
				models.insert(model);
			}

			for (const auto& model : scripts::map_module::get(source).models)
			{
				models.insert(model);
			}

			std::vector<const char*> model_list;
			for (const auto& model : models)
			{
				model_list.push_back(model.data());
			}

			for (auto type = 0; type < target::NETCONSTSTRINGTYPE_ASSET_COUNT; type++)
			{
				const auto name = std::format("ncs_{}_level", net_const_string_tags[type]);
				target::NetConstStrings asset{};
				asset.name = name.data();
				asset.stringType = static_cast<target::NetConstStringType>(type);
				asset.sourceType = target::NETCONSTSTRINGSOURCE_MAP;
				if (type == target::NETCONSTSTRINGTYPE_XMODEL)
				{
					asset.entryCount = static_cast<unsigned int>(model_list.size());
					asset.stringList = model_list.data();
				}

				target::net_const_strings::dump(&asset);
				add_csv_row("netconststrings", name);
			}
		}
	}

	std::vector<entity> read_source(const map_source& source)
	{
		const auto* ents = source.map_ents ? source.map_ents : source.clip_map ? source.clip_map->mapEnts : nullptr;
		if (!ents || !ents->entityString)
		{
			return {};
		}

		return iw7::map_entities::parse(std::string(ents->entityString, strnlen(ents->entityString, ents->numEntityChars)));
	}

	const std::vector<entity>& get_entities(const map_source& source)
	{
		if (!converted_entities)
		{
			utils::memory::allocator allocator;
			target::MapTriggers triggers{};
			clipmap::convert_triggers(source, triggers, allocator);
			converted_entities = convert_entities(source, triggers);
		}

		return *converted_entities;
	}

	void clear()
	{
		destructibles::clear();
		converted_entities.reset();
	}

	std::string entity_text(const map_source& source)
	{
		return iw7::map_entities::write(get_entities(source));
	}

	void dump(const map_source& source)
	{
		const auto& converted = get_entities(source);
		if (converted.empty())
		{
			ZONETOOL_WARNING("mapents: \"%s\" has no entities", source.map.data());
			return;
		}

		utils::memory::allocator allocator;
		const auto name = bsp_name(source);
		const auto text = write_token_entities(converted);
		target::MapEnts asset{};
		asset.name = name.data();
		asset.entityString = allocator.duplicate_string(text);
		asset.numEntityChars = static_cast<int>(text.size());
		clipmap::convert_triggers(source, asset.trigger, allocator);

		auto spawns = convert_spawns(source);
		asset.spawnList.spawnsCount = static_cast<unsigned short>(spawns.size());
		asset.spawnList.spawns = spawns.data();
		client_triggers::convert(source, &asset, allocator);
		target::map_ents::dump(&asset);
		add_csv_row("map_ents", name);

		dump_net_const_strings(source, converted);
		ZONETOOL_INFO("mapents \"%s\": %zu entities, %u triggers, %zu spawns", name.data(), converted.size(), asset.trigger.count, spawns.size());
	}
}
