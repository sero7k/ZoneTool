#include <std_include.hpp>
#include "../include.hpp"
#include "light_fit.hpp"

#include "../parallel.hpp"
#include "world_material.hpp"
#include "world_material_bake.hpp"
#include "xmodel.hpp"
#include "xmodel_mesh.hpp"

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace light_fit
		{
			namespace
			{
				constexpr auto min_roundness = 0.00048828125f;
				constexpr auto pool_size = std::size_t{ 5000 };

				vec3 add(const vec3& a, const vec3& b, const double scale = 1.0)
				{
					return { a[0] + b[0] * scale, a[1] + b[1] * scale, a[2] + b[2] * scale };
				}

				vec3 sub(const vec3& a, const vec3& b)
				{
					return add(a, b, -1.0);
				}

				double dot(const vec3& a, const vec3& b)
				{
					return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
				}

				vec3 cross(const vec3& a, const vec3& b)
				{
					return { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
				}

				double length(const vec3& v)
				{
					return std::sqrt(dot(v, v));
				}

				vec3 normalized(const vec3& v)
				{
					const auto len = length(v);
					return len > 0.0 ? add({}, v, 1.0 / len) : v;
				}

				double smoothstep(const double t)
				{
					const auto x = std::clamp(t, 0.0, 1.0);
					return x * x * (3.0 - 2.0 * x);
				}

				double cos_of_tan(const double tangent)
				{
					return 1.0 / std::sqrt(1.0 + tangent * tangent);
				}

				bo3_light make_light(const GfxConfig_Light& config)
				{
					bo3_light light{};
					light.config = &config;
					light.spot = config.type == LIGHT_TYPE_SPOT;
					light.origin = { config.origin[0], config.origin[1], config.origin[2] };
					light.apex = light.origin;
					if (!light.spot)
					{
						const vec3 direction{ config.bulbDirAndLength[0], config.bulbDirAndLength[1], config.bulbDirAndLength[2] };
						light.half_tube = add({}, direction, config.bulbDirAndLength[3] * 0.5);
						return light;
					}

					const auto& m = config.nonSunShadowTransform;
					light.axis = normalized({ m[0][3], m[1][3], m[2][3] });
					light.ortho = std::max(config.orthoDist, 0.0f);
					light.apex = add(light.origin, light.axis, -light.ortho);
					for (auto c = 0; c < 2; c++)
					{
						const auto* edges = &config.superellipse[c * 2];
						const auto scale = std::max({ edges[0], edges[1], 1e-6f });
						light.inner[c] = edges[0] / scale;
						light.outer[c] = edges[1] / scale;
						light.slope[c] = 1.0 / std::max(length({ m[0][c], m[1][c], m[2][c] }), 1e-9);
					}
					return light;
				}

				double scale_to_edge(const double (&edge)[2], const double x, const double y, const double exponent)
				{
					if (!(edge[0] * edge[1] > 0.0))
					{
						return 0.0;
					}
					const auto sum = std::pow(x * edge[1], exponent) + std::pow(y * edge[0], exponent);
					return edge[0] * edge[1] * std::pow(sum, -1.0 / exponent);
				}

				double cone_shape(const bo3_light& light, const double x, const double y)
				{
					const auto& inner = light.inner;
					const auto& outer = light.outer;
					if (x >= outer[0] || y >= outer[1])
					{
						return 0.0;
					}
					if (light.config->roundness < min_roundness)
					{
						return smoothstep((outer[0] - x) / std::max(outer[0] - inner[0], 0.001))
							* smoothstep((outer[1] - y) / std::max(outer[1] - inner[1], 0.001));
					}
					const auto exponent = 2.0 / light.config->roundness;
					const auto to_inner = scale_to_edge(inner, x, y, exponent);
					const auto to_outer = scale_to_edge(outer, x, y, exponent);
					if (to_outer > to_inner)
					{
						return smoothstep((to_outer - 1.0) / (to_outer - to_inner));
					}
					return to_outer >= 1.0 ? 1.0 : 0.0;
				}

				double equal_area_slope(const bo3_light& light, const double (&edge)[2])
				{
					auto area = 4.0 * edge[0] * light.slope[0] * edge[1] * light.slope[1];
					if (light.config->roundness >= min_roundness)
					{
						const auto roundness = static_cast<double>(light.config->roundness);
						const auto corner = std::tgamma(1.0 + roundness * 0.5);
						area *= corner * corner / std::tgamma(1.0 + roundness);
					}
					return std::sqrt(area / std::numbers::pi);
				}

				vec3 nearest_on_tube(const bo3_light& light, const vec3& p)
				{
					const auto len_sq = dot(light.half_tube, light.half_tube);
					if (!(len_sq > 0.0))
					{
						return light.origin;
					}
					return add(light.origin, light.half_tube, std::clamp(dot(sub(p, light.origin), light.half_tube) / len_sq, -1.0, 1.0));
				}

				double depth_of(const bo3_light& light, const vec3& p)
				{
					return light.spot ? dot(sub(p, light.origin), light.axis) : length(sub(p, light.origin));
				}

				double bo3_level(const bo3_light& light, const vec3& p, const vec3& normal, const bool two_sided) // 0x141C4FB90 uploads the constants
				{
					const auto& config = *light.config;
					const auto source = light.spot ? light.origin : nearest_on_tube(light, p);
					const auto to_light = sub(light.spot ? light.apex : source, p);
					const auto distance = std::max(length(to_light), 1e-5);
					auto facing = dot(normal, to_light) / distance;
					facing = two_sided ? std::abs(facing) : std::max(facing, 0.0);

					auto depth = distance;
					auto shape = 1.0;
					if (light.spot)
					{
						const auto& m = config.nonSunShadowTransform;
						double projected[4];
						for (auto c = 0; c < 4; c++)
						{
							projected[c] = p[0] * m[0][c] + p[1] * m[1][c] + p[2] * m[2][c] + m[3][c];
						}
						if (projected[3] < 1.0)
						{
							return 0.0;
						}
						depth = projected[3] - light.ortho;
						const auto x = projected[0] / projected[3], y = projected[1] / projected[3];
						shape = cone_shape(light, std::abs(x), std::abs(y));
						if (light.cookie && shape > 0.0)
						{
							shape *= light_fit::cookie_level(config, *light.cookie, x, y);
						}
					}

					const auto range = std::max(static_cast<double>(config.cut_off) - config.cut_on, 0.001);
					const auto near_fade = std::clamp(static_cast<double>(config.near_edge), 0.001, 1.0) * range;
					const auto far_fade = (1.0 - std::clamp(static_cast<double>(config.far_edge), 0.0, 0.999)) * range;
					const auto fade = smoothstep((depth - config.cut_on) / near_fade) * smoothstep((config.cut_off - depth) / far_fade);
					const auto full_distance = std::max(static_cast<double>(config.dAttenuation), 0.0);
					const auto offset = sub(source, p);
					return std::min(full_distance * full_distance / std::max(dot(offset, offset), 1e-9), 1.0) * fade * shape * facing;
				}

				double iw7_level(const iw7_light& light, const sample_view& view, const bool two_sided)
				{
					if (view.distance >= light.radius)
					{
						return 0.0;
					}
					const auto cone = std::clamp((view.cone_cos - light.cos_outer) / (light.cos_inner - light.cos_outer), 0.0, 1.0);
					const auto window = smoothstep(cone * std::clamp((1.0 - view.distance / light.radius) / light.falloff, 0.0, 1.0));
					if (window <= 0.0)
					{
						return 0.0;
					}
					const auto ratio = light.bulb_radius / view.distance;
					const auto height = view.facing / ratio;
					auto front = std::clamp(ratio * ratio * view.facing, 0.0, 1.0);
					if (height * height < 1.0)
					{
						const auto sphere = std::clamp(ratio * ratio * (0.5 * height + 0.5), 0.0, 1.0);
						front = sphere * std::sqrt(sphere);
					}
					const auto back = two_sided ? std::clamp(-ratio * ratio * view.facing, 0.0, 1.0) : 0.0;
					return (front * window + back) / (light.bulb_radius * light.bulb_radius);
				}

				double reach_of(const bo3_light& light)
				{
					const auto cut_off = static_cast<double>(light.config->cut_off);
					if (!light.spot)
					{
						return cut_off * 1.4 + 16.0;
					}
					const auto corner = std::hypot(light.slope[0] * light.outer[0], light.slope[1] * light.outer[1]) * (cut_off + light.ortho);
					return std::max(cut_off * 2.0, std::hypot(cut_off, corner)) + 16.0;
				}

				double furthest_offset(const bo3_light& light)
				{
					const auto cut_on = static_cast<double>(light.config->cut_on);
					const auto cut_off = static_cast<double>(light.config->cut_off);
					if (!light.spot)
					{
						return std::min(cut_off * 0.4, 16.0);
					}
					return cut_on >= 4.0 ? cut_on + std::min(4.5, 0.15 * (cut_off - cut_on)) : 0.0;
				}

				double distance_to_emitters(const bo3_light& light, const vec3& p)
				{
					const auto offset = sub(p, nearest_on_tube(light, p));
					if (!light.spot)
					{
						return length(offset) - furthest_offset(light);
					}
					const auto along = std::clamp(dot(offset, light.axis), 0.0, furthest_offset(light));
					return length(add(offset, light.axis, -along));
				}

				bool in_widest_cone(const bo3_light& light, const vec3& p)
				{
					const auto from_behind = sub(p, add(light.origin, light.axis, -16.0));
					return dot(from_behind, light.axis) >= light.widest_cone * length(from_behind);
				}

				bool shadowed(const world_lightmap::sun_blockers& blockers, const bo3_light& light, const vec3& emitter, const double near_plane,
					const sample& s)
				{
					const auto side = dot(s.normal, sub(emitter, s.position)) >= 0.0 ? 0.4 : -0.4;
					const auto p = add(s.position, s.normal, side);
					const auto ray = sub(p, emitter);
					const auto depth = light.spot ? dot(ray, light.axis) : length(ray);
					if (depth <= near_plane)
					{
						return false;
					}
					const auto start = add(emitter, ray, near_plane / depth);
					return blockers.blocked(start.data(), p.data());
				}

				bool casts_shadows(const GfxConfig_Light& config)
				{
					return config.shadowQuality != SHADOW_QUALITY_NONE && config.shadowQuality != SHADOW_QUALITY_INVALID;
				}

				double near_plane_of(const bo3_light& light)
				{
					return light.ortho + std::max(light.config->cut_on, 1.0f);
				}

				bool near_sphere(const float* mins, const float* maxs, const vec3& center, const double radius)
				{
					auto distance_sq = 0.0;
					for (auto c = 0; c < 3; c++)
					{
						const auto d = std::max({ mins[c] - center[c], 0.0, center[c] - maxs[c] });
						distance_sq += d * d;
					}
					return distance_sq <= radius * radius;
				}

				void add_corner(receiver& surface, const float* xyz)
				{
					for (auto c = 0; c < 3; c++)
					{
						surface.mins[c] = surface.triangles.size() < 3 ? xyz[c] : std::min(surface.mins[c], xyz[c]);
						surface.maxs[c] = surface.triangles.size() < 3 ? xyz[c] : std::max(surface.maxs[c], xyz[c]);
					}
					surface.triangles.insert(surface.triangles.end(), xyz, xyz + 3);
				}

				template <typename F>
				void for_each_patch(const triangle& t, const double area, const bo3_light& light, const double reach, const F& visit)
				{
					const auto center = add({}, add(add(t[0], t[1]), t[2]), 1.0 / 3.0);
					const auto radius = std::max({ length(sub(t[0], center)), length(sub(t[1], center)), length(sub(t[2], center)) });
					if (length(sub(center, light.origin)) > reach + radius)
					{
						return;
					}
					if (radius <= std::max(0.8, 0.12 * (distance_to_emitters(light, center) - radius)))
					{
						visit(center, area);
						return;
					}
					const auto ab = add({}, add(t[0], t[1]), 0.5), bc = add({}, add(t[1], t[2]), 0.5), ca = add({}, add(t[2], t[0]), 0.5);
					for_each_patch(triangle{ t[0], ab, ca }, area * 0.25, light, reach, visit);
					for_each_patch(triangle{ ab, t[1], bc }, area * 0.25, light, reach, visit);
					for_each_patch(triangle{ ca, bc, t[2] }, area * 0.25, light, reach, visit);
					for_each_patch(triangle{ ab, bc, ca }, area * 0.25, light, reach, visit);
				}

				std::uint64_t mix(std::uint64_t value) // splitmix64
				{
					value += 0x9E3779B97F4A7C15ull;
					value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
					value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
					return value ^ (value >> 31);
				}

				vec3 random_point_in(const bo3_light& light, std::mt19937& random)
				{
					const auto cut_off = static_cast<double>(light.config->cut_off);
					const auto unit = [](std::mt19937& generator) { return generator() / static_cast<double>(std::mt19937::max()) * 2.0 - 1.0; }; // the same on every compiler
					if (!light.spot)
					{
						vec3 offset{};
						do
						{
							offset = { unit(random), unit(random), unit(random) };
						}
						while (length(offset) > 1.0);
						return add(light.origin, offset, cut_off);
					}

					const auto& m = light.config->nonSunShadowTransform;
					const auto furthest = cut_off + light.ortho;
					const auto nearest = light.ortho / furthest;
					const auto depth = furthest * std::cbrt(std::lerp(nearest * nearest * nearest, 1.0, unit(random) * 0.5 + 0.5));
					auto p = add(light.apex, light.axis, depth);
					for (auto c = 0; c < 2; c++)
					{
						p = add(p, normalized({ m[0][c], m[1][c], m[2][c] }), depth * light.slope[c] * light.outer[c] * unit(random));
					}
					return p;
				}

				lit_region measure(const bo3_light& light, const std::vector<sample>& samples)
				{
					lit_region lit{};
					for (const auto& s : samples)
					{
						lit.threshold = std::max(lit.threshold, s.target * 0.05);
					}
					auto total = 0.0;
					for (const auto& s : samples)
					{
						const auto weight = s.area * s.target;
						total += weight;
						lit.depth += weight * depth_of(light, s.position);
						if (s.target > lit.threshold)
						{
							lit.area += s.area;
							lit.level += weight;
						}
					}
					if (lit.area > 0.0)
					{
						lit.level /= lit.area;
						lit.depth /= total;
					}
					return lit;
				}

				std::vector<emitter_offset> emitter_offsets(const bo3_light& light, const std::vector<sample>& samples)
				{
					std::vector<emitter_offset> out{ {} };
					const auto cut_on = static_cast<double>(light.config->cut_on);
					const auto cut_off = static_cast<double>(light.config->cut_off);
					const auto furthest = furthest_offset(light);
					if (light.spot)
					{
						for (const auto distance : { cut_on * 0.25, cut_on * 0.5, cut_on * 0.75, cut_on * 0.9, cut_on, furthest })
						{
							if (distance <= furthest && distance < cut_off - 1.0 && furthest > 0.0)
							{
								out.push_back({ light.axis, distance });
							}
						}
						return out;
					}

					vec3 away{};
					const auto full_distance = static_cast<double>(light.config->dAttenuation);
					for (const auto& s : samples)
					{
						const auto to_light = sub(light.origin, s.position);
						const auto distance = std::max(length(to_light), 1e-6);
						if (distance < cut_off * 0.5)
						{
							const auto facing = std::max(dot(s.normal, to_light) / distance, 0.0);
							away = add(away, s.normal, s.area * std::min(facing * full_distance * full_distance / (distance * distance), 1.0));
						}
					}
					for (const auto distance : { 4.0, 8.0, 16.0 })
					{
						if (distance <= furthest && length(away) > 0.0)
						{
							out.push_back({ normalized(away), distance });
						}
					}
					return out;
				}

				std::vector<iw7_light> candidates(const bo3_light& light, const vec3& origin, const double shift, const lit_region& lit,
					const std::vector<sample>& samples)
				{
					const auto& config = *light.config;
					const auto reach = std::max(config.cut_off - shift, 1.0);
					iw7_light base{};
					base.origin = origin;
					base.radius = config.cut_off;
					base.tube = !light.spot && shift <= 0.0 && length(light.half_tube) > 0.01;

					std::vector<iw7_light> shapes;
					if (light.spot)
					{
						std::vector<double> distances;
						for (const auto& s : samples)
						{
							if (s.target > lit.threshold)
							{
								distances.push_back(length(sub(s.position, origin)));
							}
						}
						const auto last = distances.begin() + static_cast<std::ptrdiff_t>(distances.size() * 98 / 100);
						std::ranges::nth_element(distances, last);

						const auto outer = std::max(equal_area_slope(light, light.outer), 1e-6);
						const auto softness = equal_area_slope(light, light.inner) / outer;
						const auto tangent = outer * (lit.depth + light.ortho) / std::max(lit.depth - shift, 1.0);
						std::vector widths{ 0.8, 1.0, 1.25 };
						std::vector inners{ softness, 0.7 };
						if (light.cookie)
						{
							widths.insert(widths.end(), { 0.35, 0.5, 0.65 });
							inners.push_back(0.2);
						}
						for (const auto width : widths)
						{
							for (const auto inner : inners)
							{
								base.cos_outer = std::clamp(cos_of_tan(tangent * width), light.widest_cone, 0.997);
								base.cos_inner = std::clamp(cos_of_tan(tangent * width * inner), base.cos_outer + 0.002, 0.9999);
								for (const auto radius : { reach, reach / std::max(base.cos_outer, 0.5), *last / 0.8 })
								{
									base.radius = radius;
									shapes.push_back(base);
								}
							}
						}
					}
					else
					{
						shapes.push_back(base);
					}

					std::vector<iw7_light> out;
					const auto far_fade = (1.0 - std::clamp(static_cast<double>(config.far_edge), 0.0, 0.999)) * (config.cut_off - config.cut_on);
					for (auto shape : shapes)
					{
						for (const auto bulb_radius : { 1.0, 2.0, 4.0, 8.0, 12.0, 16.0, 24.0, 32.0, 48.0, 64.0 })
						{
							if (bulb_radius > 12.0 && bulb_radius * 2.0 < shape.radius) // visible highlight disc
							{
								continue;
							}
							shape.bulb_radius = bulb_radius;
							shape.falloff = 0.2;
							out.push_back(shape);
							if (far_fade > 0.2 * shape.radius)
							{
								shape.falloff = std::min(far_fade / shape.radius, 1.0);
								out.push_back(shape);
							}
						}
					}
					return out;
				}

				std::pair<double, double> best_power(const std::vector<sample>& samples, const std::vector<double>& unit, const double ambient)
				{
					auto received = 0.0, wanted = 0.0;
					for (auto i = 0u; i < samples.size(); i++)
					{
						if (samples[i].target > 0.0)
						{
							received += samples[i].area * unit[i];
							wanted += samples[i].area * samples[i].target;
						}
					}
					if (!(received > 0.0))
					{
						return { 0.0, std::numeric_limits<double>::max() };
					}

					auto power = wanted / received;
					auto low = 0.0, high = std::numeric_limits<double>::max();
					for (auto step = 0; step < 12; step++)
					{
						auto slope = 0.0, curvature = 0.0;
						for (auto i = 0u; i < samples.size(); i++)
						{
							if (unit[i] > 0.0)
							{
								const auto gain = unit[i] / (ambient + samples[i].target);
								const auto inverse = (ambient + samples[i].target) / (ambient + power * unit[i]);
								slope += samples[i].area * gain * (1.0 - inverse * inverse);
								curvature += samples[i].area * gain * gain * 2.0 * inverse * inverse * inverse;
							}
						}
						(slope > 0.0 ? high : low) = power;
						auto next = power - slope / curvature;
						if (!(next > low && next < high))
						{
							next = slope > 0.0 ? std::sqrt(std::max(low, power * 1e-3) * power) : std::min(power * 4.0, std::sqrt(power) * std::sqrt(high));
						}
						const auto settled = std::abs(next - power) < 0.005 * power;
						power = next;
						if (settled)
						{
							break;
						}
					}

					auto cost = 0.0;
					for (auto i = 0u; i < samples.size(); i++)
					{
						const auto ratio = (ambient + power * unit[i]) / (ambient + samples[i].target);
						cost += samples[i].area * (ratio + 1.0 / ratio - 2.0); // convex in the power
					}
					return { power, cost };
				}

				iw7_light unlit_light(const bo3_light& light)
				{
					const auto cut_off = std::max(static_cast<double>(light.config->cut_off), 1.0);
					const auto full_distance = std::max(static_cast<double>(light.config->dAttenuation), 1.0);
					iw7_light out{};
					out.origin = light.origin;
					out.radius = cut_off;
					out.power = full_distance * full_distance;
					if (light.spot)
					{
						const auto widen = (cut_off + light.ortho) / cut_off;
						out.cos_outer = std::clamp(cos_of_tan(equal_area_slope(light, light.outer) * widen), light.widest_cone, 0.997);
						out.cos_inner = std::clamp(cos_of_tan(equal_area_slope(light, light.inner) * widen), out.cos_outer + 0.002, 0.9999);
						out.radius = cut_off / std::max(out.cos_outer, 0.5);
					}
					return out;
				}
			}

			double cookie_level(const GfxConfig_Light& config, const light_cookies::slice& cookie, const double x, const double y) // 0x141C4BB20
			{
				const auto along_u = config.cookieScale[0] * x, along_v = config.cookieScale[1] * y;
				const auto cos_angle = std::cos(config.cookieAngle), sin_angle = std::sin(config.cookieAngle);
				const auto u = 0.5 * (along_u * cos_angle + along_v * sin_angle) + 0.5 + config.cookieOffset[0];
				const auto v = 0.5 * (along_u * sin_angle - along_v * cos_angle) + 0.5 + config.cookieOffset[1];
				return light_cookies::luminance_at(cookie, u, v);
			}

			double level_in_air(const GfxConfig_Light& config, const vec3& p, const light_cookies::slice* cookie)
			{
				auto light = make_light(config);
				light.cookie = cookie;
				const auto to_light = sub(light.spot ? light.apex : nearest_on_tube(light, p), p);
				return bo3_level(light, p, normalized(to_light), false);
			}

			double level_behind(const GfxConfig_Light& config, const vec3& p, const vec3& normal, const world_lightmap::sun_blockers& blockers)
			{
				const auto light = make_light(config);
				const auto level = bo3_level(light, p, add({}, normal, -1.0), false);
				sample s{};
				s.position = p;
				s.normal = normal;
				return level > 0.0 && casts_shadows(config) && shadowed(blockers, light, light.apex, near_plane_of(light), s) ? 0.0 : level;
			}

			void sample_pool::add(const sample& s, const std::uint64_t key)
			{
				this->area += s.area;
				if (this->samples.size() == pool_size)
				{
					if (key >= this->samples.front().first)
					{
						return;
					}

					std::ranges::pop_heap(this->samples, {}, &std::pair<std::uint64_t, sample>::first);
					this->samples.pop_back();
				}

				this->samples.emplace_back(key, s);
				std::ranges::push_heap(this->samples, {}, &std::pair<std::uint64_t, sample>::first);
			}

			std::vector<sample> sample_pool::take()
			{
				std::ranges::sort_heap(this->samples, {}, &std::pair<std::uint64_t, sample>::first);
				auto kept = 0.0;
				std::vector<sample> result;
				for (const auto& [key, s] : this->samples)
				{
					kept += s.area;
					result.push_back(s);
				}

				for (auto& s : result)
				{
					s.area *= this->area / kept;
				}

				return result;
			}

			fitter::fitter(const GfxWorld* world, const std::vector<const GfxConfig_Light*>& lights)
			{
				if (!world || lights.empty())
				{
					return;
				}
				blockers_.emplace(world);

				std::vector<bo3_light> sources;
				for (const auto* light : lights)
				{
					sources.push_back(make_light(*light));
				}
				const auto in_reach = [&](const float* mins, const float* maxs)
				{
					return std::ranges::any_of(sources, [&](const bo3_light& light)
					{
						return near_sphere(mins, maxs, light.origin, reach_of(light));
					});
				};

				for (auto i = 0u; i < world->dpvs.staticSurfaceCount; i++)
				{
					const auto& surface = world->dpvs.surfaces[i];
					if (!world_material::receives_light(surface.material))
					{
						continue;
					}
					receiver r{};
					const auto first = static_cast<unsigned int>(surface.tris.vertexDataOffset0) / 12u;
					const auto* indices = world->draw.indices + surface.tris.baseIndex;
					for (auto k = 0u; k < surface.tris.triCount * 3u; k++)
					{
						add_corner(r, reinterpret_cast<const float*>(world->draw.vd0.data + (first + indices[k]) * 12u));
					}
					if (in_reach(r.mins, r.maxs))
					{
						receivers_.push_back(std::move(r));
					}
				}

				std::vector<const GfxStaticModelDrawInst*> placed;
				std::unordered_map<const Material*, bool> two_sided;
				for (auto i = 0u; i < world->dpvs.smodelCount; i++)
				{
					const auto& inst = world->dpvs.smodelDrawInsts[i];
					if (!inst.model || inst.hidden || !in_reach(inst.mins, inst.maxs))
					{
						continue;
					}
					const auto meshes = xmodel::lod_meshes(inst.model);
					if (meshes.empty())
					{
						continue;
					}
					placed.push_back(&inst);
					for (const auto* material : meshes.front().second)
					{
						if (!two_sided.contains(material) && world_material::receives_light(material))
						{
							two_sided.emplace(material, false);
						}
					}
				}

				std::vector<std::pair<const Material* const, bool>*> materials;
				for (auto& entry : two_sided)
				{
					materials.push_back(&entry);
				}
				parallel_for(static_cast<std::uint32_t>(materials.size()), [&](const std::uint32_t i, std::uint32_t)
				{
					materials[i]->second = world_material::bake::writes_backlit(materials[i]->first);
				});

				std::vector<std::vector<receiver>> model_surfaces(placed.size());
				parallel_for(static_cast<std::uint32_t>(placed.size()), [&](const std::uint32_t i, std::uint32_t)
				{
					const auto& placement = placed[i]->placement;
					const auto meshes = xmodel::lod_meshes(placed[i]->model);
					const auto& [mesh, surface_materials] = meshes.front();
					for (auto s = 0u; s < surface_materials.size(); s++)
					{
						const auto material = two_sided.find(surface_materials[s]);
						std::vector<zonetool::iw7::GfxWorldVertex> verts;
						std::vector<unsigned short> indices;
						if (material == two_sided.end() || !xmodel_mesh::append_placed_world(mesh, s, 0, mesh->surfs[s].triCount, placement.origin,
							placement.axis, placement.scale, verts, indices, 0xFFFF))
						{
							continue;
						}
						receiver r{};
						r.two_sided = material->second;
						for (const auto index : indices)
						{
							add_corner(r, verts[index].xyz);
						}
						model_surfaces[i].push_back(std::move(r));
					}
				});
				for (auto& surfaces : model_surfaces)
				{
					std::ranges::move(surfaces, std::back_inserter(receivers_));
				}
			}

			std::vector<sample> fitter::sample_surfaces(const bo3_light& light, const double brightness) const
			{
				const auto reach = reach_of(light);
				sample_pool lit, dark;
				for (auto index = std::uint64_t{}; index < receivers_.size(); index++)
				{
					const auto& surface = receivers_[index];
					if (!near_sphere(surface.mins, surface.maxs, light.origin, reach))
					{
						continue;
					}
					for (auto i = 0u; i < surface.triangles.size(); i += 9)
					{
						triangle corners{};
						for (auto k = 0u; k < 9; k++)
						{
							corners[k / 3][k % 3] = surface.triangles[i + k];
						}
						const auto back = cross(sub(corners[1], corners[0]), sub(corners[2], corners[0]));
						const auto size = length(back);
						if (size < 1e-7)
						{
							continue;
						}
						sample s{};
						s.normal = add({}, back, -1.0 / size);
						s.two_sided = surface.two_sided;
						auto patch = mix(mix(index) + i);
						for_each_patch(corners, size * 0.5, light, reach, [&](const vec3& center, const double area)
						{
							patch = mix(patch);
							const auto level = bo3_level(light, center, s.normal, s.two_sided);
							s.position = center;
							s.area = area;
							s.target = level * brightness;
							if (level > 0.01)
							{
								lit.add(s, patch);
							}
							else if (level > 0.0 || !light.spot || in_widest_cone(light, center))
							{
								dark.add(s, patch);
							}
						});
					}
				}
				auto samples = lit.take();
				std::ranges::copy(dark.take(), std::back_inserter(samples));
				this->apply_shadows(light, samples);
				return samples;
			}

			std::vector<sample> fitter::sample_air(const bo3_light& light, const double brightness, const double total_area) const
			{
				std::mt19937 random(1);
				std::vector<sample> samples(2000);
				for (auto& s : samples)
				{
					s.in_air = true;
					s.position = random_point_in(light, random);
					s.normal = normalized(sub(light.spot ? light.apex : nearest_on_tube(light, s.position), s.position));
					s.target = bo3_level(light, s.position, s.normal, false) * brightness;
				}
				this->apply_shadows(light, samples);
				std::erase_if(samples, [](const sample& s) { return !(s.target > 0.0); });
				for (auto& s : samples)
				{
					s.area = total_area / static_cast<double>(samples.size());
				}
				return samples;
			}

			void fitter::apply_shadows(const bo3_light& light, std::vector<sample>& samples) const
			{
				if (!casts_shadows(*light.config))
				{
					return;
				}
				const auto near_plane = near_plane_of(light);
				for (auto& s : samples)
				{
					if (s.target > 0.0 && shadowed(*blockers_, light, light.apex, near_plane, s))
					{
						s.target = 0.0;
					}
				}
			}

			std::vector<sample_view> fitter::view_samples(const bo3_light& light, const vec3& origin, const bool casts_shadow,
				const double near_plane, const std::vector<sample>& samples) const
			{
				std::vector<sample_view> views(samples.size());
				for (auto i = 0u; i < samples.size(); i++)
				{
					const auto& s = samples[i];
					auto& view = views[i];
					const auto to_light = sub(origin == light.origin ? nearest_on_tube(light, s.position) : origin, s.position);
					view.distance = std::max(length(to_light), 1e-6);
					view.facing = s.in_air ? 1.0 : dot(s.normal, to_light) / view.distance;
					view.cone_cos = light.spot ? -dot(to_light, light.axis) / view.distance : 1.0;
					view.visible = !casts_shadow || view.cone_cos <= light.widest_cone || !shadowed(*blockers_, light, origin, near_plane, s);
				}
				return views;
			}

			iw7_light fitter::fit(const GfxConfig_Light& config, const light_cookies::slice* cookie, const double brightness, const bool casts_shadow) const
			{
				auto light = make_light(config);
				light.cookie = cookie;
				light.widest_cone = casts_shadow ? 0.25 : 0.03;
				auto best = unlit_light(light);
				const auto surfaces = this->sample_surfaces(light, brightness);
				const auto lit = measure(light, surfaces);
				if (!(lit.threshold > 1e-4))
				{
					return best;
				}

				auto samples = this->sample_air(light, brightness, lit.area * 0.1);
				samples.insert(samples.end(), surfaces.begin(), surfaces.end());

				auto best_score = std::numeric_limits<double>::max();
				std::vector<double> unit(samples.size());
				for (const auto& offset : emitter_offsets(light, surfaces))
				{
					const auto origin = add(light.origin, offset.direction, offset.distance);
					const auto views = this->view_samples(light, origin, casts_shadow, 8.0, samples); // shadow map near plane
					for (auto& candidate : candidates(light, origin, offset.distance, lit, surfaces))
					{
						for (auto i = 0u; i < samples.size(); i++)
						{
							unit[i] = views[i].visible ? iw7_level(candidate, views[i], samples[i].two_sided) : 0.0;
						}
						const auto [power, cost] = best_power(samples, unit, std::min(lit.level, 1.0));
						const auto score = cost * (1.0 + (offset.distance > 0.0 ? 0.02 : 0.0) + (candidate.bulb_radius > 1.0 ? 0.01 : 0.0));
						if (score < best_score)
						{
							best_score = score;
							best = candidate;
							best.power = power / brightness;
							best.error = cost / lit.area;
						}
					}
				}
				return best;
			}

			light_receivers fitter::find_receivers(const GfxConfig_Light& config, const light_cookies::slice* cookie, const double brightness) const
			{
				auto light = make_light(config);
				light.cookie = cookie;
				light_receivers result{};
				result.origin = light.origin;
				result.ortho = light.ortho;
				if (light.spot)
				{
					result.outer_tangent = std::max(equal_area_slope(light, light.outer), 1e-6);
					result.inner_tangent = equal_area_slope(light, light.inner);
				}
				const auto surfaces = this->sample_surfaces(light, brightness);
				result.lit = measure(light, surfaces);
				if (!(result.lit.threshold > 1e-4))
				{
					result.lit = {};
					return result;
				}
				result.offsets = emitter_offsets(light, surfaces);
				result.samples = this->sample_air(light, brightness, result.lit.area * 0.1);
				result.samples.insert(result.samples.end(), surfaces.begin(), surfaces.end());
				return result;
			}

			std::vector<sample_view> fitter::view_receivers(const GfxConfig_Light& config, const light_receivers& receivers, const vec3& origin,
				const bool casts_shadow, const double near_plane) const
			{
				return this->view_samples(make_light(config), origin, casts_shadow, near_plane, receivers.samples);
			}

			double fitter::open_share(const vec3& from, const vec3& to) const
			{
				const auto crossing = blockers_ ? blockers_->last_crossing(to.data(), from.data()) : -1.0;
				return crossing < 0.0 ? 1.0 : 1.0 - crossing;
			}
		}
	}
}
