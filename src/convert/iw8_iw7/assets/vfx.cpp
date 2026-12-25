#include <std_include.hpp>

#include "../include.hpp"
#include "vfx.hpp"
#include "lightdef.hpp"
#include "material.hpp"
#include "xmodel.hpp"

#include <iw7/assets/particle_system.hpp>

namespace zonetool::iw8::converter::iw7::vfx
{
	namespace
	{
		namespace target = zonetool::iw7;

		using dropped_modules = std::set<std::uint16_t>;

		target::float4 convert_float4(const float4& value)
		{
			target::float4 result{};
			std::memcpy(result.v, value.v, sizeof(result.v));
			return result;
		}

		target::ParticleFloatRange convert_range(const ParticleFloatRange& range)
		{
			return {range.min, range.max};
		}

		target::ParticleCurveDef convert_curve(const ParticleCurveDef& curve, utils::memory::allocator& allocator)
		{
			target::ParticleCurveDef result{};
			result.numControlPoints = curve.controlPoints ? curve.numControlPoints : 0;
			result.scale = curve.scale;
			result.controlPoints = allocator.allocate_array<target::ParticleCurveControlPointDef>(result.numControlPoints);

			for (auto i = 0; i < result.numControlPoints; i++)
			{
				result.controlPoints[i].time = curve.controlPoints[i].time;
				result.controlPoints[i].value = curve.controlPoints[i].value;
				result.controlPoints[i].invTimeDelta = curve.controlPoints[i].invTimeDelta;
			}

			return result;
		}

		template <std::size_t Count>
		void convert_curves(const ParticleCurveDef (&curves)[Count], target::ParticleCurveDef (&result)[Count],
			utils::memory::allocator& allocator)
		{
			for (auto i = 0u; i < Count; i++)
			{
				result[i] = convert_curve(curves[i], allocator);
			}
		}

		float evaluate_curve(const ParticleCurveDef& curve)
		{
			return curve.controlPoints && curve.numControlPoints ? curve.controlPoints[0].value * curve.scale : 0.0f;
		}

		target::ParticleSystemDef* convert_child_system(ParticleSystemDef* asset, utils::memory::allocator& allocator);

		target::Material* convert_material(Material* asset, const Particle_MaterialData& data, utils::memory::allocator& allocator)
		{
			const auto name = asset ? material::dump_effect(asset, data) : std::string{};
			if (name.empty())
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::Material>();
			result->name = allocator.duplicate_string(name);
			return result;
		}

		XModel* find_model(XModel* asset)
		{
			const auto loaded = asset->numBones ? nullptr : find_transient_model(asset->name);
			return loaded ? loaded : asset;
		}

		bool convert_linked_assets(const ParticleLinkedAssetListDef& list, const ParticleModuleType type,
			target::ParticleLinkedAssetListDef& result, utils::memory::allocator& allocator)
		{
			result.numAssets = list.assetList ? list.numAssets : 0;
			result.assetList = allocator.allocate_array<target::ParticleLinkedAssetDef>(result.numAssets);

			for (auto i = 0; i < result.numAssets; i++)
			{
				const auto& asset = list.assetList[i];
				auto& converted = result.assetList[i];

				switch (type)
				{
				case PARTICLE_MODULE_INIT_MODEL:
				case PARTICLE_MODULE_INIT_SPAWN_SHAPE_MESH:
					if (asset.model)
					{
						converted.model = allocator.allocate<target::XModel>();
						converted.model->name = asset.model->name;
						xmodel::dump(find_model(asset.model));
					}
					break;
				case PARTICLE_MODULE_INIT_DECAL:
					for (auto j = 0; j < 3; j++)
					{
						if (const auto source = asset.decal.materials[j]; source && material::dump(source))
						{
							converted.decal.materials[j] = allocator.allocate<target::Material>();
							converted.decal.materials[j]->name = source->name;
						}
					}
					break;
				case PARTICLE_MODULE_INIT_LIGHT_OMNI:
				case PARTICLE_MODULE_INIT_LIGHT_SPOT:
					if (asset.lightDef)
					{
						converted.lightDef = allocator.allocate<target::GfxLightDef>();
						converted.lightDef->name = asset.lightDef->name;
						lightdef::dump(asset.lightDef);
					}
					break;
				case PARTICLE_MODULE_INIT_SOUND:
					converted.sound = asset.sound;
					break;
				case PARTICLE_MODULE_INIT_RUNNER:
				case PARTICLE_MODULE_TEST_AGE:
				case PARTICLE_MODULE_TEST_BIRTH:
				case PARTICLE_MODULE_TEST_DEATH:
				case PARTICLE_MODULE_TEST_IMPACT:
					converted.particleSystem = convert_child_system(const_cast<ParticleSystemDef*>(asset.particleSystem), allocator);
					break;
				default:
					return false;
				}
			}

			return true;
		}

		void convert_spawn_shape(const ParticleModuleInitSpawnShape& shape, target::ParticleModuleInitSpawnShape& result)
		{
			result.m_axisFlags = static_cast<char>(shape.m_axisFlags);
			result.m_spawnFlags = static_cast<char>(shape.m_spawnFlags & ~target::PARTICLE_SPAWN_USE_CURVE_VALUES);
			result.m_normalAxisIndex = shape.m_normalAxis;
			result.m_offset = convert_float4(shape.m_calculationOffset);
		}

		void convert_test(const ParticleModuleTest& test, const ParticleModuleType type, target::ParticleModuleTest& result,
			utils::memory::allocator& allocator)
		{
			result.m_moduleIndex = test.m_moduleIndex;
			result.m_useOrientationOptions[0] = static_cast<char>(test.m_useOrientationOptions);
			result.m_useScaleOptions[0] = static_cast<char>(test.m_useScaleOptions);
			result.m_useVelocityOptions[0] = static_cast<char>(test.m_useVelocityOptions);
			result.m_eventHandlerData.m_nextState = test.m_eventHandlerData.m_nextState;
			result.m_eventHandlerData.m_kill = test.m_eventHandlerData.m_kill;
			convert_linked_assets(test.m_eventHandlerData.m_linkedAssetList, type, result.m_eventHandlerData.m_linkedAssetList, allocator);
		}

		std::optional<target::ParticleModuleType> convert_module_data(const ParticleModuleDef& module,
			target::ParticleModuleTypeDef& result, utils::memory::allocator& allocator)
		{
			const auto& data = module.moduleData;

			switch (module.moduleType)
			{
			case PARTICLE_MODULE_INIT_ATLAS:
			{
				const auto& atlas = data.initAtlas;
				result.initAtlas.m_startFrame = atlas.m_startFrame;
				result.initAtlas.m_loopCount = atlas.m_loopCount;
				result.initAtlas.m_randomIndex = atlas.m_randomIndex;
				result.initAtlas.m_playOverLife = atlas.m_playOverLife;

				result.initAtlas.m_playRate = atlas.m_playOverLife ? 0 : static_cast<int>(std::lround(evaluate_curve(atlas.m_curves[0])));
				return target::PARTICLE_MODULE_INIT_ATLAS;
			}
			case PARTICLE_MODULE_INIT_ATTRIBUTES:
			{
				const auto& attributes = data.initAttributes;
				result.initAttributes.m_useNonUniformInterpolationForColor = attributes.m_useNonUniformInterpolationForColor;
				result.initAttributes.m_useNonUniformInterpolationForSize = attributes.m_useNonUniformInterpolationForSize;
				result.initAttributes.m_sizeMin = convert_float4(attributes.m_sizeMin);
				result.initAttributes.m_sizeMax = convert_float4(attributes.m_sizeMax);
				result.initAttributes.m_colorMin = convert_float4(attributes.m_colorMin);
				result.initAttributes.m_colorMax = convert_float4(attributes.m_colorMax);
				result.initAttributes.m_velocityMin = convert_float4(attributes.m_velocityMin);
				result.initAttributes.m_velocityMax = convert_float4(attributes.m_velocityMax);
				return target::PARTICLE_MODULE_INIT_ATTRIBUTES;
			}
			case PARTICLE_MODULE_INIT_BEAM:
			{
				const auto& beam = data.initBeam;
				auto& converted = result.initBeam;
				converted.m_beamFlags = static_cast<target::ParticleModuleInitBeamFlags>(beam.m_beamFlags);
				converted.m_splitDistance = beam.m_splitDistance;
				converted.m_startPos = convert_float4(beam.m_startPos);
				converted.m_endPos = convert_float4(beam.m_endPos);
				converted.m_offset = convert_float4(beam.m_offset);
				converted.m_curvePoint1 = convert_float4(beam.m_curvePoint1);
				converted.m_curvePoint2 = convert_float4(beam.m_curvePoint2);
				converted.m_scrollRateUV = beam.m_scrollRateUV;
				converted.m_scrollRateSpiralGraph = beam.m_scrollRateSpiralGraph;
				converted.m_spiralRepeatDistance = beam.m_spiralRepeatDistance;
				convert_linked_assets(beam.m_linkedAssetList, module.moduleType, converted.m_linkedAssetList, allocator);
				return target::PARTICLE_MODULE_INIT_BEAM;
			}
			case PARTICLE_MODULE_INIT_GEO_TRAIL:
			{
				const auto& trail = data.initGeoTrail;
				auto& converted = result.initGeoTrail;
				converted.m_numPointsMax = trail.m_numPointsMax;
				converted.m_splitDistance = trail.m_splitDistance;
				converted.m_splitAngle = trail.m_splitAngle;
				converted.m_centerOffset = trail.m_centerOffset;
				converted.m_numSheets = trail.m_numSheets;
				converted.m_fadeInDistance = trail.m_fadeInDistance;
				converted.m_fadeOutDistance = trail.m_fadeOutDistance;
				converted.m_tileDistance = trail.m_tileDistance;
				converted.m_tileOffset = convert_range(trail.m_tileOffset);
				converted.m_scrollTime = trail.m_scrollTime;
				converted.m_useLocalVelocity = trail.m_useLocalVelocity;
				converted.m_useVerticalTexture = trail.m_useVerticalTexture;
				converted.m_cameraFacing = trail.m_cameraFacing;
				converted.m_fixLeadingEdge = trail.m_fixLeadingEdge;
				converted.m_clampUVs = trail.m_clampUVs;
				return target::PARTICLE_MODULE_INIT_GEO_TRAIL;
			}
			case PARTICLE_MODULE_INIT_LIGHT_SPOT:
			{
				const auto& spot = data.initLightSpot;
				auto& converted = result.initLightSpot;
				converted.m_fovOuter = spot.m_fovOuter;
				converted.m_fovInner = spot.m_fovInner;
				converted.m_bulbRadius = spot.m_bulbRadius;
				converted.m_bulbLength = spot.m_bulbLength;
				converted.m_brightness = spot.m_brightness;
				converted.m_intensityUV = spot.m_intensityUV;
				converted.m_intensityIR = spot.m_intensityIR;
				converted.m_shadowSoftness = spot.m_shadowSoftness;
				converted.m_shadowBias = spot.m_shadowBias;
				converted.m_shadowArea = spot.m_shadowArea;
				converted.m_shadowNearPlane = spot.m_shadowNearPlane;
				converted.m_toneMappingScaleFactor = spot.m_toneMappingScaleFactor;
				converted.m_disableVolumetric = spot.m_disableVolumetric;
				converted.m_disableShadowMap = spot.m_disableShadowMap;
				converted.m_disableDynamicShadows = spot.m_disableDynamicShadows;
				convert_linked_assets(spot.m_linkedAssetList, module.moduleType, converted.m_linkedAssetList, allocator);
				return target::PARTICLE_MODULE_INIT_LIGHT_SPOT;
			}
			case PARTICLE_MODULE_INIT_SOUND:
				convert_linked_assets(data.initSound.m_linkedAssetList, module.moduleType, result.initSound.m_linkedAssetList, allocator);
				return target::PARTICLE_MODULE_INIT_SOUND;
			case PARTICLE_MODULE_INIT_CAMERA_OFFSET:
				return target::PARTICLE_MODULE_INIT_CAMERA_OFFSET;
			case PARTICLE_MODULE_INIT_FLARE:
			{
				const auto& flare = data.initFlare;
				result.initFlare.m_position = flare.m_position;
				result.initFlare.m_direction = convert_float4(flare.m_direction);
				result.initFlare.m_angularRotCount = flare.m_angularRotCount;
				result.initFlare.m_flareFlags = flare.m_flareFlags;
				result.initFlare.m_depthScaleRange = convert_range(flare.m_depthScaleRange);
				result.initFlare.m_depthScaleValue = convert_range(flare.m_depthScaleValue);
				result.initFlare.m_radialRot = convert_range(flare.m_radialRot);
				result.initFlare.m_radialScaleX = convert_range(flare.m_radialScaleX);
				result.initFlare.m_radialScaleY = convert_range(flare.m_radialScaleY);
				convert_curves(flare.m_curves, result.initFlare.m_curves, allocator);
				return target::PARTICLE_MODULE_INIT_FLARE;
			}
			case PARTICLE_MODULE_INIT_DECAL:
			{
				const auto& decal = data.initDecal;
				result.initDecal.m_lerpColor = convert_float4(decal.m_lerpColor);
				result.initDecal.m_lerpWaitTime = static_cast<unsigned short>(decal.m_projectionAxis << 8); // TODO: iw7 decal layout unproven, stock data has the axis in this byte
				convert_linked_assets(decal.m_linkedAssetList, module.moduleType, result.initDecal.m_linkedAssetList, allocator);
				return target::PARTICLE_MODULE_INIT_DECAL;
			}
			case PARTICLE_MODULE_INIT_LIGHT_OMNI:
			{
				const auto& omni = data.initLightOmni;
				auto& converted = result.initLightOmni;
				converted.m_intensityIR = omni.m_intensityIR;
				converted.m_shadowSoftness = omni.m_shadowSoftness;
				converted.m_shadowBias = omni.m_shadowBias;
				converted.m_shadowArea = omni.m_shadowArea;
				converted.m_tonemappingScaleFactor = omni.m_toneMappingScaleFactor;
				converted.m_disableVolumetric = omni.m_disableVolumetric;
				convert_linked_assets(omni.m_linkedAssetList, module.moduleType, converted.m_linkedAssetList, allocator);
				return target::PARTICLE_MODULE_INIT_LIGHT_OMNI;
			}
			case PARTICLE_MODULE_INIT_MATERIAL:
			{
				const auto& list = data.initMaterial.m_linkedAssetList;
				auto& converted = result.initMaterial.m_linkedAssetList;
				converted.assetList = allocator.allocate_array<target::ParticleLinkedAssetDef>(list.assetList ? list.numAssets : 0);
				for (auto i = 0; list.assetList && i < list.numAssets; i++)
				{
					if (const auto material = convert_material(list.assetList[i].material, data.initMaterial.m_materialData, allocator))
					{
						converted.assetList[converted.numAssets++].material = material;
					}
				}
				return target::PARTICLE_MODULE_INIT_MATERIAL;
			}
			case PARTICLE_MODULE_INIT_MIRROR_TEXTURE:
			{
				const auto& mirror = data.initMirrorTexture;
				result.initMirrorTexture.m_mirrorHorizontal = static_cast<target::ParticleMirrorTextureType>(mirror.m_mirrorHorizontal);
				result.initMirrorTexture.m_mirrorVertical = static_cast<target::ParticleMirrorTextureType>(mirror.m_mirrorVertical);
				return target::PARTICLE_MODULE_INIT_MIRROR_TEXTURE;
			}
			case PARTICLE_MODULE_INIT_MODEL:
			{
				result.initModel.m_usePhysics = data.initModel.m_usePhysics;
				result.initModel.m_motionBlurHQ = data.initModel.m_motionBlurHQ;
				convert_linked_assets(data.initModel.m_linkedAssetList, module.moduleType,
					result.initModel.m_linkedAssetList, allocator);
				return target::PARTICLE_MODULE_INIT_MODEL;
			}
			case PARTICLE_MODULE_INIT_OCCLUSION_QUERY:
			{
				const auto& query = data.initOcclusionQuery;
				result.initOcclusionQuery.m_fadeInTime = query.m_fadeInTime;
				result.initOcclusionQuery.m_fadeOutTime = query.m_fadeOutTime;
				result.initOcclusionQuery.m_worldSize[0] = query.m_scale.min; // iw7 struct has m_scale and m_worldSize swapped
				result.initOcclusionQuery.m_worldSize[1] = query.m_scale.max;
				result.initOcclusionQuery.m_scale = {query.m_worldSize[0], query.m_worldSize[1]};
				return target::PARTICLE_MODULE_INIT_OCCLUSION_QUERY;
			}
			case PARTICLE_MODULE_INIT_ORIENTED_SPRITE:
				result.initOrientedSprite.m_orientationQuat = convert_float4(data.initOrientedSprite.m_orientationQuat);
				return target::PARTICLE_MODULE_INIT_ORIENTED_SPRITE;
			case PARTICLE_MODULE_INIT_PLAYER_FACING:
				return target::PARTICLE_MODULE_INIT_PLAYER_FACING;
			case PARTICLE_MODULE_INIT_RELATIVE_VELOCITY:
				result.initRelativeVelocity.m_velocityType = static_cast<target::ParticleRelativeVelocityType>(data.initRelativeVelocity.m_velocityType);
				result.initRelativeVelocity.m_useBoltInfo = data.initRelativeVelocity.m_useBoltInfo;
				return target::PARTICLE_MODULE_INIT_RELATIVE_VELOCITY;
			case PARTICLE_MODULE_INIT_ROTATION:
				result.initRotation.m_rotationAngle = convert_range(data.initRotation.m_rotationAngle);
				result.initRotation.m_rotationRate = convert_range(data.initRotation.m_rotationRate);
				return target::PARTICLE_MODULE_INIT_ROTATION;
			case PARTICLE_MODULE_INIT_ROTATION_3D:
			{
				const auto& rotation = data.initRotation3D;
				result.initRotation3D.m_rotationAngleMin = convert_float4(rotation.m_rotationAngleMin);
				result.initRotation3D.m_rotationAngleMax = convert_float4(rotation.m_rotationAngleMax);
				result.initRotation3D.m_rotationRateMin = convert_float4(rotation.m_rotationRateMin);
				result.initRotation3D.m_rotationRateMax = convert_float4(rotation.m_rotationRateMax);
				return target::PARTICLE_MODULE_INIT_ROTATION_3D;
			}
			case PARTICLE_MODULE_INIT_RUNNER:
			{
				const auto& runner = data.initRunner;
				result.initRunner.m_useOrientationOptions = runner.m_useOrientationOptions;
				result.initRunner.m_useScaleOptions = runner.m_useScaleOptions;
				result.initRunner.m_useVelocityOptions = runner.m_useVelocityOptions;
				result.initRunner.m_attachToParent = runner.m_attachToParent;
				result.initRunner.m_stopChildOnDeath = runner.m_stopChildOnDeath;
				result.initRunner.m_killChildOnDeath = runner.m_killChildOnDeath;
				result.initRunner.m_legacyOrientationVelocity = runner.m_legacyOrientationVelocity;
				result.initRunner.m_legacyOrientationRotation = runner.m_legacyOrientationRotation;
				convert_linked_assets(runner.m_linkedAssetList, module.moduleType, result.initRunner.m_linkedAssetList, allocator);
				return target::PARTICLE_MODULE_INIT_RUNNER;
			}
			case PARTICLE_MODULE_INIT_SPAWN:
				convert_curves(data.initSpawn.m_curves, result.initSpawn.m_curves, allocator);
				return target::PARTICLE_MODULE_INIT_SPAWN;
			case PARTICLE_MODULE_INIT_SPAWN_SHAPE_BOX:
			{
				const auto& box = data.initSpawnShapeBox;
				auto& converted = result.initSpawnShapeBox;
				convert_spawn_shape(box, converted);
				converted.m_useBeamInfo = box.m_useBeamInfo;
				converted.m_dimensionsMin = convert_float4(box.m_dimensionsMin);
				converted.m_dimensionsMax = convert_float4(box.m_dimensionsMax);
				return target::PARTICLE_MODULE_INIT_SPAWN_SHAPE_BOX;
			}
			case PARTICLE_MODULE_INIT_SPAWN_SHAPE_CYLINDER:
			{
				const auto& cylinder = data.initSpawnShapeCylinder;
				auto& converted = result.initSpawnShapeCylinder;
				convert_spawn_shape(cylinder, converted);
				converted.unk = convert_float4(cylinder.m_offset); // TODO: stock data only, iw7 field unnamed
				converted.m_hasRotation = cylinder.m_hasRotation;
				converted.m_rotateCalculatedOffset = cylinder.m_rotateCalculatedOffset;
				converted.m_halfHeight = cylinder.m_halfHeight;
				converted.m_radius = convert_range(cylinder.m_radius);
				converted.m_directionQuat = convert_float4(cylinder.m_directionQuat);
				return target::PARTICLE_MODULE_INIT_SPAWN_SHAPE_CYLINDER;
			}
			case PARTICLE_MODULE_INIT_SPAWN_SHAPE_ELLIPSOID:
			{
				const auto& ellipsoid = data.initSpawnShapeEllipsoid;
				auto& converted = result.initSpawnShapeEllipsoid;
				convert_spawn_shape(ellipsoid, converted);
				std::memcpy(converted.m_pad, ellipsoid.m_offset.v, sizeof(converted.m_pad));
				converted.m_radiusMin = convert_float4(ellipsoid.m_radiusMin);
				converted.m_radiusMax = convert_float4(ellipsoid.m_radiusMax);
				return target::PARTICLE_MODULE_INIT_SPAWN_SHAPE_ELLIPSOID;
			}
			case PARTICLE_MODULE_INIT_SPAWN_SHAPE_MESH:
			{
				const auto& mesh = data.initSpawnShapeMesh;
				auto& converted = result.initSpawnShapeMesh;
				convert_spawn_shape(mesh, converted);
				converted.m_volumeCubeRoot = mesh.m_volumeCubeRoot;
				convert_linked_assets(mesh.m_linkedAssetList, module.moduleType, converted.m_linkedAssetList, allocator);
				converted.m_numMeshAssets = mesh.m_meshAssetData ? mesh.m_numMeshAssets : 0;
				converted.m_meshAssetData = allocator.allocate_array<target::ParticleSpawnMeshAssetDef>(converted.m_numMeshAssets);
				for (auto i = 0u; i < converted.m_numMeshAssets; i++)
				{
					converted.m_meshAssetData[i].m_numVertsTotal = mesh.m_meshAssetData[i].m_numVertsTotal;
					converted.m_meshAssetData[i].m_numTrisTotal = mesh.m_meshAssetData[i].m_numTrisTotal;
				}
				return target::PARTICLE_MODULE_INIT_SPAWN_SHAPE_MESH;
			}
			case PARTICLE_MODULE_INIT_SPAWN_SHAPE_SPHERE:
			{
				const auto& sphere = data.initSpawnShapeSphere;
				auto& converted = result.initSpawnShapeSphere;
				convert_spawn_shape(sphere, converted);
				converted.m_offset2 = convert_float4(sphere.m_offset);
				converted.m_radius = convert_range(sphere.m_radius);
				return target::PARTICLE_MODULE_INIT_SPAWN_SHAPE_SPHERE;
			}
			case PARTICLE_MODULE_INIT_TAIL:
			{
				const auto& tail = data.initTail;
				result.initTail.m_averagePastVelocities = tail.m_averagePastVelocities;
				result.initTail.m_maxParentSpeed = tail.m_maxParentSpeed;
				result.initTail.m_tailLeading = tail.m_tailLeading;
				result.initTail.m_scaleWithVelocity = tail.m_scaleWithVelocity;
				result.initTail.m_rotateAroundPivot = tail.m_rotateAroundPivot;
				return target::PARTICLE_MODULE_INIT_TAIL;
			}
			case PARTICLE_MODULE_INIT_VOLUMETRIC:
			{
				const auto& volumetric = data.initVolumetric;
				result.initVolumetric.m_density = volumetric.m_density;
				result.initVolumetric.m_falloff = volumetric.m_falloff;
				result.initVolumetric.m_noiseAmplitude = volumetric.m_noiseAmplitude;
				result.initVolumetric.m_noiseMode = volumetric.m_noiseMode;
				return target::PARTICLE_MODULE_INIT_VOLUMETRIC;
			}
			case PARTICLE_MODULE_ATTRACTOR:
			{
				const auto& attractor = data.attractor;
				result.attractor.m_killWhenNear = attractor.m_killWhenNear;
				result.attractor.m_forceMag = attractor.m_forceMag;
				result.attractor.m_nearDistanceSq = attractor.m_nearDistanceSq;
				result.attractor.m_attractPoint = convert_float4(attractor.m_attractPoint);
				return target::PARTICLE_MODULE_ATTRACTOR;
			}
			case PARTICLE_MODULE_COLOR_GRAPH:
				result.colorGraph.m_modulateColorByAlpha = data.colorGraph.m_modulateColorByAlpha;
				convert_curves(data.colorGraph.m_curves, result.colorGraph.m_curves, allocator);
				return target::PARTICLE_MODULE_COLOR_GRAPH;
			case PARTICLE_MODULE_COLOR_LERP:
				result.colorLerp.m_colorBegin = convert_float4(data.colorLerp.m_colorBegin);
				result.colorLerp.m_colorEnd = convert_float4(data.colorLerp.m_colorEnd);
				return target::PARTICLE_MODULE_COLOR_LERP;
			case PARTICLE_MODULE_EMISSION_GRAPH:
				convert_curves(data.emissionGraph.m_curves, result.emissionGraph.m_curves, allocator);
				return target::PARTICLE_MODULE_EMISSION_GRAPH;
			case PARTICLE_MODULE_FORCE:
				result.force.m_forceMin = convert_float4(data.force.m_forceMin);
				result.force.m_forceMax = convert_float4(data.force.m_forceMax);
				return target::PARTICLE_MODULE_FORCE;
			case PARTICLE_MODULE_GRAVITY:
				result.gravity.m_gravityPercentage = convert_range(data.gravity.m_gravityPercentage);
				return target::PARTICLE_MODULE_GRAVITY;
			case PARTICLE_MODULE_INTENSITY_GRAPH:
				convert_curves(data.intensityGraph.m_curves, result.intensityGraph.m_curves, allocator);
				return target::PARTICLE_MODULE_INTENSITY_GRAPH;
			case PARTICLE_MODULE_PARENT_VELOCITY_GRAPH:
				convert_curves(data.parentVelocityGraph.m_curves, result.parentVelocityGraph.m_curves, allocator);
				return target::PARTICLE_MODULE_PARENT_VELOCITY_GRAPH;
			case PARTICLE_MODULE_PHYSICS_RAY_CAST:
			{
				const auto& ray_cast = data.physicsRayCast;
				auto& converted = result.physicsRayCast;
				converted.m_bounce = convert_range(ray_cast.m_bounce);
				std::memcpy(converted.m_bounds.midPoint, ray_cast.m_bounds.midPoint, sizeof(converted.m_bounds.midPoint));
				std::memcpy(converted.m_bounds.halfSize, ray_cast.m_bounds.halfSize, sizeof(converted.m_bounds.halfSize));
				converted.m_useItemClip = ray_cast.m_useItemClip;
				converted.m_useSurfaceType = ray_cast.m_useSurfaceType;
				converted.m_collideWithWater = ray_cast.m_collideWithWater;
				converted.m_ignoreContentItem = ray_cast.m_ignoreContentItem;
				return target::PARTICLE_MODULE_PHYSICS_RAY_CAST;
			}
			case PARTICLE_MODULE_POSITION_GRAPH:
				convert_curves(data.positionGraph.m_curves, result.positionGraph.m_curves, allocator);
				return target::PARTICLE_MODULE_POSITION_GRAPH;
			case PARTICLE_MODULE_ROTATION_GRAPH:
				result.rotationGraph.m_useRotationRate = data.rotationGraph.m_useRotationRate;
				convert_curves(data.rotationGraph.m_curves, result.rotationGraph.m_curves, allocator);
				return target::PARTICLE_MODULE_ROTATION_GRAPH;
			case PARTICLE_MODULE_ROTATION_GRAPH_3D:
				result.rotationGraph3D.m_useRotationRate = data.rotationGraph3D.m_useRotationRate;
				convert_curves(data.rotationGraph3D.m_curves, result.rotationGraph3D.m_curves, allocator);
				return target::PARTICLE_MODULE_ROTATION_GRAPH_3D;
			case PARTICLE_MODULE_SIZE_GRAPH:
				convert_curves(data.sizeGraph.m_curves, result.sizeGraph.m_curves, allocator);
				result.sizeGraph.m_sizeBegin = convert_float4(data.sizeGraph.m_sizeBegin);
				result.sizeGraph.m_sizeEnd = convert_float4(data.sizeGraph.m_sizeEnd);
				return target::PARTICLE_MODULE_SIZE_GRAPH;
			case PARTICLE_MODULE_SIZE_LERP:
				result.sizeLerp.m_sizeBegin = convert_float4(data.sizeLerp.m_sizeBegin);
				result.sizeLerp.m_sizeEnd = convert_float4(data.sizeLerp.m_sizeEnd);
				return target::PARTICLE_MODULE_SIZE_LERP;
			case PARTICLE_MODULE_VELOCITY_GRAPH:
				convert_curves(data.velocityGraph.m_curves, result.velocityGraph.m_curves, allocator);
				result.velocityGraph.m_velocityBegin = convert_float4(data.velocityGraph.m_velocityBegin);
				result.velocityGraph.m_velocityEnd = convert_float4(data.velocityGraph.m_velocityEnd);
				return target::PARTICLE_MODULE_VELOCITY_GRAPH;
			case PARTICLE_MODULE_TEST_AGE:
				convert_test(data.testAge, module.moduleType, result.testAge, allocator);
				result.testAge.m_age = data.testAge.m_age;
				return target::PARTICLE_MODULE_TEST_AGE;
			case PARTICLE_MODULE_TEST_BIRTH:
				convert_test(data.testBirth, module.moduleType, result.testBirth, allocator);
				return target::PARTICLE_MODULE_TEST_BIRTH;
			case PARTICLE_MODULE_TEST_DEATH:
				convert_test(data.testDeath, module.moduleType, result.testDeath, allocator);
				return target::PARTICLE_MODULE_TEST_DEATH;
			case PARTICLE_MODULE_TEST_IMPACT:
				convert_test(data.testImpact, module.moduleType, result.testImpact, allocator);
				return target::PARTICLE_MODULE_TEST_IMPACT;
			case PARTICLE_MODULE_EMISSIVE_GRAPH:
				for (auto i = 0; i < 2; i++)
				{
					result.emissiveGraph.m_curves[i] = convert_curve(data.emissiveGraph.m_curves[i * 5 + 3], allocator);
				}
				return target::PARTICLE_MODULE_EMISSIVE_GRAPH;
			default:
				return {};
			}
		}

		void convert_group(const ParticleModuleGroupDef& group, target::ParticleModuleGroupDef& result,
			dropped_modules& dropped, utils::memory::allocator& allocator)
		{
			result.disabled = group.disabled;
			result.moduleDefs = allocator.allocate_array<target::ParticleModuleDef>(group.moduleDefs ? group.numModules : 0);

			for (auto i = 0; group.moduleDefs && i < group.numModules; i++)
			{
				const auto& module = group.moduleDefs[i];
				auto& converted = result.moduleDefs[result.numModules];
				const auto type = convert_module_data(module, converted.moduleData, allocator);
				if (!type)
				{
					dropped.insert(module.moduleType);
					continue;
				}

				converted.moduleType = *type;
				converted.moduleData.moduleBase.type = *type;
				converted.moduleData.moduleBase.m_flags = module.moduleData.moduleBase.m_flags;
				result.numModules++;
			}
		}

		template <typename Predicate>
		bool has_module(const target::ParticleStateDef& state, Predicate&& predicate)
		{
			for (auto i = 0; i < 3; i++)
			{
				const auto& group = state.moduleGroupDefs[i];
				for (auto j = 0; j < group.numModules; j++)
				{
					if (predicate(group.moduleDefs[j].moduleType))
					{
						return true;
					}
				}
			}

			return false;
		}

		bool is_spawn_shape(const target::ParticleModuleType type)
		{
			return type >= target::PARTICLE_MODULE_INIT_SPAWN_SHAPE_BOX && type <= target::PARTICLE_MODULE_INIT_SPAWN_SHAPE_SPHERE;
		}

		unsigned int convert_element_type(const unsigned int type)
		{
			return type < PARTICLE_ELEMENT_TYPE_DECAL ? type : type + 2; // cloud, spark cloud
		}

		unsigned long long convert_state_flags(const unsigned long long flags)
		{
			return ((flags & 0x3FF) | ((flags & ~0x3FFull) << 2)) & 0xFFFFFFFFFull;
		}

		void scale_light_intensity(target::ParticleStateDef& state, const float scale)
		{
			for (auto i = 0; i < 3; i++)
			{
				auto& group = state.moduleGroupDefs[i];
				for (auto j = 0; j < group.numModules; j++)
				{
					auto& module = group.moduleDefs[j];
					auto& data = module.moduleData;
					switch (module.moduleType)
					{
					case target::PARTICLE_MODULE_INIT_ATTRIBUTES:
						data.initAttributes.m_sizeMin.v[1] *= scale;
						data.initAttributes.m_sizeMax.v[1] *= scale;
						break;
					case target::PARTICLE_MODULE_SIZE_GRAPH:
						data.sizeGraph.m_curves[1].scale *= scale;
						data.sizeGraph.m_curves[4].scale *= scale;
						data.sizeGraph.m_sizeBegin.v[1] *= scale;
						data.sizeGraph.m_sizeEnd.v[1] *= scale;
						break;
					case target::PARTICLE_MODULE_SIZE_LERP:
						data.sizeLerp.m_sizeBegin.v[1] *= scale;
						data.sizeLerp.m_sizeEnd.v[1] *= scale;
						break;
					default:
						break;
					}
				}
			}
		}

		void convert_to_square_root(target::ParticleCurveDef& curve)
		{
			curve.scale = std::sqrt(std::max(curve.scale, 0.0f));
			for (auto i = 0; i < curve.numControlPoints; i++)
			{
				curve.controlPoints[i].value = std::sqrt(std::max(curve.controlPoints[i].value, 0.0f));
			}
		}

		target::ParticleModuleDef* find_module(target::ParticleStateDef& state, const target::ParticleModuleType type)
		{
			for (auto i = 0; i < 3; i++)
			{
				auto& group = state.moduleGroupDefs[i];
				for (auto j = 0; j < group.numModules; j++)
				{
					if (group.moduleDefs[j].moduleType == type)
					{
						return &group.moduleDefs[j];
					}
				}
			}

			return nullptr;
		}

		const ParticleModuleDef* find_source_module(const ParticleStateDef& state, const ParticleModuleType type)
		{
			for (auto i = 0; state.moduleGroupDefs && i < 3; i++)
			{
				const auto& group = state.moduleGroupDefs[i];
				for (auto j = 0; group.moduleDefs && j < group.numModules; j++)
				{
					if (group.moduleDefs[j].moduleType == type)
					{
						return &group.moduleDefs[j];
					}
				}
			}

			return nullptr;
		}

		template <typename Predicate>
		bool uses_material(const ParticleStateDef& state, Predicate&& predicate)
		{
			const auto* module = find_source_module(state, PARTICLE_MODULE_INIT_MATERIAL);
			if (!module)
			{
				return false;
			}

			const auto& list = module->moduleData.initMaterial.m_linkedAssetList;
			return std::any_of(list.assetList, list.assetList + (list.assetList ? list.numAssets : 0), [&](const ParticleLinkedAssetDef& asset)
			{
				return asset.material && predicate(asset.material, module->moduleData.initMaterial.m_materialData);
			});
		}

		void add_module(target::ParticleModuleGroupDef& group, const target::ParticleModuleDef& module, utils::memory::allocator& allocator)
		{
			const auto modules = allocator.allocate_array<target::ParticleModuleDef>(group.numModules + 1);
			std::copy_n(group.moduleDefs, group.numModules, modules);
			modules[group.numModules++] = module;
			group.moduleDefs = modules;
		}

		target::ParticleCurveDef constant_curve(const float value, utils::memory::allocator& allocator)
		{
			target::ParticleCurveDef result{};
			result.numControlPoints = 2;
			result.scale = value;
			result.controlPoints = allocator.allocate_array<target::ParticleCurveControlPointDef>(2);
			result.controlPoints[0] = {0.0f, 1.0f, 0.0f};
			result.controlPoints[1] = {1.0f, 1.0f, 1.0f};
			return result;
		}

		void convert_unlit_color(const ParticleStateDef& state, target::ParticleStateDef& result, utils::memory::allocator& allocator)
		{
			const auto* emissive = find_source_module(state, PARTICLE_MODULE_EMISSIVE_GRAPH);
			auto* color = find_module(result, target::PARTICLE_MODULE_COLOR_GRAPH);
			if (!color)
			{
				target::ParticleModuleDef module{};
				module.moduleType = target::PARTICLE_MODULE_COLOR_GRAPH;
				module.moduleData.moduleBase.type = target::PARTICLE_MODULE_COLOR_GRAPH;
				for (auto& curve : module.moduleData.colorGraph.m_curves)
				{
					curve = constant_curve(1.0f, allocator);
				}

				add_module(result.moduleGroupDefs[target::PARTICLE_MODULE_GROUP_UPDATE], module, allocator);
				color = find_module(result, target::PARTICLE_MODULE_COLOR_GRAPH);
			}

			auto& flags = color->moduleData.colorGraph.m_flags;
			if (emissive && emissive->moduleData.emissiveGraph.m_flags & target::PARTICLE_MODULE_FLAG_RANDOMIZE_BETWEEN_CURVES
				&& !(flags & target::PARTICLE_MODULE_FLAG_RANDOMIZE_BETWEEN_CURVES))
			{
				flags |= target::PARTICLE_MODULE_FLAG_RANDOMIZE_BETWEEN_CURVES;
				color->moduleData.colorGraph.m_curves[7] = color->moduleData.colorGraph.m_curves[3];
			}

			for (auto i = 0; i < 2; i++)
			{
				for (auto channel = 0; channel < 3; channel++)
				{
					color->moduleData.colorGraph.m_curves[i * 4 + channel] = emissive
						? convert_curve(emissive->moduleData.emissiveGraph.m_curves[i * 5 + channel], allocator) : constant_curve(1.0f, allocator);
				}
			}

			result.flags |= target::PARTICLE_STATE_DEF_FLAG_HAS_COLOR;
		}

		void convert_state(const ParticleStateDef& state, target::ParticleStateDef& result, dropped_modules& dropped,
			utils::memory::allocator& allocator)
		{
			result.elementType = convert_element_type(state.elementType);
			result.flags = convert_state_flags(state.flags);
			result.moduleGroupDefs = allocator.allocate_array<target::ParticleModuleGroupDef>(3);

			for (auto i = 0; state.moduleGroupDefs && i < 3; i++)
			{
				convert_group(state.moduleGroupDefs[i], result.moduleGroupDefs[i], dropped, allocator);
			}

			if (state.elementType == PARTICLE_ELEMENT_TYPE_LIGHT_OMNI || state.elementType == PARTICLE_ELEMENT_TYPE_LIGHT_SPOT)
			{
				scale_light_intensity(result, 56.0f); // stock iw7 / iw8 omni intensity
			}
			else if (auto* intensity = find_module(result, target::PARTICLE_MODULE_INTENSITY_GRAPH))
			{
				convert_to_square_root(intensity->moduleData.intensityGraph.m_curves[0]);
				convert_to_square_root(intensity->moduleData.intensityGraph.m_curves[1]);
			}

			if (uses_material(state, material::is_lit_effect))
			{
				result.flags |= target::PARTICLE_STATE_DEF_FLAG_GPU_LIGHTING;
				if (uses_material(state, material::is_directional_effect))
				{
					result.flags |= target::PARTICLE_STATE_DEF_FLAG_GPU_LIGHTING_ATLAS_1;
				}
			}

			if (uses_material(state, material::is_unlit_effect))
			{
				convert_unlit_color(state, result, allocator);
			}

			if (!has_module(result, is_spawn_shape))
			{
				result.flags &= ~static_cast<unsigned long long>(target::PARTICLE_STATE_DEF_FLAG_HAS_SPAWN_SHAPE);
			}

			if (!has_module(result, [](const auto type) { return type == target::PARTICLE_MODULE_INIT_SOUND; }))
			{
				result.flags &= ~static_cast<unsigned long long>(target::PARTICLE_STATE_DEF_FLAG_PLAY_SOUNDS);
			}
		}

		void convert_emitter(const ParticleEmitterDef& emitter, target::ParticleEmitterDef& result, dropped_modules& dropped,
			utils::memory::allocator& allocator)
		{
			result.numStates = emitter.stateDefs ? emitter.numStates : 0;
			result.stateDefs = allocator.allocate_array<target::ParticleStateDef>(result.numStates);

			for (auto i = 0; i < result.numStates; i++)
			{
				convert_state(emitter.stateDefs[i], result.stateDefs[i], dropped, allocator);
			}

			result.particleSpawnRate = convert_range(emitter.particleSpawnRate);
			result.particleLife = convert_range(emitter.particleLife);
			result.particleDelay = convert_range(emitter.particleDelay);
			result.particleCountMax = emitter.particleCountMax;
			result.particleBurstCount = {emitter.particleBurstCount.min, emitter.particleBurstCount.max};
			result.emitterLife = convert_range(emitter.emitterLife);
			result.emitterDelay = convert_range(emitter.emitterDelay);
			result.randomSeed = emitter.randomSeed;
			result.spawnRangeSq = convert_range(emitter.spawnRangeSq);
			result.fadeOutMaxDistance = emitter.fadeOutMaxDistance;
			result.fadeCurveDef = convert_curve(emitter.fadeCurveDef, allocator);
			result.spawnFrustumCullRadius = emitter.spawnFrustumCullRadius;
			result.flags = emitter.flags & 0xFFF; // stock flags
			result.gravityOptions = static_cast<target::ParticleGravityOptions>(emitter.gravityOptions);

			for (auto i = 0; i < 4; i++)
			{
				result.groupIDs[i] = static_cast<int>(emitter.groupIDs[i]);
			}

			result.unk1 = emitter.emitByDistanceDensity.min;
			result.unk2 = emitter.emitByDistanceDensity.max;
			result.particleSpawnShapeRange = convert_range(emitter.particleSpawnShapeRange);
		}

		bool is_view_mode_emitter(const ParticleEmitterDef& emitter) // no IW7 night vision or thermal view
		{
			if (emitter.flags & (PARTICLE_EMITTER_DEF_FLAG_NVG_ON | PARTICLE_EMITTER_DEF_FLAG_THERMAL_ON))
			{
				return true;
			}

			return std::any_of(emitter.stateDefs, emitter.stateDefs + (emitter.stateDefs ? emitter.numStates : 0), [](const ParticleStateDef& state)
			{
				const auto* module = find_source_module(state, PARTICLE_MODULE_INIT_MATERIAL);
				return module && module->moduleData.initMaterial.m_renderOptions == PARTICLE_RENDER_OPTION_THERMAL_VIEW_ONLY;
			});
		}

		bool is_drawable(target::ParticleEmitterDef& emitter)
		{
			return std::all_of(emitter.stateDefs, emitter.stateDefs + emitter.numStates, [](target::ParticleStateDef& state)
			{
				const auto* module = find_module(state, target::PARTICLE_MODULE_INIT_MATERIAL);
				return state.elementType != target::PARTICLE_ELEMENT_TYPE_VECTOR_FIELD
					&& (!module || module->moduleData.initMaterial.m_linkedAssetList.numAssets);
			});
		}

		target::ParticleSystemDef* convert(const ParticleSystemDef* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::ParticleSystemDef>();
			result->name = asset->name;
			result->version = asset->version;
			result->flags = asset->flags & 0x1FFFFF; // stock flags
			result->phaseOptions = static_cast<target::ParticlePhaseOptions>(asset->phaseOptions);
			result->drawFrustumCullRadius = asset->drawFrustumCullRadius;
			result->updateFrustumCullRadius = asset->updateFrustumCullRadius;
			result->sunDistance = asset->sunDistance;
			result->preRollMSec = asset->preRollMSec;
			result->editorPosition = convert_float4(asset->editorPosition);
			result->editorRotation = convert_float4(asset->editorRotation);
			result->gameTweakPosition = convert_float4(asset->gameTweakPosition);
			result->gameTweakRotation = convert_float4(asset->gameTweakRotation);

			const auto num_emitters = asset->emitterDefs ? asset->numEmitters : 0;
			std::vector<int> emitter_index(num_emitters, -1);

			dropped_modules dropped;

			result->emitterDefs = allocator.allocate_array<target::ParticleEmitterDef>(num_emitters);
			for (auto i = 0; i < num_emitters; i++)
			{
				if (is_view_mode_emitter(asset->emitterDefs[i]))
				{
					continue;
				}

				auto& emitter = result->emitterDefs[result->numEmitters];
				convert_emitter(asset->emitterDefs[i], emitter, dropped, allocator);
				if (!is_drawable(emitter))
				{
					ZONETOOL_WARNING("VFX \"%s\": emitter %d has no IW7 conversion, dropped", asset->name, i);
					emitter = {};
					continue;
				}

				emitter_index[i] = result->numEmitters++;
			}

			for (const auto type : dropped)
			{
				ZONETOOL_WARNING("VFX \"%s\": IW8 module type 0x%X has no IW7 conversion, dropped", asset->name, type);
			}

			const auto remap_emitter = [&](const int index)
			{
				return index >= 0 && index < num_emitters ? emitter_index[index] : index;
			};

			result->occlusionOverrideEmitterIndex = remap_emitter(asset->occlusionOverrideEmitterIndex);

			const auto num_nodes = asset->scriptedInputNodeDefs ? asset->numScriptedInputNodes : 0;
			result->scriptedInputNodeDefs = allocator.allocate_array<target::ParticleScriptedInputNodeDef>(num_nodes);
			for (auto i = 0; i < num_nodes; i++)
			{
				const auto& node = asset->scriptedInputNodeDefs[i];
				const auto emitter = remap_emitter(static_cast<int>(node.nodeBase.m_emitterIndex));
				if (emitter < 0)
				{
					continue;
				}

				auto& converted = result->scriptedInputNodeDefs[result->numScriptedInputNodes++];
				converted.nodeBase.m_type = static_cast<target::ParticleScriptedInputNodeType>(node.nodeBase.m_type);
				converted.nodeBase.m_flags = node.nodeBase.m_flags;
				converted.nodeBase.m_emitterIndex = emitter;

				if (node.nodeBase.m_type == PARTICLE_SCRIPTED_INPUT_NODE_KVP)
				{
					converted.KVP.m_inputRecord.key = static_cast<target::ParticleScriptedInputKey>(node.KVP.m_inputRecord.key);
					converted.KVP.m_inputRecord.dirty = node.KVP.m_inputRecord.dirty;
					converted.KVP.m_inputRecord.value = node.KVP.m_inputRecord.value;
				}
			}

			return result;
		}

		ParticleSystemDef* find_loaded(ParticleSystemDef* asset)
		{
			if (!asset->emitterDefs)
			{
				if (const auto loaded = static_cast<ParticleSystemDef*>(db_find_asset(ASSET_TYPE_VFX, asset->name)))
				{
					return loaded;
				}
			}

			return asset;
		}

		target::ParticleSystemDef* convert_child_system(ParticleSystemDef* asset, utils::memory::allocator& allocator)
		{
			if (!asset)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::ParticleSystemDef>();
			result->name = asset->name;
			dump(asset);
			return result;
		}
	}

	void dump(ParticleSystemDef* asset)
	{
		if (!asset || !mark_dumped(ASSET_TYPE_VFX, asset->name))
		{
			return;
		}

		asset = find_loaded(asset);

		utils::memory::allocator allocator;
		zonetool::iw7::particle_system::dump(convert(asset, allocator));
		add_csv_row("vfx", asset->name);
	}
}
