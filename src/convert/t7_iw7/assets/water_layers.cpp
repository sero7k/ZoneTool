#include <std_include.hpp>
#include "../include.hpp"

#include "water_layers.hpp"

#include "world_material.hpp"
#include "world_material_bake.hpp"
#include "xmodel.hpp"
#include "xmodel_mesh.hpp"

#include "../parallel.hpp"
#include "../triangle_bvh.hpp"

#include <array>

namespace zonetool::t7
{
	namespace converter::iw7::water_layers
	{
		namespace
		{
			using vec2 = std::array<float, 2>;
			using vec3 = std::array<float, 3>;

			constexpr auto max_depth = 512.0f;
			constexpr auto foam_steps = 64u;

			std::map<std::string, std::vector<std::unique_ptr<layer_material>>> layer_materials;
			std::unordered_map<const Material*, const layer_material*> layer_by_material;

			float component(const unsigned int packed, const int k)
			{
				return static_cast<float>((packed >> (10 * k)) & 1023) / 1023.0f * 2.0f - 1.0f;
			}

			vec3 unpack(const zonetool::iw7::PackedUnitVec& v)
			{
				vec3 out = { component(v.packed, 0), component(v.packed, 1), component(v.packed, 2) };
				const auto length = std::sqrt(out[0] * out[0] + out[1] * out[1] + out[2] * out[2]);
				for (auto& c : out)
				{
					c /= std::max(length, 1e-6f);
				}
				return out;
			}

			unsigned int halfway(const unsigned int a, const unsigned int b)
			{
				auto out = a & 0xC0000000u;
				for (auto k = 0; k < 3; k++)
				{
					out |= ((((a >> (10 * k)) & 1023) + ((b >> (10 * k)) & 1023) + 1) / 2) << (10 * k);
				}
				return out;
			}

			zonetool::iw7::GfxWorldVertex halfway(const zonetool::iw7::GfxWorldVertex& a, const zonetool::iw7::GfxWorldVertex& b)
			{
				auto out = a;
				for (auto k = 0; k < 3; k++)
				{
					out.xyz[k] = (a.xyz[k] + b.xyz[k]) * 0.5f;
				}
				for (auto k = 0; k < 2; k++)
				{
					out.texCoord[k] = (a.texCoord[k] + b.texCoord[k]) * 0.5f;
				}
				out.normal.packed = halfway(a.normal.packed, b.normal.packed);
				out.tangent.packed = halfway(a.tangent.packed, b.tangent.packed);
				return out;
			}

			float distance(const zonetool::iw7::GfxWorldVertex& a, const zonetool::iw7::GfxWorldVertex& b)
			{
				return std::hypot(a.xyz[0] - b.xyz[0], a.xyz[1] - b.xyz[1], a.xyz[2] - b.xyz[2]);
			}

			template <typename F>
			void for_each_triangle(const surface& s, F&& fn) // area, units per u, units per v
			{
				for (auto t = 0u; t + 2 < s.indices.size(); t += 3)
				{
					const auto& a = s.verts[s.indices[t]];
					const auto& b = s.verts[s.indices[t + 1]];
					const auto& c = s.verts[s.indices[t + 2]];
					vec3 p[2], normal, along[2];
					vec2 uv[2];
					for (auto k = 0; k < 3; k++)
					{
						p[0][k] = b.xyz[k] - a.xyz[k];
						p[1][k] = c.xyz[k] - a.xyz[k];
					}
					for (auto k = 0; k < 2; k++)
					{
						uv[0][k] = b.texCoord[k] - a.texCoord[k];
						uv[1][k] = c.texCoord[k] - a.texCoord[k];
					}
					const auto det = uv[0][0] * uv[1][1] - uv[0][1] * uv[1][0];
					for (auto k = 0; k < 3; k++)
					{
						normal[k] = p[0][(k + 1) % 3] * p[1][(k + 2) % 3] - p[0][(k + 2) % 3] * p[1][(k + 1) % 3];
						along[0][k] = det != 0.0f ? (p[0][k] * uv[1][1] - p[1][k] * uv[0][1]) / det : 0.0f;
						along[1][k] = det != 0.0f ? (p[1][k] * uv[0][0] - p[0][k] * uv[1][0]) / det : 0.0f;
					}
					fn(std::hypot(normal[0], normal[1], normal[2]) * 0.5f, std::hypot(along[0][0], along[0][1], along[0][2]),
						std::hypot(along[1][0], along[1][1], along[1][2]));
				}
			}

			void split_long_edges(surface& s)
			{
				auto area = 0.0f;
				for_each_triangle(s, [&](const float triangle, float, float) { area += triangle; });
				const auto longest = std::max(24.0f, std::sqrt(area / 1000.0f));

				std::map<std::pair<unsigned short, unsigned short>, unsigned short> middles;
				std::vector<std::array<unsigned short, 3>> open;
				for (auto t = 0u; t + 2 < s.indices.size(); t += 3)
				{
					open.push_back({ s.indices[t], s.indices[t + 1], s.indices[t + 2] });
				}
				s.indices.clear();
				while (!open.empty())
				{
					const auto triangle = open.back();
					open.pop_back();
					auto length = 0.0f;
					auto edge = 0;
					for (auto e = 0; e < 3; e++)
					{
						const auto l = distance(s.verts[triangle[e]], s.verts[triangle[(e + 1) % 3]]);
						if (l > length)
						{
							length = l;
							edge = e;
						}
					}
					if (length <= longest)
					{
						s.indices.insert(s.indices.end(), triangle.begin(), triangle.end());
						continue;
					}
					const auto a = triangle[edge], b = triangle[(edge + 1) % 3], c = triangle[(edge + 2) % 3];
					const auto [middle, added] = middles.try_emplace({ std::min(a, b), std::max(a, b) }, static_cast<unsigned short>(s.verts.size()));
					if (added)
					{
						if (s.verts.size() >= 0xFFFF)
						{
							ZONETOOL_FATAL("water %s needs more than 65535 vertices", s.material->name);
						}
						s.verts.push_back(halfway(s.verts[a], s.verts[b]));
					}
					open.push_back({ a, middle->second, c });
					open.push_back({ middle->second, b, c });
				}
			}

			std::vector<float> solid_triangles(const GfxWorld* asset, const std::vector<surface>& waters)
			{
				struct bounds
				{
					vec3 mins = { FLT_MAX, FLT_MAX, FLT_MAX };
					vec3 maxs = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
				};
				std::vector<bounds> near_water;
				for (const auto& water : waters)
				{
					auto& b = near_water.emplace_back();
					for (const auto& v : water.verts)
					{
						for (auto k = 0; k < 3; k++)
						{
							b.mins[k] = std::min(b.mins[k], v.xyz[k] - max_depth);
							b.maxs[k] = std::max(b.maxs[k], v.xyz[k] + max_depth);
						}
					}
				}
				const auto is_near = [&](const float* mins, const float* maxs)
				{
					return std::ranges::any_of(near_water, [&](const bounds& b)
					{
						return mins[0] <= b.maxs[0] && mins[1] <= b.maxs[1] && mins[2] <= b.maxs[2]
							&& maxs[0] >= b.mins[0] && maxs[1] >= b.mins[1] && maxs[2] >= b.mins[2];
					});
				};

				std::vector<float> out;
				for (auto s = 0u; s < asset->dpvs.staticSurfaceCount; s++)
				{
					const auto& tris = asset->dpvs.surfaces[s].tris;
					if (is_near(tris.mins, tris.maxs) && world_material::receives_decals(asset->dpvs.surfaces[s].material))
					{
						const auto* positions = reinterpret_cast<const float*>(asset->draw.vd0.data + tris.vertexDataOffset0);
						const auto* indices = asset->draw.indices + tris.baseIndex;
						for (auto i = 0u; i < tris.triCount * 3u; i++)
						{
							out.insert(out.end(), positions + indices[i] * 3, positions + indices[i] * 3 + 3);
						}
					}
				}
				for (auto i = 0u; i < asset->dpvs.smodelCount; i++)
				{
					const auto& inst = asset->dpvs.smodelDrawInsts[i];
					if (!inst.model || inst.hidden || !is_near(inst.mins, inst.maxs))
					{
						continue;
					}
					const auto lods = xmodel::lod_meshes(inst.model);
					for (auto s = 0u; !lods.empty() && s < lods[0].second.size(); s++)
					{
						if (lods[0].second[s] && world_material::receives_decals(lods[0].second[s]))
						{
							const auto placed = xmodel_mesh::placed_triangles(lods[0].first, s, inst.placement.origin, inst.placement.axis,
								inst.placement.scale);
							out.insert(out.end(), placed.begin(), placed.end());
						}
					}
				}
				return out;
			}

			float depth_under(const triangle_bvh& solid, const std::vector<float>& triangles, const zonetool::iw7::GfxWorldVertex& v)
			{
				const auto normal = unpack(v.normal);
				double from[3], to[3];
				for (auto k = 0; k < 3; k++)
				{
					from[k] = v.xyz[k] + normal[k] * 0.25;
					to[k] = v.xyz[k] - normal[k] * max_depth;
				}
				auto depth = FLT_MAX;
				solid.blocked(from, to, 0.0, 1.0, [&](const std::uint32_t triangle, const double tu, const double tv)
				{
					const auto* t = &triangles[static_cast<std::size_t>(triangle) * 9];
					auto d = 0.0;
					for (auto k = 0; k < 3; k++)
					{
						d += (v.xyz[k] - ((1.0 - tu - tv) * t[k] + tu * t[3 + k] + tv * t[6 + k])) * normal[k];
					}
					depth = std::min(depth, static_cast<float>(std::max(d, 0.0)));
					return false;
				});
				return depth;
			}

			std::vector<float> measure_depths(const triangle_bvh& solid, const std::vector<float>& triangles, const surface& s)
			{
				std::vector<vec2> sums(s.verts.size()); // log2(2 * depth + 1), samples
				for (auto i = 0u; i < s.indices.size(); i++)
				{
					const auto first = i - i % 3;
					const auto& b = s.verts[s.indices[first + (i + 1) % 3]];
					const auto& c = s.verts[s.indices[first + (i + 2) % 3]];
					auto beside = s.verts[s.indices[i]];
					for (auto k = 0; k < 3; k++)
					{
						beside.xyz[k] = (beside.xyz[k] * 4.0f + b.xyz[k] + c.xyz[k]) / 6.0f;
					}
					if (const auto depth = depth_under(solid, triangles, beside); depth <= max_depth)
					{
						sums[s.indices[i]][0] += std::log2(2.0f * depth + 1.0f);
						sums[s.indices[i]][1] += 1.0f;
					}
				}
				for (auto changed = true; changed;) // no floor: hidden, takes the depth of its neighbours
				{
					changed = false;
					const auto known = sums;
					for (auto i = 0u; i < s.indices.size(); i++)
					{
						const auto to = s.indices[i];
						for (const auto step : { 1u, 2u })
						{
							const auto& from = known[s.indices[i - i % 3 + (i + step) % 3]];
							if (known[to][1] == 0.0f && from[1] != 0.0f)
							{
								sums[to][0] += from[0];
								sums[to][1] += from[1];
								changed = true;
							}
						}
					}
				}
				std::vector<float> depths;
				for (const auto& [sum, samples] : sums)
				{
					depths.push_back(samples != 0.0f ? (std::exp2(sum / samples) - 1.0f) * 0.5f : max_depth);
				}
				return depths;
			}

			std::array<std::uint8_t, 4> water_colour(const world_material::bake::water_globals& g, const float depth)
			{
				auto through = 0.0f;
				vec3 added{};
				const auto count = static_cast<float>(g.view_colour.size());
				for (auto i = 0u; i < g.view_colour.size(); i++) // N.V
				{
					const auto& colour = g.view_colour[i];
					const auto seen_depth = depth * count / (static_cast<float>(i) + 0.5f);
					float ramp[4];
					g.depth_ramp->sample(std::min(std::log2(2.0f * seen_depth + 1.0f) / 12.0f, 1.0f), 0.0f, 0.0f, 0, 0, ramp);
					const auto alpha = std::clamp(colour[3] * ramp[3], 0.0f, 1.0f);
					const auto tint = 0.2126f * ramp[0] + 0.7152f * ramp[1] + 0.0722f * ramp[2];
					through += (1.0f - g.opacity + g.opacity * tint * (1.0f - alpha)) / count;
					for (auto c = 0; c < 3; c++)
					{
						added[c] += g.opacity * alpha * colour[c] / count;
					}
				}
				const auto alpha = std::clamp(1.0f - through, 1.0f / 255.0f, 1.0f);
				std::array<std::uint8_t, 4> out{};
				for (auto c = 0; c < 3; c++)
				{
					out[c] = static_cast<std::uint8_t>(std::lround(std::pow(std::min(added[c] / alpha, 1.0f), 1.0f / 2.2f) * 255.0f));
				}
				out[3] = static_cast<std::uint8_t>(std::lround(alpha * 255.0f));
				return out;
			}

			layer_material& make_layer(const Material* source, const layer kind, const char* suffix)
			{
				const std::string name = source->name;
				auto& layers = layer_materials[name];
				for (const auto& known : layers)
				{
					if (known->kind == kind)
					{
						return *known;
					}
				}
				auto& made = *layers.emplace_back(std::make_unique<layer_material>());
				made.kind = kind;
				made.source = source;
				made.name = "wc/" + name.substr(name.find('/') + 1) + suffix;
				made.material = *source;
				made.material.name = made.name.data();
				layer_by_material[&made.material] = &made;
				return made;
			}

			float tile_period(const std::array<float, 4>& tiling)
			{
				std::pair best = { FLT_MAX, FLT_MAX };
				for (const auto base : tiling)
				{
					for (auto n = 1; n <= 64; n++)
					{
						const auto period = static_cast<float>(n) / base;
						auto error = 0.101f;
						for (const auto t : tiling)
						{
							error = std::max(error, std::fabs(std::round(t * period) / (t * period) - 1.0f));
						}
						best = std::min(best, { error, period });
					}
				}
				return best.second;
			}

			void place_foam_image(foam_look& look, const world_material::bake::water_globals& g, const std::vector<surface*>& surfaces)
			{
				vec2 low = { FLT_MAX, FLT_MAX }, high = { -FLT_MAX, -FLT_MAX };
				vec2 units{}, speed{};
				auto area = 0.0f;
				for (const auto* s : surfaces)
				{
					for (const auto& v : s->verts)
					{
						for (auto axis = 0; axis < 2; axis++)
						{
							low[axis] = std::min(low[axis], v.texCoord[axis]);
							high[axis] = std::max(high[axis], v.texCoord[axis]);
						}
					}
					for_each_triangle(*s, [&](const float triangle, const float along_u, const float along_v)
					{
						area += triangle;
						units[0] += triangle * along_u;
						units[1] += triangle * along_v;
					});
				}
				for (auto axis = 0; axis < 2; axis++)
				{
					units[axis] /= area;
					for (auto i = 0; i < 4; i++)
					{
						speed[axis] += g.foam_speed[i][axis] / g.foam_tiling[i][axis] * 0.25f;
					}
				}

				look.texture = g.foam;
				look.scale = g.foam_scale;
				for (auto axis = 0; axis < 2; axis++)
				{
					const std::array<float, 4> tiling = { g.foam_tiling[0][axis], g.foam_tiling[1][axis], g.foam_tiling[2][axis], g.foam_tiling[3][axis] };
					const auto still = std::fabs(speed[axis] * units[axis]) < 0.1f * std::fabs(speed[1 - axis] * units[1 - axis]);
					const auto range = (high[axis] - low[axis]) * 1.02f;
					const auto tile = tile_period(tiling);
					const auto fits = still && range < tile;
					look.period[axis] = fits ? range : tile;
					look.origin[axis] = fits ? low[axis] - range * 0.01f : 0.0f;
					look.scroll[axis] = still ? 0.0f : speed[axis] / look.period[axis];
					for (auto i = 0; i < 4; i++)
					{
						look.repeats[i][axis] = fits ? tiling[i] * range : std::round(tiling[i] * tile);
					}
					const auto& image = look.texture->image();
					const auto density = std::min(static_cast<float>(axis ? image.height : image.width) * std::ranges::max(tiling) / units[axis], 8.0f);
					look.size[axis] = 1u << std::clamp(std::lround(std::log2(look.period[axis] * units[axis] * density)), 6l, 12l);
				}
			}

			float reveal(const float value, const float alpha, const float softness)
			{
				const auto low = std::clamp(1.0f - alpha - softness * std::sqrt(alpha), 0.0f, 1.0f);
				const auto high = std::clamp(1.0f - alpha + softness * std::sqrt(1.0f - alpha), 0.0f, 1.0f);
				return std::clamp((value - low) / std::max(high - low, 1e-5f), 0.0f, 1.0f);
			}

			using foam_samples = std::array<float, foam_steps>;
			using foam_curves = std::array<foam_samples, 256>;

			foam_samples sample_foam(const foam_look& look)
			{
				constexpr auto per_step = 64u;
				std::vector<float> values(foam_steps * per_step);
				for (auto i = 0u; i < values.size(); i++)
				{
					const auto u = std::fmod(static_cast<double>(i) * 0.7548776662466927, 1.0);
					const auto v = std::fmod(static_cast<double>(i) * 0.5698402909980532, 1.0);
					values[i] = look.amount(static_cast<float>(u), static_cast<float>(v), 1.0f / static_cast<float>(look.size[0]),
						1.0f / static_cast<float>(look.size[1]));
				}
				std::ranges::sort(values);
				foam_samples out{};
				for (auto i = 0u; i < values.size(); i++)
				{
					out[i / per_step] += values[i] / per_step;
				}
				return out;
			}

			foam_curves make_curves(const foam_samples& samples, const foam_look& look)
			{
				foam_samples base, threshold;
				for (auto i = 0u; i < foam_steps; i++)
				{
					base[i] = look.base(samples[i]);
					threshold[i] = look.threshold(samples[i]);
				}
				foam_curves out{};
				for (auto a = 0u; a < out.size(); a++)
				{
					for (auto i = 0u; i < foam_steps; i++)
					{
						out[a][i] = base[i] * reveal(threshold[i], static_cast<float>(a) / 255.0f, look.softness);
					}
				}
				return out;
			}

			std::pair<std::uint8_t, float> closest_curve(const foam_curves& curves, const foam_samples& wanted)
			{
				constexpr auto mean_weight = 8.0f;
				std::pair<std::uint8_t, float> best{ std::uint8_t{ 0 }, FLT_MAX };
				for (auto a = 0u; a < curves.size(); a++)
				{
					auto error = 0.0f, sum = 0.0f;
					for (auto i = 0u; i < foam_steps; i++)
					{
						const auto d = curves[a][i] - wanted[i];
						error += d * d;
						sum += d;
					}
					error += mean_weight * sum * sum / foam_steps;
					if (error < best.second)
					{
						best = { static_cast<std::uint8_t>(a), error };
					}
				}
				return best;
			}

			std::vector<std::uint8_t> fit_foam(foam_look& look, const std::vector<foam_target>& targets)
			{
				const auto samples = sample_foam(look);
				const auto wanted = [&](const foam_target& target)
				{
					foam_samples out{};
					for (auto i = 0u; i < foam_steps; i++)
					{
						out[i] = target.cover * std::pow(samples[i], target.power);
					}
					return out;
				};

				std::vector<foam_samples> picked;
				const auto stride = std::max<std::size_t>(1, targets.size() / 128);
				for (std::size_t i = stride / 2; i < targets.size(); i += stride)
				{
					picked.push_back(wanted(targets[i]));
				}

				std::vector<std::pair<float, foam_look>> tries;
				for (const auto base : { 0.0f, 0.5f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f })
				{
					for (const auto power : { 1.0f, 2.0f, 3.0f, 5.0f, 8.0f, 12.0f, 32.0f })
					{
						for (const auto floor : { 0.0f, 0.2f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f })
						{
							for (const auto softness : { 0.2f, 0.3f, 0.5f, 0.7f, 1.0f })
							{
								auto& attempt = tries.emplace_back(0.0f, look).second;
								attempt.base_power = base;
								attempt.reveal_power = power;
								attempt.reveal_floor = floor;
								attempt.softness = softness;
							}
						}
					}
				}
				parallel_for(static_cast<std::uint32_t>(tries.size()), [&](const std::uint32_t i, std::uint32_t)
				{
					const auto curves = make_curves(samples, tries[i].second);
					for (const auto& curve : picked)
					{
						tries[i].first += closest_curve(curves, curve).second;
					}
				});
				look = std::ranges::min_element(tries, {}, &std::pair<float, foam_look>::first)->second;

				const auto curves = make_curves(samples, look);
				std::vector<std::uint8_t> out(targets.size());
				auto cover = 0.0f, wanted_cover = 0.0f, square = 0.0f;
				for (auto i = 0u; i < targets.size(); i++)
				{
					const auto curve = wanted(targets[i]);
					out[i] = closest_curve(curves, curve).first;
					for (auto k = 0u; k < foam_steps; k++)
					{
						const auto made = curves[out[i]][k];
						cover += made;
						wanted_cover += curve[k];
						square += (made - curve[k]) * (made - curve[k]);
					}
				}
				const auto count = static_cast<float>(targets.size() * foam_steps);
				ZONETOOL_INFO("water foam: %ux%u image over %.4g x %.4g, powers %.1f and %.1f over %.1f, softness %.1f, mean cover %.3f of %.3f, rms error %.3f",
					look.size[0], look.size[1], look.period[0], look.period[1], look.base_power, look.reveal_power, look.reveal_floor, look.softness,
					cover / count, wanted_cover / count, std::sqrt(square / count));
				return out;
			}

			float seen_cover(const float depth, const float feather) // mean of min(depth * feather / N.V, 1)
			{
				const auto near_cover = std::clamp(depth * feather, 0.0f, 1.0f);
				return near_cover > 0.0f ? near_cover * (1.0f - std::log(near_cover)) : 0.0f;
			}
		}

		float foam_look::amount(const float u, const float v, const float texel_u, const float texel_v) const
		{
			const auto& image = this->texture->image();
			auto sum = 0.0f;
			for (auto i = 0; i < 4; i++)
			{
				const auto footprint = std::max(this->repeats[i][0] * texel_u * static_cast<float>(image.width),
					this->repeats[i][1] * texel_v * static_cast<float>(image.height));
				float texel[4];
				this->texture->sample(u * this->repeats[i][0] + static_cast<float>(i) * 0.755f, v * this->repeats[i][1] + static_cast<float>(i) * 0.57f,
					std::log2(std::max(footprint, 1.0f)), 0, 0, texel);
				sum += texel[0];
			}
			return std::clamp(this->scale * sum, 0.0f, 1.0f);
		}

		float foam_look::base(const float amount) const
		{
			return std::pow(amount, this->base_power);
		}

		float foam_look::threshold(const float amount) const
		{
			return this->reveal_floor + (1.0f - this->reveal_floor) * std::pow(amount, this->reveal_power);
		}

		bool layered(const Material* material)
		{
			const auto bo3 = world_material::bake::bo3_template(material);
			return bo3.starts_with("lit_water_sim_flow") || bo3.starts_with("lit_transparent_water_flow");
		}

		layer layer_of(const Material* material)
		{
			const auto found = layer_by_material.find(material);
			if (found != layer_by_material.end())
			{
				return found->second->kind;
			}
			return layered(material) ? layer::hidden : layer::none;
		}

		const layer_material& material_of(const Material* material)
		{
			return *layer_by_material.at(material);
		}

		std::vector<surface> build(const GfxWorld* asset, std::vector<surface> sources)
		{
			layer_materials.clear();
			layer_by_material.clear();
			if (sources.empty())
			{
				return {};
			}

			for (auto& source : sources)
			{
				split_long_edges(source);
			}
			const auto triangles = solid_triangles(asset, sources);
			const triangle_bvh solid(triangles);

			std::map<std::string, std::vector<std::size_t>> by_material;
			for (auto i = 0u; i < sources.size(); i++)
			{
				by_material[sources[i].material->name].push_back(i);
			}

			std::vector<surface> out;
			for (const auto& [name, members] : by_material)
			{
				const auto g = world_material::bake::read_water_globals(sources[members[0]].material);
				const auto& water = make_layer(sources[members[0]].material, layer::water, "_surface");
				std::vector<surface> foams;
				std::vector<foam_target> targets;
				std::vector<float> all_depths;
				for (const auto i : members)
				{
					auto& s = sources[i];
					auto texels = 0.0f, area = 0.0f;
					const auto& flow = g.flow->image();
					for_each_triangle(s, [&](const float triangle, const float along_u, const float along_v)
					{
						area += triangle;
						texels += triangle * std::max(static_cast<float>(flow.width) / std::max(along_u, 1e-6f),
							static_cast<float>(flow.height) / std::max(along_v, 1e-6f));
					});
					const auto spacing = std::sqrt(2.0f * area / (static_cast<float>(s.indices.size()) / 3.0f));
					const auto flow_lod = std::log2(std::max(spacing * texels / area * 0.5f, 1.0f));

					auto& foam = foams.emplace_back(s);
					const auto depths = measure_depths(solid, triangles, s);
					all_depths.insert(all_depths.end(), depths.begin(), depths.end());
					for (auto v = 0u; v < s.verts.size(); v++)
					{
						auto& vertex = s.verts[v];
						const auto colour = water_colour(g, depths[v]);
						std::ranges::copy(colour, vertex.color.array);

						float texel[4];
						g.flow->sample(vertex.texCoord[0], vertex.texCoord[1], flow_lod, 0, 0, texel);
						targets.push_back({ std::max(g.foam_power[0] + g.foam_power[1] * texel[2], 0.0f), seen_cover(depths[v], g.foam_feather) });
						std::fill_n(foam.verts[v].color.array, 3, std::uint8_t{ 255 });
						if (!s.model)
						{
							std::copy_n(foam.verts[v].xyz, 2, foam.verts[v].texCoord);
						}
					}
					s.material = &water.material;
					out.push_back(std::move(s));
				}
				std::ranges::sort(all_depths);
				ZONETOOL_INFO("water %s: %zu surfaces, %zu vertices, depth %.1f / %.1f / %.1f", name.data(), members.size(), all_depths.size(),
					all_depths[all_depths.size() / 10], all_depths[all_depths.size() / 2], all_depths[all_depths.size() * 9 / 10]);
				if (!g.foam)
				{
					continue;
				}

				auto& material = make_layer(water.source, layer::foam, "_foam");
				std::vector<surface*> placed;
				for (auto& foam : foams)
				{
					foam.material = &material.material;
					placed.push_back(&foam);
				}
				place_foam_image(material.foam, g, placed);
				const auto alphas = fit_foam(material.foam, targets);
				auto next = alphas.begin();
				for (auto& foam : foams)
				{
					for (auto& v : foam.verts)
					{
						v.color.array[3] = *next++;
					}
					out.push_back(std::move(foam));
				}
			}
			return out;
		}
	}
}
