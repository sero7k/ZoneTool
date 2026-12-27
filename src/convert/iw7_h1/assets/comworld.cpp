#include <std_include.hpp>

#include "../include.hpp"
#include "comworld.hpp"

#include <h1/assets/comworld.hpp>

namespace zonetool::iw7::converter::h1::comworld
{
	namespace
	{
		namespace target = zonetool::h1;

		ComWorld* pending_world = nullptr;
		std::vector<target::ComPrimaryLightEnv> envs;
		std::map<std::vector<std::uint16_t>, std::uint16_t> env_lookup;

		void convert_light(const ComPrimaryLight& light, target::ComPrimaryLight& new_light)
		{
			switch (light.type)
			{
			case GFX_LIGHT_TYPE_DIR:
				new_light.type = target::GFX_LIGHT_TYPE_DIR;
				break;
			case GFX_LIGHT_TYPE_SPOT:
				new_light.type = target::GFX_LIGHT_TYPE_SPOT;
				break;
			case GFX_LIGHT_TYPE_OMNI:
				new_light.type = target::GFX_LIGHT_TYPE_OMNI;
				break;
			default:
				new_light.type = target::GFX_LIGHT_TYPE_NONE;
				return;
			}

			new_light.canUseShadowMap = new_light.type == target::GFX_LIGHT_TYPE_SPOT ? light.canUseShadowMap : 0;
			new_light.physicallyBased = new_light.type != target::GFX_LIGHT_TYPE_DIR;
			new_light.exponent = light.exponent;
			for (auto i = 0; i < 3; i++)
			{
				new_light.color[i] = light.color[i];
				new_light.dir[i] = light.dir[i];
				new_light.up[i] = light.up[i];
				new_light.origin[i] = light.origin[i];
				new_light.bulbLength[i] = light.bulbLength[i];
			}

			new_light.fadeOffset[0] = light.fadeOffsetRt[0];
			new_light.fadeOffset[1] = light.fadeOffsetRt[1];
			new_light.bulbRadius = light.bulbRadius;
			if (new_light.type == target::GFX_LIGHT_TYPE_SPOT || new_light.type == target::GFX_LIGHT_TYPE_OMNI)
			{
				if (new_light.exponent == 0)
				{
					new_light.exponent = 1;
				}
				if (new_light.bulbRadius < 3.0f)
				{
					new_light.bulbRadius = 3.0f;
				}
			}
			new_light.radius = light.radius;
			new_light.cosHalfFovOuter = light.cosHalfFovOuter;
			new_light.cosHalfFovInner = light.cosHalfFovInner;
			new_light.cosHalfFovExpanded = light.cosHalfFovOuter;
			new_light.rotationLimit = light.rotationLimit;
			new_light.translationLimit = light.translationLimit;
			new_light.cucScaleVector[0] = 1.0f;
			new_light.cucScaleVector[1] = 1.0f;
			new_light.defName = light.defName;
		}

		std::vector<std::uint16_t> get_env_lights(const target::ComPrimaryLightEnv& env)
		{
			return {env.primaryLightIndices, env.primaryLightIndices + std::min<std::size_t>(env.numIndices, 4)};
		}

		target::ComWorld* convert(const ComWorld* asset, utils::memory::allocator& allocator)
		{
			const auto new_asset = allocator.allocate<target::ComWorld>();
			new_asset->name = allocator.duplicate_string(convert_map_name(asset->name));
			new_asset->isInUse = 1;
			new_asset->primaryLightCount = asset->primaryLightCount;
			new_asset->primaryLights = allocator.allocate_array<target::ComPrimaryLight>(asset->primaryLightCount);
			for (auto i = 0u; i < asset->primaryLightCount; i++)
			{
				convert_light(asset->primaryLights[i], new_asset->primaryLights[i]);
			}

			auto final_envs = envs;
			final_envs.push_back({{2047}, 1});
			new_asset->primaryLightEnvCount = static_cast<unsigned int>(final_envs.size());
			new_asset->primaryLightEnvs = allocator.allocate_array<target::ComPrimaryLightEnv>(final_envs.size());
			std::memcpy(new_asset->primaryLightEnvs, final_envs.data(), final_envs.size() * sizeof(target::ComPrimaryLightEnv));
			return new_asset;
		}
	}

	void dump(ComWorld* asset)
	{
		static_assert(sizeof(target::ComPrimaryLightEnv) == sizeof(ComPrimaryLightEnv));
		pending_world = asset;
		envs.assign(reinterpret_cast<const target::ComPrimaryLightEnv*>(asset->primaryLightEnvs),
			reinterpret_cast<const target::ComPrimaryLightEnv*>(asset->primaryLightEnvs) + asset->primaryLightEnvCount);
		env_lookup.clear();
		for (auto i = 0u; i < envs.size(); i++)
		{
			env_lookup.try_emplace(get_env_lights(envs[i]), static_cast<std::uint16_t>(i));
		}
	}

	const ComWorld* source_world()
	{
		return pending_world;
	}

	std::vector<std::uint16_t> get_light_env_lights(const std::uint16_t index)
	{
		return index < envs.size() ? get_env_lights(envs[index]) : std::vector<std::uint16_t>{};
	}

	std::uint16_t get_light_env(std::vector<std::uint16_t> lights)
	{
		if (lights.size() > 4)
		{
			lights.resize(4);
		}

		if (const auto itr = env_lookup.find(lights); itr != env_lookup.end())
		{
			return itr->second;
		}

		target::ComPrimaryLightEnv env{};
		std::copy(lights.begin(), lights.end(), env.primaryLightIndices);
		env.numIndices = static_cast<unsigned char>(lights.size());
		const auto index = static_cast<std::uint16_t>(envs.size());
		envs.push_back(env);
		env_lookup.emplace(std::move(lights), index);
		return index;
	}

	unsigned int get_light_env_count()
	{
		return static_cast<unsigned int>(envs.size()) + 1;
	}

	void finish()
	{
		if (!pending_world)
		{
			return;
		}

		utils::memory::allocator allocator;
		const auto new_asset = convert(pending_world, allocator);
		target::com_world::dump(new_asset);
		add_csv_row("com_map", new_asset->name);
		pending_world = nullptr;
		envs.clear();
		env_lookup.clear();
	}
}
