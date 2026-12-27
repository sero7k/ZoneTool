#include <std_include.hpp>
#include "dynents.hpp"

namespace zonetool::t8::converter::t9::dynents
{
	namespace
	{
		namespace target = zonetool::t9;

		target::PhysPreset* convert_preset(const PhysPreset* source, converted_assets& assets)
		{
			const auto* asset = resolve(ASSET_TYPE_PHYSPRESET, source);
			if (!asset)
			{
				return nullptr;
			}

			const auto [converted, is_new] = assets.add<target::PhysPreset>(asset);
			if (is_new)
			{
				constexpr auto size = offsetof(PhysPreset, fx) - offsetof(PhysPreset, flags);
				static_assert(offsetof(target::PhysPreset, fx) - offsetof(target::PhysPreset, flags) == size);
				converted->name = convert_name(asset->name);
				std::memcpy(&converted->flags, &asset->flags, size); // TODO: impact sounds
			}

			return converted;
		}

		target::DynModel* convert_prop(const DynEntityDef& source, converted_assets& assets)
		{
			auto* converted = assets.allocator.allocate<target::DynModel>();
			converted->model1 = xmodel::convert(resolve(ASSET_TYPE_XMODEL, source.xModel), assets);
			converted->model2 = xmodel::convert(resolve(ASSET_TYPE_XMODEL, source.destroyedxModel), assets);
			converted->effects2[1] = fx::convert(resolve(ASSET_TYPE_FX, source.destroyFx), assets);
			converted->physPreset = convert_preset(source.physPreset, assets);
			converted->health = source.health;
			converted->flags = source.flags;
			converted->contents = source.contents;
			return converted;
		}
	}

	zonetool::t9::ClipMap* convert(const ClipMap* source, converted_assets& assets)
	{
		auto* converted = assets.allocator.allocate<target::ClipMap>();
		const std::span definitions{source->dynEntDefList[0], source->dynEntDefList[0] ? source->dynEntCount[0] : 0u};
		std::vector<target::ClipMapDynModel> props;
		for (const auto& definition : definitions)
		{
			if (!definition.xModel)
			{
				continue; // free slots, TODO: rattle points, their effects are in the entities
			}

			auto& prop = props.emplace_back();
			prop.dynModel = convert_prop(definition, assets);
			std::ranges::copy(definition.pose.quat, prop.quat);
			std::ranges::copy(definition.pose.origin, prop.origin);
			prop.scale = definition.scale;
		}

		converted->dynModelCount = static_cast<std::uint16_t>(props.size());
		converted->dynModels = assets.allocator.allocate_array<target::ClipMapDynModel>(props.size());
		std::ranges::copy(props, converted->dynModels);
		return converted;
	}
}
