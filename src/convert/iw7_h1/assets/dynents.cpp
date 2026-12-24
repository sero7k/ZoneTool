#include <std_include.hpp>

#include "../include.hpp"
#include "dynents.hpp"
#include "particle_system.hpp"
#include "xmodel.hpp"

#include <h1/assets/physpreset.hpp>

namespace zonetool::iw7::converter::h1::dynents
{
	namespace
	{
		namespace target = zonetool::h1;

		enum prop_column
		{
			COLUMN_INDEX,
			COLUMN_HEALTH,
			COLUMN_EFFECT,
			COLUMN_PRESET,
			COLUMN_MASS,
			COLUMN_BOUNCE,
			COLUMN_FRICTION,
			COLUMN_BULLET_FORCE,
			COLUMN_EXPLOSIVE_FORCE,
			COLUMN_COUNT,
		};

		std::set<int> props;

		const char* get_text(const StringTable* table, const int row, const prop_column column)
		{
			const auto* text = table->values[row * table->columnCount + column].string;
			return text ? text : "";
		}

		float get_number(const StringTable* table, const int row, const prop_column column)
		{
			return static_cast<float>(std::atof(get_text(table, row, column)));
		}

		const StringTable* find_table(const MapEnts* ents)
		{
			const auto name = std::format("maps/mp/{}_props.csv", std::filesystem::path(ents->name).stem().string());
			const auto* table = static_cast<const StringTable*>(db_find_asset(ASSET_TYPE_STRINGTABLE, name.data()));
			return table && table->values && table->columnCount == COLUMN_COUNT ? table : nullptr;
		}

		std::string dump_preset(const StringTable* table, const int row)
		{
			const std::string source_name = get_text(table, row, COLUMN_PRESET);
			const auto name = source_name.empty() ? "t7_fixed_prop" : "t7_" + source_name;

			target::PhysPreset preset{};
			preset.name = name.data();
			preset.sndAliasPrefix = "";
			preset.mass = source_name.empty() ? 100.0f : get_number(table, row, COLUMN_MASS);
			preset.bounce = get_number(table, row, COLUMN_BOUNCE);
			preset.friction = source_name.empty() ? 1.0f : get_number(table, row, COLUMN_FRICTION);
			preset.bulletForceScale = get_number(table, row, COLUMN_BULLET_FORCE);
			preset.explosiveForceScale = get_number(table, row, COLUMN_EXPLOSIVE_FORCE);
			preset.contents = 42001553;
			preset.minMomentum = 250.0f;
			preset.maxMomentum = 250.0f;
			preset.maxVolume = 1.0f;
			preset.minPitch = 1.0f;
			preset.maxPitch = 1.0f;
			target::phys_preset::dump(&preset);
			add_csv_row("physpreset", name);
			return name;
		}

		template <typename T>
		T* make_reference(const std::string& name, utils::memory::allocator& allocator)
		{
			auto* reference = allocator.allocate<T>();
			reference->name = allocator.duplicate_string(name);
			return reference;
		}
	}

	bool is_prop(const int index)
	{
		return props.contains(index);
	}

	std::uint32_t count()
	{
		return static_cast<std::uint32_t>(props.size());
	}

	void convert(const MapEnts* ents, target::clipMap_t* clipmap, utils::memory::allocator& allocator)
	{
		props.clear();
		const auto* table = find_table(ents);
		if (!table)
		{
			return;
		}

		std::vector<target::DynEntityDef> defs;
		auto breakable = 0u;
		for (auto row = 0; row < table->rowCount; row++)
		{
			const auto index = std::atoi(get_text(table, row, COLUMN_INDEX));
			if (index < 0 || index >= ents->dynEntCount[0])
			{
				continue;
			}

			const auto& source = ents->dynEntDefList[0][index];
			if (!source.baseModel || !source.baseModel->name)
			{
				continue;
			}

			xmodel::dump_used(source.baseModel->name);

			auto& def = defs.emplace_back();
			const auto health = *get_text(table, row, COLUMN_PRESET) ? 0 : std::atoi(get_text(table, row, COLUMN_HEALTH)); // physics props do not break
			def.type = health ? target::DYNENT_TYPE_DESTRUCT : target::DYNENT_TYPE_CLUTTER;
			def.health = static_cast<unsigned short>(std::min(health, 0xFFFF));
			def.pose = std::bit_cast<target::GfxPlacement>(source.initialPose);
			def.baseModel = make_reference<target::XModel>(source.baseModel->name, allocator);
			def.physPreset = make_reference<target::PhysPreset>(dump_preset(table, row), allocator);
			def.contents = target::CONTENTS_SOLID;
			def.impactDamageThreshold = 2500.0f;
			def.impactDamageScale = 0.02f;

			const std::string effect = get_text(table, row, COLUMN_EFFECT);
			if (health && !effect.empty() && particle_system::dump_used(effect))
			{
				def.destroyFx = make_reference<target::FxEffectDef>(effect, allocator);
			}

			props.insert(index);
			breakable += health != 0;
		}

		const auto def_count = defs.size();
		clipmap->dynEntCount[0] = static_cast<unsigned short>(def_count);
		clipmap->dynEntDefList[0] = allocator.allocate_array<target::DynEntityDef>(def_count);
		clipmap->dynEntPoseList[0] = allocator.allocate_array<target::DynEntityPose>(def_count);
		clipmap->dynEntClientList[0] = allocator.allocate_array<target::DynEntityClient>(def_count);
		clipmap->dynEntCollList[0] = allocator.allocate_array<target::DynEntityColl>(def_count);
		std::ranges::copy(defs, clipmap->dynEntDefList[0]);
		ZONETOOL_INFO("dynents: %zu props with physics, %u of them break", def_count, breakable);
	}
}
