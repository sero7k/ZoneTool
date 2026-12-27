#include <std_include.hpp>

#include "../include.hpp"
#include "particle_system.hpp"
#include "gfximage.hpp"
#include "material.hpp"
#include "xmodel.hpp"
#include "xsurface.hpp"

#include <iw7/assets/particle_system.hpp>
#include <iw7/common/level_builder.hpp>

#include <utils/string.hpp>

#include <mutex>
#include <regex>
#include <unordered_map>
#include <unordered_set>

namespace zonetool::h1
{
	namespace converter::iw7
	{
		namespace particle_system
		{
			namespace
			{
				namespace target = zonetool::iw7;

				std::mutex g_track_mutex;
				std::vector<FxEffectDef*> pending_effects;
				std::unordered_set<std::string> seen_effects;
				std::unordered_set<std::string> dumped_models;
				std::unordered_set<std::string> dumped_surfs;
				std::unordered_set<std::string> dumped_materials;
				std::unordered_set<std::string> dumped_images;
				std::unordered_set<std::string> required_models;
				std::unordered_set<std::string> required_surfs;
				std::unordered_set<std::string> required_materials;
				std::unordered_set<std::string> required_images;
				std::unordered_map<std::string, std::string> shared_unlit_aliases;
				float g_fx_sky_intensity = 10.0f;

				target::PARTICLE_ELEMENT_TYPE convert_elem_type(const FxElemType type)
				{
					switch (type)
					{
					case FX_ELEM_TYPE_FLARE: return target::PARTICLE_ELEMENT_TYPE_FLARE;
					case FX_ELEM_TYPE_SPRITE_ORIENTED: return target::PARTICLE_ELEMENT_TYPE_ORIENTED_SPRITE;
					case FX_ELEM_TYPE_TAIL:
					case FX_ELEM_TYPE_LINE: return target::PARTICLE_ELEMENT_TYPE_TAIL;
					case FX_ELEM_TYPE_TRAIL: return target::PARTICLE_ELEMENT_TYPE_GEO_TRAIL;
					case FX_ELEM_TYPE_CLOUD: return target::PARTICLE_ELEMENT_TYPE_CLOUD;
					case FX_ELEM_TYPE_SPARK_CLOUD: return target::PARTICLE_ELEMENT_TYPE_SPARK_CLOUD;
					case FX_ELEM_TYPE_MODEL: return target::PARTICLE_ELEMENT_TYPE_MODEL;
					case FX_ELEM_TYPE_OMNI_LIGHT: return target::PARTICLE_ELEMENT_TYPE_LIGHT_OMNI;
					case FX_ELEM_TYPE_SPOT_LIGHT: return target::PARTICLE_ELEMENT_TYPE_LIGHT_SPOT;
					case FX_ELEM_TYPE_DECAL: return target::PARTICLE_ELEMENT_TYPE_DECAL;
					case FX_ELEM_TYPE_RUNNER: return target::PARTICLE_ELEMENT_TYPE_RUNNER;
					default: return target::PARTICLE_ELEMENT_TYPE_BILLBOARD_SPRITE;
					}
				}

				bool is_cloud(const FxElemDef* elem)
				{
					return elem->elemType == FX_ELEM_TYPE_CLOUD || elem->elemType == FX_ELEM_TYPE_SPARK_CLOUD;
				}

				bool is_raw_sprite(const FxElemDef* elem)
				{
					switch (elem->elemType)
					{
					case FX_ELEM_TYPE_SPRITE_BILLBOARD:
					case FX_ELEM_TYPE_SPRITE_ORIENTED:
					case FX_ELEM_TYPE_SPRITE_ROTATED:
					case FX_ELEM_TYPE_TAIL:
					case FX_ELEM_TYPE_LINE:
					case FX_ELEM_TYPE_TRAIL:
					case FX_ELEM_TYPE_FLARE:
						return true;
					default:
						return false;
					}
				}

				const FxElemVisuals& visual_at(const FxElemDef* elem, const int index)
				{
					return elem->visualCount > 1 ? elem->visuals.array[index] : elem->visuals.instance;
				}

				bool is_post_spritelight(const FxElemDef* elem)
				{
					if (!is_raw_sprite(elem) || elem->visualCount < 1)
					{
						return false;
					}
					if (elem->visualCount > 1 && !elem->visuals.array)
					{
						return false;
					}
					const auto* mat = visual_at(elem, 0).material;
					if (!mat || !mat->name || !*mat->name)
					{
						return false;
					}
					if (!mat->techniqueSet)
					{
						if (const auto* full = db_find_x_asset_header_safe(ASSET_TYPE_MATERIAL, mat->name).material; full && full->techniqueSet)
						{
							mat = full;
						}
					}
					if (mat->techniqueSet && mat->techniqueSet->name)
					{
						return source_techset_name(mat) == "post_spritelight";
					}
					return std::strcmp(mat->name, "fx_post_light_sprite") == 0;
				}

				bool is_sprite(const FxElemDef* elem)
				{
					return is_raw_sprite(elem) && !is_post_spritelight(elem);
				}

				bool is_lit(const FxElemDef* elem)
				{
					return elem->elemLitType != FX_ELEM_LIT_TYPE_NONE && elem->hdrLightingFrac > 0.0f;
				}

				bool is_elem_convertible(const FxEffectDef* asset, const FxElemDef* elem)
				{
					if (is_post_spritelight(elem))
					{
						return true;
					}

					switch (elem->elemType)
					{
					case FX_ELEM_TYPE_SPARK_FOUNTAIN:
					case FX_ELEM_TYPE_SOUND:
					case FX_ELEM_TYPE_PARTICLE_SIM_ANIMATION:
					case FX_ELEM_TYPE_VECTORFIELD:
						ZONETOOL_WARNING("Effect \"%s\": IW7 has no element of type %d, skipping it", asset->name, elem->elemType);
						return false;
					case FX_ELEM_TYPE_OMNI_LIGHT:
					case FX_ELEM_TYPE_SPOT_LIGHT:
						return true;
					case FX_ELEM_TYPE_DECAL:
						return elem->visualCount && elem->visuals.markArray;
					case FX_ELEM_TYPE_FLARE:
						return elem->visualCount && (elem->visualCount == 1 ? elem->visuals.instance.anonymous != nullptr : elem->visuals.array != nullptr);
					case FX_ELEM_TYPE_SPRITE_ROTATED:
					case FX_ELEM_TYPE_LINE:
						ZONETOOL_WARNING("Effect \"%s\": element type %d is converted to a sprite", asset->name, elem->elemType);
						break;
					default:
						break;
					}

					if (!elem->visualCount || (elem->visualCount > 1 && !elem->visuals.array))
					{
						ZONETOOL_WARNING("Effect \"%s\": element without visuals, skipping it", asset->name);
						return false;
					}

					for (auto i = 0; i < elem->visualCount; i++)
					{
						if (!visual_at(elem, i).anonymous)
						{
							ZONETOOL_WARNING("Effect \"%s\": element with a null visual, skipping it", asset->name);
							return false;
						}
					}

					return true;
				}

				template <typename T>
				T* name_reference(const std::string& name, utils::memory::allocator& allocator)
				{
					const auto reference = allocator.manual_allocate<T>(sizeof(const char*));
					reference->name = allocator.duplicate_string(name);
					return reference;
				}

				target::ParticleLinkedAssetDef* allocate_assets(target::ParticleLinkedAssetListDef& list, const int count, utils::memory::allocator& allocator)
				{
					list.numAssets = count;
					list.assetList = allocator.allocate_array<target::ParticleLinkedAssetDef>(count);
					return list.assetList;
				}

				void set_child_effect(target::ParticleLinkedAssetListDef& list, const char* effect_name, utils::memory::allocator& allocator)
				{
					allocate_assets(list, 1, allocator)->particleSystem = name_reference<target::ParticleSystemDef>(asset_name(effect_name), allocator);
				}

				template <typename T>
				T& add_module(emitter_build& build, const target::ParticleModuleType type, T target::ParticleModuleTypeDef::* data)
				{
					auto& module_def = build.modules.emplace_back();
					module_def.moduleType = type;
					(module_def.moduleData.*data).type = type;
					return module_def.moduleData.*data;
				}

				void allocate_curve(target::ParticleCurveDef& curve, const int count, const float scale, utils::memory::allocator& allocator)
				{
					curve.scale = scale;
					curve.numControlPoints = count;
					curve.controlPoints = allocator.allocate_array<target::ParticleCurveControlPointDef>(count);
				}

				void set_flat_curve(target::ParticleCurveDef& curve, const float value, const float scale, utils::memory::allocator& allocator)
				{
					allocate_curve(curve, 2, scale, allocator);
					curve.controlPoints[0].value = value;
					curve.controlPoints[1].time = 1.0f;
					curve.controlPoints[1].value = value;
				}

				void set_inverse_time_deltas(target::ParticleCurveDef* curves, const int count)
				{
					for (auto i = 0; i < count; i++)
					{
						for (auto point = 1; point < curves[i].numControlPoints; point++)
						{
							curves[i].controlPoints[point].invTimeDelta = 1.0f / (curves[i].controlPoints[point].time - curves[i].controlPoints[point - 1].time);
						}
					}
				}

				void flag_random_curves(const target::ParticleCurveDef& first, const target::ParticleCurveDef& second, unsigned int& flags)
				{
					if (first.numControlPoints != second.numControlPoints || first.scale != second.scale)
					{
						return;
					}

					for (auto i = 0; i < first.numControlPoints; i++)
					{
						if (first.controlPoints[i].value != second.controlPoints[i].value)
						{
							flags |= target::PARTICLE_MODULE_FLAG_RANDOMIZE_BETWEEN_CURVES;
						}
					}
				}

				int point_count(const int interval_count)
				{
					return std::max(interval_count, 1) + 1;
				}

				float point_time(const int point, const int count)
				{
					return static_cast<float>(point) / static_cast<float>(count - 1);
				}

				const FxElemVisStateSample& visual_sample(const FxElemDef* elem, const int point)
				{
					return elem->visSamples[std::min<int>(point, elem->visStateIntervalCount)];
				}

				const FxElemVelStateSample& velocity_sample(const FxElemDef* elem, const int point)
				{
					return elem->velSamples[std::min<int>(point, elem->velIntervalCount)];
				}

				float max_emissive(const FxElemVisualState& state)
				{
					return std::max({ state.emissiveScale[0], state.emissiveScale[1], state.emissiveScale[2] });
				}

				float intensity_value(const FxElemDef* elem, const FxElemVisualState& state)
				{
					const float sky_scale = std::max(g_fx_sky_intensity, 10.0f) / 10.0f;
					if (is_lit(elem))
					{
						return std::sqrt(std::max(0.0f, elem->hdrLightingFrac * 0.5f / (3.14159265f * sky_scale)));
					}
					return std::sqrt(std::max(0.0f, max_emissive(state)) / sky_scale);
				}

				float color_value(const FxElemDef* elem, const FxElemVisualState& state, const int channel)
				{
					if (channel == 3)
					{
						return state.color[3];
					}
					if (is_lit(elem))
					{
						return std::sqrt(std::max(0.0f, state.color[channel]));
					}

					const auto intensity = max_emissive(state);
					const auto linear = intensity > 0.0f ? state.color[channel] * state.emissiveScale[channel] / intensity : 0.0f;
					return std::sqrt(std::max(0.0f, linear));
				}

				void add_init_spawn_module(emitter_build& build)
				{
					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_SPAWN, &target::ParticleModuleTypeDef::initSpawn);

					allocate_curve(data.m_curves[0], 3, 1.0f, *build.allocator);
					data.m_curves[0].controlPoints[0].value = 1.0f;
					data.m_curves[0].controlPoints[1].time = 0.75f;
					data.m_curves[0].controlPoints[1].value = 1.0f;
					data.m_curves[0].controlPoints[2].time = 1.0f;
					set_inverse_time_deltas(data.m_curves, 1);
				}

				void add_init_attributes_module(emitter_build& build)
				{
					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_ATTRIBUTES, &target::ParticleModuleTypeDef::initAttributes);

					data.m_useNonUniformInterpolationForSize = (build.elem->flags & FX_ELEM_NONUNIFORM_SCALE) != 0;
					for (auto i = 0; i < 3; i++)
					{
						data.m_sizeMin.v[i] = 10.0f;
						data.m_sizeMax.v[i] = 10.0f;
					}
					for (auto i = 0; i < 4; i++)
					{
						data.m_colorMin.v[i] = 1.0f;
						data.m_colorMax.v[i] = 1.0f;
					}
				}

				void add_init_flare_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (elem->elemType != FX_ELEM_TYPE_FLARE || !elem->extended.flareDef)
					{
						return;
					}

					const auto* flare = elem->extended.flareDef;
					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_FLARE, &target::ParticleModuleTypeDef::initFlare);
					data.m_position = flare->position;
					data.m_direction.v[0] = flare->dir[0];
					data.m_direction.v[1] = flare->dir[1];
					data.m_direction.v[2] = flare->dir[2];
					data.m_direction.v[3] = 0.0f;
					data.m_angularRotCount = flare->angularRotCount;
					data.m_flareFlags = static_cast<unsigned int>(flare->flags);
					data.m_depthScaleRange.min = flare->depthScaleRange.base;
					data.m_depthScaleRange.max = flare->depthScaleRange.base + flare->depthScaleRange.amplitude;
					data.m_depthScaleValue.min = flare->depthScaleValue.base;
					data.m_depthScaleValue.max = flare->depthScaleValue.base + flare->depthScaleValue.amplitude;
					data.m_radialRot.min = flare->radialRot.base;
					data.m_radialRot.max = flare->radialRot.base + flare->radialRot.amplitude;
					data.m_radialScaleX.min = flare->radialScaleX.base;
					data.m_radialScaleX.max = flare->radialScaleX.base + flare->radialScaleX.amplitude;
					data.m_radialScaleY.min = flare->radialScaleY.base;
					data.m_radialScaleY.max = flare->radialScaleY.base + flare->radialScaleY.amplitude;

					const std::array<std::pair<int, const float*>, 4> sources
					{{
						{flare->intensityXIntervalCount, flare->intensityX},
						{flare->intensityYIntervalCount, flare->intensityY},
						{flare->srcCosIntensityIntervalCount, flare->srcCosIntensity},
						{flare->srcCosScaleIntervalCount, flare->srcCosScale},
					}};

					for (std::size_t c = 0; c < sources.size(); c++)
					{
						const auto [intervals, samples] = sources[c];
						auto& curve = data.m_curves[c];
						if (!samples || intervals <= 0)
						{
							set_flat_curve(curve, 1.0f, 1.0f, *build.allocator);
							continue;
						}

						const auto count = intervals + 1;
						auto scale = 0.0f;
						for (auto i = 0; i < count; i++)
						{
							scale = std::max(scale, std::abs(samples[i]));
						}
						if (scale <= 0.0f)
						{
							set_flat_curve(curve, 0.0f, 1.0f, *build.allocator);
							continue;
						}

						allocate_curve(curve, count, scale, *build.allocator);
						for (auto i = 0; i < count; i++)
						{
							curve.controlPoints[i].time = point_time(i, count);
							curve.controlPoints[i].value = samples[i] / scale;
						}
					}

					set_inverse_time_deltas(data.m_curves, 4);
				}

				void add_init_cloud_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!is_cloud(elem))
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_CLOUD, &target::ParticleModuleTypeDef::initCloud);
					if (elem->elemType == FX_ELEM_TYPE_SPARK_CLOUD)
					{
						data.m_pad[0] = 1; // spark buffer (sub_140D23BB0)
					}

					const auto count = point_count(elem->visStateIntervalCount);
					auto largest = 0.0f;
					if (elem->visSamples)
					{
						for (auto i = 0; i < count; i++)
						{
							const auto& sample = visual_sample(elem, i);
							largest = std::max({ largest, std::abs(sample.base.scale), std::abs(sample.base.scale + sample.amplitude.scale) });
						}
					}

					for (auto curve_index = 0; curve_index < 2; curve_index++)
					{
						auto& curve = data.curves[curve_index];
						if (!largest)
						{
							set_flat_curve(curve, 1.0f, 1.0f, *build.allocator);
							continue;
						}

						allocate_curve(curve, count, largest, *build.allocator);
						for (auto i = 0; i < count; i++)
						{
							const auto& sample = visual_sample(elem, i);
							curve.controlPoints[i].time = point_time(i, count);
							curve.controlPoints[i].value = (curve_index == 0 ? sample.base.scale : sample.base.scale + sample.amplitude.scale) / largest;
						}
					}

					set_inverse_time_deltas(data.curves, 2);
					flag_random_curves(data.curves[0], data.curves[1], data.m_flags);
				}

				bool is_sprite_atlas_tail(const FxElemDef* elem)
				{
					return (elem->elemType == FX_ELEM_TYPE_TAIL || elem->elemType == FX_ELEM_TYPE_LINE)
						&& elem->atlas.colIndexBits > 0 && elem->atlas.rowIndexBits > 0;
				}

				void add_init_tail_module(emitter_build& build)
				{
					if ((build.elem->elemType != FX_ELEM_TYPE_TAIL && build.elem->elemType != FX_ELEM_TYPE_LINE)
						|| is_sprite_atlas_tail(build.elem))
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_TAIL, &target::ParticleModuleTypeDef::initTail);
					data.m_tailLeading = true;
				}

				void add_init_geo_trail_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (elem->elemType != FX_ELEM_TYPE_TRAIL)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_GEO_TRAIL, &target::ParticleModuleTypeDef::initGeoTrail);
					data.m_numPointsMax = 16;
					data.m_numSheets = 2;
					if (const auto trail = elem->extended.trailDef)
					{
						data.m_splitDistance = static_cast<float>(trail->repeatDist);
						data.m_tileDistance = static_cast<float>(trail->repeatDist);
						data.m_scrollTime = static_cast<float>(trail->scrollTimeMsec) / 1000.0f;
					}
				}

				void set_light_def(emitter_build& build, unsigned int& flags, target::ParticleLinkedAssetListDef& list)
				{
					const auto elem = build.elem;
					const auto light_def = (!is_post_spritelight(elem) && elem->visualCount) ? visual_at(elem, 0).lightDef : nullptr;
					const auto name = light_def && light_def->name && *light_def->name ? light_def->name : "light_fx_default";

					allocate_assets(list, 1, *build.allocator)->lightDef = name_reference<target::GfxLightDef>(name, *build.allocator);
					flags |= target::PARTICLE_MODULE_FLAG_HAS_LIGHT_DEFS;
					build.system_flags |= target::PARTICLE_SYSTEM_DEF_FLAG_HAS_LIGHTS;
					build.emitter_flags |= target::PARTICLE_EMITTER_DEF_FLAG_HAS_LIGHTS;
				}

				void add_init_omni_light_module(emitter_build& build)
				{
					if (build.elem->elemType != FX_ELEM_TYPE_OMNI_LIGHT && !is_post_spritelight(build.elem))
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_LIGHT_OMNI, &target::ParticleModuleTypeDef::initLightOmni);
					data.m_tonemappingScaleFactor = 1.0f;
					set_light_def(build, data.m_flags, data.m_linkedAssetList);
				}

				void add_init_spot_light_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (elem->elemType != FX_ELEM_TYPE_SPOT_LIGHT)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_LIGHT_SPOT, &target::ParticleModuleTypeDef::initLightSpot);

					const auto spot = elem->extended.spotLightDef;
					data.m_fovOuter = spot ? spot->halfFovOuter : 0.7853981852531433f;
					data.m_fovInner = spot ? spot->halfFovInner : 0.0f;
					data.m_bulbRadius = spot ? spot->bulbRadius : 1.0f;
					data.m_bulbLength = spot ? spot->bulbLength : 0.3f;
					data.m_brightness = spot ? spot->brightness : 1.0f;
					data.m_shadowSoftness = 0.5f;
					data.m_shadowBias = 0.4f;
					data.m_shadowArea = 0.01f;
					data.m_toneMappingScaleFactor = 1.0f;
					data.m_exponent = spot ? spot->exponent : 0;
					set_light_def(build, data.m_flags, data.m_linkedAssetList);
				}

				void add_init_model_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (elem->elemType != FX_ELEM_TYPE_MODEL)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_MODEL, &target::ParticleModuleTypeDef::initModel);

					const auto assets = allocate_assets(data.m_linkedAssetList, elem->visualCount, *build.allocator);
					for (auto i = 0; i < elem->visualCount; i++)
					{
						assets[i].model = name_reference<target::XModel>(visual_at(elem, i).model->name, *build.allocator);
					}
				}

				void add_init_runner_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (elem->elemType != FX_ELEM_TYPE_RUNNER)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_RUNNER, &target::ParticleModuleTypeDef::initRunner);
					data.m_useOrientationOptions = target::PARTICLE_USE_ORIENTATION_OPTION_RELATIVE_ROTATION;

					const auto assets = allocate_assets(data.m_linkedAssetList, elem->visualCount, *build.allocator);
					for (auto i = 0; i < elem->visualCount; i++)
					{
						assets[i].particleSystem = name_reference<target::ParticleSystemDef>(asset_name(visual_at(elem, i).effectDef.handle->name), *build.allocator);
					}

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_CHILD_EFFECTS;
				}

				void add_init_decal_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (elem->elemType != FX_ELEM_TYPE_DECAL)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_DECAL, &target::ParticleModuleTypeDef::initDecal);
					data.m_lerpWaitTime = 1280;
					for (auto& channel : data.m_lerpColor.v)
					{
						channel = 1.0f;
					}

					const auto marks = elem->visuals.markArray;
					const auto assets = allocate_assets(data.m_linkedAssetList, elem->visualCount, *build.allocator);
					for (auto i = 0; i < elem->visualCount; i++)
					{
						for (auto material = 0; material < 3; material++)
						{
							if (const auto mark = marks[i].materials[material])
							{
								assets[i].decal.materials[material] = name_reference<target::Material>(mark->name, *build.allocator);
							}
						}
					}
				}

				void add_init_oriented_sprite_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (elem->elemType != FX_ELEM_TYPE_SPRITE_ORIENTED || is_post_spritelight(elem))
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_ORIENTED_SPRITE, &target::ParticleModuleTypeDef::initOrientedSprite);
					for (auto& component : data.m_orientationQuat.v)
					{
						component = 0.5f;
					}

					if ((elem->flags & FX_ELEM_RUN_MASK) == FX_ELEM_RUN_RELATIVE_TO_SPAWN)
					{
						data.m_orientationQuat.v[1] = -0.5f;
						data.m_orientationQuat.v[2] = -0.5f;
					}
				}

				void add_init_material_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!is_sprite(elem) && !is_cloud(elem))
					{
						build.system_flags |= target::PARTICLE_SYSTEM_DEF_FLAG_HAS_NON_SPRITES;
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_MATERIAL, &target::ParticleModuleTypeDef::initMaterial);

					const auto assets = allocate_assets(data.m_linkedAssetList, elem->visualCount, *build.allocator);
					for (auto i = 0; i < elem->visualCount; i++)
					{
						std::string mat_name = visual_at(elem, i).material->name;
						if (is_sprite(elem) && !is_lit(elem))
						{
							if (const auto alias = shared_unlit_aliases.find(mat_name); alias != shared_unlit_aliases.end())
							{
								mat_name = alias->second;
							}
						}
						assets[i].material = name_reference<target::Material>(mat_name, *build.allocator);
					}

					if (is_cloud(elem))
					{
						build.system_flags |= target::PARTICLE_SYSTEM_DEF_FLAG_HAS_NON_SPRITES;
						return;
					}

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_IS_SPRITE;
					build.system_flags |= target::PARTICLE_SYSTEM_DEF_FLAG_HAS_SPRITES;
					if (is_lit(elem))
					{
						build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_GPU_LIGHTING;
					}
				}

				void add_init_atlas_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!is_sprite(elem) && elem->elemType != FX_ELEM_TYPE_CLOUD)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_ATLAS, &target::ParticleModuleTypeDef::initAtlas);

					const auto random_start = (elem->atlas.behavior & 3) == 1;
					const auto play_over_life = (elem->atlas.behavior & 4) != 0;
					data.m_startFrame = random_start ? 0 : elem->atlas.index;
					data.m_randomIndex = random_start;
					data.m_playOverLife = play_over_life;
					data.m_loopCount = (!play_over_life && (elem->atlas.behavior & 8) != 0) ? elem->atlas.loopCount : -1;
					data.m_playRate = play_over_life ? 0 : elem->atlas.fps;
				}

				void add_init_relative_velocity_module(emitter_build& build)
				{
					const auto elem = build.elem;
					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_RELATIVE_VELOCITY, &target::ParticleModuleTypeDef::initRelativeVelocity);

					switch (elem->flags & FX_ELEM_RUN_MASK)
					{
					case FX_ELEM_RUN_RELATIVE_TO_WORLD:
						data.m_velocityType = target::PARTICLE_RELATIVE_VELOCITY_TYPE_WORLD;
						break;
					case FX_ELEM_RUN_RELATIVE_TO_OFFSET:
						data.m_velocityType = target::PARTICLE_RELATIVE_VELOCITY_TYPE_RELATIVE_TO_EFFECT_ORIGIN;
						break;
					default:
						data.m_velocityType = target::PARTICLE_RELATIVE_VELOCITY_TYPE_LOCAL;
						break;
					}

					if (elem->elemType == FX_ELEM_TYPE_TRAIL)
					{
						data.m_velocityType = target::PARTICLE_RELATIVE_VELOCITY_TYPE_LOCAL_WITH_BOLT_INFO;
						data.m_useBoltInfo = true;
					}
				}

				void add_init_rotation_module(emitter_build& build)
				{
					const auto& rotation = build.elem->initialRotation;
					if (rotation.base == 0.0f && rotation.amplitude == 0.0f)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_ROTATION, &target::ParticleModuleTypeDef::initRotation);
					data.m_rotationAngle.min = rotation.base;
					data.m_rotationAngle.max = rotation.base + rotation.amplitude;

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_ROTATION_1D_INIT;
				}

				bool is_range_used(const FxFloatRange* ranges)
				{
					return std::any_of(ranges, ranges + 3, [](const FxFloatRange& range) { return range.base != 0.0f || range.amplitude != 0.0f; });
				}

				void add_init_rotation_3d_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!is_range_used(elem->spawnAngles) && !is_range_used(elem->angularVelocity) && !is_cloud(elem))
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_ROTATION_3D, &target::ParticleModuleTypeDef::initRotation3D);
					for (auto i = 0; i < 3; i++)
					{
						data.m_rotationRateMin.v[i] = elem->angularVelocity[i].base * 1000.0f;
						data.m_rotationRateMax.v[i] = (elem->angularVelocity[i].base + elem->angularVelocity[i].amplitude) * 1000.0f;
						data.m_rotationAngleMin.v[i] = elem->spawnAngles[i].base;
						data.m_rotationAngleMax.v[i] = elem->spawnAngles[i].base + elem->spawnAngles[i].amplitude;
					}

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_ROTATION_3D_INIT;
				}

				bool has_nonzero_cylinder(const FxElemDef* elem)
				{
					return (elem->flags & FX_ELEM_SPAWN_OFFSET_MASK) == FX_ELEM_SPAWN_OFFSET_CYLINDER
						&& (elem->spawnOffsetRadius.base != 0.0f || elem->spawnOffsetRadius.amplitude != 0.0f
							|| elem->spawnOffsetHeight.base != 0.0f || elem->spawnOffsetHeight.amplitude != 0.0f);
				}

				bool has_nonzero_sphere(const FxElemDef* elem)
				{
					return (elem->flags & FX_ELEM_SPAWN_OFFSET_MASK) == FX_ELEM_SPAWN_OFFSET_SPHERE
						&& (elem->spawnOffsetRadius.base != 0.0f || elem->spawnOffsetRadius.amplitude != 0.0f);
				}

				void add_init_spawn_shape_box_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!is_range_used(elem->spawnOrigin) && (has_nonzero_cylinder(elem) || has_nonzero_sphere(elem)))
					{
						return;
					}
					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_SPAWN_SHAPE_BOX, &target::ParticleModuleTypeDef::initSpawnShapeBox);
					data.m_axisFlags = target::PARTICLE_MODULE_AXES_FLAG_ALL;

					if ((elem->flags & FX_ELEM_SPAWN_RELATIVE_TO_EFFECT) == 0 && elem->elemType != FX_ELEM_TYPE_TRAIL)
					{
						data.m_flags |= target::PARTICLE_MODULE_FLAG_USE_WORLD_SPACE;
					}

					for (auto i = 0; i < 3; i++)
					{
						data.m_dimensionsMin.v[i] = elem->spawnOrigin[i].base;
						data.m_dimensionsMax.v[i] = elem->spawnOrigin[i].base + elem->spawnOrigin[i].amplitude;
					}

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_SPAWN_SHAPE;
				}

				void add_init_spawn_shape_cylinder_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!has_nonzero_cylinder(elem))
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_SPAWN_SHAPE_CYLINDER, &target::ParticleModuleTypeDef::initSpawnShapeCylinder);
					data.m_axisFlags = target::PARTICLE_MODULE_AXES_FLAG_ALL;

					data.m_hasRotation = true;
					data.m_directionQuat.v[1] = 0.7071067690849304f; // z axis to x axis
					data.m_directionQuat.v[3] = 0.7071067690849304f;
					data.m_radius.min = elem->spawnOffsetRadius.base;
					data.m_radius.max = elem->spawnOffsetRadius.base + elem->spawnOffsetRadius.amplitude;
					data.m_halfHeight = elem->spawnOffsetHeight.amplitude * 0.5f;
					data.unk.v[0] = elem->spawnOffsetHeight.base + data.m_halfHeight;

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_SPAWN_SHAPE;
				}

				void add_init_spawn_shape_sphere_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!has_nonzero_sphere(elem))
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INIT_SPAWN_SHAPE_SPHERE, &target::ParticleModuleTypeDef::initSpawnShapeSphere);
					data.m_axisFlags = target::PARTICLE_MODULE_AXES_FLAG_ALL;

					data.m_radius.min = elem->spawnOffsetRadius.base;
					data.m_radius.max = elem->spawnOffsetRadius.base + elem->spawnOffsetRadius.amplitude;

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_SPAWN_SHAPE;
				}

				void add_color_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!elem->visSamples)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_COLOR_GRAPH, &target::ParticleModuleTypeDef::colorGraph);
					data.m_modulateColorByAlpha = false;

					const auto count = point_count(elem->visStateIntervalCount);
					for (auto& curve : data.m_curves)
					{
						allocate_curve(curve, count, 1.0f, *build.allocator);
					}

					for (auto i = 0; i < count; i++)
					{
						const auto& sample = visual_sample(elem, i);
						for (auto channel = 0; channel < 4; channel++)
						{
							data.m_curves[channel].controlPoints[i].value = color_value(elem, sample.base, channel);
							data.m_curves[channel + 4].controlPoints[i].value = color_value(elem, sample.amplitude, channel);
						}
						for (auto& curve : data.m_curves)
						{
							curve.controlPoints[i].time = point_time(i, count);
						}
					}

					set_inverse_time_deltas(data.m_curves, 8);
					for (auto channel = 0; channel < 4; channel++)
					{
						flag_random_curves(data.m_curves[channel], data.m_curves[channel + 4], data.m_flags);
					}

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_COLOR;
				}

				void add_intensity_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!elem->visSamples || (!is_sprite(elem) && !is_cloud(elem)))
					{
						return;
					}

					const auto count = point_count(elem->visStateIntervalCount);
					auto largest = 0.0f;
					auto is_identity = true;
					for (auto i = 0; i < count; i++)
					{
						const auto& sample = visual_sample(elem, i);
						for (const auto& state : { sample.base, sample.amplitude })
						{
							const auto value = intensity_value(elem, state);
							largest = std::max(largest, value);
							is_identity &= value == 1.0f;
						}
					}

					if (is_identity || !largest)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_INTENSITY_GRAPH, &target::ParticleModuleTypeDef::intensityGraph);
					allocate_curve(data.m_curves[0], count, largest, *build.allocator);
					allocate_curve(data.m_curves[1], count, largest, *build.allocator);
					for (auto i = 0; i < count; i++)
					{
						const auto& sample = visual_sample(elem, i);
						data.m_curves[0].controlPoints[i].time = point_time(i, count);
						data.m_curves[0].controlPoints[i].value = intensity_value(elem, sample.base) / largest;
						data.m_curves[1].controlPoints[i].time = point_time(i, count);
						data.m_curves[1].controlPoints[i].value = intensity_value(elem, sample.amplitude) / largest;
					}

					set_inverse_time_deltas(data.m_curves, 2);
					flag_random_curves(data.m_curves[0], data.m_curves[1], data.m_flags);

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_INTENSITY_CURVE;
				}

				float size_value(const FxElemVisualState& state, const size_channel channel)
				{
					switch (channel)
					{
					case size_channel::width: return state.size[0];
					case size_channel::height: return state.size[1];
					case size_channel::scale: return state.scale;
					default: return 0.0f;
					}
				}

				void add_size_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!elem->visSamples)
					{
						return;
					}

					size_channel axes[3] = { size_channel::none, size_channel::none, size_channel::none };
					if (is_sprite(elem) || is_cloud(elem))
					{
						axes[0] = size_channel::width;
						axes[1] = size_channel::height;
					}
					else if (is_post_spritelight(elem))
					{
						axes[0] = size_channel::width;
						axes[1] = size_channel::scale;
					}
					else
					{
						switch (elem->elemType)
						{
						case FX_ELEM_TYPE_DECAL:
							axes[0] = size_channel::width;
							axes[1] = size_channel::width;
							break;
						case FX_ELEM_TYPE_OMNI_LIGHT:
						case FX_ELEM_TYPE_SPOT_LIGHT:
							axes[0] = size_channel::width;
							axes[1] = size_channel::scale;
							break;
						case FX_ELEM_TYPE_MODEL:
							axes[0] = size_channel::scale;
							axes[1] = size_channel::scale;
							axes[2] = size_channel::scale;
							break;
						default:
							return;
						}
					}

					const auto count = point_count(elem->visStateIntervalCount);

					float scales[3]{};
					for (auto axis = 0; axis < 3; axis++)
					{
						for (auto i = 0; i < count; i++)
						{
							const auto& sample = visual_sample(elem, i);
							const auto base = size_value(sample.base, axes[axis]);
							scales[axis] = std::max({ scales[axis], std::abs(base), std::abs(base + size_value(sample.amplitude, axes[axis])) });
						}
					}

					if (!scales[0] && !scales[1] && !scales[2])
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_SIZE_GRAPH, &target::ParticleModuleTypeDef::sizeGraph);
					for (auto axis = 0; axis < 3; axis++)
					{
						auto& first = data.m_curves[axis];
						auto& second = data.m_curves[axis + 3];

						if (!scales[axis])
						{
							const auto is_light_scale = axes[axis] == size_channel::scale && elem->elemType != FX_ELEM_TYPE_MODEL;
							set_flat_curve(first, 1.0f, is_light_scale ? 1.0f : 0.0f, *build.allocator);
							set_flat_curve(second, 1.0f, is_light_scale ? 1.0f : 0.0f, *build.allocator);
							continue;
						}

						allocate_curve(first, count, scales[axis], *build.allocator);
						allocate_curve(second, count, scales[axis], *build.allocator);
						for (auto i = 0; i < count; i++)
						{
							const auto& sample = visual_sample(elem, i);
							const auto base = size_value(sample.base, axes[axis]);
							first.controlPoints[i].time = point_time(i, count);
							first.controlPoints[i].value = base / scales[axis];
							second.controlPoints[i].time = point_time(i, count);
							second.controlPoints[i].value = (base + size_value(sample.amplitude, axes[axis])) / scales[axis];
						}

						flag_random_curves(first, second, data.m_flags);
					}

					set_inverse_time_deltas(data.m_curves, 6);
				}

				void add_rotation_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!elem->visSamples)
					{
						return;
					}

					const auto count = point_count(elem->visStateIntervalCount);
					const auto rate_per_second = static_cast<float>(count - 1) * 1000.0f;

					auto largest = 0.0f;
					for (auto i = 0; i < count; i++)
					{
						const auto& sample = visual_sample(elem, i);
						largest = std::max({ largest, std::abs(sample.base.rotationDelta), std::abs(sample.amplitude.rotationDelta) });
					}

					const auto scale = largest * rate_per_second * 2.0f;
					if (!scale)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_ROTATION_GRAPH, &target::ParticleModuleTypeDef::rotationGraph);
					data.m_useRotationRate = true;

					allocate_curve(data.m_curves[0], count, scale, *build.allocator);
					allocate_curve(data.m_curves[1], count, scale, *build.allocator);
					for (auto i = 0; i < count; i++)
					{
						const auto& sample = visual_sample(elem, i);
						data.m_curves[0].controlPoints[i].time = point_time(i, count);
						data.m_curves[0].controlPoints[i].value = sample.base.rotationDelta * rate_per_second / scale;
						data.m_curves[1].controlPoints[i].time = point_time(i, count);
						data.m_curves[1].controlPoints[i].value = (sample.base.rotationDelta + sample.amplitude.rotationDelta) * rate_per_second / scale;
					}

					set_inverse_time_deltas(data.m_curves, 2);
					flag_random_curves(data.m_curves[0], data.m_curves[1], data.m_flags);

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_ROTATION_1D_CURVE;
				}

				float length_squared(const float* v)
				{
					return v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
				}

				void add_velocity_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!elem->velSamples)
					{
						return;
					}

					const auto has_local = (elem->flags & FX_ELEM_HAS_VELOCITY_GRAPH_LOCAL) != 0;
					const auto has_world = (elem->flags & FX_ELEM_HAS_VELOCITY_GRAPH_WORLD) != 0;
					if (!has_local && !has_world)
					{
						return;
					}

					const auto count = point_count(elem->velIntervalCount);
					const auto units_per_second = static_cast<float>(count - 1) * 1000.0f;

					const auto emit_velocity = [&](const bool world)
					{
						float scales[3]{};
						for (auto i = 0; i < count; i++)
						{
							const auto& sample = velocity_sample(elem, i);
							const auto& velocity = world ? sample.world.velocity : sample.local.velocity;
							for (auto axis = 0; axis < 3; axis++)
							{
								scales[axis] = std::max({ scales[axis], std::abs(velocity.base[axis]), std::abs(velocity.amplitude[axis]) });
							}
						}

						if (!scales[0] && !scales[1] && !scales[2])
						{
							return;
						}

						auto& data = add_module(build, target::PARTICLE_MODULE_VELOCITY_GRAPH, &target::ParticleModuleTypeDef::velocityGraph);
						if (world)
						{
							data.m_flags |= target::PARTICLE_MODULE_FLAG_USE_WORLD_SPACE;
						}

						for (auto axis = 0; axis < 3; axis++)
						{
							auto& first = data.m_curves[axis];
							auto& second = data.m_curves[axis + 3];

							const auto scale = scales[axis] * units_per_second * 2.0f;
							if (!scale)
							{
								set_flat_curve(first, 0.0f, 1.0f, *build.allocator);
								set_flat_curve(second, 0.0f, 1.0f, *build.allocator);
								continue;
							}

							allocate_curve(first, count, scale, *build.allocator);
							allocate_curve(second, count, scale, *build.allocator);
							for (auto i = 0; i < count; i++)
							{
								const auto& sample = velocity_sample(elem, i);
								const auto& velocity = world ? sample.world.velocity : sample.local.velocity;
								first.controlPoints[i].time = point_time(i, count);
								first.controlPoints[i].value = velocity.base[axis] * units_per_second / scale;
								second.controlPoints[i].time = point_time(i, count);
								second.controlPoints[i].value = (velocity.base[axis] + velocity.amplitude[axis]) * units_per_second / scale;
							}

							flag_random_curves(first, second, data.m_flags);
						}

						set_inverse_time_deltas(data.m_curves, 6);

						build.state_flags |= world ? target::PARTICLE_STATE_DEF_FLAG_HAS_VELOCITY_CURVE_WORLD : target::PARTICLE_STATE_DEF_FLAG_HAS_VELOCITY_CURVE_LOCAL;
					};

					if (has_local)
					{
						emit_velocity(false);
					}
					if (has_world)
					{
						emit_velocity(true);
					}
				}

				void add_gravity_module(emitter_build& build)
				{
					const auto& gravity = build.elem->gravity;
					if (gravity.base == 0.0f && gravity.amplitude == 0.0f)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_GRAVITY, &target::ParticleModuleTypeDef::gravity);
					data.m_gravityPercentage.min = gravity.base;
					data.m_gravityPercentage.max = gravity.base + gravity.amplitude;
				}

				bool wants_ray_cast(const FxElemDef* elem, const target::ParticleEmitterDef* emitter)
				{
					if ((elem->flags & (FX_ELEM_USE_COLLISION | FX_ELEM_USE_MODEL_PHYSICS)) == 0)
					{
						return false;
					}

					const auto reacts = (elem->flags & FX_ELEM_USE_MODEL_PHYSICS) != 0
						|| elem->effectOnImpact.handle
						|| (elem->flags & FX_ELEM_DIE_ON_TOUCH) != 0;
					return reacts && emitter->particleCountMax <= 32;
				}

				void add_physics_ray_cast_module(emitter_build& build)
				{
					const auto elem = build.elem;
					if (!build.ray_cast)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_PHYSICS_RAY_CAST, &target::ParticleModuleTypeDef::physicsRayCast);
					data.m_bounce.min = elem->reflectionFactor.base;
					data.m_bounce.max = elem->reflectionFactor.base + elem->reflectionFactor.amplitude;
					std::memcpy(data.m_bounds.midPoint, elem->collBounds.midPoint, sizeof(data.m_bounds.midPoint));
					std::memcpy(data.m_bounds.halfSize, elem->collBounds.halfSize, sizeof(data.m_bounds.halfSize));
					data.m_useItemClip = elem->useItemClip != 0;

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_RAY_CAST_PHYSICS;
				}

				void add_death_module(emitter_build& build)
				{
					const auto effect = build.elem->effectOnDeath.handle;
					if (!effect)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_TEST_DEATH, &target::ParticleModuleTypeDef::testDeath);
					data.m_moduleIndex = build.test_module_count++;
					set_child_effect(data.m_eventHandlerData.m_linkedAssetList, effect->name, *build.allocator);

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_CHILD_EFFECTS;
				}

				void add_impact_module(emitter_build& build)
				{
					const auto elem = build.elem;
					const auto effect = elem->effectOnImpact.handle;
					const auto dies_on_touch = (elem->flags & FX_ELEM_DIE_ON_TOUCH) != 0;
					if (!build.ray_cast || (elem->flags & FX_ELEM_USE_COLLISION) == 0 || (!effect && !dies_on_touch))
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_TEST_IMPACT, &target::ParticleModuleTypeDef::testImpact);
					data.m_moduleIndex = build.test_module_count++;
					data.m_eventHandlerData.m_kill = dies_on_touch;
					if (effect)
					{
						set_child_effect(data.m_eventHandlerData.m_linkedAssetList, effect->name, *build.allocator);
						build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_CHILD_EFFECTS;
					}

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HANDLE_ON_IMPACT;
				}

				void add_birth_module(emitter_build& build)
				{
					const auto effect = build.elem->effectEmitted.handle;
					if (!effect)
					{
						return;
					}

					auto& data = add_module(build, target::PARTICLE_MODULE_TEST_BIRTH, &target::ParticleModuleTypeDef::testBirth);
					data.m_moduleIndex = build.test_module_count++;
					set_child_effect(data.m_eventHandlerData.m_linkedAssetList, effect->name, *build.allocator);

					build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_CHILD_EFFECTS;
				}

				void move_modules(emitter_build& build, target::ParticleModuleGroupDef& group)
				{
					group.numModules = static_cast<int>(build.modules.size());
					if (group.numModules)
					{
						group.moduleDefs = build.allocator->allocate_array<target::ParticleModuleDef>(build.modules.size());
						std::memcpy(group.moduleDefs, build.modules.data(), sizeof(target::ParticleModuleDef) * build.modules.size());
					}
					build.modules.clear();
				}

				void set_spawn(const FxElemDef* elem, const bool looping, target::ParticleEmitterDef* emitter, emitter_build& build)
				{
					emitter->particleSpawnRate.min = 5.0f;
					emitter->particleSpawnRate.max = 5.0f;
					emitter->particleBurstCount.min = 1;
					emitter->particleBurstCount.max = 1;

					if (!looping)
					{
						const auto a = elem->spawn.oneShot.count.base;
						const auto b = elem->spawn.oneShot.count.base + elem->spawn.oneShot.count.amplitude;
						emitter->particleBurstCount.min = std::max(std::min(a, b), 0);
						emitter->particleBurstCount.max = std::max(std::max(a, b), 0);
						emitter->particleCountMax = std::max<int>(emitter->particleBurstCount.max, 1);
						build.emitter_flags |= target::PARTICLE_EMITTER_DEF_FLAG_USE_BURST_MODE;
						return;
					}

					if (elem->spawn.looping.count == 1)
					{
						emitter->particleBurstCount.min = 1;
						emitter->particleBurstCount.max = 1;
						emitter->particleCountMax = 1;
						build.emitter_flags |= target::PARTICLE_EMITTER_DEF_FLAG_USE_BURST_MODE;
						return;
					}

					const auto interval = std::max(elem->spawn.looping.intervalMsec, 1);
					const auto spawn_rate = 1000.0f / static_cast<float>(interval);
					emitter->particleSpawnRate.min = spawn_rate;
					emitter->particleSpawnRate.max = spawn_rate;

					auto alive_count = static_cast<int>(std::ceil(spawn_rate * emitter->particleLife.max)) + 1;
					if (elem->spawn.looping.count != 0x7FFFFFFF)
					{
						const auto particle_count = std::max(elem->spawn.looping.count, 1);
						const auto emitter_life = static_cast<float>(particle_count * interval) / 1000.0f;
						emitter->emitterLife.min = emitter_life;
						emitter->emitterLife.max = emitter_life;
						alive_count = std::min(alive_count, particle_count);
					}

					emitter->particleCountMax = std::max(alive_count, 1);
				}

				void set_distance_fade(const FxElemDef* elem, target::ParticleEmitterDef* emitter, utils::memory::allocator& allocator)
				{
					const bool has_far = elem->fadeInRange.amplitude > 0.0f;
					const bool has_near = elem->fadeOutRange.amplitude > 0.0f;
					if (!has_far && !has_near)
					{
						return;
					}

					const float far0 = elem->fadeInRange.base;
					const float far1 = far0 + elem->fadeInRange.amplitude;
					const float near0 = elem->fadeOutRange.base;
					const float near1 = near0 + elem->fadeOutRange.amplitude;
					const float max_dist = std::max(has_far ? far1 : 0.0f, has_near ? near1 : 0.0f);
					if (max_dist <= 0.0f)
					{
						return;
					}

					std::vector<float> dists{ 0.0f, max_dist };
					if (has_near)
					{
						dists.push_back(std::clamp(near0, 0.0f, max_dist));
						dists.push_back(std::clamp(near1, 0.0f, max_dist));
					}
					if (has_far)
					{
						dists.push_back(std::clamp(far0, 0.0f, max_dist));
						dists.push_back(std::clamp(far1, 0.0f, max_dist));
					}
					std::sort(dists.begin(), dists.end());

					std::vector<float> pts;
					for (const float d : dists)
					{
						if (pts.empty() || (d - pts.back()) > 1e-3f)
						{
							pts.push_back(d);
						}
					}
					if (pts.size() < 2)
					{
						return;
					}
					pts.front() = 0.0f;
					pts.back() = max_dist;

					emitter->fadeOutMaxDistance = max_dist;
					allocate_curve(emitter->fadeCurveDef, static_cast<int>(pts.size()), 1.0f, allocator);
					for (std::size_t i = 0; i < pts.size(); i++)
					{
						const float d = pts[i];
						const float far_fade = has_far ? std::clamp(1.0f - (d - far0) / elem->fadeInRange.amplitude, 0.0f, 1.0f) : 1.0f;
						const float near_fade = has_near ? std::clamp((d - near0) / elem->fadeOutRange.amplitude, 0.0f, 1.0f) : 1.0f;
						emitter->fadeCurveDef.controlPoints[i].time = (i + 1 == pts.size()) ? 1.0f : (d / max_dist);
						emitter->fadeCurveDef.controlPoints[i].value = std::min(far_fade, near_fade);
					}
					set_inverse_time_deltas(&emitter->fadeCurveDef, 1);
				}

				void convert_emitter(const FxEffectDef* asset, const FxElemDef* elem, const bool looping, target::ParticleEmitterDef* emitter, emitter_build& build)
				{
					build.elem = elem;
					build.state_flags = 0;
					build.emitter_flags = 0;
					build.test_module_count = 0;

					if (is_lit(elem) && max_emissive(elem->visSamples ? elem->visSamples[0].base : FxElemVisualState{}) > 0.0f)
					{
						ZONETOOL_WARNING("Effect \"%s\": lit element with an emissive scale, the emissive part is dropped", asset->name);
					}

					emitter->particleLife.min = static_cast<float>(elem->lifeSpanMsec.base) / 1000.0f;
					emitter->particleLife.max = static_cast<float>(elem->lifeSpanMsec.base + elem->lifeSpanMsec.amplitude) / 1000.0f;
					set_spawn(elem, looping, emitter, build);
					build.ray_cast = wants_ray_cast(elem, emitter);

					emitter->particleDelay.min = static_cast<float>(elem->spawnDelayMsec.base) / 1000.0f;
					emitter->particleDelay.max = static_cast<float>(elem->spawnDelayMsec.base + elem->spawnDelayMsec.amplitude) / 1000.0f;
					emitter->spawnRangeSq.min = elem->spawnRange.base * elem->spawnRange.base;
					emitter->spawnRangeSq.max = (elem->spawnRange.base + elem->spawnRange.amplitude) * (elem->spawnRange.base + elem->spawnRange.amplitude);
					set_distance_fade(elem, emitter, *build.allocator);
					emitter->spawnFrustumCullRadius = elem->spawnFrustumCullRadius;
					emitter->randomSeed = elem->randomSeed;
					emitter->unk2 = 100.0f;

					if (elem->flags & FX_ELEM_DRAW_PAST_FOG)
					{
						build.emitter_flags |= target::PARTICLE_EMITTER_DEF_FLAG_DRAW_PAST_FOG;
					}
					if (elem->flags & FX_ELEM_BLOCK_SIGHT)
					{
						build.state_flags |= target::PARTICLE_STATE_DEF_FLAG_BLOCKS_SIGHT;
					}

					emitter->numStates = 1;
					emitter->stateDefs = build.allocator->allocate<target::ParticleStateDef>();

					const auto state = emitter->stateDefs;
					state->elementType = is_post_spritelight(elem)
						? target::PARTICLE_ELEMENT_TYPE_LIGHT_OMNI
						: (is_sprite_atlas_tail(elem)
							? target::PARTICLE_ELEMENT_TYPE_BILLBOARD_SPRITE
							: convert_elem_type(elem->elemType));
					state->moduleGroupDefs = build.allocator->allocate_array<target::ParticleModuleGroupDef>(target::PARTICLE_MODULE_GROUP_COUNT);

					add_init_spawn_module(build);
					add_init_attributes_module(build);
					add_init_flare_module(build);
					add_init_cloud_module(build);
					add_init_tail_module(build);
					add_init_geo_trail_module(build);
					add_init_omni_light_module(build);
					add_init_spot_light_module(build);
					add_init_model_module(build);
					add_init_runner_module(build);
					add_init_decal_module(build);
					add_init_oriented_sprite_module(build);
					add_init_material_module(build);
					add_init_atlas_module(build);
					add_init_relative_velocity_module(build);
					add_init_rotation_module(build);
					add_init_rotation_3d_module(build);
					add_init_spawn_shape_box_module(build);
					add_init_spawn_shape_cylinder_module(build);
					add_init_spawn_shape_sphere_module(build);
					move_modules(build, state->moduleGroupDefs[target::PARTICLE_MODULE_GROUP_INIT]);

					add_color_module(build);
					add_intensity_module(build);
					add_size_module(build);
					add_rotation_module(build);
					add_velocity_module(build);
					add_gravity_module(build);
					add_physics_ray_cast_module(build);
					move_modules(build, state->moduleGroupDefs[target::PARTICLE_MODULE_GROUP_UPDATE]);

					add_death_module(build);
					add_impact_module(build);
					add_birth_module(build);
					move_modules(build, state->moduleGroupDefs[target::PARTICLE_MODULE_GROUP_TEST]);

					emitter->flags = build.emitter_flags;
					state->flags = build.state_flags;
				}
			}

			std::string asset_name(const std::string& effect_name)
			{
				return "vfx/" + effect_name;
			}

			std::string port_createfx(const std::string& fx_source, const std::string& createfx_source)
			{
				using zonetool::iw7::level_builder::strip_script_comments;

				std::string body;
				std::smatch match;

				const auto fx_text = strip_script_comments(fx_source);
				const std::regex load_fx(R"(level\._effect\s*\[\s*"([^"]+)\"\s*\]\s*=\s*loadfx\s*\(\s*"([^"]+)\"\s*\)\s*;)", std::regex_constants::icase);
				for (auto begin = fx_text.cbegin(); std::regex_search(begin, fx_text.cend(), match, load_fx); begin = match[0].second)
				{
					body += std::format("\n    level._effect[\"{}\"] = loadfx( \"{}\" );", match[1].str(), asset_name(match[2].str()));
				}

				if (body.empty())
				{
					return body;
				}

				const auto createfx_text = strip_script_comments(createfx_source);
				const std::regex statement(R"(ent\s*=\s*(?:[\w\\]+::)?create(\w+)\s*\(\s*("[^"]+\")?\s*\)\s*;)"
					R"(|ent\s+set_origin_and_angles\s*\(\s*(\([^)]*\))\s*,\s*(\([^)]*\))\s*\)\s*;)"
					R"(|ent\.v\s*\[\s*("[^"]+\")\s*\]\s*=\s*([^;]+);)", std::regex_constants::icase);
				auto is_effect = false;
				std::string current_fxid;
				for (auto begin = createfx_text.cbegin(); std::regex_search(begin, createfx_text.cend(), match, statement); begin = match[0].second)
				{
					if (match[1].matched)
					{
						const auto kind = utils::string::to_lower(match[1].str());
						is_effect = match[2].matched && (kind == "oneshoteffect" || kind == "loopeffect");
						if (is_effect)
						{
							current_fxid = utils::string::to_lower(match[2].str());
							body += std::format("\n    ent = scripts\\engine\\utility::create{}( {} );", kind, match[2].str());
						}
					}
					else if (!is_effect)
					{
						continue;
					}
					else if (match[3].matched)
					{
						auto angles = match[4].str();
						if (current_fxid.find("bird_") != std::string::npos)
						{
							const std::regex pitch_270(R"(\(\s*270(?:\.0+)?\s*,)");
							if (std::regex_search(angles, pitch_270))
							{
								angles = "(0, 0, 0)";
							}
						}
						body += std::format("\n    ent.v[\"origin\"] = {};\n    ent.v[\"angles\"] = {};", match[3].str(), angles);
					}
					else
					{
						body += std::format("\n    ent.v[{}] = {};", match[5].str(), match[6].str());
					}
				}

				return body;
			}

			zonetool::iw7::ParticleSystemDef* convert(FxEffectDef* asset, utils::memory::allocator& allocator)
			{
				const auto new_asset = allocator.allocate<zonetool::iw7::ParticleSystemDef>();
				new_asset->name = allocator.duplicate_string(asset_name(asset->name));

				emitter_build build{};
				build.allocator = &allocator;
				build.system_flags = zonetool::iw7::PARTICLE_SYSTEM_DEF_FLAG_KILL_STOPPED_INFINITE_EFFECTS;
				if ((asset->flags & FX_EFFECT_LINK_TO_SUN) != 0)
				{
					build.system_flags |= zonetool::iw7::PARTICLE_SYSTEM_DEF_FLAG_ALIGN_TO_SUN;
				}

				const auto elem_count = asset->elemDefCountLooping + asset->elemDefCountOneShot;
				new_asset->emitterDefs = allocator.allocate_array<zonetool::iw7::ParticleEmitterDef>(std::max(elem_count, 1));
				for (auto i = 0; i < elem_count; i++)
				{
					const auto elem = &asset->elemDefs[i];
					if (is_elem_convertible(asset, elem))
					{
						convert_emitter(asset, elem, i < asset->elemDefCountLooping, &new_asset->emitterDefs[new_asset->numEmitters++], build);
					}
				}

				new_asset->flags = build.system_flags;
				new_asset->version = 15;
				new_asset->occlusionOverrideEmitterIndex = -1;
				new_asset->phaseOptions = zonetool::iw7::PARTICLE_PHASE_OPTION_PHASE_NEVER;
				new_asset->drawFrustumCullRadius = -1.0f;
				new_asset->updateFrustumCullRadius = -1.0f;
				new_asset->sunDistance = 100000.0f;
				new_asset->editorRotation.v[3] = 1.0f;

				return new_asset;
			}

			void dump(FxEffectDef* asset)
			{
				if (!asset || !asset->name || !*asset->name)
				{
					return;
				}
				std::lock_guard lock(g_track_mutex);
				if (seen_effects.insert(asset->name).second)
				{
					pending_effects.push_back(asset);
				}
			}

			void mark_dumped_model(const char* name)
			{
				if (name && *name)
				{
					std::lock_guard lock(g_track_mutex);
					dumped_models.insert(name);
				}
			}

			void mark_dumped_surfs(const char* name)
			{
				if (name && *name)
				{
					std::lock_guard lock(g_track_mutex);
					dumped_surfs.insert(name);
				}
			}

			void mark_dumped_material(const char* name)
			{
				if (name && *name)
				{
					std::lock_guard lock(g_track_mutex);
					dumped_materials.insert(name);
				}
			}

			void mark_dumped_image(const char* name)
			{
				if (name && *name)
				{
					std::lock_guard lock(g_track_mutex);
					dumped_images.insert(name);
				}
			}

			void require_model(const char* name)
			{
				if (name && *name)
				{
					std::lock_guard lock(g_track_mutex);
					required_models.insert(name);
				}
			}

			void require_surfs(const char* name)
			{
				if (name && *name)
				{
					std::lock_guard lock(g_track_mutex);
					required_surfs.insert(name);
				}
			}

			void require_material(const char* name)
			{
				if (name && *name)
				{
					std::lock_guard lock(g_track_mutex);
					required_materials.insert(name);
				}
			}

			void require_image(const char* name)
			{
				if (name && *name)
				{
					std::lock_guard lock(g_track_mutex);
					required_images.insert(name);
				}
			}

			void set_sky_intensity(const float sky_intensity)
			{
				g_fx_sky_intensity = sky_intensity;
			}

			void finish()
			{
				if (pending_effects.empty() && required_models.empty() && required_surfs.empty()
					&& required_materials.empty() && required_images.empty())
				{
					return;
				}

				const std::size_t initial_count = pending_effects.size();
				std::unordered_set<std::string> used_models = required_models;
				std::unordered_set<std::string> used_materials = required_materials;
				std::unordered_set<std::string> mat_used_lit;
				std::unordered_set<std::string> mat_used_unlit;

				const auto queue_child = [&](const FxEffectDef* ref)
				{
					if (!ref || !ref->name || !*ref->name || seen_effects.contains(ref->name))
					{
						return;
					}
					if (auto* loaded = db_find_x_asset_header_safe(ASSET_TYPE_FX, ref->name).fx)
					{
						seen_effects.insert(loaded->name);
						pending_effects.push_back(loaded);
					}
					else
					{
						ZONETOOL_WARNING("Child effect \"%s\" not found in loaded H1 zones", ref->name);
					}
				};

				for (std::size_t idx = 0; idx < pending_effects.size(); idx++)
				{
					const auto* fx = pending_effects[idx];
					const int count = fx->elemDefCountLooping + fx->elemDefCountOneShot;
					for (int i = 0; i < count; i++)
					{
						const auto* elem = &fx->elemDefs[i];
						if (!is_elem_convertible(fx, elem))
						{
							continue;
						}

						if (elem->elemType == FX_ELEM_TYPE_RUNNER)
						{
							for (int v = 0; v < elem->visualCount; v++)
							{
								queue_child(visual_at(elem, v).effectDef.handle);
							}
						}
						queue_child(elem->effectOnDeath.handle);
						queue_child(elem->effectOnImpact.handle);
						queue_child(elem->effectEmitted.handle);

						if (elem->elemType == FX_ELEM_TYPE_MODEL)
						{
							for (int v = 0; v < elem->visualCount; v++)
							{
								if (const auto* mdl = visual_at(elem, v).model; mdl && mdl->name && *mdl->name)
								{
									used_models.insert(mdl->name);
								}
							}
						}
						else if (is_sprite(elem) || is_cloud(elem))
						{
							for (int v = 0; v < elem->visualCount; v++)
							{
								if (const auto* mat = visual_at(elem, v).material; mat && mat->name && *mat->name)
								{
									used_materials.insert(mat->name);
									if (is_sprite(elem))
									{
										(is_lit(elem) ? mat_used_lit : mat_used_unlit).insert(mat->name);
									}
								}
							}
						}
						else if (elem->elemType == FX_ELEM_TYPE_DECAL && elem->visuals.markArray)
						{
							for (int v = 0; v < elem->visualCount; v++)
							{
								for (int m = 0; m < 3; m++)
								{
									if (const auto* mat = elem->visuals.markArray[v].materials[m]; mat && mat->name && *mat->name)
									{
										used_materials.insert(mat->name);
									}
								}
							}
						}
					}
				}

				const auto dump_image_ref = [&](GfxImage* img)
				{
					if (!img || !img->name || !*img->name || dumped_images.contains(img->name))
					{
						return;
					}
					if (!img->pixelData && !img->streamed)
					{
						if (auto* full = db_find_x_asset_header_safe(ASSET_TYPE_IMAGE, img->name).image)
						{
							img = full;
						}
					}
					dumped_images.insert(img->name);
					gfximage::dump(img);
				};

				const auto dump_material_images = [&](Material* mat)
				{
					for (int t = 0; t < mat->textureCount; t++)
					{
						dump_image_ref(mat->textureTable[t].u.image);
					}
				};

				std::size_t extra_models = 0;
				for (const auto& name : used_models)
				{
					if (dumped_models.contains(name))
					{
						continue;
					}
					auto* model = db_find_x_asset_header_safe(ASSET_TYPE_XMODEL, name.c_str()).model;
					if (!model)
					{
						ZONETOOL_WARNING("Effect model \"%s\" not found in loaded H1 zones", name.c_str());
						continue;
					}
					dumped_models.insert(name);
					xmodel::dump(model);
					extra_models++;

					for (int l = 0; l < model->numLods; l++)
					{
						auto* surfs = model->lodInfo[l].modelSurfs;
						if (!surfs || !surfs->name || dumped_surfs.contains(surfs->name))
						{
							continue;
						}
						if (!surfs->surfs)
						{
							surfs = db_find_x_asset_header_safe(ASSET_TYPE_XMODEL_SURFS, surfs->name).modelSurfs;
						}
						if (surfs && surfs->surfs)
						{
							dumped_surfs.insert(surfs->name);
							xsurface::dump(surfs);
						}
					}

					for (int s = 0; s < model->numsurfs; s++)
					{
						auto* mat = model->materialHandles ? model->materialHandles[s] : nullptr;
						if (!mat || !mat->name || dumped_materials.contains(mat->name))
						{
							continue;
						}
						if (!mat->techniqueSet)
						{
							mat = db_find_x_asset_header_safe(ASSET_TYPE_MATERIAL, mat->name).material;
						}
						if (mat)
						{
							dump_material_images(mat);
							dumped_materials.insert(mat->name);
							material::dump(mat);
						}
					}
				}

				std::size_t extra_surfs = 0;
				for (const auto& name : required_surfs)
				{
					if (dumped_surfs.contains(name))
					{
						continue;
					}
					if (auto* surfs = db_find_x_asset_header_safe(ASSET_TYPE_XMODEL_SURFS, name.c_str()).modelSurfs; surfs && surfs->surfs)
					{
						dumped_surfs.insert(name);
						xsurface::dump(surfs);
						extra_surfs++;
					}
				}

				shared_unlit_aliases.clear();
				std::size_t unlit_mats = 0;
				for (const auto& name : used_materials)
				{
					auto* mat = db_find_x_asset_header_safe(ASSET_TYPE_MATERIAL, name.c_str()).material;
					if (!mat)
					{
						ZONETOOL_WARNING("Effect material \"%s\" not found in loaded H1 zones", name.c_str());
						continue;
					}
					dump_material_images(mat);

					const bool used_lit = mat_used_lit.contains(name);
					const bool used_unlit = mat_used_unlit.contains(name);
					const auto ts = source_techset_name(mat);
					const bool is_blend_fx = ts.starts_with("effect_") && ts.find("_add") == std::string_view::npos;

					if (used_unlit && !used_lit && is_blend_fx)
					{
						dumped_materials.insert(name);
						material::dump(mat, true, nullptr);
						unlit_mats++;
					}
					else
					{
						if (!dumped_materials.contains(name))
						{
							dumped_materials.insert(name);
							material::dump(mat, false, nullptr);
						}
						if (used_unlit && used_lit && is_blend_fx)
						{
							const auto alias = name + "_unlit";
							material::dump(mat, true, alias.c_str());
							shared_unlit_aliases.emplace(name, alias);
							unlit_mats++;
						}
					}
				}

				for (const auto& name : required_images)
				{
					if (dumped_images.contains(name))
					{
						continue;
					}
					if (auto* img = db_find_x_asset_header_safe(ASSET_TYPE_IMAGE, name.c_str()).image)
					{
						dumped_images.insert(name);
						gfximage::dump(img);
					}
				}

				for (auto* fx : pending_effects)
				{
					utils::memory::allocator allocator;
					zonetool::iw7::particle_system::dump(convert(fx, allocator));
				}

				ZONETOOL_INFO("Dumped %zu particle systems (%zu from common), %zu extra models, %zu extra surfs, %zu unlit effect materials",
					pending_effects.size(), pending_effects.size() - initial_count, extra_models, extra_surfs, unlit_mats);

				clear();
			}

			void clear()
			{
				pending_effects.clear();
				seen_effects.clear();
				dumped_models.clear();
				dumped_surfs.clear();
				dumped_materials.clear();
				dumped_images.clear();
				required_models.clear();
				required_surfs.clear();
				required_materials.clear();
				required_images.clear();
				shared_unlit_aliases.clear();
				g_fx_sky_intensity = 10.0f;
			}
		}
	}
}
