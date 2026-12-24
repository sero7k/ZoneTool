#include <std_include.hpp>
#include "light_shape.hpp"

#include <t7_iw7/assets/light_fit.hpp>
#include <t7_iw7/map_common.hpp>

namespace zonetool::t7::converter::h1::comworld::light_shape
{
	namespace
	{
		namespace map = zonetool::t7::converter::iw7::map;
		namespace light_fit = zonetool::t7::converter::iw7::light_fit;

		using light_fit::vec3;

		constexpr auto min_cos = 0.03;
		constexpr auto max_cos = 0.997;

		vec3 add(const vec3& a, const vec3& b, const double scale)
		{
			return {a[0] + b[0] * scale, a[1] + b[1] * scale, a[2] + b[2] * scale};
		}

		double dot(const vec3& a, const vec3& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		double length(const vec3& v)
		{
			return std::sqrt(dot(v, v));
		}

		vec3 normalize(const vec3& v)
		{
			return add({}, v, 1.0 / std::max(length(v), 1e-9));
		}

		double get_cos(const double tangent)
		{
			return 1.0 / std::sqrt(1.0 + tangent * tangent);
		}

		projection get_projection(const GfxConfig_Light& light)
		{
			const auto& m = light.nonSunShadowTransform;
			projection result{};
			result.forward = normalize({m[0][3], m[1][3], m[2][3]});
			for (auto axis = 0; axis < 2; axis++)
			{
				const vec3 column{m[0][axis], m[1][axis], m[2][axis]};
				result.axis[axis] = normalize(column);
				result.slope[axis] = 1.0 / std::max(length(column), 1e-9);

				const auto* edges = &light.superellipse[axis * 2];
				const auto scale = std::max({edges[0], edges[1], 1e-6f});
				result.inner[axis] = edges[0] / scale;
				result.outer[axis] = edges[1] / scale;
			}

			return result;
		}

		double get_cone_tangent(const projection& source, const double (&edge)[2], const double roundness) // circle with the area of the superellipse
		{
			const auto corner = std::tgamma(1.0 + roundness * 0.5);
			const auto area = 4.0 * source.slope[0] * edge[0] * source.slope[1] * edge[1] * corner * corner / std::tgamma(1.0 + roundness);
			return std::sqrt(area / std::numbers::pi);
		}

		struct sample
		{
			double weight;
			double target;
			double distance_sq;
			double depth;
			double cone_cos;
		};

		struct shape
		{
			double radius;
			double fade_begin;
			double fade_end;
			double cos_outer;
			double cos_inner;
			int exponent;
			double power;
		};

		double get_level(const shape& light, const sample& s, const bool is_spot) // lmo_sm_lmpb_l0s, lmo_sm_lmpb_l0o
		{
			const auto window = (s.distance_sq + 1.0) / (light.radius * light.radius) - 1.0;
			if (window >= 0.0)
			{
				return 0.0;
			}

			const auto along = is_spot ? light.fade_begin : light.fade_begin * light.fade_begin;
			const auto range = (is_spot ? light.fade_end : light.fade_end * light.fade_end) - along;
			const auto fade = range > 0.001 ? std::clamp(((is_spot ? s.depth : s.distance_sq) - along) / range, 0.0, 1.0) : 1.0;
			const auto cone = is_spot ? std::clamp((s.cone_cos - light.cos_outer) / (light.cos_inner - light.cos_outer), 0.0, 1.0) : 1.0;
			return window / (window - s.distance_sq) * fade * fade * std::pow(cone, light.exponent);
		}

		void add_sample(std::vector<sample>& samples, const GfxConfig_Light& source, const vec3& axis, const vec3& point, const double brightness,
			const double weight)
		{
			const vec3 origin{source.origin[0], source.origin[1], source.origin[2]};
			const vec3 tube{source.bulbDirAndLength[0], source.bulbDirAndLength[1], source.bulbDirAndLength[2]};
			auto offset = add(point, origin, -1.0);
			const auto half_length = source.type == LIGHT_TYPE_OMNI ? source.bulbDirAndLength[3] * 0.5 : 0.0;
			if (half_length > 0.0)
			{
				offset = add(offset, tube, -std::clamp(dot(offset, tube), -half_length, half_length));
			}

			sample s{};
			s.weight = weight;
			s.target = light_fit::level_in_air(source, point) * brightness;
			s.distance_sq = dot(offset, offset);
			s.depth = dot(offset, axis);
			s.cone_cos = s.depth / std::max(std::sqrt(s.distance_sq), 1e-6);
			samples.push_back(s);
		}

		std::vector<sample> sample_spot(const GfxConfig_Light& source, const projection& cone, const double brightness)
		{
			constexpr auto depth_steps = 32;
			constexpr auto side_steps = 13;
			constexpr auto margin = 1.2;

			const vec3 origin{source.origin[0], source.origin[1], source.origin[2]};
			std::vector<sample> samples;
			for (auto i = 0; i < depth_steps; i++)
			{
				const auto depth = source.cut_off * margin * (i + 0.5) / depth_steps;
				const auto center = add(origin, cone.forward, depth);
				const auto spread = (depth + std::max(source.orthoDist, 0.0f)) * margin;
				for (auto x = 0; x < side_steps; x++)
				{
					for (auto y = 0; y < side_steps; y++)
					{
						const auto side = [&](const int step, const int axis)
						{
							return ((step + 0.5) / side_steps * 2.0 - 1.0) * cone.slope[axis] * cone.outer[axis] * spread;
						};

						const auto point = add(add(center, cone.axis[0], side(x, 0)), cone.axis[1], side(y, 1));
						add_sample(samples, source, cone.forward, point, brightness, depth);
					}
				}
			}

			return samples;
		}

		std::vector<sample> sample_omni(const GfxConfig_Light& source, const double brightness)
		{
			constexpr auto distance_steps = 48;
			constexpr auto margin = 1.2;

			const vec3 origin{source.origin[0], source.origin[1], source.origin[2]};
			std::vector<sample> samples;
			for (auto i = 0; i < distance_steps; i++)
			{
				const auto distance = source.cut_off * margin * (i + 0.5) / distance_steps;
				for (const auto& direction : std::initializer_list<vec3>{{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}})
				{
					add_sample(samples, source, {}, add(origin, direction, distance), brightness, distance);
				}
			}

			return samples;
		}

		double get_ambient(const std::vector<sample>& samples)
		{
			auto lit = 0.0;
			auto weight = 0.0;
			for (const auto& s : samples)
			{
				if (s.target > 0.0)
				{
					lit += s.weight * s.target;
					weight += s.weight;
				}
			}

			return weight > 0.0 ? std::clamp(lit / weight, 1e-4, 1.0) : 1.0;
		}

		double fit_power(shape& light, const std::vector<sample>& samples, const double ambient, const bool is_spot)
		{
			std::vector<double> levels(samples.size());
			std::ranges::transform(samples, levels.begin(), [&](const sample& s) { return get_level(light, s, is_spot); });
			const auto get_error = [&](const double power)
			{
				auto error = 0.0;
				for (std::size_t i = 0; i < samples.size(); i++)
				{
					const auto ratio = (ambient + power * levels[i]) / (ambient + samples[i].target);
					error += samples[i].weight * (ratio + 1.0 / ratio - 2.0); // convex in the power
				}

				return error;
			};

			auto low = std::log(light.power) - 1.0;
			auto high = low + 2.0;
			for (auto step = 0; step < 16; step++)
			{
				const auto third = (high - low) / 3.0;
				if (get_error(std::exp(low + third)) < get_error(std::exp(high - third)))
				{
					high -= third;
				}
				else
				{
					low += third;
				}
			}

			light.power = std::exp((low + high) * 0.5);
			return get_error(light.power);
		}

		shape fit(const GfxConfig_Light& source, const projection& cone, const double brightness)
		{
			const auto is_spot = source.type == LIGHT_TYPE_SPOT;
			const auto range = std::max(static_cast<double>(source.cut_off) - source.cut_on, 0.001);
			const auto full_distance = std::max(static_cast<double>(source.dAttenuation), 1.0);
			shape best{};
			best.radius = source.cut_off;
			best.fade_begin = source.cut_on;
			best.fade_end = source.cut_on + std::clamp(static_cast<double>(source.near_edge), 0.001, 1.0) * range;
			best.cos_outer = 0.5;
			best.cos_inner = 0.9659;
			best.exponent = 1;
			best.power = brightness * full_distance * full_distance; // both games: inverse square past dAttenuation
			auto outer = 1.0;
			auto inner = 1.0;
			if (is_spot)
			{
				outer = get_cone_tangent(cone, cone.outer, source.roundness);
				inner = get_cone_tangent(cone, cone.inner, source.roundness);
				best.cos_outer = std::clamp(get_cos(outer), min_cos, max_cos);
				best.cos_inner = std::clamp(get_cos(inner), best.cos_outer + 0.002, 0.9999);
			}

			const auto samples = is_spot ? sample_spot(source, cone, brightness) : sample_omni(source, brightness);
			const auto ambient = get_ambient(samples);
			auto best_error = fit_power(best, samples, ambient, is_spot);
			const auto try_shape = [&](shape candidate)
			{
				const auto error = fit_power(candidate, samples, ambient, is_spot);
				if (error < best_error)
				{
					best_error = error;
					best = candidate;
				}
			};

			for (auto pass = 0; pass < 3; pass++)
			{
				for (const auto scale : {0.9, 0.95, 1.05, 1.1, 1.2})
				{
					auto candidate = best;
					candidate.radius = std::clamp(best.radius * scale, source.cut_off * 0.8, source.cut_off * 1.6);
					try_shape(candidate);
				}

				for (const auto begin : {0.0, static_cast<double>(source.cut_on)})
				{
					for (const auto end : {0.0, full_distance * 0.7, full_distance, full_distance * 1.4, source.cut_on * 1.5, best.fade_end * 0.8, best.fade_end * 1.2})
					{
						auto candidate = best;
						candidate.fade_begin = begin;
						candidate.fade_end = std::min(end, range + source.cut_on);
						if (candidate.fade_end > begin + 0.1 || candidate.fade_end == 0.0)
						{
							try_shape(candidate);
						}
					}
				}

				for (const auto exponent : {1, 2, 3})
				{
					for (const auto outer_scale : {0.9, 1.0, 1.1, 1.2})
					{
						for (const auto inner_scale : {0.0, 0.3, 0.5, 0.7, 0.85, 1.0})
						{
							auto candidate = best;
							candidate.exponent = exponent;
							candidate.cos_outer = std::clamp(get_cos(outer * outer_scale), min_cos, max_cos);
							candidate.cos_inner = std::clamp(get_cos(inner * inner_scale), candidate.cos_outer + 0.002, 0.9999);
							if (is_spot && pass < 2)
							{
								try_shape(candidate);
							}
						}
					}
				}
			}

			return best;
		}
	}

	converted_light convert(const GfxConfig_Light& source, const float brightness_scale)
	{
		const auto is_spot = source.type == LIGHT_TYPE_SPOT;
		const auto scale = source.exploderFade * brightness_scale * map::bo3_light_scale;
		const auto brightness = std::max({source._color[0], source._color[1], source._color[2], 0.001f}) * std::max(scale, 1e-6f);

		converted_light result{};
		if (is_spot)
		{
			result.cone = get_projection(source);
		}

		const auto best = fit(source, result.cone, brightness);

		auto& light = result.light;
		light.type = is_spot ? target::GFX_LIGHT_TYPE_SPOT : target::GFX_LIGHT_TYPE_OMNI;
		light.canUseShadowMap = is_spot && source.shadowQuality != SHADOW_QUALITY_NONE && source.shadowQuality != SHADOW_QUALITY_INVALID;
		light.physicallyBased = 1;
		light.exponent = static_cast<unsigned char>(best.exponent);
		light.dir[2] = 1.0f;
		light.up[1] = 1.0f;
		for (auto i = 0; i < 3; i++)
		{
			light.origin[i] = source.origin[i];
			light.color[i] = source._color[i] * scale * static_cast<float>(best.power / brightness);
			if (is_spot)
			{
				light.dir[i] = static_cast<float>(-result.cone.forward[i]);
				light.up[i] = static_cast<float>(result.cone.axis[1][i]);
			}
			else
			{
				light.bulbLength[i] = source.bulbDirAndLength[i] * source.bulbDirAndLength[3] * 0.5f;
			}
		}

		light.radius = static_cast<float>(best.radius);
		light.fadeOffset[0] = static_cast<float>(best.fade_begin); // sub_140093510
		light.fadeOffset[1] = static_cast<float>(best.fade_end);
		light.bulbRadius = std::max(source.bulbRadius, 3.0f);
		light.cosHalfFovOuter = static_cast<float>(best.cos_outer);
		light.cosHalfFovInner = static_cast<float>(best.cos_inner);
		light.cosHalfFovExpanded = light.cosHalfFovOuter;
		light.rotationLimit = 1.0f;
		light.cucScaleVector[0] = 1.0f;
		light.cucScaleVector[1] = 1.0f;
		light.defName = "light_point_linear";
		return result;
	}
}
