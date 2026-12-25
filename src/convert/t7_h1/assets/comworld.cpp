#include <std_include.hpp>
#include "comworld.hpp"
#include "comworld/light_projector.hpp"
#include "comworld/light_shape.hpp"

#include <t7_iw7/assets/light_cookies.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/parallel.hpp>

#include <h1/assets/comworld.hpp>

namespace zonetool::t7::converter::h1::comworld
{
	namespace
	{
		namespace map = zonetool::t7::converter::iw7::map;

		constexpr auto min_color_length_sq = 0.001f; // BO3 light cull threshold (0x141CBF070)
		constexpr auto first_local_light = 2u;
		constexpr std::uint16_t no_light = 2047; // last environment of every stock map

		converted_world converted;

		light_group get_group(const GfxConfig_Light& light)
		{
			const auto state = 1u << map::lighting_state();
			const auto* color = light._color;
			const auto length_sq = color[0] * color[0] + color[1] * color[1] + color[2] * color[2];
			if ((light.type != LIGHT_TYPE_SPOT && light.type != LIGHT_TYPE_OMNI) || !(light.lightStateMask & state)
				|| light.exploderDisabled || length_sq < min_color_length_sq)
			{
				return light_group::none;
			}

			const std::string_view def = light.lightDefName;
			return def.starts_with("cookie_flicker") ? light_group::flicker : def.starts_with("gobo_") ? light_group::projector : light_group::steady;
		}

		std::uint32_t hash_exploder(const std::string_view name) // 0x1402009D0
		{
			std::uint32_t hash = 5381;
			for (const auto c : name)
			{
				hash = hash * 33 + static_cast<std::uint32_t>(std::tolower(static_cast<unsigned char>(c)));
			}

			return hash;
		}

		std::unordered_set<unsigned int> find_end_game_lights(const ComWorld* source)
		{
			std::unordered_set<unsigned int> lights;
			for (const auto& exploder : std::span(source->lightExploders, source->lightExploderCount))
			{
				if (static_cast<std::uint32_t>(exploder.nameHash) == hash_exploder("exploder_mp_endgame_lights")) // top three players, _end_game_flow.csc
				{
					std::ranges::transform(std::span(exploder.triggerData, exploder.triggerCount), std::inserter(lights, lights.end()), &ComLightTriggerData::primaryLightIndex);
				}
			}

			return lights;
		}

		void report_dropped(const ComWorld* source)
		{
			const auto state = 1u << map::lighting_state();
			const auto end_game_lights = find_end_game_lights(source);
			auto off = 0u;
			auto end_game = 0u;
			auto exploders = 0u;
			auto others = 0u;
			for (auto i = 0u; i < source->primaryLightCount; i++)
			{
				const auto& light = source->primaryLights[i].config;
				if (get_group(light) == light_group::none)
				{
					(!(light.lightStateMask & state) ? off : !light.exploderDisabled ? others : end_game_lights.contains(i) ? end_game : exploders)++;
				}
			}

			if (off || end_game)
			{
				ZONETOOL_INFO("comworld: %u lights are off in lighting state %u, %u belong to the end of a BO3 match", off, map::lighting_state(), end_game);
			}

			if (exploders || others)
			{
				ZONETOOL_WARNING("comworld: %u lights left out: %u wait for a script exploder, %u have no color or no known type", exploders + others, exploders, others);
			}
		}

		std::vector<unsigned int> select_lights(const ComWorld* source)
		{
			std::vector<unsigned int> selected;
			for (const auto group : {light_group::steady, light_group::flicker, light_group::projector})
			{
				for (auto i = 0u; i < source->primaryLightCount; i++)
				{
					if (get_group(source->primaryLights[i].config) == group)
					{
						selected.push_back(i);
					}
				}
			}

			if (first_local_light + selected.size() > no_light)
			{
				const auto get_importance = [&](const unsigned int i)
				{
					const auto& light = source->primaryLights[i].config;
					return std::max({light._color[0], light._color[1], light._color[2]}) * light.cut_off * light.cut_off;
				};

				ZONETOOL_WARNING("comworld: %zu lights, H1 holds %u", selected.size(), no_light - first_local_light);
				std::ranges::stable_sort(selected, std::greater{}, get_importance);
				selected.resize(no_light - first_local_light);
				std::ranges::sort(selected);
			}

			return selected;
		}

		const GfxSunVolume* find_sun(const GfxWorld* world)
		{
			if (!world || !world->sunVolumes || !world->sunVolumeCount)
			{
				return nullptr;
			}

			const auto has_sun = [](const GfxSunVolume& volume)
			{
				return (volume.sun.lightStateMask & (1u << map::lighting_state())) != 0;
			};

			const auto& main_volume = world->sunVolumes[map::main_sun_volume(world)];
			if (has_sun(main_volume))
			{
				return &main_volume;
			}

			const std::span volumes(world->sunVolumes, world->sunVolumeCount);
			const auto found = std::ranges::find_if(volumes, has_sun);
			return found != volumes.end() ? &*found : nullptr;
		}

		std::pair<float, float> get_sun_angles(const GfxSunVolume& volume) // pitch, yaw
		{
			const auto state = map::lighting_state();
			const auto& sun = volume.sun.settings[state];
			const auto& sst = volume.multiResSST[state];
			const auto& tree = sst.config.uniformMip;
			if (!sst.shadowTree || tree.spanInInches <= 0.0f || (tree.pitch == sun.pitch && tree.yaw == sun.yaw))
			{
				return {sun.pitch, sun.yaw};
			}

			ZONETOOL_INFO("comworld: sun at %g %g, its world shadows fall from %g %g", sun.pitch, sun.yaw, tree.pitch, tree.yaw);
			return {tree.pitch, tree.yaw};
		}

		target::ComPrimaryLight convert_sun(const GfxSunVolume* volume)
		{
			target::ComPrimaryLight light{};
			if (!volume)
			{
				ZONETOOL_WARNING("comworld: the map has no sun in lighting state %u", map::lighting_state());
				return light;
			}

			constexpr auto to_radians = std::numbers::pi_v<float> / 180.0f;
			const auto& sun = volume->sun.settings[map::lighting_state()];
			const auto [sun_pitch, sun_yaw] = get_sun_angles(*volume);
			const auto pitch = sun_pitch * to_radians;
			const auto yaw = sun_yaw * to_radians;
			light.type = target::GFX_LIGHT_TYPE_DIR;
			light.dir[0] = -std::cos(pitch) * std::cos(yaw);
			light.dir[1] = -std::cos(pitch) * std::sin(yaw);
			light.dir[2] = std::sin(pitch);
			for (auto i = 0; i < 3; i++)
			{
				light.color[i] = sun.color[i] * sun.intensity * map::bo3_light_scale;
			}

			return light;
		}

		void update_envs()
		{
			converted.world.primaryLightEnvs = converted.envs.data();
			converted.world.primaryLightEnvCount = static_cast<unsigned int>(converted.envs.size());
		}

		std::uint16_t add_env(const std::vector<std::uint16_t>& lights)
		{
			target::ComPrimaryLightEnv env{};
			std::ranges::copy(lights, env.primaryLightIndices);
			env.numIndices = static_cast<unsigned char>(lights.size());
			const auto index = static_cast<std::uint16_t>(converted.envs.size());
			converted.envs.push_back(env);
			converted.env_lookup.emplace(lights, index);
			update_envs();
			return index;
		}

		void convert(const map_source& source)
		{
			converted = {};
			converted.source = source.com_world;
			converted.name = bsp_name(source);
			converted.light_remap.resize(source.com_world->primaryLightCount);

			report_dropped(source.com_world);
			const auto selected = select_lights(source.com_world);
			converted.lights.resize(first_local_light + selected.size());
			converted.lights[1] = comworld::convert_sun(source.gfx_world);
			std::vector<const GfxConfig_Light*> configs;
			std::vector<const iw7::light_cookies::slice*> cookies;
			converted.projectors.assign(converted.lights.size(), nullptr);
			converted.shapes.resize(converted.lights.size());
			converted.gfx_world = source.gfx_world;
			for (std::size_t i = 0; i < selected.size(); i++)
			{
				const auto& light = source.com_world->primaryLights[selected[i]];
				converted.light_remap[selected[i]] = static_cast<std::uint16_t>(first_local_light + i);
				const auto* cookie = light_projector::get_cookie(source.gfx_world, light);
				const auto is_projected = light_projector::can_project(source.gfx_world, light);
				configs.push_back(&light.config);
				cookies.push_back(is_projected ? nullptr : cookie);
				if (is_projected)
				{
					converted.projectors[first_local_light + i] = &light;
				}
			}

			const iw7::light_fit::fitter fitter(source.gfx_world, configs);
			std::vector<light_shape::converted_light> lights(selected.size());
			iw7::parallel_for(static_cast<std::uint32_t>(selected.size()), [&](const std::uint32_t i, std::uint32_t)
			{
				lights[i] = light_shape::convert(*configs[i], fitter, cookies[i], converted.projectors[first_local_light + i] != nullptr);
			});

			auto projectors = 0u;
			std::vector<light_projector::shaped_light> shaped;
			for (std::size_t i = 0; i < selected.size(); i++)
			{
				const auto& light = source.com_world->primaryLights[selected[i]];
				if (light_projector::can_project(source.gfx_world, light))
				{
					light_projector::project(source.gfx_world, light, lights[i]);
					projectors++;
				}

				converted.lights[first_local_light + i] = lights[i].light;
				if (lights[i].image)
				{
					converted.shapes[first_local_light + i] = std::move(lights[i].image);
					shaped.emplace_back(&converted.lights[first_local_light + i], &*converted.shapes[first_local_light + i]);
				}
			}

			light_projector::project_shapes(shaped);

			converted.world.name = converted.name.data();
			converted.world.isInUse = 1;
			converted.world.primaryLightCount = static_cast<unsigned int>(converted.lights.size());
			converted.world.primaryLights = converted.lights.data();

			add_env({});
			for (std::size_t i = 1; i < converted.lights.size(); i++)
			{
				add_env({static_cast<std::uint16_t>(i)});
			}

			ZONETOOL_INFO("comworld: %zu of %u lights are on in lighting state %u, %u project an image, %zu the shape of their cone, %zu shapes left out for their edges", selected.size(),
				source.com_world->primaryLightCount, map::lighting_state(), projectors, shaped.size(),
				static_cast<std::size_t>(std::ranges::count(lights, true, &light_shape::converted_light::has_edges)));
		}
	}

	target::ComPrimaryLight convert_sun(const GfxWorld* world)
	{
		return convert_sun(find_sun(world));
	}

	const target::ComWorld* get(const map_source& source)
	{
		if (!source.com_world)
		{
			return nullptr;
		}

		if (converted.source != source.com_world)
		{
			convert(source);
		}

		return &converted.world;
	}

	std::uint16_t get_light_env(const map_source& source, std::vector<std::uint16_t> lights)
	{
		if (!get(source))
		{
			return 0;
		}

		lights.resize(std::min<std::size_t>(lights.size(), 4));
		std::ranges::sort(lights);
		const auto env = converted.env_lookup.find(lights);
		return env != converted.env_lookup.end() ? env->second : add_env(lights);
	}

	std::optional<std::uint16_t> find_light(const map_source& source, const unsigned int source_light)
	{
		if (!get(source) || source_light >= converted.light_remap.size() || !converted.light_remap[source_light])
		{
			return {};
		}

		return converted.light_remap[source_light];
	}

	float get_image_level(const std::uint16_t light, const std::array<double, 3>& position)
	{
		if (const auto& shape = converted.shapes[light])
		{
			return static_cast<float>(light_shape::get_level(*shape, position));
		}

		const auto* source = converted.projectors[light];
		return source ? light_projector::get_level(converted.gfx_world, *source, position) : 1.0f;
	}

	void dump(const map_source& source)
	{
		if (!get(source))
		{
			return;
		}

		get_light_env(source, {no_light});
		target::com_world::dump(&converted.world);
		add_csv_row("com_map", converted.name);
	}

	void clear()
	{
		converted = {};
		light_projector::clear();
	}
}
