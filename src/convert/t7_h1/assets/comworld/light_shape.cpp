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
		namespace light_cookies = zonetool::t7::converter::iw7::light_cookies;

		using light_fit::vec3;

		constexpr auto min_cos = 0.03;
		constexpr auto max_cos = 0.997;
		constexpr auto largest_step = 0.45; // stops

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
			bool has_edges; // of a better image
		};

		struct image_ray
		{
			vec3 direction; // 1 deep
			std::array<double, 6> terms;
			double depth;
			double distance_sq;
			double level; // BO3's light there
		};

		struct source_light
		{
			const GfxConfig_Light& config;
			const light_cookies::slice* cookie;
			double brightness;
		};

		double get_level(const source_light& light, const vec3& position)
		{
			return light_fit::level_in_air(light.config, position, light.cookie) * light.brightness;
		}

		void set_depth(image_ray& ray, const source_light& source, const shape_image& image, const double depth)
		{
			ray.depth = depth;
			ray.distance_sq = depth * depth * dot(ray.direction, ray.direction);
			ray.level = get_level(source, add(image.origin, ray.direction, depth));
		}

		std::array<double, 6> solve(std::array<std::array<double, 7>, 6> rows)
		{
			for (auto i = 0u; i < 6; i++)
			{
				const auto pivot = std::ranges::max_element(rows.begin() + i, rows.end(), {}, [&](const auto& row) { return std::abs(row[i]); });
				std::swap(rows[i], *pivot);
				for (auto k = 0u; k < 6; k++)
				{
					const auto factor = k != i && rows[i][i] != 0.0 ? rows[k][i] / rows[i][i] : 0.0;
					for (auto column = i; column < 7 && factor != 0.0; column++)
					{
						rows[k][column] -= factor * rows[i][column];
					}
				}
			}

			std::array<double, 6> result{};
			for (auto i = 0u; i < 6; i++)
			{
				result[i] = rows[i][i] != 0.0 ? rows[i][6] / rows[i][i] : 0.0;
			}

			return result;
		}

		std::vector<image_ray> smooth_depths(std::vector<image_ray> rays, const source_light& source, const shape_image& image, const double furthest) // a prop has no outline in the image, a wall is linear in 1 / depth
		{
			constexpr auto near_plane = 1.0; // 0x140607FA0
			constexpr auto passes = 12u;
			std::vector<std::pair<const image_ray*, double>> lit;
			for (const auto& ray : rays)
			{
				if (ray.level > 0.0)
				{
					lit.emplace_back(&ray, 1.0);
				}
			}

			std::array<double, 6> factors{};
			for (auto pass = 0u; pass < passes; pass++) // least absolute error
			{
				std::array<std::array<double, 7>, 6> rows{};
				for (const auto& [ray, weight] : lit)
				{
					for (auto i = 0u; i < 6; i++)
					{
						for (auto k = 0u; k < 6; k++)
						{
							rows[i][k] += weight * ray->terms[i] * ray->terms[k];
						}

						rows[i][6] += weight * ray->terms[i] / ray->depth;
					}
				}

				factors = solve(rows);
				for (auto& [ray, weight] : lit)
				{
					const auto difference = std::inner_product(factors.begin(), factors.end(), ray->terms.begin(), 0.0) * ray->depth - 1.0;
					weight = 1.0 / std::max(std::abs(difference), 0.01);
				}
			}

			for (auto& ray : rays)
			{
				const auto value = std::inner_product(factors.begin(), factors.end(), ray.terms.begin(), 0.0);
				const auto depth = 1.0 / std::clamp(value, near_plane / furthest, near_plane);
				set_depth(ray, source, image, std::min(depth, furthest / length(ray.direction)));
			}

			return rays;
		}

		void lower_to_convex(std::vector<double>& values, const std::vector<unsigned int>& line)
		{
			std::vector<unsigned int> hull;
			for (auto i = 0u; i < line.size(); i++)
			{
				const auto is_above = [&](const unsigned int a, const unsigned int b)
				{
					return (values[line[b]] - values[line[a]]) * (i - a) >= (values[line[i]] - values[line[a]]) * (b - a);
				};
				while (hull.size() > 1 && is_above(hull[hull.size() - 2], hull.back()))
				{
					hull.pop_back();
				}

				hull.push_back(i);
			}

			for (auto k = 0u; k + 1 < hull.size(); k++)
			{
				const auto begin = values[line[hull[k]]], end = values[line[hull[k + 1]]];
				for (auto i = hull[k] + 1; i < hull[k + 1]; i++)
				{
					values[line[i]] = std::lerp(begin, end, static_cast<double>(i - hull[k]) / (hull[k + 1] - hull[k]));
				}
			}
		}

		std::vector<image_ray> find_room(std::vector<image_ray> rays, const source_light& source, const shape_image& image) // the convex room behind the props, a wall is linear in 1 / depth
		{
			constexpr auto size = static_cast<int>(shape_image_size);
			constexpr auto passes = 4;
			constexpr std::array<std::array<int, 2>, 8> steps{{{1, 0}, {0, 1}, {1, 1}, {1, -1}, {2, 1}, {1, 2}, {2, -1}, {1, -2}}};
			const auto is_inside = [](const int x, const int y) { return x >= 0 && y >= 0 && x < size && y < size; };
			std::vector<double> values(rays.size());
			std::ranges::transform(rays, values.begin(), [](const image_ray& ray) { return 1.0 / ray.depth; });
			for (auto pass = 0; pass < passes; pass++)
			{
				for (const auto& [across, down] : steps)
				{
					for (auto start = 0; start < size * size; start++)
					{
						auto x = start % size, y = start / size;
						if (is_inside(x - across, y - down))
						{
							continue;
						}

						std::vector<unsigned int> line;
						for (; is_inside(x, y); x += across, y += down)
						{
							line.push_back(y * size + x);
						}

						lower_to_convex(values, line);
					}
				}
			}

			for (auto i = 0u; i < rays.size(); i++)
			{
				set_depth(rays[i], source, image, 1.0 / values[i]);
			}

			return rays;
		}

		std::vector<image_ray> cast_rays(const source_light& source, const light_fit::fitter& fitter, const shape_image& image, const double offset, const double lit_depth)
		{
			constexpr auto near_plane = 1.0; // 0x140607FA0
			constexpr auto last = shape_image_size - 1;
			const auto reach = std::max(source.config.cut_off - offset, near_plane + 1.0);
			std::vector<image_ray> rays(shape_image_size * shape_image_size);
			for (auto i = 0u; i < rays.size(); i++)
			{
				const auto x = 2.0 * (i % shape_image_size) / last - 1.0; // the outer texels are the edge, no light reads its neighbour's
				const auto y = 1.0 - 2.0 * (i / shape_image_size) / last;
				rays[i].direction = add(add(image.forward, image.right, x * image.tangent), image.up, y * image.tangent);
				rays[i].terms = {1.0, x, y, x * x, x * y, y * y};
				const auto share = fitter.open_share(add(image.origin, rays[i].direction, near_plane), add(image.origin, rays[i].direction, reach));
				set_depth(rays[i], source, image, share < 1.0 ? near_plane + share * (reach - near_plane) : std::max(lit_depth - offset, near_plane));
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

		bool has_edges(const source_light& source, const std::vector<image_ray>& rays, const shape& light, const shape_image& image, const double nearest,
			const double ambient) // between two texels on one surface
		{
			const auto get_error = [&](const std::uint32_t texel, const double depth) // against BO3
			{
				const auto& direction = rays[texel].direction;
				const auto size_sq = dot(direction, direction);
				const sample s{.distance_sq = depth * depth * size_sq, .depth = depth, .cone_cos = 1.0 / std::sqrt(size_sq)};
				const auto wanted = depth == rays[texel].depth ? rays[texel].level : get_level(source, add(image.origin, direction, depth));
				return std::log2((ambient + light.power * image.levels[texel] * get_level(light, s, true)) / (ambient + wanted));
			};
			const auto is_step = [&](const std::uint32_t a, const std::uint32_t b)
			{
				return std::ranges::any_of(std::array{rays[a].depth, rays[b].depth}, [&](const double depth)
				{
					return depth > nearest && std::abs(get_error(a, depth) - get_error(b, depth)) >= largest_step; // the lamp itself is nearer
				});
			};

			for (auto i = 0u; i < rays.size(); i++)
			{
				if (((i + 1) % shape_image_size && is_step(i, i + 1)) || (i + shape_image_size < rays.size() && is_step(i, i + shape_image_size)))
				{
					return true;
				}
			}

			return false;
		}

		std::vector<double> find_cones(const std::vector<sample>& samples, const double threshold, const std::array<double, 2>& limits) // to 5 % and to 0.5 % of the light
		{
			std::vector<double> cones;
			for (const auto limit : limits)
			{
				for (const auto share : {1.0, 0.1})
				{
					auto cone = max_cos;
					for (const auto& s : samples)
					{
						if (s.target > threshold * share && s.cone_cos > min_cos)
						{
							cone = std::min(cone, std::max(s.cone_cos, limit));
						}
					}

					if (cone < max_cos && std::ranges::none_of(cones, [&](const double other) { return std::abs(other - cone) <= 0.01; }))
					{
						cones.push_back(cone);
					}
				}
			}

			return cones;
		}

		struct rim_point
		{
			vec3 side;
			double depth;
		};

		std::vector<rim_point> find_rim(const source_light& source, const light_fit::fitter& fitter, const projection& cone, const vec3& origin, const shape& light,
			const double nearest)
		{
			constexpr auto near_plane = 1.0; // 0x140607FA0
			constexpr auto count = 180u;
			const auto reach = std::max(source.config.cut_off - light.offset, near_plane + 1.0);
			std::vector<rim_point> points;
			for (auto i = 0u; i < count; i++)
			{
				const auto angle = 2.0 * std::numbers::pi * i / count;
				const auto side = add(add({}, cone.axis[0], std::cos(angle)), cone.axis[1], std::sin(angle));
				const auto direction = add(cone.forward, side, get_tangent(light.cos_outer) * 0.999);
				const auto share = fitter.open_share(add(origin, direction, near_plane), add(origin, direction, reach));
				const auto depth = near_plane + share * (reach - near_plane);
				if (share < 1.0 && depth > nearest)
				{
					points.push_back({side, depth});
				}
			}

			return points;
		}

		double get_rim_step(const source_light& source, const std::vector<rim_point>& points, const vec3& forward, const vec3& origin, const shape& light,
			const shape_image* image, const double ambient) // stops against BO3, 95 % of the rim has less
		{
			constexpr auto turn = 5.0 * std::numbers::pi / 180.0;
			if (points.empty())
			{
				return 0.0;
			}

			const auto rim = std::acos(light.cos_outer);
			std::vector<double> steps;
			for (const auto& point : points)
			{
				const auto get_error = [&](const double angle)
				{
					const auto direction = add(forward, point.side, std::tan(std::max(angle, 0.0)));
					const auto position = add(origin, direction, point.depth);
					const auto size_sq = dot(direction, direction);
					const sample s{.distance_sq = point.depth * point.depth * size_sq, .depth = point.depth, .cone_cos = 1.0 / std::sqrt(size_sq)};
					const auto level = light.power * get_level(light, s, true) * (image ? light_shape::get_level(*image, position) : 1.0);
					return std::log2((ambient + level) / (ambient + get_level(source, position)));
				};
				auto step = 0.0;
				for (auto i = 0; i < 8; i++)
				{
					const auto angle = rim - turn * 0.25 * i;
					step = std::max(step, std::abs(get_error(angle) - get_error(angle - turn)));
				}

				steps.push_back(step);
			}

			const auto place = steps.begin() + steps.size() * 19 / 20;
			std::ranges::nth_element(steps, place);
			return *place;
		}

		image_fit fit_image(const source_light& source, const projection& cone, const light_fit::fitter& fitter, const light_fit::light_receivers& receivers,
			const shape& round)
		{
			constexpr auto near_plane = 1.0; // 0x140607FA0
			constexpr auto widest_cone = 0.05;
			const auto get_nearest = [&](const shape& light) { return std::min(light.fade_end, (receivers.lit.depth - light.offset) * 0.25); };
			const auto ambient = std::min(receivers.lit.level, 1.0);
			const auto round_origin = add(receivers.origin, round.direction, round.offset);
			const auto round_rim = find_rim(source, fitter, cone, round_origin, round, get_nearest(get_source_shape(source.config, receivers, round.offset, receivers.lit.depth)));
			const auto largest_rim = std::max(get_rim_step(source, round_rim, cone.forward, round_origin, round, nullptr, ambient), largest_step);
			image_fit best{.error = std::numeric_limits<double>::max()};
			for (const auto& offset : receivers.offsets)
			{
				shape_image image{.origin = add(receivers.origin, offset.direction, offset.distance), .forward = cone.forward, .right = cone.axis[0], .up = cone.axis[1]};
				auto samples = make_samples(receivers, fitter.view_receivers(source.config, receivers, image.origin, true, near_plane));
				auto furthest = 0.0;
				for (std::size_t i = 0; i < samples.size(); i++)
				{
					auto& s = samples[i];
					s.weight = receivers.samples[i].in_air ? 0.0 : s.weight;
					if (s.target > receivers.lit.threshold && s.cone_cos > std::min(widest_cone, round.cos_outer))
					{
						furthest = std::max(furthest, std::sqrt(s.distance_sq));
					}
				}

				for (const auto lit_cone : furthest > 0.0 ? find_cones(samples, receivers.lit.threshold, {round.cos_outer, widest_cone}) : std::vector<double>{})
				{
					auto candidate = get_source_shape(source.config, receivers, offset.distance, receivers.lit.depth);
					candidate.direction = offset.direction;
					const auto nearest = get_nearest(candidate);
					image.tangent = get_tangent(lit_cone);
					set_cone(candidate, image.tangent, 0.0);
					const auto rim = find_rim(source, fitter, cone, image.origin, candidate, nearest);
					const auto surfaces = cast_rays(source, fitter, image, offset.distance, receivers.lit.depth);
					const auto room = find_room(surfaces, source, image);
					const auto smooth = smooth_depths(surfaces, source, image, furthest);
					const std::array<std::pair<double, double>, 2> fades{{{candidate.fade_begin, candidate.fade_end}, {0.0, 0.0}}};
					for (const auto* rays : {&surfaces, &room, &smooth})
					{
						for (const auto& [begin, end] : fades)
						{
							for (const auto radius : {1.3, 2.0, 3.0})
							{
								candidate.fade_begin = begin;
								candidate.fade_end = end;
								candidate.radius = furthest * radius;
								draw_image(*rays, candidate, image);
								for (const auto soft_rim : {0.9, 0.75, 0.5, 0.3, 0.1})
								{
									set_cone(candidate, image.tangent, image.tangent * soft_rim);
									std::vector<double> levels(samples.size());
									for (std::size_t i = 0; i < samples.size(); i++)
									{
										levels[i] = samples[i].facing > 0.0 ? get_level(candidate, samples[i], true) * samples[i].facing * light_shape::get_level(image, receivers.samples[i].position) : 0.0;
									}

									const auto error = fit_power(candidate, samples, levels, ambient);
									if (error * (offset.distance > 0.0 ? 1.02 : 1.0) >= best.error)
									{
										continue;
									}

									if (get_rim_step(source, rim, cone.forward, image.origin, candidate, &image, ambient) > largest_rim ||
										has_edges(source, surfaces, candidate, image, nearest, ambient))
									{
										best.has_edges = true;
										continue;
									}

									best = {candidate, image, error, best.has_edges};
								}
							}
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
		return edge > 0.0 && std::max(std::abs(x), std::abs(y)) < 1.0 ? get_level(image, x, y) : 0.0;
	}

	double get_level(const shape_image& image, const double x, const double y)
	{
		constexpr auto last = shape_image_size - 1;
		const auto column = (x + 1.0) * 0.5 * last;
		const auto row = (1.0 - y) * 0.5 * last;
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
		if (light.canUseShadowMap && !receivers.samples.empty())
		{
			result.error = get_error_on_surfaces(source, fitter, receivers, best, nullptr);
		}

		if (light.canUseShadowMap && !is_projected && !receivers.samples.empty())
		{
			auto image = fit_image({source, cookie, brightness}, result.cone, fitter, receivers, best);
			const auto error = image.image.levels.empty() ? result.error : get_error_on_surfaces(source, fitter, receivers, image.light, &image.image);
			if (error < result.error)
			{
				result.error = error;
				best = image.light;
				result.image = std::move(image.image);
			}
			result.has_edges = image.has_edges && !result.image;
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
