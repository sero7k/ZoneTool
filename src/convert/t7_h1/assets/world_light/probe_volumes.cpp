#include <std_include.hpp>
#include "probe_volumes.hpp"

namespace zonetool::t7::converter::h1::world_light
{
	namespace
	{
		probe_plane flip(const probe_plane& plane)
		{
			return {plane.normal * -1.0f, -plane.distance};
		}

		convex_volume get_half_weight_volume(const GfxConfig_ProbeBlend& blend)
		{
			const auto origin = to_vector(blend.origin);
			convex_volume result;
			for (auto i = 0u; i < std::min<unsigned int>(blend.faceCount, std::size(blend.faces)); i++)
			{
				const auto& face = blend.faces[i];
				const auto normal = to_vector(blend.rotation[0]) * face[0] + to_vector(blend.rotation[1]) * face[1] + to_vector(blend.rotation[2]) * face[2];
				const auto margin = 0.5f * std::max(blend.blends[i], 0.1f) - (blend.negative ? 0.0f : blend.blends[i]);
				result.push_back(flip({normal, face[3] + margin + dot(normal, origin)}));
			}

			for (auto axis = 0u; axis < 3 && !blend.faceCount; axis++)
			{
				const auto normal = to_vector(blend.rotation[axis]);
				const auto center = dot(normal, origin);
				result.push_back({normal, center + blend.size_max[axis] + 0.5f * blend.blend_maxs[axis]});
				result.push_back({normal * -1.0f, -center + blend.size_min[axis] + 0.5f * blend.blend_mins[axis]});
			}

			return result;
		}

		bool contains(const convex_volume& volume, const vector3& position)
		{
			return std::ranges::all_of(volume, [&](const auto& plane) { return dot(plane.normal, position) <= plane.distance + 0.1f; });
		}

		bool is_empty(convex_volume volume)
		{
			for (auto axis = 0u; axis < 3; axis++)
			{
				vector3 normal{axis == 0 ? 1.0f : 0.0f, axis == 1 ? 1.0f : 0.0f, axis == 2 ? 1.0f : 0.0f};
				volume.push_back({normal, 32768.0f});
				volume.push_back({normal * -1.0f, 32768.0f});
			}

			for (std::size_t i = 0; i < volume.size(); i++)
			{
				for (auto j = i + 1; j < volume.size(); j++)
				{
					const auto edge = cross(volume[i].normal, volume[j].normal);
					for (auto k = j + 1; k < volume.size(); k++)
					{
						const auto determinant = dot(edge, volume[k].normal);
						if (std::abs(determinant) < 1e-4f)
						{
							continue;
						}

						const auto corner = (cross(volume[j].normal, volume[k].normal) * volume[i].distance
							+ cross(volume[k].normal, volume[i].normal) * volume[j].distance + edge * volume[k].distance) * (1.0f / determinant);
						if (contains(volume, corner))
						{
							return false;
						}
					}
				}
			}

			return true;
		}

		std::vector<convex_volume> cut_out(const convex_volume& volume, const convex_volume& hole)
		{
			auto rest = volume;
			rest.insert(rest.end(), hole.begin(), hole.end());
			if (is_empty(rest))
			{
				return {volume};
			}

			rest = volume;
			std::vector<convex_volume> result;
			for (const auto& plane : hole)
			{
				auto outer = rest;
				outer.push_back(flip(plane));
				if (!is_empty(outer))
				{
					result.push_back(std::move(outer));
				}

				rest.push_back(plane);
			}

			return result;
		}
	}

	std::vector<convex_volume> get_probe_volumes(const GfxReflectionProbeArray& array, const GfxReflectionProbe& probe)
	{
		std::vector<convex_volume> result;
		if (probe.exploderFade[0] < 0.5f)
		{
			return result;
		}

		const std::span blends(array.blends + probe.firstBlend, probe.numBlends);
		for (const auto& blend : blends)
		{
			if (!blend.negative)
			{
				result.push_back(get_half_weight_volume(blend));
			}
		}

		for (const auto& blend : blends)
		{
			if (blend.negative)
			{
				const auto hole = get_half_weight_volume(blend);
				std::vector<convex_volume> parts;
				for (const auto& volume : result)
				{
					std::ranges::move(cut_out(volume, hole), std::back_inserter(parts));
				}

				result = std::move(parts);
			}
		}

		return result;
	}
}
