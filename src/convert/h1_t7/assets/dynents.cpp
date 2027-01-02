#include <std_include.hpp>
#include "dynents.hpp"
#include "surface_flags.hpp"
#include "xmodel.hpp"

namespace zonetool::h1::converter::t7::dynents
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto free_count = 500u; // sub_14146BEA0
		constexpr auto no_constraint = static_cast<std::int16_t>(0x1FF);
		constexpr auto mass_scale = 0.001f; // bucket_metal and cardboardbox_empty of both games

		enum dynent_flags
		{
			flag_physics = 0x20,
			flag_client = 0x200,
		};

		std::vector<DynEntityDef> get_props(const clipMap_t* clip_map)
		{
			std::vector<DynEntityDef> props;
			std::copy_if(clip_map->dynEntDefList[0], clip_map->dynEntDefList[0] + (clip_map->dynEntDefList[0] ? clip_map->dynEntCount[0] : 0u), std::back_inserter(props), [](const DynEntityDef& prop)
			{
				return prop.type != DYNENT_TYPE_SCRIPTABLEINST && prop.type != DYNENT_TYPE_SCRIPTABLEPHYSICS; // run by scriptables.cpp
			});
			return props;
		}

		target::PhysPreset* convert_preset(const PhysPreset* preset, utils::memory::allocator& allocator) // TODO: damping, MWR has none in its preset
		{
			if (!preset)
			{
				return nullptr;
			}

			const auto* loaded = static_cast<const PhysPreset*>(db_find_asset(ASSET_TYPE_PHYSPRESET, preset->name + (preset->name[0] == ',' ? 1 : 0)));
			const auto& source = loaded ? *loaded : *preset;
			auto* converted = allocator.allocate<target::PhysPreset>();
			converted->name = allocator.duplicate_string(std::format("mwr_{}", source.name));
			converted->mass = source.mass * mass_scale;
			converted->bounce = source.bounce;
			converted->friction = source.friction;
			converted->bulletForceScale = source.bulletForceScale;
			converted->explosiveForceScale = source.explosiveForceScale;
			converted->gravityScale = 1.0f;
			if (mark_written(target::ASSET_TYPE_PHYSPRESET, converted->name))
			{
				write_asset(target::ASSET_TYPE_PHYSPRESET, converted, converted->name);
			}

			auto* reference = allocator.allocate<target::PhysPreset>();
			reference->name = converted->name;
			return reference;
		}

		bool convert_prop(const DynEntityDef& source, target::DynEntityDef& converted, utils::memory::allocator& allocator)
		{
			std::copy_n(source.pose.quat, 4, converted.pose.quat);
			std::copy_n(source.pose.origin, 3, converted.pose.origin);
			std::ranges::fill(converted.physConstraints, no_constraint);
			const auto name = source.baseModel ? xmodel::dump_physical(source.baseModel) : std::string{};
			if (name.empty())
			{
				return false;
			}

			add_run_time_asset(target::BGCACHE_XMODEL, name);
			converted.xModel = allocator.allocate<target::XModel>();
			converted.xModel->name = allocator.duplicate_string(name);
			converted.physPreset = convert_preset(source.physPreset, allocator);
			converted.health = source.health;
			converted.flags = flag_client | flag_physics;
			converted.contents = surface_flags::convert_contents(static_cast<std::uint32_t>(source.contents)) | CONTENTS_ITEMCLIP; // stock physics props
			return true;
		}
	}

	std::uint32_t count(const clipMap_t* clip_map)
	{
		return static_cast<std::uint32_t>(clip_map ? get_props(clip_map).size() : 0) + free_count;
	}

	void convert(const clipMap_t* source, target::clipMap_t& converted, utils::memory::allocator& allocator)
	{
		const auto props = get_props(source);
		const auto total = count(source);
		converted.originalDynEntCount = static_cast<target::DynEntityId>(props.size());
		converted.dynEntCount[0] = static_cast<target::DynEntityId>(total);
		converted.dynEntDefList[0] = allocator.allocate_array<target::DynEntityDef>(total);
		converted.dynEntPoseList[0] = allocator.allocate_array<target::DynEntityPose>(total);
		converted.dynEntClientList[0] = allocator.allocate_array<target::DynEntityClient>(total);
		converted.dynEntCollList[0] = allocator.allocate_array<target::DynEntityColl>(total);

		auto lost = 0u;
		for (auto i = 0u; i < props.size(); i++)
		{
			lost += convert_prop(props[i], converted.dynEntDefList[0][i], allocator) ? 0 : 1;
		}

		ZONETOOL_INFO("dynents: %zu physics props, %u slots, %zu pieces of scriptables are left out", props.size() - lost, total, source->dynEntCount[0] - props.size());
		if (lost || source->dynEntCount[1])
		{
			ZONETOOL_WARNING("dynents: %u props without a model, %u brushes with physics are not converted", lost, static_cast<std::uint32_t>(source->dynEntCount[1]));
		}
	}
}
