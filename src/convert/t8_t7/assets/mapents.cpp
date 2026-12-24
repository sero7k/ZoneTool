#include <std_include.hpp>
#include "mapents.hpp"

namespace zonetool::t8::converter::t7::mapents
{
	namespace
	{
		std::string check_string(const char* text)
		{
			if (text && (text[0] & 0xC0) == 0x80)
			{
				throw std::runtime_error("the entity strings are encrypted");
			}

			return text ? text : "";
		}

		std::string make_value(const TriggerEntry& entry)
		{
			switch (entry.type)
			{
			case TRIGGER_ENTRY_TYPE_STRING:
				return check_string(entry.value.string);
			case TRIGGER_ENTRY_TYPE_VECTOR:
				return std::format("{} {} {}", entry.value.vector[0], entry.value.vector[1], entry.value.vector[2]);
			case TRIGGER_ENTRY_TYPE_HASH:
				return xhash_name(entry.value.hash);
			case TRIGGER_ENTRY_TYPE_FLOAT:
				return std::format("{}", entry.value.number);
			case TRIGGER_ENTRY_TYPE_INT:
				return std::format("{}", static_cast<std::int32_t>(entry.value.integer));
			default:
				throw std::runtime_error(std::format("entity value type {}", static_cast<int>(entry.type)));
			}
		}

		std::string make_classname(std::string name)
		{
			if (name.starts_with("trigger_") && name.ends_with("_new"))
			{
				name.resize(name.size() - 4);
			}

			return name;
		}

		std::string make_text(const TriggerGroup* groups, const std::uint64_t count, const std::uint32_t trigger_model_count)
		{
			std::string text;
			for (auto i = 0ull; groups && i < count; i++)
			{
				text += "{\n";
				for (auto j = 0u; groups[i].entries && j < groups[i].entryCount; j++)
				{
					const auto& entry = groups[i].entries[j];
					const auto key = check_string(entry.key);
					const auto value = make_value(entry);
					text += std::format("\"{}\" \"{}\"\n", key, key == "classname" ? make_classname(value) : value);
				}

				if (i < trigger_model_count)
				{
					text += std::format("\"model\" \"?{}\"\n", i);
				}

				text += "}\n";
			}

			return text;
		}

		void convert_triggers(const TriggerList* triggers, zonetool::t7::MapTriggers& converted, utils::memory::allocator& allocator)
		{
			converted.count = triggers->modelCount;
			converted.models = allocator.allocate_array<zonetool::t7::TriggerModel>(triggers->modelCount);
			for (auto i = 0u; i < triggers->modelCount; i++)
			{
				converted.models[i].contents = triggers->models[i].contents;
				converted.models[i].hullCount = triggers->models[i].hullCount;
				converted.models[i].firstHull = triggers->models[i].firstHull;
			}

			converted.hullCount = triggers->hullCount;
			converted.hulls = allocator.allocate_array<zonetool::t7::TriggerHull>(triggers->hullCount);
			for (auto i = 0u; i < triggers->hullCount; i++)
			{
				const auto& hull = triggers->hulls[i];
				std::copy_n(hull.midPoint, 3, converted.hulls[i].bounds.midPoint);
				std::copy_n(hull.halfSize, 3, converted.hulls[i].bounds.halfSize);
				converted.hulls[i].contents = hull.contents;
				converted.hulls[i].slabCount = hull.slabCount;
				converted.hulls[i].firstSlab = hull.firstSlab;
			}

			converted.slabCount = triggers->slabCount;
			converted.slabs = allocator.allocate_array<zonetool::t7::TriggerSlab>(triggers->slabCount);
			for (auto i = 0u; i < triggers->slabCount; i++)
			{
				std::copy_n(triggers->slabs[i].dir, 3, converted.slabs[i].dir);
				converted.slabs[i].midPoint = triggers->slabs[i].midPoint;
				converted.slabs[i].halfSize = triggers->slabs[i].halfSize;
			}
		}
	}

	zonetool::t7::MapEnts* convert(const EntityList* entities, const TriggerList* triggers, const std::string& map_name, utils::memory::allocator& allocator)
	{
		std::string text;
		if (entities)
		{
			text += make_text(entities->groups, entities->groupCount, 0);
		}

		auto* converted = allocator.allocate<zonetool::t7::MapEnts>();
		if (triggers)
		{
			text += make_text(triggers->groups, triggers->groupCount, triggers->modelCount);
			convert_triggers(triggers, converted->trigger, allocator);
		}

		converted->name = allocator.duplicate_string(std::format("maps/mp/{}.d3dbsp", map_name));
		converted->entityString = allocator.duplicate_string(text);
		converted->numEntityChars = static_cast<std::int32_t>(text.size() + 1);
		return converted;
	}

	void dump(const EntityList* entities, const TriggerList* triggers, const std::string& map_name)
	{
		utils::memory::allocator allocator;
		auto* converted = convert(entities, triggers, map_name, allocator);
		write_asset(zonetool::t7::ASSET_TYPE_MAP_ENTS, converted, converted->name);
	}
}
