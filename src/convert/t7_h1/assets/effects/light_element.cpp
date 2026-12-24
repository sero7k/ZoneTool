#include <std_include.hpp>
#include "light_element.hpp"

#include <t7_iw7/map_common.hpp>

namespace zonetool::t7::converter::h1::effects
{
	namespace
	{
		constexpr auto candela_to_square_inch = 0.00202683f; // pi * 0.0254^2 (0x140093500)

		float decode_srgb(const std::uint8_t value)
		{
			const auto color = static_cast<float>(value) / 255.0f;
			return color <= 0.04045f ? color / 12.92f : std::pow((color + 0.055f) / 1.055f, 2.4f);
		}

		const GfxConfig_Light* find_template(const FxElemDef* elem)
		{
			const auto* description = elem->visualCount == 1 ? elem->visuals.instance.lightDescription : nullptr;
			return description ? reinterpret_cast<const GfxConfig_Light*>(description->unknown8) : nullptr;
		}

		void set_colors(const FxElemVisStateSample& source, target::FxElemVisStateSample& sample, const float base_scale, const float other_scale)
		{
			for (auto channel = 0; channel < 3; channel++)
			{
				sample.base.color[channel] = decode_srgb(source.base.color[channel]) * base_scale;
				sample.amplitude.color[channel] = decode_srgb(source.amplitude.color[channel]) * other_scale;
			}

			sample.base.color[3] = static_cast<float>(source.base.color[3]) / 255.0f;
			sample.amplitude.color[3] = static_cast<float>(source.amplitude.color[3]) / 255.0f;
		}

		target::FxOmniLightDef* make_omni_light(utils::memory::allocator& allocator)
		{
			const auto light = allocator.allocate<target::FxOmniLightDef>();
			light->bulbRadius = 1.0f;
			light->fadeOffsetRt[1] = -1.0f;
			return light;
		}

		target::FxSpotLightDef* make_spot_light(const FxElemDef* elem, const GfxConfig_Light* config, utils::memory::allocator& allocator)
		{
			const auto light = allocator.allocate<target::FxSpotLightDef>();
			light->halfFovOuter = elem->visSamples[0].base.lightFov * 0.5f * std::numbers::pi_v<float> / 180.0f;
			light->halfFovInner = light->halfFovOuter * std::clamp(config->near_edge, 0.0f, 1.0f);
			light->radius = 1.0f;
			light->brightness = 1.0f;
			light->maxLength = std::numeric_limits<float>::max();
			light->bulbRadius = 1.0f;
			light->fadeOffsetRt[1] = 1.0f;
			return light;
		}
	}

	bool is_light(const FxElemType type)
	{
		return type == FX_ELEM_TYPE_OMNI_LIGHT || type == FX_ELEM_TYPE_SPOT_LIGHT;
	}

	bool convert_light(const element_context& context, target::FxElemDef& result)
	{
		const auto* elem = context.elem;
		const auto* config = find_template(elem);
		if (!config)
		{
			ZONETOOL_WARNING("effect \"%s\": light element %d has no light description", context.effect->name, context.index);
			return false;
		}

		const auto spot = config->type != LIGHT_TYPE_OMNI;
		const auto unit = config->dAttenuation * config->dAttenuation * candela_to_square_inch * iw7::map::bo3_light_scale;
		result.elemType = spot ? target::FX_ELEM_TYPE_SPOT_LIGHT : target::FX_ELEM_TYPE_OMNI_LIGHT;
		result.visualCount = 1; // 0 is never drawn (0x1402D7670)
		result.visStateIntervalCount = elem->visStateIntervalCount;
		result.visSamples = context.allocator.allocate_array<target::FxElemVisStateSample>(elem->visStateIntervalCount + 1);
		for (auto i = 0; i <= elem->visStateIntervalCount; i++)
		{
			const auto& source = elem->visSamples[i];
			auto& sample = result.visSamples[i];
			sample.base.size[0] = source.base.lightRadius;
			sample.amplitude.size[0] = source.amplitude.lightRadius;
			if (spot)
			{
				set_colors(source, sample, source.base.intensity * unit, (source.base.intensity + source.amplitude.intensity) * unit);
				sample.base.size[1] = 1.0f; // scales the outer angle (0x1400E9680)
				sample.base.scale = 1.0f; // scales the inner angle
			}
			else
			{
				set_colors(source, sample, 1.0f, 1.0f);
				sample.base.scale = source.base.intensity * unit;
				sample.amplitude.scale = source.amplitude.intensity * unit;
			}
		}

		if (spot)
		{
			result.flags = static_cast<target::FxElemDefFlags>(result.flags | target::FX_ELEM_NONUNIFORM_SCALE);
			result.extended.spotLightDef = make_spot_light(elem, config, context.allocator);
		}
		else
		{
			result.extended.omniLightDef = make_omni_light(context.allocator);
		}

		return true;
	}
}
