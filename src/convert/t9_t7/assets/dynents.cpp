#include <std_include.hpp>
#include "../converter.hpp"
#include "dynents.hpp"
#include "model_physics.hpp"
#include "placed_models.hpp"

namespace zonetool::t9::converter::t7::dynents
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto free_count = 500u; // sub_14146BEA0
		constexpr auto contents_item_clip = 0x400u; // stock physics props
		constexpr auto no_constraint = static_cast<__int16>(0x1FF);

		enum dyn_ent_flags
		{
			flag_physics = 0x20,
			flag_breaks = 0x40,
			flag_client = 0x200,
		};

		auto has_target_flags = false;

		struct counters
		{
			std::uint32_t props;
			std::uint32_t breakable;
			std::uint32_t rattles;
			std::uint32_t silent;
			std::uint32_t failed;
		};

		std::span<const ClipMapDynModel> get_entries(const ClipMap* clip_map)
		{
			return {clip_map ? clip_map->dynModels : nullptr, clip_map && clip_map->dynModels ? clip_map->dynModelCount : 0u};
		}

		target::XModel* make_model(const XModel* model, const float scale, utils::memory::allocator& allocator)
		{
			const auto name = model ? dump_model(model, scale) : std::string{};
			if (name.empty())
			{
				return nullptr;
			}

			add_run_time_model(name);
			auto* reference = allocator.allocate<target::XModel>();
			reference->name = allocator.duplicate_string(name);
			return reference;
		}

		target::FxEffectDef* make_effect(const std::string& name, utils::memory::allocator& allocator)
		{
			if (name.empty())
			{
				return nullptr;
			}

			auto* reference = allocator.allocate<target::FxEffectDef>();
			reference->name = allocator.duplicate_string(name);
			return reference;
		}

		bool convert_prop(target::DynEntityDef& converted, const DynModel& source, const float scale, utils::memory::allocator& allocator)
		{
			converted.xModel = make_model(source.model1, scale, allocator);
			if (!converted.xModel)
			{
				return false;
			}

			converted.destroyedxModel = make_model(source.model2, scale, allocator);
			converted.destroyFx = make_effect(fx::dump(source.effects2[1]), allocator);
			if (const auto preset = model_physics::dump(source.physPreset); !preset.empty())
			{
				converted.physPreset = allocator.allocate<target::PhysPreset>();
				converted.physPreset->name = allocator.duplicate_string(preset);
			}

			converted.health = source.health;
			converted.flags = flag_client | (converted.physPreset ? flag_physics : converted.destroyedxModel ? 0 : flag_breaks);
			converted.contents = static_cast<target::contents_t>(model_physics::convert_contents(source.contents | (converted.physPreset ? contents_item_clip : 0u)));
			if (has_target_flags)
			{
				converted.flags = static_cast<int>(source.flags);
				converted.contents = static_cast<target::contents_t>(source.contents);
			}

			return true;
		}

		bool convert_rattle(target::DynEntityDef& converted, const DynModel* source, const std::uint32_t index, utils::memory::allocator& allocator)
		{
			converted.rattleFx = make_effect(fx::dump_rattle(source, index), allocator);
			converted.health = 50;
			converted.flags = flag_client | flag_physics;
			converted.contents = target::CONTENTS_SOLID;
			return converted.rattleFx != nullptr;
		}
	}

	std::string dump_model(const XModel* model, const float scale)
	{
		const auto name = xhash_name(model->name) + (scale == 1.0f ? "_dyn" : std::format("_dyn_{}", std::lround(scale * 1000.0f)));
		return xmodel::dump_physical(model, name, {scale}) ? name : std::string{};
	}

	std::string dump_thrown_model(const XModel* model, const PhysPreset* preset)
	{
		const auto preset_name = model_physics::dump(preset ? preset : model_physics::find_preset(model));
		const auto name = std::format("{}_throw_{}", xhash_name(model->name), preset_name);
		return !preset_name.empty() && xmodel::dump_physical(model, name, {.preset = preset_name}) ? name : std::string{};
	}

	std::uint32_t count(const ClipMap* clip_map)
	{
		return static_cast<std::uint32_t>(std::ranges::count_if(get_entries(clip_map), [](const ClipMapDynModel& entry) { return entry.dynModel != nullptr; })) + free_count;
	}

	void use_target_flags(const bool enabled)
	{
		has_target_flags = enabled;
	}

	void convert(target::clipMap_t& converted, const ClipMap* clip_map, utils::memory::allocator& allocator)
	{
		const auto total = count(clip_map);
		converted.originalDynEntCount = static_cast<target::DynEntityId>(total - free_count);
		converted.dynEntCount[0] = static_cast<target::DynEntityId>(total);
		converted.dynEntDefList[0] = allocator.allocate_array<target::DynEntityDef>(total);
		converted.dynEntPoseList[0] = allocator.allocate_array<target::DynEntityPose>(total);
		converted.dynEntClientList[0] = allocator.allocate_array<target::DynEntityClient>(total);
		converted.dynEntCollList[0] = allocator.allocate_array<target::DynEntityColl>(total);

		counters result{};
		auto index = 0u;
		for (const auto& entry : get_entries(clip_map))
		{
			if (!entry.dynModel)
			{
				continue;
			}

			auto& definition = converted.dynEntDefList[0][index];
			std::ranges::copy(entry.quat, definition.pose.quat);
			std::ranges::copy(entry.origin, definition.pose.origin);
			std::ranges::fill(definition.physConstraints, no_constraint);
			const auto* loaded = static_cast<const DynModel*>(db_find_asset(ASSET_TYPE_DYNMODEL, xhash_name(entry.dynModel->name)));
			const auto* source = loaded ? loaded : entry.dynModel;
			if (!source->model1)
			{
				(convert_rattle(definition, source, index, allocator) ? result.rattles : result.silent)++;
			}
			else if (convert_prop(definition, *source, entry.scale > 0.0f ? entry.scale : 1.0f, allocator))
			{
				(definition.physPreset ? result.props : result.breakable)++;
			}
			else
			{
				result.failed++;
				ZONETOOL_WARNING("dynents: prop \"%s\" at (%g %g %g) has no model that can be converted", xhash_name(source->name).data(), entry.origin[0], entry.origin[1], entry.origin[2]);
			}

			index++;
		}

		ZONETOOL_INFO("dynents: %u physics props, %u props without physics, %u rattle points, %u rattle points without an effect, %u not converted, %u slots", result.props,
			result.breakable, result.rattles, result.silent, result.failed, total);
	}
}
