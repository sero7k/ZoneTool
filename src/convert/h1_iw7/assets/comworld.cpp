#include <std_include.hpp>

#include "../include.hpp"
#include "clipmap.hpp"
#include "comworld.hpp"

#include <iw7/assets/comworld.hpp>

namespace zonetool::h1
{
	namespace converter::iw7
	{
		namespace com_world
		{
			namespace
			{
				std::vector<light_info> g_last_primary_lights;

				unsigned int unique_entity_id(const unsigned int index, std::unordered_set<unsigned int>& used)
				{
					unsigned int id = 0;
					auto salt = index + 1;
					while (!id || used.contains(id))
					{
						id = (id ^ (salt * 0x9E3779B1u)) * 0x85EBCA6Bu;
						salt++;
					}
					used.insert(id);
					return id;
				}
			}

			const std::vector<light_info>& last_primary_lights()
			{
				return g_last_primary_lights;
			}
#define COPY_VALUE_COMWORLD(name) \
		lights[i].name = h1_lights[i].name; \

#define COPY_ARR_COMWORLD(name) \
		std::memcpy(&lights[i].name, &h1_lights[i].name, sizeof(lights[i].name)); \

			zonetool::iw7::ComPrimaryLight* convert_primary_lights(zonetool::h1::ComPrimaryLight* h1_lights, const unsigned int count,
				utils::memory::allocator& allocator)
			{
				const auto lights = allocator.allocate_array<zonetool::iw7::ComPrimaryLight>(count);
				std::unordered_set<unsigned int> used_entity_ids;

				for (auto i = 0u; i < count; i++)
				{
					lights[i].type = static_cast<zonetool::iw7::GfxLightType>(h1_lights[i].type);
					COPY_VALUE_COMWORLD(canUseShadowMap);
					lights[i].needsDynamicShadows = h1_lights[i].physicallyBased;
					COPY_VALUE_COMWORLD(exponent);
					lights[i].isVolumetric = 0;
					COPY_ARR_COMWORLD(color);
					COPY_ARR_COMWORLD(dir);
					COPY_ARR_COMWORLD(up);
					COPY_ARR_COMWORLD(origin);
					std::memcpy(&lights[i].fadeOffsetRt, &h1_lights[i].fadeOffset, sizeof(lights[i].fadeOffsetRt));
					COPY_VALUE_COMWORLD(bulbRadius);
					COPY_ARR_COMWORLD(bulbLength);
					COPY_VALUE_COMWORLD(radius);
					COPY_VALUE_COMWORLD(cosHalfFovOuter);
					COPY_VALUE_COMWORLD(cosHalfFovInner);
					COPY_VALUE_COMWORLD(rotationLimit);
					COPY_VALUE_COMWORLD(translationLimit);
					lights[i].defName = h1_lights[i].defName;

					lights[i].transientZoneList = 0;
					lights[i].entityId = 0;
					lights[i].uvIntensity = 0.0f;
					lights[i].irIntensity = 0.0f;
					lights[i].shadowSoftness = 0.0f;
					lights[i].shadowBias = 0.0f;
					lights[i].distanceFalloff = 0.0f;

					if (lights[i].type == zonetool::iw7::GFX_LIGHT_TYPE_SPOT || lights[i].type == zonetool::iw7::GFX_LIGHT_TYPE_OMNI)
					{
						const auto is_spot = lights[i].type == zonetool::iw7::GFX_LIGHT_TYPE_SPOT;
						lights[i].entityId = unique_entity_id(i, used_entity_ids);
						lights[i].exponent = 0;
						lights[i].canUseShadowMap = (is_spot && h1_lights[i].canUseShadowMap != 0) ? 1 : 0;
						lights[i].needsDynamicShadows = lights[i].canUseShadowMap;
						lights[i].shadowSoftness = 0.55f;
						lights[i].shadowBias = 0.4f;
						lights[i].shadowArea = 0.00179f;
						lights[i].distanceFalloff = 0.2f;
						if (!lights[i].defName || !*lights[i].defName)
						{
							lights[i].defName = "light_point_linear";
						}
					}
				}

				return lights;
			}

#undef COPY_VALUE_COMWORLD
#undef COPY_ARR_COMWORLD

			zonetool::iw7::ComWorld* convert(zonetool::h1::ComWorld* asset, utils::memory::allocator& allocator)
			{
				const auto new_asset = allocator.allocate<zonetool::iw7::ComWorld>();

				REINTERPRET_CAST_SAFE(name);

				new_asset->isInUse = 1; //COPY_VALUE(isInUse);
				new_asset->useForwardPlus = 1;
				new_asset->bakeQuality = 3;

				COPY_VALUE(primaryLightCount);
				new_asset->primaryLights = convert_primary_lights(asset->primaryLights, asset->primaryLightCount, allocator);
				g_last_primary_lights.clear();
				g_last_primary_lights.reserve(asset->primaryLightCount);
				for (unsigned int i = 0; i < asset->primaryLightCount; i++)
				{
					const auto& src = new_asset->primaryLights[i];
					light_info info{};
					info.type = src.type;
					std::memcpy(info.origin, src.origin, sizeof(info.origin));
					std::memcpy(info.dir, src.dir, sizeof(info.dir));
					std::memcpy(info.bulb_length, src.bulbLength, sizeof(info.bulb_length));
					info.radius = src.radius;
					info.cos_half_fov_outer = src.cosHalfFovOuter;
					info.can_use_shadow_map = src.canUseShadowMap != 0;
					info.needs_dynamic_shadows = src.needsDynamicShadows != 0;
					g_last_primary_lights.push_back(info);
				}
				COPY_VALUE(primaryLightEnvCount);

				const auto* clipmap = db_find_x_asset_header_safe(ASSET_TYPE_CLIPMAP, asset->name).clipMap;
				const auto first_scriptable = clipmap ? clip_map::first_scriptable_light(clipmap, asset->primaryLightCount) : std::nullopt;
				new_asset->firstScriptablePrimaryLight = first_scriptable.value_or(new_asset->primaryLightCount);
				new_asset->scriptablePrimaryLightCount = new_asset->primaryLightCount - new_asset->firstScriptablePrimaryLight;
				
				//REINTERPRET_CAST_SAFE(primaryLightEnvs);
				new_asset->primaryLightEnvCount = asset->primaryLightCount;
				new_asset->primaryLightEnvs = allocator.allocate_array<zonetool::iw7::ComPrimaryLightEnv>(asset->primaryLightCount);
				for (unsigned short i = 0; i < asset->primaryLightCount; i++)
				{
					if (asset->primaryLights[i].type != 0)
					{
						new_asset->primaryLightEnvs[i].numIndices = 1;
						new_asset->primaryLightEnvs[i].primaryLightIndices[0] = i;
					}
				}

				new_asset->changeListInfo.changeListNumber = 1232774;
				new_asset->changeListInfo.time = 1480386331;
				new_asset->changeListInfo.userName = allocator.duplicate_string("manyomi");

				new_asset->numUmbraGates = 0;
				new_asset->umbraGateNames = nullptr;
				for (auto i = 0; i < 4; i++)
				{
					new_asset->umbraGateInitialStates[i] = -1;
				}

				return new_asset;
			}

			void dump(zonetool::h1::ComWorld* asset)
			{
				utils::memory::allocator allocator;
				const auto converted_asset = convert(asset, allocator);
				zonetool::iw7::com_world::dump(converted_asset);
			}
		}
	}
}
