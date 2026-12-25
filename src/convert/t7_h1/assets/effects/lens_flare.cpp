#include <std_include.hpp>
#include "lens_flare.hpp"
#include "../material.hpp"

#include <t7_iw7/map_common.hpp>

#include <numeric>

namespace zonetool::t7::converter::h1::effects
{
	namespace
	{
		constexpr auto screen_steps = 16;
		constexpr auto cosine_steps = 32;

		using screen_quarter = std::array<std::array<double, screen_steps + 1>, screen_steps + 1>;

		const NewLensflareDef* find_flare(const FxElemDef* elem)
		{
			const auto* flare = elem->extended.lensflareDef;
			const auto* loaded = flare ? iw7::find_asset<NewLensflareDef>(ASSET_TYPE_NEW_LENSFLARE_DEF, flare->name) : nullptr;
			return loaded ? loaded : flare;
		}

		bool is_screen_gradient(const LensflareGradient& gradient)
		{
			return std::ranges::contains(gradient.modes, LENSFLARE_GRADIENT_SOURCE_TO_SCREEN);
		}

		float mix_gradients(const LensflareGradientMixMode mode, const float first, const float second)
		{
			switch (mode)
			{
			case LENSFLARE_GRADIENT_ADD: return first + second;
			case LENSFLARE_GRADIENT_MIN: return std::min(first, second);
			case LENSFLARE_GRADIENT_MAX: return std::max(first, second);
			default: return first * second;
			}
		}

		float evaluate_gradient(const LensflareGradient& gradient, const float distance)
		{
			std::vector<float> values;
			for (auto i = 0; i < 2; i++)
			{
				if (gradient.modes[i] != LENSFLARE_GRADIENT_SOURCE_TO_SCREEN)
				{
					continue;
				}

				const auto length = std::max(gradient.radialPosEnd[i] - gradient.radialPosBegin[i], 1.0e-6f);
				const auto progress = std::clamp((distance - gradient.radialPosBegin[i]) / length, 0.0f, 1.0f);
				const auto value = std::lerp(gradient.innerValue[i], gradient.outerValue[i], progress);
				values.push_back(std::copysign(std::pow(std::abs(value), gradient.power[i]), value));
			}

			if (values.size() == 2)
			{
				return mix_gradients(gradient.mixMode, values[0], values[1]);
			}

			return values.empty() ? 1.0f : values.front();
		}

		std::vector<float> separate_axes(const screen_quarter& light) // H1 multiplies one curve per screen axis (0x1402D5DD2)
		{
			std::array<double, screen_steps + 1> axis;
			axis.fill(1.0);
			for (auto round = 0; round < 256; round++)
			{
				const auto length = std::inner_product(axis.begin(), axis.end(), axis.begin(), 0.0);
				if (length <= 0.0)
				{
					break;
				}

				auto next = axis;
				for (auto x = 0; x <= screen_steps; x++)
				{
					const auto along = std::inner_product(axis.begin(), axis.end(), light[x].begin(), 0.0) / length;
					next[x] = std::sqrt(axis[x] * std::clamp(along, 0.0, 1.0));
				}

				axis = next;
			}

			std::vector<float> curve;
			for (auto i = -screen_steps; i <= screen_steps; i++)
			{
				curve.push_back(static_cast<float>(axis[std::abs(i)]));
			}

			return curve;
		}

		float gradient_peak(const LensflareGradient& gradient)
		{
			auto peak = 1.0f;
			for (auto i = 0; i <= screen_steps * 2; i++)
			{
				peak = std::max(peak, evaluate_gradient(gradient, static_cast<float>(i) / screen_steps));
			}

			return peak;
		}

		screen_fit fit_screen(const NewLensflareElement& layer, const float peak)
		{
			screen_fit result;
			screen_quarter light{};
			auto weight = 0.0, first = 0.0, second = 0.0, size_sum = 0.0, size_moment = 0.0;
			for (auto y = 0; y <= screen_steps; y++)
			{
				for (auto x = 0; x <= screen_steps; x++)
				{
					const auto distance = std::hypot(static_cast<float>(x), static_cast<float>(y)) / screen_steps;
					const auto size = evaluate_gradient(layer.scaleGradient, distance);
					light[y][x] = iw7::map::flare_fade(std::max(0.0f, evaluate_gradient(layer.colorGradient, distance)) / peak);
					weight += light[y][x];
					first += light[y][x] * distance;
					second += light[y][x] * distance * distance;
					size_sum += light[y][x] * size;
					size_moment += light[y][x] * distance * size;
				}
			}

			if (is_screen_gradient(layer.colorGradient))
			{
				result.axis = separate_axes(light);
			}

			const auto determinant = weight * second - first * first;
			if (is_screen_gradient(layer.scaleGradient) && determinant > 1.0e-9)
			{
				result.size.base = static_cast<float>((size_sum * second - size_moment * first) / determinant);
				result.size.amplitude = static_cast<float>((weight * size_moment - first * size_sum) / determinant);
			}

			return result;
		}

		std::vector<float> make_view_cone(const FxElemDef* elem)
		{
			const auto squared_cosine = [](const unsigned int degrees)
			{
				const auto cosine = std::cos(static_cast<float>(degrees) * std::numbers::pi_v<float> / 180.0f);
				return cosine * cosine;
			};

			const auto inner = squared_cosine(elem->falloffBeginAngle);
			const auto outer = squared_cosine(elem->falloffEndAngle);
			std::vector<float> curve;
			for (auto i = 0; i <= cosine_steps; i++)
			{
				const auto cosine = static_cast<float>(i) / cosine_steps;
				curve.push_back(iw7::map::flare_fade(std::clamp((cosine * cosine - outer) / (inner - outer), 0.0f, 1.0f)));
			}

			return curve;
		}

		void store_curve(const std::vector<float>& values, float*& curve, int& interval_count, utils::memory::allocator& allocator)
		{
			const auto samples = values.empty() ? std::vector{1.0f, 1.0f} : values;
			interval_count = static_cast<int>(samples.size()) - 1;
			curve = allocator.allocate_array<float>(samples.size());
			std::ranges::copy(samples, curve);
		}

		void set_direction(const FxElemDef* elem, target::FxFlareDef* flare)
		{
			const auto* direction = elem->collMins;
			const auto length = std::hypot(direction[0], direction[1], direction[2]);
			flare->dir[0] = 1.0f;
			for (auto i = 0; i < 3 && length > 1.0e-4f; i++)
			{
				flare->dir[i] = direction[i] / length;
			}
		}

		target::FxFlareDef* make_flare(const FxElemDef* elem, const NewLensflareDef* source, const NewLensflareElement& layer, const screen_fit& screen,
			utils::memory::allocator& allocator)
		{
			const auto flare = allocator.allocate<target::FxFlareDef>();
			flare->position = 1.0f;
			if (layer.scaleType == LENSFLARE_SCREEN_SCALE) // grows with the depth (0x1402D5F0F)
			{
				flare->depthScaleRange = {0.0f, 1.0f};
				flare->depthScaleValue = {0.0f, 1.0f};
			}

			flare->radialScaleX = screen.size;
			flare->radialScaleY = screen.size;
			flare->flags = target::FX_FLARE_SEPARATE_RADIAL_SCALE_Y;
			set_direction(elem, flare);

			std::vector<float> cone;
			if ((source->type & LENSFLARE_DIRECTIONAL) && elem->falloffEndAngle > elem->falloffBeginAngle)
			{
				cone = make_view_cone(elem);
				flare->flags |= target::FX_FLARE_DIRECTION_CURVES;
			}

			flare->flags |= screen.axis.empty() ? 0 : target::FX_FLARE_SCREEN_CURVES;
			store_curve(screen.axis, flare->intensityX, flare->intensityXIntervalCount, allocator);
			store_curve(screen.axis, flare->intensityY, flare->intensityYIntervalCount, allocator);
			store_curve(cone, flare->srcCosIntensity, flare->srcCosIntensityIntervalCount, allocator);
			store_curve({}, flare->srcCosScale, flare->srcCosScaleIntervalCount, allocator);
			return flare;
		}

		void set_samples(const FxElemDef* elem, const NewLensflareElement& layer, const float peak, target::FxElemDef& result,
			utils::memory::allocator& allocator)
		{
			constexpr auto world_half_size = 25.0f;
			constexpr auto screen_half_size = 0.5f * 0.8494f; // 0x1414BC8F6, half of the screen is 0.8494 wide at the depth 1 with cg_fov 65
			const auto half_size = layer.scaleType == LENSFLARE_WORLD_SCALE ? world_half_size : screen_half_size;
			result.visSamples = allocator.allocate_array<target::FxElemVisStateSample>(elem->visStateIntervalCount + 1);
			for (auto i = 0; i <= elem->visStateIntervalCount; i++)
			{
				const auto& source = elem->visSamples[i];
				auto& sample = result.visSamples[i];
				for (auto channel = 0; channel < 3; channel++)
				{
					const auto light = iw7::map::flare_light(std::max(0.0f, layer.color[channel]) * layer.colorIntensity * peak);
					sample.base.color[channel] = sample.amplitude.color[channel] = 1.0f;
					sample.base.emissiveScale[channel] = sample.amplitude.emissiveScale[channel] = light;
				}

				sample.base.color[3] = iw7::map::flare_fade(std::clamp(source.base.intensity, 0.0f, 1.0f));
				sample.amplitude.color[3] = iw7::map::flare_fade(std::clamp(source.base.intensity + source.amplitude.intensity, 0.0f, 1.0f));
				sample.base.size[0] = layer.scaleX * half_size;
				sample.base.size[1] = layer.scaleY * half_size;
			}
		}

		void set_distance_fade(const NewLensflareElement& layer, target::FxElemDef& result)
		{
			for (const auto& ramp : layer.distanceRamps)
			{
				if (ramp.slope > 0.0f)
				{
					result.fadeOutRange = {-ramp.offset / ramp.slope, 1.0f / ramp.slope};
				}
				else if (ramp.slope < 0.0f)
				{
					result.fadeInRange = {(1.0f - ramp.offset) / ramp.slope, -1.0f / ramp.slope};
				}
			}
		}

		bool is_supported(const element_context& context, const NewLensflareElement& layer, const unsigned int index)
		{
			if (layer.colorIntensity <= 0.0f || layer.scaleX <= 0.0f || layer.scaleY <= 0.0f)
			{
				return false;
			}

			if (!layer.image)
			{
				ZONETOOL_WARNING("effect \"%s\": lens flare layer %u of element %d has no image, it is left out", context.effect->name, index, context.index);
				return false;
			}

			if (layer.count != 1)
			{
				ZONETOOL_WARNING("effect \"%s\": lens flare layer %u of element %d is repeated, it is not converted", context.effect->name,
					index, context.index);
				return false;
			}

			return true;
		}
	}

	std::vector<target::FxElemDef> convert_lens_flare(const element_context& context, const target::FxElemDef& base)
	{
		std::vector<target::FxElemDef> result;
		const auto* elem = context.elem;
		const auto* source = find_flare(elem);
		if (!source || !source->elements)
		{
			ZONETOOL_WARNING("effect \"%s\": the lens flare of element %d is not loaded", context.effect->name, context.index);
			return result;
		}

		for (auto i = 0u; i < source->elementCount; i++)
		{
			const auto& layer = source->elements[i];
			const auto name = is_supported(context, layer, i) ? material::use_flare(layer.image) : "";
			if (name.empty())
			{
				continue;
			}

			auto converted = base;
			const auto peak = gradient_peak(layer.colorGradient);
			converted.elemType = target::FX_ELEM_TYPE_FLARE;
			converted.visualCount = 1;
			converted.visuals.instance.material = name_reference<target::Material>(name, context.allocator);
			converted.collBounds = {};
			converted.flags = static_cast<target::FxElemDefFlags>((converted.flags & ~target::FX_ELEM_USE_COLLISION) | target::FX_ELEM_NONUNIFORM_SCALE);
			converted.flags2 |= target::FX_ELEM2_USE_EMISSIVE_DRAW;
			if (elem->extraFlags & FX_ELEM_LENSFLARE_OCCLUDED_BY_GEOMETRY)
			{
				converted.flags = static_cast<target::FxElemDefFlags>(converted.flags | target::FX_ELEM_USE_OCCLUSION_QUERY);
			}

			set_samples(elem, layer, peak, converted, context.allocator);
			set_distance_fade(layer, converted);
			converted.extended.flareDef = make_flare(elem, source, layer, fit_screen(layer, peak), context.allocator);
			result.push_back(converted);
		}

		return result;
	}

	int lens_flare_size(const target::FxFlareDef* flare)
	{
		const auto sample_count = flare->intensityXIntervalCount + flare->intensityYIntervalCount
			+ flare->srcCosIntensityIntervalCount + flare->srcCosScaleIntervalCount + 4;
		return static_cast<int>(sizeof(target::FxFlareDef) + sample_count * sizeof(float));
	}
}
