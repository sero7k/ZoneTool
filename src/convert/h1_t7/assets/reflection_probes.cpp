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
	}

	bool build(const GfxWorld* source, const light_volume::volume& light, const std::string& map_name, target::GfxReflectionProbeArray& probes, utils::memory::allocator& allocator)
	{
		constexpr auto local_probe = 1u; // 0 is MWR's plain default
		const auto& draw = source->draw;
		const auto* image = draw.reflectionProbeCount > local_probe ? find_loaded(draw.reflectionProbes[local_probe]) : nullptr;
		const auto cube = image ? hdr_cube::load(image) : std::nullopt;
		if (!cube)
		{
			ZONETOOL_WARNING("reflection probes \"%s\": MWR's cube is not readable, the reflections stay white", map_name.data());
			return false;
		}

		if (draw.reflectionProbeCount > local_probe + 1)
		{
			ZONETOOL_WARNING("reflection probes \"%s\": only one of %u probes is converted", map_name.data(), draw.reflectionProbeCount - 1); // TODO: one box for each probe
		}

		const auto origin = geometry::to_vec3(draw.reflectionProbeOrigins[local_probe].origin);
		const auto baked = light_volume::sample(light, origin);
		const auto probe_count = probes.localReflectionProbeCount + 1;
		const auto exposure = probes.configs[0].exposure;
		std::string data;
		for (auto level = 0u; level < level_count; level++) // all probes of a level, then the next level
		{
			const auto blocks = make_level(*cube, baked, exposure, level);
			for (auto i = 0u; i < probe_count; i++)
			{
				data += blocks;
			}
		}

		if (data.size() != probes.pixelData->dataSize)
		{
			ZONETOOL_ERROR("reflection probes \"%s\": %zu of %u bytes", map_name.data(), data.size(), probes.pixelData->dataSize);
			return false;
		}

		sun_volume::set_buffer(*probes.pixelData, probes.pixelData->name, target::SWT_PROBE_ARRAY, data, allocator);
		ZONETOOL_INFO("reflection probes \"%s\": cube \"%s\" of %zu texels at %g %g %g, light from above %g %g %g, from below %g %g %g", map_name.data(), image->name, cube->size(), origin[0], origin[1],
			origin[2], baked[4][0], baked[4][1], baked[4][2], baked[5][0], baked[5][1], baked[5][2]);
		return true;
	}
}
