#include <std_include.hpp>
#include "../include.hpp"
#include "../map_common.hpp"

#include "exposure_zones.hpp"

#include <DirectXPackedVector.h>

namespace zonetool::t7
{
	namespace converter::iw7::exposure_zones
	{
		namespace
		{
			constexpr float cell_size[3] = { 64.0f, 64.0f, 48.0f };
			constexpr auto lowest_key = -7.5f; // tonemapMinExposureAdjust

			map_exposure built;
			constexpr auto level_stride = 100;
			std::vector<exposure_limits> limit_sets; // the first one is of the sun

			exposure_limits make_limits(const float compensation, const float low, const float high)
			{
				exposure_limits out;
				out.compensation = std::exp2(compensation);
				out.low = 0.18f * std::exp2(low - 3.0f);
				out.high = std::max(0.18f * std::exp2(high - 3.0f), out.low);
				return out;
			}

			void override_ev(const std::uint16_t packed, float& ev)
			{
				if (packed != 0xFFFF)
				{
					ev = static_cast<float>(packed) / 1024.0f - 32.0f;
				}
			}

			bool is_inside(const GfxWorld* world, const GfxExposureVolume& volume, const float point[3])
			{
				return std::ranges::all_of(std::span(world->exposureVolumePlanes + volume.planeStart, static_cast<std::size_t>(volume.planeCount)), [&](const auto& plane)
				{
					return plane[0] * point[0] + plane[1] * point[1] + plane[2] * point[2] + plane[3] <= 0.0f;
				});
			}

			exposure_limits read_limits(const GfxWorld* world, const float point[3]) // sub_141CF0B70
			{
				const auto state = map::lighting_state();
				std::vector<const GfxExposureVolume*> volumes;
				for (auto i = 0u; world->exposureVolumes && i < world->exposureVolumeCount; i++)
				{
					const auto& volume = world->exposureVolumes[i];
					if (volume.bankMask & (1u << state) && is_inside(world, volume, point))
					{
						volumes.push_back(&volume);
					}
				}
				std::ranges::stable_sort(volumes, {}, &GfxExposureVolume::priority);

				const auto& settings = world->sunVolumes[map::main_sun_volume(world)].sun.settings[state];
				auto compensation = settings.evcmp, low = settings.evmin, high = settings.evmax;
				for (const auto* volume : volumes)
				{
					override_ev(volume->evcmp[state], compensation);
					override_ev(volume->evmin[state], low);
					override_ev(volume->evmax[state], high);
				}
				return make_limits(compensation, low, high);
			}

			std::uint32_t find_limits(const GfxWorld* world, const float point[3])
			{
				const auto limits = read_limits(world, point);
				const auto found = std::ranges::find(limit_sets, limits);
				if (found == limit_sets.end())
				{
					limit_sets.push_back(limits);
					return static_cast<std::uint32_t>(limit_sets.size() - 1);
				}
				return static_cast<std::uint32_t>(found - limit_sets.begin());
			}

			const exposure_limits& get_limits(const int level)
			{
				return limit_sets[(level + level_stride / 2) / level_stride];
			}

			float blend_weight(const GfxExposureProbeBlend& blend, const float point[3])
			{
				float local[3];
				matrix(blend.angles).to_local(point, blend.pos, local);
				auto weight = 1.0f;
				if (blend.numFaces)
				{
					for (auto f = 0u; f < blend.numFaces; f++)
					{
						const auto& face = blend.faces[f];
						weight *= std::clamp(face[0] * local[0] + face[1] * local[1] + face[2] * local[2] + face[3], 0.0f, 1.0f);
					}
					return weight;
				}
				for (auto c = 0; c < 3; c++)
				{
					const auto above = std::clamp((local[c] - blend.size[c]) / std::max(blend.blendMaxs[c], 0.1f), 0.0f, 1.0f);
					const auto below = std::clamp((-local[c] - blend.size[c]) / std::max(blend.blendMins[c], 0.1f), 0.0f, 1.0f);
					weight *= 1.0f - std::max(above, below);
				}
				return weight;
			}

			float probe_weight(const GfxExposureProbe& probe, const float point[3])
			{
				auto inside = 0.0f, outside = 0.0f;
				for (auto b = 0u; b < probe.numBlends; b++)
				{
					auto& side = probe.blends[b].negative ? outside : inside;
					side = std::max(side, blend_weight(probe.blends[b], point));
				}
				return inside * (1.0f - outside);
			}

			std::optional<float> horizontal_exposure(const GfxExposureProbe& probe, const float point[3])
			{
				float local[3];
				matrix(probe.angles).to_local(point, probe.pos, local);
				const std::uint32_t size[3] = { probe.dX, probe.dY, probe.dZ };
				std::uint32_t cell[3];
				float fraction[3];
				for (auto c = 0; c < 3; c++)
				{
					const auto u = (local[c] + probe.size[c]) / (2.0f * probe.size[c]);
					if (!(u >= 0.0f && u <= 1.0f) || !size[c])
					{
						return {};
					}
					const auto t = u * static_cast<float>(size[c] - 1);
					cell[c] = static_cast<std::uint32_t>(t);
					fraction[c] = t - static_cast<float>(cell[c]);
				}

				auto sum = 0.0f;
				for (auto corner = 0u; corner < 8; corner++)
				{
					auto weight = 1.0f;
					std::uint32_t at[3];
					for (auto c = 0; c < 3; c++)
					{
						const auto upper = (corner >> c) & 1;
						at[c] = std::min(cell[c] + upper, size[c] - 1);
						weight *= upper ? fraction[c] : 1.0f - fraction[c];
					}
					const auto voxel = (at[2] * size[1] + at[1]) * size[0] + at[0];
					for (const auto plane : { 0u, 1u, 3u, 4u })
					{
						sum += 0.25f * weight * DirectX::PackedVector::XMConvertHalfToFloat(probe.pData[plane * size[0] * size[1] * size[2] + voxel]);
					}
				}
				return sum * probe.value;
			}

			std::optional<float> exposure_at(const GfxExposureGrid& grid, const float point[3])
			{
				float weight[2]{}, sum[2]{};
				for (auto i = 0u; i < grid.nProbe; i++)
				{
					const auto& probe = grid.pEprobe[i];
					if (!probe.pData)
					{
						continue;
					}
					const auto value = horizontal_exposure(probe, point);
					if (!value)
					{
						continue;
					}
					const auto w = probe_weight(probe, point);
					weight[probe.priority] += w;
					sum[probe.priority] += w * *value;
				}
				const auto priority = std::min(weight[1], 1.0f);
				const auto total = priority + (1.0f - priority) * weight[0];
				if (total <= 0.0f)
				{
					return {};
				}
				const auto blended = sum[1] + (1.0f - priority) * sum[0];
				return total < 1.0f ? blended + (1.0f - total) * grid.baseValue : blended / total;
			}

			int to_level(const float value, const std::uint32_t limits = 0)
			{
				return static_cast<int>(std::lround(std::log2(std::max(value, 1e-3f)) * 2.0f)) + static_cast<int>(limits) * level_stride;
			}

			float to_value(const int level)
			{
				const auto limits = (level + level_stride / 2) / level_stride;
				return std::exp2(static_cast<float>(level - limits * level_stride) / 2.0f);
			}

			bool detailed(const GfxExposureProbe& probe)
			{
				const std::uint32_t size[3] = { probe.dX, probe.dY, probe.dZ };
				for (auto c = 0; c < 2; c++)
				{
					if (2.0f * probe.size[c] > 128.0f * static_cast<float>(size[c]))
					{
						return false;
					}
				}
				return probe.pData != nullptr;
			}

			float to_ev(const float value)
			{
				return std::log2(std::max(value, 1e-3f));
			}

			key_curve fit_curve(const float value, const float low, const float high, const float from, const float to, const float compensation)
			{
				const auto first = std::exp2((from - low) / 2.2f);
				const auto last = std::exp2((to - high) / 2.2f);
				key_curve best;
				auto smallest = std::numeric_limits<float>::max();
				for (auto start = from - 8.0f; start <= from; start += 0.25f)
				{
					for (auto power = 1.0f; power <= 8.0f; power += 0.25f)
					{
						key_curve curve;
						curve.start = start;
						curve.power = power;
						curve.gain = (last - first) / (std::pow(to - start, power) - std::pow(from - start, power));
						curve.base = first - curve.gain * std::pow(from - start, power);
						if (curve.base <= std::exp2((compensation + lowest_key) / 2.2f) * 0.999f)
						{
							continue;
						}
						auto error = 0.0f;
						for (auto step = 0; step <= 32; step++)
						{
							const auto metered = from + (to - from) * static_cast<float>(step) / 32.0f;
							const auto exposure = std::clamp((value + metered) * 0.5f, low, high); // exposure_compute
							error = std::max(error, std::fabs(std::max(metered - curve.at(metered), low) - exposure));
						}
						if (error < smallest)
						{
							smallest = error;
							best = curve;
						}
					}
				}
				return best;
			}

			lattice sample(const GfxWorld* world, const GfxExposureGrid& grid)
			{
				float mins[3], maxs[3];
				std::fill_n(mins, 3, std::numeric_limits<float>::max());
				std::fill_n(maxs, 3, std::numeric_limits<float>::lowest());
				for (auto i = 0u; i < grid.nProbe; i++)
				{
					const auto& probe = grid.pEprobe[i];
					if (!detailed(probe))
					{
						continue;
					}
					const matrix rotation(probe.angles);
					for (auto c = 0; c < 3; c++)
					{
						auto extent = 0.0f;
						for (auto k = 0; k < 3; k++)
						{
							extent += std::fabs(rotation.m[k][c]) * probe.size[k];
						}
						mins[c] = std::min(mins[c], probe.pos[c] - extent);
						maxs[c] = std::max(maxs[c], probe.pos[c] + extent);
					}
				}

				lattice out;
				if (mins[0] > maxs[0])
				{
					return out;
				}
				for (auto c = 0; c < 3; c++)
				{
					out.origin[c] = mins[c];
					out.size[c] = std::max(1, static_cast<int>(std::ceil((maxs[c] - mins[c]) / cell_size[c])));
				}
				out.values.resize(static_cast<std::size_t>(out.size[0]) * out.size[1] * out.size[2], std::numeric_limits<float>::quiet_NaN());
				out.limits.resize(out.values.size());
				for (auto z = 0; z < out.size[2]; z++)
				{
					for (auto y = 0; y < out.size[1]; y++)
					{
						for (auto x = 0; x < out.size[0]; x++)
						{
							const float point[3] = { out.origin[0] + (x + 0.5f) * cell_size[0], out.origin[1] + (y + 0.5f) * cell_size[1],
								out.origin[2] + (z + 0.5f) * cell_size[2] };
							const auto limits = find_limits(world, point);
							const auto value = exposure_at(grid, point);
							out.limits[out.index(x, y, z)] = limits;
							if (value || limits)
							{
								out.at(x, y, z) = to_ev(limit_sets[limits].apply(value.value_or(grid.baseValue)));
							}
						}
					}
				}
				return out;
			}

			std::vector<zone> merge(lattice cells, const float base, const float tolerance)
			{
				const auto add = [&](span range, const std::uint32_t limits, const int (&from)[3], const int (&to)[3]) -> std::optional<span>
				{
					for (auto z = from[2]; z < to[2]; z++)
					{
						for (auto y = from[1]; y < to[1]; y++)
						{
							for (auto x = from[0]; x < to[0]; x++)
							{
								if (cells.limits_at(x, y, z) != limits)
								{
									return {};
								}
								const auto value = cells.at(x, y, z);
								if (std::isnan(value))
								{
									continue;
								}
								range.low = std::min(range.low, value);
								range.high = std::max(range.high, value);
								if (range.high - range.low > tolerance)
								{
									return {};
								}
							}
						}
					}
					return range;
				};

				std::vector<std::array<int, 3>> seeds;
				for (auto z = 0; z < cells.size[2]; z++)
				{
					for (auto y = 0; y < cells.size[1]; y++)
					{
						for (auto x = 0; x < cells.size[0]; x++)
						{
							const auto value = cells.at(x, y, z);
							if (std::fabs(value - base) > tolerance * 0.5f || (cells.limits_at(x, y, z) && !std::isnan(value)))
							{
								seeds.push_back({ x, y, z });
							}
						}
					}
				}
				std::ranges::stable_sort(seeds, std::greater{}, [&](const std::array<int, 3>& c)
				{
					return std::fabs(cells.at(c[0], c[1], c[2]) - base);
				});

				std::vector<zone> zones;
				for (const auto& seed : seeds)
				{
					const auto value = cells.at(seed[0], seed[1], seed[2]);
					if (std::isnan(value))
					{
						continue;
					}
					int from[3] = { seed[0], seed[1], seed[2] };
					int to[3] = { seed[0] + 1, seed[1] + 1, seed[2] + 1 };
					const auto limits = cells.limits_at(seed[0], seed[1], seed[2]);
					span range{ value, value };
					for (auto grown = true; grown;)
					{
						grown = false;
						for (auto side = 0; side < 6; side++)
						{
							const auto c = side / 2;
							const auto up = side % 2 == 0;
							if (up ? to[c] >= cells.size[c] : from[c] <= 0)
							{
								continue;
							}
							int slab_from[3] = { from[0], from[1], from[2] };
							int slab_to[3] = { to[0], to[1], to[2] };
							slab_from[c] = up ? to[c] : from[c] - 1;
							slab_to[c] = slab_from[c] + 1;
							if (const auto wider = add(range, limits, slab_from, slab_to))
							{
								range = *wider;
								(up ? to[c] : from[c]) += up ? 1 : -1;
								grown = true;
							}
						}
					}
					zone out{};
					out.level = to_level(std::exp2((range.low + range.high) * 0.5f), limits);
					for (auto c = 0; c < 3; c++)
					{
						out.mins[c] = cells.origin[c] + from[c] * cell_size[c];
						out.maxs[c] = cells.origin[c] + to[c] * cell_size[c];
					}
					for (auto z = from[2]; z < to[2]; z++)
					{
						for (auto y = from[1]; y < to[1]; y++)
						{
							std::fill_n(&cells.at(from[0], y, z), to[0] - from[0], std::numeric_limits<float>::quiet_NaN());
						}
					}
					zones.push_back(out);
				}
				return zones;
			}
		}

		const map_exposure& build(const GfxWorld* world)
		{
			built = {};
			limit_sets.clear();
			if (!world->sunVolumes || !world->sunVolumeCount)
			{
				return built;
			}
			const auto& grid = world->sunVolumes[map::main_sun_volume(world)].exposureGrid[map::lighting_state()];
			if (grid.baseValue <= 0.0f)
			{
				return built;
			}
			const auto& settings = world->sunVolumes[map::main_sun_volume(world)].sun.settings[map::lighting_state()];
			limit_sets.push_back(make_limits(settings.evcmp, settings.evmin, settings.evmax));
			const auto limits = limit_sets.front();
			const auto base = limits.apply(grid.baseValue);
			built.base_level = to_level(base);
			const auto cells = sample(world, grid);
			auto tolerance = 0.5f;
			built.zones = merge(cells, to_ev(base), tolerance);
			while (built.zones.size() > 329) // sub_140877970
			{
				tolerance += 0.25f;
				built.zones = merge(cells, to_ev(base), tolerance);
			}
			std::map<int, unsigned int> levels;
			for (const auto& box : built.zones)
			{
				levels[box.level]++;
			}
			std::string text;
			for (const auto& [level, boxes] : levels)
			{
				text += std::format(" {:.0f}{}:{}", to_value(level), level < level_stride / 2 ? "" : " in a volume", boxes);
			}
			ZONETOOL_INFO("exposure: BO3 grid of %u probes, base %.1f x %g clamped to %g..%g is %.1f, %zu zones of %zu levels within %.3f EV (value:zones%s)",
				grid.nProbe, grid.baseValue, limits.compensation, limits.low, limits.high, base, built.zones.size(), levels.size(), tolerance * 0.5f,
				text.data());
			ZONETOOL_INFO("exposure: %u BO3 exposure volumes give %zu sets of limits", world->exposureVolumeCount, limit_sets.size() - 1);
			return built;
		}

		const map_exposure& current()
		{
			return built;
		}

		void clear()
		{
			built = {};
			limit_sets.clear();
		}

		float ev_at(const GfxWorld* world, const float point[3])
		{
			if (!built.base_level)
			{
				return 3.0f;
			}
			const auto& grid = world->sunVolumes[map::main_sun_volume(world)].exposureGrid[map::lighting_state()];
			return to_ev(read_limits(world, point).apply(exposure_at(grid, point).value_or(grid.baseValue)) / 0.18f) + 3.0f;
		}

		std::string vision_name(const std::string& map, const int level)
		{
			return std::format("{}_exp{}", map, level);
		}

		std::string vision_keys(const int level)
		{
			const auto to_iw7_ev = [](const float ev)
			{
				return 2.84f + std::log2(1000.0f * map::bo3_light_scale) + ev;
			};
			const auto& limits = get_limits(level);
			const auto compensation = to_ev(limits.compensation);
			const auto value = to_ev(std::clamp(to_value(level), limits.low, limits.high));
			const auto high = std::min(value + 1.0f, to_ev(limits.high));
			auto low = std::max(value - 1.0f, to_ev(limits.low));
			const auto from = std::max(2.0f * low - value, value + 2.0f * (compensation + lowest_key));
			low = std::max(low, (value + from) * 0.5f);

			std::string keys;
			if (low >= high)
			{
				keys += "tonemapAuto \"0\"\n";
				keys += std::format("tonemapExposure \"{:.4f}\"\n", to_iw7_ev(high));
				keys += std::format("tonemapMaxExposure \"{:.4f}\"\n", to_iw7_ev(high));
				return keys;
			}

			const auto to = 2.0f * high - value + 2.0f;
			const auto curve = fit_curve(value, low, high, from, to, compensation);
			const auto middle = (curve.start + to) * 0.5f;
			keys += "tonemapAuto \"1\"\n";
			keys += std::format("tonemapExposure \"{:.4f}\"\n", to_iw7_ev(value));
			keys += "tonemapAutoExposureAdjustCurve \"1\"\n";
			keys += std::format("tonemapMaxExposure \"{:.4f}\"\n", to_iw7_ev(low));
			keys += "tonemapAdaptSpeed \"0.095\"\n"; // exposure_compute
			keys += std::format("tonemapDarkEv \"{:.4f}\"\n", to_iw7_ev(curve.start - compensation));
			keys += std::format("tonemapMidEv \"{:.4f}\"\n", to_iw7_ev(middle - compensation));
			keys += std::format("tonemapLightEv \"{:.4f}\"\n", to_iw7_ev(to - compensation));
			keys += std::format("tonemapDarkExposureAdjust \"{:.6f}\"\n", curve.at(curve.start) - compensation);
			keys += std::format("tonemapMidExposureAdjust \"{:.6f}\"\n", curve.at(middle) - compensation);
			keys += std::format("tonemapLightExposureAdjust \"{:.6f}\"\n", curve.at(to) - compensation);
			keys += std::format("tonemapMinExposureAdjust \"{:g}\"\n", lowest_key);
			keys += "tonemapMaxExposureAdjust \"7.5\"\n";
			return keys;
		}
	}
}
