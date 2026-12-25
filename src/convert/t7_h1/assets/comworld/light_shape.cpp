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

		double get_tangent(const double cosine)
		{
			return std::sqrt(1.0 - cosine * cosine) / cosine;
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
			}

			return result;
		}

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

		std::vector<sample> make_samples(const light_fit::light_receivers& receivers, const std::vector<light_fit::sample_view>& views)
		{
			std::vector<sample> samples(views.size());
			for (std::size_t i = 0; i < samples.size(); i++)
			{
				const auto& source = receivers.samples[i];
				const auto& view = views[i];
				samples[i] = {source.area, source.target, view.distance * view.distance, view.distance * view.cone_cos, view.cone_cos,
					view.visible ? std::clamp(source.two_sided ? std::abs(view.facing) : view.facing, 0.0, 1.0) : 0.0};
			}

			return samples;
		}

		double fit_power(shape& light, const std::vector<sample>& samples, const std::vector<double>& levels, const double ambient)
		{
			auto received = 0.0;
			auto wanted = 0.0;
			for (std::size_t i = 0; i < samples.size(); i++)
			{
				if (samples[i].target > 0.0)
				{
					received += samples[i].weight * levels[i];
					wanted += samples[i].weight * samples[i].target;
				}
			}

			if (received <= 0.0)
			{
				return std::numeric_limits<double>::max();
			}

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

			const auto middle = std::log(wanted / received);
			auto low = middle - 1.5;
			auto high = middle + 1.5;
			for (auto step = 0; step < 14; step++)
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

		double fit_power(shape& light, const std::vector<sample>& samples, const double ambient, const bool is_spot)
		{
			std::vector<double> levels(samples.size());
			std::ranges::transform(samples, levels.begin(), [&](const sample& s)
			{
				return s.facing > 0.0 ? get_level(light, s, is_spot) * s.facing : 0.0;
			});
			return fit_power(light, samples, levels, ambient);
		}

		void set_cone(shape& light, const double outer, const double inner)
		{
			light.cos_outer = std::clamp(get_cos(outer), min_cos, max_cos);
			light.cos_inner = std::clamp(get_cos(inner), light.cos_outer + 0.002, 0.9999);
		}

		shape get_source_shape(const GfxConfig_Light& source, const light_fit::light_receivers& receivers, const double offset, const double depth)
		{
			const auto range = std::max(static_cast<double>(source.cut_off) - source.cut_on, 0.001);
			const auto full_distance = std::max(static_cast<double>(source.dAttenuation), 1.0);
			shape result{};
			result.offset = offset;
			result.radius = source.cut_off;
			result.fade_begin = std::max(source.cut_on - offset, 0.0);
			result.fade_end = std::max(source.cut_on - offset + std::clamp(static_cast<double>(source.near_edge), 0.001, 1.0) * range, 0.0);
			result.exponent = 1;
			result.power = full_distance * full_distance; // both games: inverse square past dAttenuation
			const auto widening = (depth + receivers.ortho) / std::max(depth - offset, 1.0);
			set_cone(result, receivers.outer_tangent * widening, receivers.inner_tangent * widening);
			return result;
		}

		shape fit(const GfxConfig_Light& source, const light_fit::fitter& fitter, const light_fit::light_receivers& receivers, const bool casts_shadow,
			const double brightness)
		{
			constexpr auto shadow_near_plane = 1.0; // 0x140607FA0
			const auto is_spot = source.type == LIGHT_TYPE_SPOT;
			if (receivers.samples.empty())
			{
				auto result = get_source_shape(source, receivers, 0.0, std::max(static_cast<double>(source.cut_off), 1.0));
				result.power *= brightness;
				return result;
			}

			const auto ambient = std::min(receivers.lit.level, 1.0);
			shape best{};
			std::vector<sample> samples;
			auto best_error = std::numeric_limits<double>::max();
			for (const auto& offset : receivers.offsets)
			{
				const auto origin = add(receivers.origin, offset.direction, offset.distance);
				auto view = make_samples(receivers, fitter.view_receivers(source, receivers, origin, casts_shadow, shadow_near_plane));
				const auto base = get_source_shape(source, receivers, offset.distance, receivers.lit.depth);
				const auto outer = get_tangent(base.cos_outer);
				const auto softness = std::clamp(receivers.inner_tangent / receivers.outer_tangent, 0.0, 1.0);
				auto is_best = false;
				const auto try_shape = [&](shape candidate)
				{
					const auto error = fit_power(candidate, view, ambient, is_spot);
					if (error * (offset.distance > 0.0 ? 1.02 : 1.0) < best_error)
					{
						best_error = error;
						best = candidate;
						best.direction = offset.direction;
						is_best = true;
					}
				};

				const std::vector<double> widths = is_spot ? std::vector{0.8, 1.0, 1.25} : std::vector{1.0};
				const std::vector<double> inner_widths = is_spot ? std::vector{softness, softness * 0.6} : std::vector{1.0};
				for (const auto width : widths)
				{
					for (const auto inner : inner_widths)
					{
						for (const auto radius : {1.0, 1.3})
						{
							auto candidate = base;
							candidate.radius = base.radius * radius;
							set_cone(candidate, outer * width, outer * width * inner);
							try_shape(candidate);
						}
					}
				}

				if (is_best)
				{
					samples = std::move(view);
				}
			}

			const auto offset = best.offset;
			const auto cut_on = std::max(source.cut_on - offset, 0.0);
			const auto full_distance = std::max(source.dAttenuation - offset, 1.0);
			const auto furthest_fade = std::max(source.cut_off - offset, 0.1);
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

				for (const auto begin : {0.0, cut_on})
				{
					for (const auto end : {0.0, full_distance * 0.7, full_distance, full_distance * 1.4, cut_on * 1.5, best.fade_end * 0.8, best.fade_end * 1.2})
					{
						auto candidate = best;
						candidate.fade_begin = begin;
						candidate.fade_end = std::min(end, furthest_fade);
						if (candidate.fade_end > begin + 0.1 || candidate.fade_end == 0.0)
						{
							try_shape(candidate);
						}
					}
				}

				if (!is_spot || pass == 2)
				{
					continue;
				}

				const auto outer = get_tangent(best.cos_outer);
				for (const auto exponent : {1, 2, 3})
				{
					for (const auto outer_scale : {0.9, 1.0, 1.1, 1.2})
					{
						for (const auto inner_scale : {0.0, 0.3, 0.5, 0.7, 0.85, 1.0})
						{
							auto candidate = best;
							candidate.exponent = exponent;
							set_cone(candidate, outer * outer_scale, outer * outer_scale * inner_scale);
							try_shape(candidate);
						}
					}
				}
			}

			return best;
		}

		double get_error_on_surfaces(const GfxConfig_Light& source, const light_fit::fitter& fitter, const light_fit::light_receivers& receivers, const shape& light,
			const shape_image* image)
		{
			constexpr auto near_plane = 1.0; // 0x140607FA0
			const auto ambient = std::min(receivers.lit.level, 1.0);
			const auto origin = add(receivers.origin, light.direction, light.offset);
			const auto samples = make_samples(receivers, fitter.view_receivers(source, receivers, origin, true, near_plane));
			auto error = 0.0;
			for (std::size_t i = 0; i < samples.size(); i++)
			{
				const auto& s = samples[i];
				if (receivers.samples[i].in_air)
				{
					continue;
				}

				const auto level = s.facing > 0.0 ? light.power * get_level(light, s, true) * s.facing : 0.0;
				const auto ratio = (ambient + level * (image ? light_shape::get_level(*image, receivers.samples[i].position) : 1.0)) / (ambient + s.target);
				error += s.weight * (ratio + 1.0 / ratio - 2.0);
			}

			return error;
		}

		struct image_fit
		{
			shape light;
			shape_image image;
			double error;
		};

		struct image_ray
		{
			double depth; // of the first surface
			double distance_sq;
			double level; // BO3's light there
		};

		std::vector<image_ray> cast_rays(const GfxConfig_Light& source, const light_fit::fitter& fitter, const shape_image& image, const double offset, const double lit_depth)
		{
			constexpr auto near_plane = 1.0; // 0x140607FA0
			const auto reach = std::max(source.cut_off - offset, near_plane + 1.0);
			std::vector<image_ray> rays(shape_image_size * shape_image_size);
			for (auto i = 0u; i < rays.size(); i++)
			{
				const auto across = ((i % shape_image_size + 0.5) / shape_image_size * 2.0 - 1.0) * image.tangent;
				const auto upwards = (1.0 - (i / shape_image_size + 0.5) / shape_image_size * 2.0) * image.tangent;
				const auto direction = add(add(image.forward, image.right, across), image.up, upwards);
				const auto share = fitter.open_share(add(image.origin, direction, near_plane), add(image.origin, direction, reach));
				const auto depth = share < 1.0 ? near_plane + share * (reach - near_plane) : std::max(lit_depth - offset, near_plane);
				rays[i] = {depth, depth * depth * dot(direction, direction), light_fit::level_in_air(source, add(image.origin, direction, depth))};
			}

			return rays;
		}

		void draw_image(const std::vector<image_ray>& rays, shape light, shape_image& image)
		{
			light.cos_outer = 0.0;
			light.cos_inner = min_cos;
			image.levels.resize(rays.size());
			std::ranges::transform(rays, image.levels.begin(), [&](const image_ray& ray)
			{
				const auto level = get_level(light, sample{.distance_sq = ray.distance_sq, .depth = ray.depth, .cone_cos = 1.0}, true);
				return level > 0.0 ? static_cast<float>(ray.level / level) : 0.0f;
			});
			const auto brightest = std::max(std::ranges::max(image.levels), std::numeric_limits<float>::min());
			std::ranges::for_each(image.levels, [&](float& level) { level /= brightest; });
		}

		image_fit fit_image(const GfxConfig_Light& source, const projection& cone, const light_fit::fitter& fitter, const light_fit::light_receivers& receivers,
			const double widest_cone)
		{
			constexpr auto near_plane = 1.0; // 0x140607FA0
			const auto ambient = std::min(receivers.lit.level, 1.0);
			image_fit best{.error = std::numeric_limits<double>::max()};
			for (const auto& offset : receivers.offsets)
			{
				shape_image image{.origin = add(receivers.origin, offset.direction, offset.distance), .forward = cone.forward, .right = cone.axis[0], .up = cone.axis[1]};
				const auto samples = make_samples(receivers, fitter.view_receivers(source, receivers, image.origin, true, near_plane));
				auto lit_cone = max_cos;
				auto furthest = 0.0;
				for (const auto& s : samples)
				{
					if (s.target > receivers.lit.threshold && s.cone_cos > widest_cone)
					{
						lit_cone = std::min(lit_cone, s.cone_cos);
						furthest = std::max(furthest, std::sqrt(s.distance_sq));
					}
				}

				if (furthest <= 0.0)
				{
					continue;
				}

				auto candidate = get_source_shape(source, receivers, offset.distance, receivers.lit.depth);
				candidate.direction = offset.direction;
				candidate.cos_outer = lit_cone;
				candidate.cos_inner = lit_cone + 0.002;
				image.tangent = get_tangent(lit_cone);
				const auto rays = cast_rays(source, fitter, image, offset.distance, receivers.lit.depth);
				const std::array<std::pair<double, double>, 2> fades{{{candidate.fade_begin, candidate.fade_end}, {0.0, 0.0}}};
				for (const auto& [begin, end] : fades)
				{
					for (const auto radius : {1.1, 1.5, 2.0})
					{
						candidate.fade_begin = begin;
						candidate.fade_end = end;
						candidate.radius = furthest * radius;
						draw_image(rays, candidate, image);
						std::vector<double> levels(samples.size());
						for (std::size_t i = 0; i < samples.size(); i++)
						{
							levels[i] = samples[i].facing > 0.0 ? get_level(candidate, samples[i], true) * samples[i].facing * light_shape::get_level(image, receivers.samples[i].position) : 0.0;
						}

						const auto error = fit_power(candidate, samples, levels, ambient);
						if (error * (offset.distance > 0.0 ? 1.02 : 1.0) < best.error)
						{
							best = {candidate, image, error};
						}
					}
				}
			}

			return best;
		}
	}

	double get_level(const shape_image& image, const vec3& position)
	{
		const auto offset = add(position, image.origin, -1.0);
		const auto edge = dot(offset, image.forward) * image.tangent;
		const auto x = dot(offset, image.right) / edge;
		const auto y = dot(offset, image.up) / edge;
		if (!(edge > 0.0) || std::max(std::abs(x), std::abs(y)) >= 1.0)
		{
			return 0.0;
		}

		constexpr auto last = shape_image_size - 1;
		const auto column = std::clamp((x + 1.0) * 0.5 * shape_image_size - 0.5, 0.0, static_cast<double>(last));
		const auto row = std::clamp((1.0 - y) * 0.5 * shape_image_size - 0.5, 0.0, static_cast<double>(last));
		const auto left = static_cast<std::uint32_t>(column), top = static_cast<std::uint32_t>(row);
		const auto get = [&](const std::uint32_t at_row, const std::uint32_t at_column)
		{
			return static_cast<double>(image.levels[std::min(at_row, last) * shape_image_size + std::min(at_column, last)]);
		};
		return std::lerp(std::lerp(get(top, left), get(top, left + 1), column - left), std::lerp(get(top + 1, left), get(top + 1, left + 1), column - left), row - top);
	}

	double get_level(const target::ComPrimaryLight& light, const vec3& position, const vec3& normal)
	{
		const auto is_spot = light.type == target::GFX_LIGHT_TYPE_SPOT;
		if (!is_spot && light.type != target::GFX_LIGHT_TYPE_OMNI)
		{
			return 0.0;
		}

		auto to_light = add({light.origin[0], light.origin[1], light.origin[2]}, position, -1.0);
		const vec3 tube{light.bulbLength[0], light.bulbLength[1], light.bulbLength[2]};
		if (const auto size = dot(tube, tube); size > 0.0)
		{
			to_light = add(to_light, tube, std::clamp(-dot(to_light, tube) / size, -1.0, 1.0));
		}

		sample s{};
		s.distance_sq = dot(to_light, to_light);
		const auto distance = std::max(std::sqrt(s.distance_sq), 1e-6);
		s.depth = dot(to_light, {light.dir[0], light.dir[1], light.dir[2]});
		s.cone_cos = s.depth / distance;
		const shape converted{light.radius, light.fadeOffset[0], light.fadeOffset[1], light.cosHalfFovOuter, light.cosHalfFovInner, light.exponent};
		const auto facing = dot(normal, to_light) / distance;
		return facing > 0.0 ? facing * get_level(converted, s, is_spot) : 0.0;
	}

	converted_light convert(const GfxConfig_Light& source, const iw7::light_fit::fitter& fitter, const iw7::light_cookies::slice* cookie, const bool is_projected)
	{
		const auto is_spot = source.type == LIGHT_TYPE_SPOT;
		const auto scale = source.exploderFade * map::bo3_light_scale;
		const auto brightness = std::max({source._color[0], source._color[1], source._color[2], 0.001f}) * std::max(scale, 1e-6f);

		converted_light result{};
		if (is_spot)
		{
			result.cone = get_projection(source);
		}

		auto& light = result.light;
		light.type = is_spot ? target::GFX_LIGHT_TYPE_SPOT : target::GFX_LIGHT_TYPE_OMNI;
		light.canUseShadowMap = is_spot && source.shadowQuality != SHADOW_QUALITY_NONE && source.shadowQuality != SHADOW_QUALITY_INVALID;
		const auto receivers = fitter.find_receivers(source, cookie, brightness);
		auto best = fit(source, fitter, receivers, light.canUseShadowMap, brightness);
		if (light.canUseShadowMap && !is_projected && !receivers.samples.empty())
		{
			auto image = fit_image(source, result.cone, fitter, receivers, best.cos_outer);
			if (!image.image.levels.empty()
				&& get_error_on_surfaces(source, fitter, receivers, image.light, &image.image) < get_error_on_surfaces(source, fitter, receivers, best, nullptr))
			{
				best = image.light;
				result.image = std::move(image.image);
			}
		}

		const auto depth = receivers.samples.empty() ? static_cast<double>(source.cut_off) : receivers.lit.depth;
		for (auto& slope : result.cone.slope)
		{
			slope *= (depth + receivers.ortho) / std::max(depth - best.offset, 1.0);
		}

		light.physicallyBased = 1;
		light.exponent = static_cast<unsigned char>(best.exponent);
		light.dir[2] = 1.0f;
		light.up[1] = 1.0f;
		for (auto i = 0; i < 3; i++)
		{
			light.origin[i] = static_cast<float>(source.origin[i] + best.direction[i] * best.offset);
			light.color[i] = source._color[i] * scale * static_cast<float>(best.power / brightness);
			if (is_spot)
			{
				light.dir[i] = static_cast<float>(-result.cone.forward[i]);
				light.up[i] = static_cast<float>(result.cone.axis[1][i]);
			}
			else if (best.offset == 0.0)
			{
				light.bulbLength[i] = source.bulbDirAndLength[i] * source.bulbDirAndLength[3] * 0.5f;
			}
		}

		light.radius = static_cast<float>(best.radius);
		light.fadeOffset[0] = static_cast<float>(best.fade_begin); // sub_140093510
		light.fadeOffset[1] = static_cast<float>(best.fade_end);
		light.bulbRadius = std::max(source.bulbRadius, 3.0f) / std::clamp(source.specScale, 1e-5f, 1.0f); // a large bulb has a weak highlight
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
