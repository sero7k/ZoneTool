#include <std_include.hpp>

#include "../include.hpp"
#include "comworld.hpp"
#include "image.hpp"
#include "light_effects.hpp"

namespace zonetool::t9::converter::t7::light_effects
{
	namespace
	{
		namespace target = zonetool::t7;

		float get_value(const FxElemDef& animation, const bool curve_b, const std::uint32_t key)
		{
			const auto& curve = animation.channels[FX_CHANNEL_EMISSIVE];
			const auto count = curve_b ? curve.keyCountB : curve.keyCountA;
			if (!count)
			{
				return curve_b ? 0.0f : 1.0f;
			}

			const auto at = (curve_b ? curve.startB : curve.startA) + std::min(key, count - 1u);
			return animation.values && at < animation.valueCount ? std::bit_cast<float>(animation.values[at]) : 0.0f;
		}

		const FxElemDef* find_animation(const std::uint64_t name, const StaticLevelFxList* list)
		{
			for (auto i = 0u; name && list && list->effects && i < list->effectCount; i++)
			{
				const auto* effect = list->effects[i].effect ? static_cast<const FxEffectDef*>(db_find_asset(ASSET_TYPE_FX, xhash_name(list->effects[i].effect->name))) : nullptr;
				for (auto e = 0; effect && effect->elemDefs && e < effect->elemDefCounts[0]; e++)
				{
					if (effect->elemDefs[e].elemType == FX_ELEM_TYPE_LIGHT_ANIMATION && effect->elemDefs[e].animation == name)
					{
						return &effect->elemDefs[e];
					}
				}
			}

			return nullptr;
		}

		float get_lowest(const FxElemDef& animation)
		{
			auto lowest = 1.0f;
			for (auto key = 0u; key <= animation.recordCount; key++)
			{
				lowest = std::min(lowest, get_value(animation, false, key));
			}

			return lowest;
		}

		float to_srgb(const float value)
		{
			return value <= 0.0031308f ? value * 12.92f : 1.055f * std::pow(value, 1.0f / 2.4f) - 0.055f;
		}

		std::array<float, 3> get_angles(const target::GfxConfig_Light& light) // the matrix has right, up and forward (sub_1422A69A0)
		{
			if (light.type != target::LIGHT_TYPE_SPOT)
			{
				return {};
			}

			const auto& matrix = light.nonSunShadowTransform;
			const auto degrees = 180.0f / std::numbers::pi_v<float>;
			const auto pitch = std::asin(std::clamp(light.wldDir[2], -1.0f, 1.0f)) * degrees;
			if (std::abs(light.wldDir[2]) > 0.9999f)
			{
				return {pitch, std::atan2(matrix[0][0], -matrix[1][0]) * degrees, 0.0f};
			}

			const auto width = std::hypot(matrix[0][0], matrix[1][0], matrix[2][0]);
			const auto height = std::hypot(matrix[0][1], matrix[1][1], matrix[2][1]);
			return {pitch, std::atan2(-light.wldDir[1], -light.wldDir[0]) * degrees, std::atan2(-matrix[2][0] / width, matrix[2][1] / height) * degrees};
		}

		void write_effect(const std::string& name, const FxElemDef& animation, const target::GfxConfig_Light& light, target::LightDescription* description, utils::memory::allocator& allocator)
		{
			const auto life = std::max(animation.lifeSpanMsec.base, 1);
			auto* elem = allocator.allocate<target::FxElemDef>();
			elem->elemType = target::FX_ELEM_TYPE_OMNI_LIGHT;
			elem->flags = target::FX_ELEM_UNKNOWN_2 | target::FX_ELEM_UNKNOWN_80 | target::FX_ELEM_UNKNOWN_20000000;
			elem->spawn.looping = {life, INT_MAX, {1, 0}};
			elem->lifeSpanMsec = {life, 0};
			elem->visualCount = 1;
			elem->visuals.instance.lightDescription = description;
			elem->computeVisuals = elem->visuals;
			elem->extended.lightDescription = description;
			elem->velIntervalCount = 1;
			elem->inhIntervalCount = 1;
			elem->attIntervalCount = 1;
			elem->velSamples = allocator.allocate_array<target::FxElemVelStateSample>(2);
			elem->inheritSamples = allocator.allocate_array<target::FxFloatRange>(2);
			elem->attSamples = allocator.allocate_array<std::uint64_t>(2);
			elem->visStateIntervalCount = animation.recordCount;
			elem->visSamples = allocator.allocate_array<target::FxElemVisStateSample>(animation.recordCount + 1);
			for (auto key = 0u; key <= animation.recordCount; key++)
			{
				auto& sample = elem->visSamples[key];
				set_color(sample, light._color, get_value(animation, false, key), get_value(animation, true, key));
				sample.base.lightRadius = light.cut_off;
				sample.base.lightAngle = 2.0f * std::acos(std::clamp(light.cosHalfFov, 0.0f, 1.0f)) * 180.0f / std::numbers::pi_v<float>;
			}

			elem->alphaDissolve = 1.0f;
			elem->falloffBeginAngle = 65;
			elem->falloffEndAngle = 85;
			elem->libDefIndex = 0xFFFF;
			elem->libVisualIndex = 0xFFFF;

			auto* effect = allocator.allocate<target::FxEffectDef>();
			effect->name = allocator.duplicate_string(name);
			effect->elemDefCountLooping = 1;
			effect->elemDefs = elem;
			effect->msecLoopingLife = INT_MAX;
			effect->occlusionQueryScaleRange = {1.0f, 0.0f};
			effect->libDefIndex = 0xFFFF;
			std::ranges::fill(effect->boundingBoxDim, light.cut_off);
			write_asset(target::ASSET_TYPE_FX, effect, name);
		}
	}

	target::LightDescription* dump_description(const ComPrimaryLight& source, const std::string& name, utils::memory::allocator& allocator)
	{
		auto* description = allocator.allocate<target::LightDescription>();
		description->name = allocator.duplicate_string(name);
		description->light = comworld::convert(source);
		auto& light = description->light.config; // the effect gives place, direction, color, range and angle
		std::ranges::fill(light.origin, 0.0f);
		light.bulbDirAndLength[0] = 0.0f;
		light.bulbDirAndLength[1] = 0.0f;
		light.bulbDirAndLength[2] = 1.0f;
		light.bulbDirAndLength[3] = 0.0f;
		write_asset(target::ASSET_TYPE_LIGHT_DESCRIPTION, description, name);
		return description;
	}

	void set_color(target::FxElemVisStateSample& sample, const float (&color)[3], const float base, const float amplitude)
	{
		const auto brightest = std::max({color[0], color[1], color[2], 1e-6f});
		for (auto i = 0; i < 3; i++)
		{
			sample.base.color[i] = static_cast<std::uint8_t>(std::lround(std::clamp(to_srgb(std::max(color[i], 0.0f) / brightest), 0.0f, 1.0f) * 255.0f));
		}

		sample.base.color[3] = 0xFF;
		std::ranges::copy(sample.base.color, sample.amplitude.color);
		sample.base.emissive = brightest * base;
		sample.base.unknown24 = 1.0f;
		sample.amplitude.emissive = brightest * amplitude;
	}

	void add_cookies(const StaticLevelFxList* effects)
	{
		for (auto i = 0u; effects && effects->effects && i < effects->effectCount; i++)
		{
			const auto* effect = effects->effects[i].effect ? static_cast<const FxEffectDef*>(db_find_asset(ASSET_TYPE_FX, xhash_name(effects->effects[i].effect->name))) : nullptr;
			const auto count = effect && effect->elemDefs ? effect->elemDefCounts[0] + effect->elemDefCounts[1] + effect->elemDefCounts[2] : 0;
			for (auto e = 0; e < count; e++)
			{
				const auto& elem = effect->elemDefs[e];
				const auto is_light = elem.elemType == FX_ELEM_TYPE_LIGHT;
				const auto* light = is_light && elem.visualCount <= 1 ? elem.visuals.instance.lightDef : nullptr;
				if (light && light->light.type != COM_PRIMARY_LIGHT_TYPE_AREA && light->light.cookieName[0])
				{
					image::add_cookie(light->light.cookieName);
				}
			}
		}
	}

	bool is_flickering(const ComPrimaryLight& light, const StaticLevelFxList* effects)
	{
		const auto visible_change = 0.8f; // TODO: weaker animations (the T9 fluorescent tubes, 0.86 to 1) stay steady lights
		const auto* animation = find_animation(light.animation, effects);
		return animation && get_lowest(*animation) < visible_change;
	}

	std::vector<fx::placed_effect> dump_flickering(const Lighting* lighting, const StaticLevelFxList* effects, const std::string& map_name)
	{
		std::vector<fx::placed_effect> placed;
		for (auto i = 0u; lighting && lighting->primaryLights && i < lighting->primaryLightCount; i++)
		{
			const auto& source = lighting->primaryLights[i];
			if (!comworld::is_convertible(source) || !is_flickering(source, effects))
			{
				continue;
			}

			utils::memory::allocator allocator;
			const auto name = std::format("{}_flicker_{}", map_name, i);
			const auto light = comworld::convert(source).config;
			write_effect(name, *find_animation(source.animation, effects), light, dump_description(source, name, allocator), allocator);

			placed.push_back({name, {light.origin[0], light.origin[1], light.origin[2]}, get_angles(light), -1, 1.0f});
		}

		ZONETOOL_INFO("comworld \"%s\": %zu flickering lights are effects", map_name.data(), placed.size());
		return placed;
	}
}
