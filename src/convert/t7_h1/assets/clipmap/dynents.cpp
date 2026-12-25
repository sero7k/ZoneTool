#include <std_include.hpp>
#include "dynents.hpp"
#include "surface_flags.hpp"
#include "../effects.hpp"
#include "../xmodel.hpp"
#include "../xmodel/collision.hpp"
#include "../xmodel/surface_states.hpp"

#include <t7_iw7/assets/xmodel.hpp>

namespace zonetool::t7::converter::h1::clipmap
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;

		constexpr auto no_constraint = 511;
		constexpr auto impact_damage_threshold = 2500.0f; // every stock clutter and destruct
		constexpr auto impact_damage_scale = 0.02f;

		const XModel* get_model(const DynEntityDef& def)
		{
			const auto* model = def.xModel;
			return model && model->name && model->name[0] == ',' ? stage::find_asset<const XModel>(ASSET_TYPE_XMODEL, model->name + 1) : model;
		}

		const PhysPreset* get_preset(const DynEntityDef& def)
		{
			static const PhysPreset immovable{.name = "dynent_default", .flags = PHYSPRESET_DEFAULT, .mass = 10.0f};
			const auto* preset = xmodel::collision::get_loaded(def.physPreset);
			return preset && preset->name ? preset : &immovable;
		}

		bool is_jointed(const DynEntityDef& def)
		{
			return std::ranges::any_of(def.physConstraints, [](const auto constraint) { return constraint != no_constraint; });
		}

		bool breaks(const DynEntityDef& def) // sub_1414700A0
		{
			const auto leaves_model = def.destroyedxModel && (def.flags & DYNENT_FLAG_PHYSICS);
			return !leaves_model && (def.destroyedxModel || (def.flags & DYNENT_FLAG_DESTRUCTIBLE));
		}

		template <typename T>
		T* make_stub(const std::string& name, utils::memory::allocator& allocator)
		{
			auto* stub = allocator.allocate<T>();
			stub->name = allocator.duplicate_string(name);
			return stub;
		}

		void convert(const DynEntityDef& source, target::DynEntityDef& def, utils::memory::allocator& allocator)
		{
			def.type = breaks(source) ? target::DYNENT_TYPE_DESTRUCT : target::DYNENT_TYPE_CLUTTER;
			std::ranges::copy(source.pose.quat, def.pose.quat);
			std::ranges::copy(source.pose.origin, def.pose.origin);
			def.baseModel = make_stub<target::XModel>(xmodel::use(source.xModel), allocator);
			def.physPreset = xmodel::collision::dump_preset(get_preset(source), allocator);
			def.contents = target::CONTENTS_SOLID | (convert_contents(source.contents) & target::CONTENTS_GLASS);
			def.impactDamageThreshold = impact_damage_threshold;
			def.impactDamageScale = impact_damage_scale;
			if (def.type != target::DYNENT_TYPE_DESTRUCT)
			{
				return;
			}

			def.health = static_cast<unsigned short>(std::clamp(source.health, 1, 0xFFFF));
			if (const auto effect = effects::use(source.destroyFx); !effect.empty())
			{
				def.destroyFx = make_stub<target::FxEffectDef>(effect, allocator);
			}
		}
	}

	bool is_native_dynent(const DynEntityDef& def)
	{
		const auto* model = get_model(def);
		if (!model || (is_jointed(def) && !breaks(def))) // H1 has no joints, but a prop that only breaks needs none
		{
			return false;
		}

		return std::ranges::none_of(stage::xmodel::lod_meshes(model), [](const auto& lod) { return stage::xmodel_mesh::skinned(lod.first) && xmodel::surface_states::is_skinned(lod.first); });
	}

	std::vector<const DynEntityDef*> native_dynents(const map_source& source)
	{
		std::vector<const DynEntityDef*> result;
		const auto* clip_map = source.clip_map;
		for (auto list = 0; clip_map && list < 2; list++)
		{
			for (const auto& def : std::span(clip_map->dynEntDefList[list], clip_map->dynEntCount[list]))
			{
				if (is_native_dynent(def))
				{
					result.push_back(&def);
				}
			}
		}

		return result;
	}

	void write_dynents(const map_source& source, target::clipMap_t* asset, utils::memory::allocator& allocator)
	{
		const auto dynents = native_dynents(source);
		if (dynents.empty())
		{
			return;
		}

		const auto count = dynents.size();
		asset->dynEntCount[0] = static_cast<unsigned short>(count);
		asset->dynEntDefList[0] = allocator.allocate_array<target::DynEntityDef>(count);
		asset->dynEntPoseList[0] = allocator.allocate_array<target::DynEntityPose>(count);
		asset->dynEntClientList[0] = allocator.allocate_array<target::DynEntityClient>(count);
		asset->dynEntCollList[0] = allocator.allocate_array<target::DynEntityColl>(count);
		for (std::size_t i = 0; i < count; i++)
		{
			convert(*dynents[i], asset->dynEntDefList[0][i], allocator);
		}

		ZONETOOL_INFO("clipmap: %zu dynents", count);
	}
}
