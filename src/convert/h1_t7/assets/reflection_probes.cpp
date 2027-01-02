#include <std_include.hpp>
#include "hdr_cube.hpp"
#include "image.hpp"
#include "reflection_probes.hpp"

#include <t7/sun_volume.hpp>

namespace zonetool::h1::converter::t7::reflection_probes
{
	namespace
	{
		namespace target = zonetool::t7;
		namespace sun_volume = target::sun_volume;

		using geometry::vec3;

		constexpr auto probe_size = 256u;
		constexpr auto level_count = 7u;
		constexpr auto diffuse_level = 6u; // BO3 reads its diffuse light there, the probe volume holds all of it

		const GfxImage* find_loaded(const GfxImage* image)
		{
			const auto* loaded = image && image->name ? static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, image->name + (image->name[0] == ',' ? 1 : 0))) : nullptr;
			return loaded ? loaded : image;
		}

		float get_source_level(const std::uint32_t level) // BO3 reads level 5 x (1 - gloss), MWR 6 x (1 - gloss)
		{
			const auto gloss = std::clamp(1.0f - (static_cast<float>(level) - (std::numbers::sqrt2_v<float> - 0.8448f)) / 5.0f, 0.0f, 1.0f); // local probes, as in t7_h1
			return 6.0f * (1.0f - std::min(gloss * 17.0f / 16.0f, 1.0f));
		}

		vec3 get_light(const light_volume::axis_light& light, const vec3& direction)
		{
			vec3 result{};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto& side = light[axis * 2 + (direction[axis] < 0.0f ? 1 : 0)];
				for (auto channel = 0; channel < 3; channel++)
				{
					result[channel] += side[channel] * direction[axis] * direction[axis];
				}
			}

			return result;
		}

		std::string make_level(const hdr_cube::cube& source, const light_volume::axis_light& light, const float exposure, const std::uint32_t level)
		{
			const auto size = probe_size >> level;
			const auto source_level = get_source_level(level);
			std::string data;
			for (auto face = 0u; face < 6; face++)
			{
				std::vector<vec3> texels;
				texels.reserve(size * size);
				for (auto i = 0u; i < size * size; i++)
				{
					const auto get_side = [&](const std::uint32_t at) { return (static_cast<float>(at) + 0.5f) / static_cast<float>(size) * 2.0f - 1.0f; };
					auto direction = hdr_cube::get_direction(face, get_side(i % size), get_side(i / size));
					direction = geometry::scale(direction, 1.0f / geometry::length(direction));
					const auto color = level == diffuse_level ? vec3{1.0f, 1.0f, 1.0f} : source.sample(direction, source_level);
					const auto baked = level == diffuse_level ? vec3{exposure, exposure, exposure} : get_light(light, direction); // MWR multiplies the cube with the baked light
					texels.push_back({color[0] * baked[0] / exposure, color[1] * baked[1] / exposure, color[2] * baked[2] / exposure});
				}

				data += hdr_cube::compress(texels, size, size);
			}

			return data;
		}

		vec3 get_origin(const GfxWorld* source, const region& region)
		{
			return geometry::to_vec3(source->draw.reflectionProbeOrigins[region.probe].origin);
		}

		struct lit_sample
		{
			vec3 place;
			float level;
			float area;
			light_volume::axis_light light;
		};

		bool is_inside(const geometry::box& bounds, const vec3& place)
		{
			return place[0] >= bounds.min[0] && place[0] <= bounds.max[0] && place[1] >= bounds.min[1] && place[1] <= bounds.max[1] && place[2] >= bounds.min[2] && place[2] <= bounds.max[2];
		}

		std::vector<lit_sample> get_samples(const GfxWorld* source, const region& region, const light_volume::volume& light)
		{
			std::vector<lit_sample> samples;
			for (const auto& surface : std::span(source->dpvs.surfaces, source->surfaceCount))
			{
				if (surface.laf.fields.reflectionProbeIndex != region.probe)
				{
					continue;
				}

				const auto* vertices = source->draw.vd.vertices + surface.tris.firstVertex;
				const auto* indices = source->draw.indices + surface.tris.baseIndex;
				for (auto k = 0; k < surface.tris.triCount * 3; k += 3)
				{
					const auto a = geometry::to_vec3(vertices[indices[k]].xyz), b = geometry::to_vec3(vertices[indices[k + 1]].xyz), c = geometry::to_vec3(vertices[indices[k + 2]].xyz);
					const vec3 center{(a[0] + b[0] + c[0]) / 3.0f, (a[1] + b[1] + c[1]) / 3.0f, (a[2] + b[2] + c[2]) / 3.0f};
					if (!is_inside(region.bounds, center))
					{
						continue;
					}

					auto& added = samples.emplace_back(lit_sample{center, 0.0f, geometry::triangle_area(a, b, c), light_volume::sample(light, center)});
					for (const auto& side : added.light)
					{
						added.level += geometry::dot(side, {0.2126f, 0.7152f, 0.0722f}) / 6.0f;
					}
				}
			}

			return samples;
		}

		struct cut
		{
			double gain;
			int axis;
			float place;
		};

		cut find_cut(const geometry::box& bounds, const std::vector<lit_sample>& samples) // where the light of both sides differs most, in stops
		{
			constexpr auto steps = 16;
			constexpr auto smallest = 96.0f;
			constexpr auto smallest_share = 0.01;
			cut best{};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto length = bounds.max[axis] - bounds.min[axis];
				for (auto step = 1; step < steps; step++)
				{
					const auto place = bounds.min[axis] + length * static_cast<float>(step) / steps;
					if (std::min(place - bounds.min[axis], bounds.max[axis] - place) < smallest)
					{
						continue;
					}

					std::array<double, 2> area{}, stops{};
					for (const auto& sample : samples)
					{
						const auto side = sample.place[axis] < place ? 0 : 1;
						area[side] += sample.area;
						stops[side] += sample.area * std::log2(std::max(sample.level, 0.002f));
					}

					const auto total = area[0] + area[1];
					if (std::min(area[0], area[1]) <= total * smallest_share)
					{
						continue;
					}

					const auto difference = stops[0] / area[0] - stops[1] / area[1];
					const auto gain = difference * difference * area[0] * area[1] / total;
					if (gain > best.gain)
					{
						best = {gain, axis, place};
					}
				}
			}

			return best;
		}

		light_volume::axis_light get_surface_light(const GfxWorld* source, const region& region, const light_volume::volume& light) // BO3 lowers a cube to the light around a surface, but never raises it
		{
			auto samples = get_samples(source, region, light);
			const auto total = std::accumulate(samples.begin(), samples.end(), 0.0f, [](const float sum, const lit_sample& entry) { return sum + entry.area; });
			if (total <= 0.0f)
			{
				return light_volume::sample(light, get_origin(source, region));
			}

			std::ranges::sort(samples, {}, &lit_sample::level);
			auto passed = 0.0f;
			const auto middle = std::ranges::find_if(samples, [&](const lit_sample& entry) { return (passed += entry.area) >= total * 0.5f; });
			const auto wanted = middle != samples.end() ? middle->level : samples.back().level;
			light_volume::axis_light result{};
			auto level = 0.0f;
			for (const auto& entry : samples)
			{
				level += entry.level * entry.area / total;
				for (auto side = 0u; side < result.size(); side++)
				{
					for (auto channel = 0; channel < 3; channel++)
					{
						result[side][channel] += entry.light[side][channel] * entry.area / total;
					}
				}
			}

			std::ranges::transform(result, result.begin(), [&](const vec3& side) { return geometry::scale(side, level > 0.0f ? wanted / level : 1.0f); });
			return result;
		}

		bool overlap(const geometry::box& a, const geometry::box& b)
		{
			return a.min[0] < b.max[0] && a.max[0] > b.min[0] && a.min[1] < b.max[1] && a.max[1] > b.min[1] && a.min[2] < b.max[2] && a.max[2] > b.min[2];
		}

		void set_blend(target::GfxConfig_ProbeBlend& blend, const geometry::box& bounds)
		{
			constexpr auto width = 32.0f; // MWR changes the probe at the edge of a surface
			const auto half = geometry::scale(geometry::subtract(bounds.max, bounds.min), 0.5f);
			const auto center = geometry::subtract(bounds.max, half);
			std::ranges::copy(center, blend.origin);
			std::ranges::copy(center, blend.cullOrigin);
			std::ranges::copy(half, blend.size_min);
			std::ranges::copy(half, blend.size_max);
			std::fill_n(blend.blend_mins, 3, width);
			std::fill_n(blend.blend_maxs, 3, width);
			std::ranges::fill(blend.blends, width);
			blend.rotation[0][0] = blend.rotation[1][1] = blend.rotation[2][2] = 1.0f;
			blend.cullRadius = geometry::length(half) + width * 2.0f;
		}

		void add_face(target::GfxConfig_ProbeBlend& blend, const vec3& normal, const vec3& point) // the normal points out, the plane is relative to the origin of the blend
		{
			auto& face = blend.faces[blend.faceCount++];
			std::ranges::copy(normal, face);
			face[3] = -geometry::dot(normal, geometry::subtract(point, geometry::to_vec3(blend.origin)));
		}

		void set_nearer_part(target::GfxConfig_ProbeBlend& blend, const geometry::box& bounds, const vec3& origin, const vec3& other) // of a box, nearer to its probe than to the other one
		{
			set_blend(blend, bounds);
			blend.negative = true;
			for (auto axis = 0; axis < 3; axis++)
			{
				vec3 normal{};
				normal[axis] = 1.0f;
				add_face(blend, normal, bounds.max);
				add_face(blend, geometry::scale(normal, -1.0f), bounds.min);
			}

			const auto way = geometry::subtract(other, origin);
			const auto distance = geometry::length(way);
			add_face(blend, geometry::scale(way, 1.0f / distance), geometry::subtract(other, geometry::scale(way, 0.5f)));
		}

		void place_probes(const GfxWorld* source, const std::vector<region>& regions, const light_volume::volume& light, target::GfxReflectionProbeArray& probes, utils::memory::allocator& allocator)
		{
			std::vector<target::GfxConfig_ProbeBlend> blends;
			for (auto i = 0u; i < regions.size(); i++)
			{
				const auto origin = get_origin(source, regions[i]);
				auto& probe = probes.configs[i + 1];
				probe.firstBlend = static_cast<std::uint16_t>(blends.size());
				set_blend(blends.emplace_back(), regions[i].bounds);
				for (const auto& other : regions)
				{
					const auto other_origin = get_origin(source, other);
					if (other.probe != regions[i].probe && overlap(regions[i].bounds, other.bounds) && geometry::length(geometry::subtract(origin, other_origin)) > 1.0f)
					{
						set_nearer_part(blends.emplace_back(), other.bounds, other_origin, origin);
					}
				}

				probe.numBlends = static_cast<std::uint16_t>(blends.size() - probe.firstBlend);
				probe.umbraId = -1; // culled by its box (sub_141C99C30)
				const auto& box = blends[probe.firstBlend];
				auto& config = probe.config;
				std::copy_n(box.origin, 3, config.origin);
				std::copy_n(box.cullOrigin, 3, config.cullOrigin);
				config.cullRadius = box.cullRadius;
				config.planeCount = 1; // without one the box becomes the walls of the reflection (sub_141C50870)
				config.wldClipPlanes[0][3] = -65504.0f;
				for (auto axis = 0; axis < 3; axis++)
				{
					config.size_min[axis] = config.size_max[axis] = box.size_min[axis] + box.blend_mins[axis];
				}

				light_volume::place(light, probe);
			}

			probes.blends = geometry::copy_array(blends, allocator);
			probes.probeBlendsCount = static_cast<std::uint32_t>(blends.size());
		}
	}

	std::vector<region> find_regions(const GfxWorld* source, const geometry::box& play_area)
	{
		constexpr auto lost_share = 0.03; // at each side, a few surfaces far away read a probe too: 74 % of mp_crash's surfaces find their probe, 51 % by the nearest one
		constexpr auto margin = 16.0f;
		std::map<std::uint32_t, std::vector<vec3>> places;
		const auto add = [&](const std::uint32_t probe, const vec3& place)
		{
			auto is_inside = probe && probe < source->draw.reflectionProbeCount; // 0 is MWR's plain default
			for (auto axis = 0; axis < 3; axis++)
			{
				is_inside &= place[axis] >= play_area.min[axis] && place[axis] <= play_area.max[axis];
			}

			if (is_inside)
			{
				places[probe].push_back(place);
			}
		};
		for (auto i = 0u; i < source->surfaceCount; i++)
		{
			const auto& surface = source->dpvs.surfaces[i];
			const auto* vertices = source->draw.vd.vertices + surface.tris.firstVertex;
			const auto* indices = source->draw.indices + surface.tris.baseIndex;
			geometry::box bounds;
			for (auto k = 0; k < surface.tris.triCount * 3; k++)
			{
				bounds.include(geometry::to_vec3(vertices[indices[k]].xyz));
			}

			if (!bounds.empty())
			{
				add(surface.laf.fields.reflectionProbeIndex, geometry::subtract(bounds.max, geometry::scale(geometry::subtract(bounds.max, bounds.min), 0.5f)));
			}
		}

		for (auto i = 0u; i < source->dpvs.smodelCount; i++)
		{
			add(source->dpvs.smodelDrawInsts[i].reflectionProbeIndex, geometry::to_vec3(source->dpvs.smodelInsts[i].bounds.midPoint));
		}

		std::vector<std::pair<std::size_t, region>> found;
		for (auto& [probe, points] : places)
		{
			if (points.size() < 4)
			{
				continue;
			}

			region result{probe, {}};
			for (auto axis = 0; axis < 3; axis++)
			{
				std::ranges::sort(points, {}, [&](const vec3& point) { return point[axis]; });
				const auto lost = static_cast<std::size_t>(static_cast<double>(points.size()) * lost_share);
				result.bounds.min[axis] = points[lost][axis] - margin;
				result.bounds.max[axis] = points[points.size() - 1 - lost][axis] + margin;
			}

			found.emplace_back(points.size(), result);
		}

		std::ranges::stable_sort(found, std::greater{}, [](const auto& entry) { return entry.first; });
		std::vector<region> result;
		std::ranges::transform(found, std::back_inserter(result), [](const auto& entry) { return entry.second; });
		return result;
	}

	std::vector<region> split_by_light(const GfxWorld* source, const std::vector<region>& regions, const light_volume::volume& light) // MWR lights the cube at each surface, a BO3 probe has one light
	{
		constexpr auto most_regions = 64u;
		struct part
		{
			region place;
			std::vector<lit_sample> samples;
			cut best;
		};

		const auto make_part = [](const region& place, std::vector<lit_sample> samples)
		{
			const auto best = find_cut(place.bounds, samples);
			return part{place, std::move(samples), best};
		};
		std::vector<part> parts;
		std::ranges::transform(regions, std::back_inserter(parts), [&](const region& entry) { return make_part(entry, get_samples(source, entry, light)); });
		while (!parts.empty() && parts.size() < most_regions)
		{
			const auto next = std::ranges::max_element(parts, {}, [](const part& entry) { return entry.best.gain; });
			if (next->best.gain <= 0.0)
			{
				break;
			}

			const auto [gain, axis, place] = next->best;
			auto lower = next->place, upper = next->place;
			lower.bounds.max[axis] = upper.bounds.min[axis] = place;
			std::vector<lit_sample> lower_samples, upper_samples;
			for (const auto& sample : next->samples)
			{
				(sample.place[axis] < place ? lower_samples : upper_samples).push_back(sample);
			}

			*next = make_part(lower, std::move(lower_samples));
			parts.push_back(make_part(upper, std::move(upper_samples)));
		}

		std::vector<region> result;
		std::ranges::transform(parts, std::back_inserter(result), [](const part& entry) { return entry.place; });
		return result;
	}

	bool build(const GfxWorld* source, std::vector<region> regions, const light_volume::volume& light, const std::string& map_name, target::GfxReflectionProbeArray& probes, utils::memory::allocator& allocator)
	{
		const auto& draw = source->draw;
		if (regions.empty() && draw.reflectionProbeCount > 1)
		{
			regions.push_back({1, light.bounds});
		}

		const auto exposure = probes.configs[0].exposure;
		std::vector<std::array<std::string, level_count>> pictures;
		for (const auto& region : regions)
		{
			const auto* image = find_loaded(draw.reflectionProbes[region.probe]);
			const auto cube = image ? hdr_cube::load(image) : std::nullopt;
			if (!cube)
			{
				ZONETOOL_WARNING("reflection probes \"%s\": MWR's cube %u is not readable, the reflections stay white", map_name.data(), region.probe);
				return false;
			}

			const auto baked = get_surface_light(source, region, light);
			auto& levels = pictures.emplace_back();
			for (auto level = 0u; level < level_count; level++)
			{
				levels[level] = make_level(*cube, baked, exposure, level);
			}
		}

		std::string data;
		for (auto level = 0u; level < level_count && !pictures.empty(); level++) // all probes of a level, then the next level
		{
			data += pictures[0][level]; // the map probe
			for (const auto& levels : pictures)
			{
				data += levels[level];
			}
		}

		if (data.size() != probes.pixelData->dataSize)
		{
			ZONETOOL_ERROR("reflection probes \"%s\": %zu of %u bytes", map_name.data(), data.size(), probes.pixelData->dataSize);
			return false;
		}

		sun_volume::set_buffer(*probes.pixelData, probes.pixelData->name, target::SWT_PROBE_ARRAY, data, allocator);
		if (regions.size() > 1) // one probe covers the whole map
		{
			place_probes(source, regions, light, probes, allocator);
		}

		ZONETOOL_INFO("reflection probes \"%s\": %zu of %u, %u blends", map_name.data(), regions.size(), draw.reflectionProbeCount - 1, probes.probeBlendsCount);
		return true;
	}
}
