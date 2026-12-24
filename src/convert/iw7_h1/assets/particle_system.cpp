#include <std_include.hpp>

#include "../include.hpp"
#include "particle_system.hpp"
#include "material.hpp"
#include "scriptfile.hpp"
#include "xmodel.hpp"

namespace zonetool::iw7::converter::h1::particle_system
{
	namespace
	{
		namespace target = zonetool::h1;

		std::unordered_set<std::string> dumped_effects;
		std::map<std::string, int> skipped_elements;
		std::map<int, int> skipped_modules;

		struct emitter_source
		{
			const ParticleEmitterDef* emitter;
			const ParticleStateDef* state;
			std::unordered_map<int, const ParticleModuleTypeDef*> modules;

			template <typename T>
			const T* find(const ParticleModuleType type, T ParticleModuleTypeDef::* data) const
			{
				const auto module = this->modules.find(type);
				return module != this->modules.end() ? &(module->second->*data) : nullptr;
			}
		};

		struct sample_range
		{
			float base;
			float amplitude;
		};

		float curve_value(const ParticleCurveDef& curve, const float time)
		{
			if (!curve.controlPoints || curve.numControlPoints <= 0)
			{
				return 0.0f;
			}

			const auto points = curve.controlPoints;
			if (time <= points[0].time || curve.numControlPoints == 1)
			{
				return points[0].value * curve.scale;
			}

			for (auto i = 1; i < curve.numControlPoints; i++)
			{
				if (time <= points[i].time)
				{
					const auto span = points[i].time - points[i - 1].time;
					const auto lerp = span > 0.0f ? (time - points[i - 1].time) / span : 1.0f;
					return (points[i - 1].value + (points[i].value - points[i - 1].value) * lerp) * curve.scale;
				}
			}

			return points[curve.numControlPoints - 1].value * curve.scale;
		}

		sample_range curve_range(const ParticleCurveDef& first, const ParticleCurveDef& second, const unsigned int flags, const float time)
		{
			const auto base = curve_value(first, time);
			const auto other = (flags & PARTICLE_MODULE_FLAG_RANDOMIZE_BETWEEN_CURVES) ? curve_value(second, time) : base;
			return {base, other - base};
		}

		int curve_intervals(const ParticleCurveDef* curves, const int count)
		{
			auto intervals = 1;
			for (auto i = 0; i < count; i++)
			{
				intervals = std::max(intervals, curves[i].numControlPoints - 1);
			}

			return intervals;
		}

		emitter_source read_emitter(const ParticleEmitterDef* emitter)
		{
			emitter_source source{emitter, emitter->stateDefs, {}};
			if (!source.state || !source.state->moduleGroupDefs)
			{
				return source;
			}

			for (auto group = 0; group < PARTICLE_MODULE_GROUP_COUNT; group++)
			{
				const auto& module_group = source.state->moduleGroupDefs[group];
				for (auto i = 0; i < module_group.numModules; i++)
				{
					const auto& module = module_group.moduleDefs[i];
					if ((module.moduleData.moduleBase.m_flags & PARTICLE_MODULE_FLAG_DISABLED) == 0)
					{
						source.modules.try_emplace(module.moduleType, &module.moduleData);
					}
				}
			}

			return source;
		}

		std::optional<target::FxElemType> convert_elem_type(const unsigned int type)
		{
			switch (type)
			{
			case PARTICLE_ELEMENT_TYPE_BILLBOARD_SPRITE: return target::FX_ELEM_TYPE_SPRITE_BILLBOARD;
			case PARTICLE_ELEMENT_TYPE_ORIENTED_SPRITE: return target::FX_ELEM_TYPE_SPRITE_ORIENTED;
			case PARTICLE_ELEMENT_TYPE_TAIL: return target::FX_ELEM_TYPE_TAIL;
			case PARTICLE_ELEMENT_TYPE_CLOUD: return target::FX_ELEM_TYPE_CLOUD;
			case PARTICLE_ELEMENT_TYPE_SPARK_CLOUD: return target::FX_ELEM_TYPE_SPARK_CLOUD;
			case PARTICLE_ELEMENT_TYPE_MODEL: return target::FX_ELEM_TYPE_MODEL;
			case PARTICLE_ELEMENT_TYPE_LIGHT_OMNI: return target::FX_ELEM_TYPE_OMNI_LIGHT;
			case PARTICLE_ELEMENT_TYPE_DECAL: return target::FX_ELEM_TYPE_DECAL;
			case PARTICLE_ELEMENT_TYPE_RUNNER: return target::FX_ELEM_TYPE_RUNNER;
			default: return std::nullopt;
			}
		}

		const char* element_type_name(const unsigned int type)
		{
			switch (type)
			{
			case PARTICLE_ELEMENT_TYPE_BEAM: return "beam";
			case PARTICLE_ELEMENT_TYPE_FLARE: return "flare";
			case PARTICLE_ELEMENT_TYPE_GEO_TRAIL: return "geo trail";
			case PARTICLE_ELEMENT_TYPE_LIGHT_SPOT: return "spot light";
			case PARTICLE_ELEMENT_TYPE_VECTOR_FIELD: return "vector field";
			case PARTICLE_ELEMENT_TYPE_VOLUMETRIC: return "volumetric";
			default: return "unknown";
			}
		}

		bool is_sprite(const target::FxElemType type)
		{
			return type == target::FX_ELEM_TYPE_SPRITE_BILLBOARD || type == target::FX_ELEM_TYPE_SPRITE_ORIENTED
				|| type == target::FX_ELEM_TYPE_TAIL || type == target::FX_ELEM_TYPE_CLOUD || type == target::FX_ELEM_TYPE_SPARK_CLOUD;
		}

		template <typename T>
		T* name_reference(const char* name, utils::memory::allocator& allocator)
		{
			const auto reference = allocator.allocate<T>();
			reference->name = allocator.duplicate_string(name);
			return reference;
		}

		const ParticleLinkedAssetListDef* visual_list(const emitter_source& source, const target::FxElemType type)
		{
			switch (type)
			{
			case target::FX_ELEM_TYPE_MODEL:
				if (const auto model = source.find(PARTICLE_MODULE_INIT_MODEL, &ParticleModuleTypeDef::initModel))
				{
					return &model->m_linkedAssetList;
				}
				return nullptr;
			case target::FX_ELEM_TYPE_RUNNER:
				if (const auto runner = source.find(PARTICLE_MODULE_INIT_RUNNER, &ParticleModuleTypeDef::initRunner))
				{
					return &runner->m_linkedAssetList;
				}
				return nullptr;
			case target::FX_ELEM_TYPE_DECAL:
				if (const auto decal = source.find(PARTICLE_MODULE_INIT_DECAL, &ParticleModuleTypeDef::initDecal))
				{
					return &decal->m_linkedAssetList;
				}
				return nullptr;
			case target::FX_ELEM_TYPE_OMNI_LIGHT:
				return nullptr;
			default:
				if (const auto material = source.find(PARTICLE_MODULE_INIT_MATERIAL, &ParticleModuleTypeDef::initMaterial))
				{
					return &material->m_linkedAssetList;
				}
				return nullptr;
			}
		}

		target::FxEffectDef* effect_reference(const ParticleSystemDef* effect, utils::memory::allocator& allocator)
		{
			if (!effect || !effect->name)
			{
				return nullptr;
			}

			dump_used(effect->name);
			return name_reference<target::FxEffectDef>(effect->name, allocator);
		}

		target::FxElemVisuals convert_visual(const ParticleLinkedAssetDef& asset, const target::FxElemType type, utils::memory::allocator& allocator)
		{
			target::FxElemVisuals visual{};
			switch (type)
			{
			case target::FX_ELEM_TYPE_MODEL:
				if (asset.model && asset.model->name)
				{
					xmodel::dump_used(asset.model->name);
					visual.model = name_reference<target::XModel>(asset.model->name, allocator);
				}
				break;
			case target::FX_ELEM_TYPE_RUNNER:
				visual.effectDef.handle = effect_reference(asset.particleSystem, allocator);
				break;
			default:
				if (asset.material && asset.material->name)
				{
					material::dump_used(asset.material->name);
					visual.material = name_reference<target::Material>(asset.material->name, allocator);
				}
				break;
			}

			return visual;
		}

		bool set_visuals(const emitter_source& source, target::FxElemDef* elem, utils::memory::allocator& allocator)
		{
			const auto list = visual_list(source, elem->elemType);
			if (elem->elemType == target::FX_ELEM_TYPE_OMNI_LIGHT)
			{
				return true;
			}

			if (!list || !list->assetList || list->numAssets <= 0)
			{
				return false;
			}

			const auto count = std::min(list->numAssets, 255);
			elem->visualCount = static_cast<unsigned char>(count);
			if (elem->elemType == target::FX_ELEM_TYPE_DECAL)
			{
				elem->visuals.markArray = allocator.allocate_array<target::FxElemMarkVisuals>(count);
				for (auto i = 0; i < count; i++)
				{
					for (auto m = 0; m < 3; m++)
					{
						if (const auto mark = list->assetList[i].decal.materials[m]; mark && mark->name)
						{
							material::dump_used(mark->name);
							elem->visuals.markArray[i].materials[m] = name_reference<target::Material>(mark->name, allocator);
						}
					}
				}
				return true;
			}

			if (count == 1)
			{
				elem->visuals.instance = convert_visual(list->assetList[0], elem->elemType, allocator);
				return elem->visuals.instance.anonymous != nullptr;
			}

			elem->visuals.array = allocator.allocate_array<target::FxElemVisuals>(count);
			for (auto i = 0; i < count; i++)
			{
				elem->visuals.array[i] = convert_visual(list->assetList[i], elem->elemType, allocator);
				if (!elem->visuals.array[i].anonymous)
				{
					return false;
				}
			}

			return true;
		}

		void set_atlas(const emitter_source& source, target::FxElemDef* elem)
		{
			const auto atlas = source.find(PARTICLE_MODULE_INIT_ATLAS, &ParticleModuleTypeDef::initAtlas);
			const auto list = visual_list(source, elem->elemType);
			elem->atlas.entryCount = 1; // divisor (0x1402DA8C0)
			if (!is_sprite(elem->elemType) || !list || !list->numAssets || !list->assetList[0].material)
			{
				return;
			}

			const auto* material = list->assetList[0].material;
			if (const auto* loaded = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, material->name)))
			{
				material = loaded;
			}

			const auto columns = std::max<int>(material->info.textureAtlasColumnCount, 1);
			const auto rows = std::max<int>(material->info.textureAtlasRowCount, 1);
			elem->atlas.entryCount = static_cast<short>(columns * rows);
			elem->atlas.colIndexBits = static_cast<unsigned char>(std::bit_width(static_cast<unsigned int>(columns - 1)));
			elem->atlas.rowIndexBits = static_cast<unsigned char>(std::bit_width(static_cast<unsigned int>(rows - 1)));
			if (!atlas)
			{
				return;
			}

			elem->atlas.fps = static_cast<unsigned char>(std::clamp(atlas->m_playRate, 0, 255));
			elem->atlas.index = static_cast<unsigned char>(std::clamp(atlas->m_startFrame, 0, 255));
			elem->atlas.behavior = atlas->m_randomIndex ? 1 : 0; // FX_ATLAS_START_RANDOM
			if (atlas->m_playOverLife)
			{
				elem->atlas.behavior |= 4; // FX_ATLAS_PLAY_OVER_LIFE
			}

			if (atlas->m_loopCount >= 0)
			{
				elem->atlas.behavior |= 8; // FX_ATLAS_LOOP_ONLY_N_TIMES
				elem->atlas.loopCount = static_cast<unsigned char>(std::clamp(atlas->m_loopCount, 0, 255));
			}
		}

		void set_spawn_shape(const emitter_source& source, target::FxElemDef* elem)
		{
			auto local = true;
			if (const auto box = source.find(PARTICLE_MODULE_INIT_SPAWN_SHAPE_BOX, &ParticleModuleTypeDef::initSpawnShapeBox))
			{
				for (auto i = 0; i < 3; i++)
				{
					elem->spawnOrigin[i].base = box->m_offset.v[i] + box->m_dimensionsMin.v[i];
					elem->spawnOrigin[i].amplitude = box->m_dimensionsMax.v[i] - box->m_dimensionsMin.v[i];
				}
				local = (box->m_flags & PARTICLE_MODULE_FLAG_USE_WORLD_SPACE) == 0;
			}
			else if (const auto sphere = source.find(PARTICLE_MODULE_INIT_SPAWN_SHAPE_SPHERE, &ParticleModuleTypeDef::initSpawnShapeSphere))
			{
				elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | target::FX_ELEM_SPAWN_OFFSET_SPHERE);
				elem->spawnOffsetRadius = {sphere->m_radius.min, sphere->m_radius.max - sphere->m_radius.min};
				for (auto i = 0; i < 3; i++)
				{
					elem->spawnOrigin[i].base = sphere->m_offset.v[i];
				}
				local = (sphere->m_flags & PARTICLE_MODULE_FLAG_USE_WORLD_SPACE) == 0;
			}
			else if (const auto cylinder = source.find(PARTICLE_MODULE_INIT_SPAWN_SHAPE_CYLINDER, &ParticleModuleTypeDef::initSpawnShapeCylinder))
			{
				elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | target::FX_ELEM_SPAWN_OFFSET_CYLINDER);
				elem->spawnOffsetRadius = {cylinder->m_radius.min, cylinder->m_radius.max - cylinder->m_radius.min};
				elem->spawnOffsetHeight = {-cylinder->m_halfHeight, cylinder->m_halfHeight * 2.0f};
				for (auto i = 0; i < 3; i++)
				{
					elem->spawnOrigin[i].base = cylinder->m_offset.v[i];
				}
				local = (cylinder->m_flags & PARTICLE_MODULE_FLAG_USE_WORLD_SPACE) == 0;
			}

			if (local)
			{
				elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | target::FX_ELEM_SPAWN_RELATIVE_TO_EFFECT);
			}
		}

		void set_run_relative(const emitter_source& source, target::FxElemDef* elem)
		{
			auto run = target::FX_ELEM_RUN_RELATIVE_TO_SPAWN;
			if (const auto relative = source.find(PARTICLE_MODULE_INIT_RELATIVE_VELOCITY, &ParticleModuleTypeDef::initRelativeVelocity))
			{
				switch (relative->m_velocityType)
				{
				case PARTICLE_RELATIVE_VELOCITY_TYPE_WORLD:
				case PARTICLE_RELATIVE_VELOCITY_TYPE_WORLD_WITH_BOLT_INFO:
					run = target::FX_ELEM_RUN_RELATIVE_TO_WORLD;
					break;
				case PARTICLE_RELATIVE_VELOCITY_TYPE_RELATIVE_TO_EFFECT_ORIGIN:
				case PARTICLE_RELATIVE_VELOCITY_TYPE_RELATIVE_TO_EFFECT_ORIGIN_WITH_BOLT_INFO:
					run = target::FX_ELEM_RUN_RELATIVE_TO_OFFSET;
					break;
				default:
					break;
				}
			}
			else if (elem->elemType == target::FX_ELEM_TYPE_SPRITE_ORIENTED)
			{
				if (const auto oriented = source.find(PARTICLE_MODULE_INIT_ORIENTED_SPRITE, &ParticleModuleTypeDef::initOrientedSprite))
				{
					const auto& q = oriented->m_orientationQuat.v;
					const auto normal_x = 2.0f * (q[0] * q[2] + q[3] * q[1]);
					if (normal_x > 0.5f)
					{
						run = target::FX_ELEM_RUN_RELATIVE_TO_EFFECT;
					}
				}
			}

			elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | run);
		}

		void set_velocity_samples(const emitter_source& source, target::FxElemDef* elem, utils::memory::allocator& allocator)
		{
			const auto graph = source.find(PARTICLE_MODULE_VELOCITY_GRAPH, &ParticleModuleTypeDef::velocityGraph);
			const auto attributes = source.find(PARTICLE_MODULE_INIT_ATTRIBUTES, &ParticleModuleTypeDef::initAttributes);
			const auto world = graph && (graph->m_flags & PARTICLE_MODULE_FLAG_USE_WORLD_SPACE);
			const auto intervals = graph ? std::min(curve_intervals(graph->m_curves, 6), 31) : 1;

			elem->velIntervalCount = static_cast<unsigned char>(intervals);
			elem->velSamples = allocator.allocate_array<target::FxElemVelStateSample>(intervals + 1);

			auto has_velocity = false;
			for (auto i = 0; i <= intervals; i++)
			{
				const auto time = static_cast<float>(i) / static_cast<float>(intervals);
				auto& frame = world ? elem->velSamples[i].world : elem->velSamples[i].local;
				for (auto axis = 0; axis < 3; axis++)
				{
					sample_range velocity{};
					if (graph)
					{
						velocity = curve_range(graph->m_curves[axis], graph->m_curves[axis + 3], graph->m_flags, time);
					}

					if (attributes)
					{
						velocity.base += attributes->m_velocityMin.v[axis];
						velocity.amplitude += attributes->m_velocityMax.v[axis] - attributes->m_velocityMin.v[axis];
					}

					frame.velocity.base[axis] = velocity.base / (static_cast<float>(intervals) * 1000.0f);
					frame.velocity.amplitude[axis] = velocity.amplitude / (static_cast<float>(intervals) * 1000.0f);
					has_velocity |= velocity.base != 0.0f || velocity.amplitude != 0.0f;
				}
			}

			for (auto i = 1; i <= intervals; i++)
			{
				for (const auto frame : {&target::FxElemVelStateSample::local, &target::FxElemVelStateSample::world})
				{
					auto& previous = elem->velSamples[i - 1].*frame;
					auto& current = elem->velSamples[i].*frame;
					for (auto axis = 0; axis < 3; axis++)
					{
						current.totalDelta.base[axis] = previous.totalDelta.base[axis] + (previous.velocity.base[axis] + current.velocity.base[axis]) * 0.5f;
						current.totalDelta.amplitude[axis] = previous.totalDelta.amplitude[axis] + (previous.velocity.amplitude[axis] + current.velocity.amplitude[axis]) * 0.5f;
					}
				}
			}

			if (has_velocity)
			{
				elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | (world ? target::FX_ELEM_HAS_VELOCITY_GRAPH_WORLD : target::FX_ELEM_HAS_VELOCITY_GRAPH_LOCAL));
			}
		}

		enum class sprite_glow
		{
			none,
			color, // own emissive image
			mask, // emissive mask over the color image
		};

		struct sprite_shading
		{
			sprite_glow glow;
			float glow_scale;
		};

		sprite_shading get_shading(const emitter_source& source)
		{
			sprite_shading result{sprite_glow::none, 1.0f};
			const auto material = source.find(PARTICLE_MODULE_INIT_MATERIAL, &ParticleModuleTypeDef::initMaterial);
			const auto list = material ? &material->m_linkedAssetList : nullptr;
			const auto asset = list && list->numAssets > 0 && list->assetList ? list->assetList[0].material : nullptr;
			if (!asset || !asset->techniqueSet || !asset->techniqueSet->name)
			{
				return result;
			}

			const auto tokens = utils::string::split(asset->techniqueSet->name, '_');
			if (std::ranges::contains(tokens, "evc"))
			{
				result.glow_scale = scriptfile::get_exposure_scale();
			}

			if (source.modules.contains(PARTICLE_MODULE_EMISSIVE_GRAPH))
			{
				result.glow = std::ranges::contains(tokens, "emm") ? sprite_glow::mask : sprite_glow::color;
				for (auto i = 0; i < asset->constantCount; i++)
				{
					if (std::string_view(asset->constantTable[i].name, strnlen(asset->constantTable[i].name, sizeof(asset->constantTable[i].name))) == "emissivePara")
					{
						result.glow_scale *= asset->constantTable[i].literal[0];
					}
				}
			}

			return result;
		}

		int visual_intervals(const emitter_source& source)
		{
			auto intervals = 1;
			if (const auto color = source.find(PARTICLE_MODULE_COLOR_GRAPH, &ParticleModuleTypeDef::colorGraph))
			{
				intervals = std::max(intervals, curve_intervals(color->m_curves, 8));
			}
			if (const auto size = source.find(PARTICLE_MODULE_SIZE_GRAPH, &ParticleModuleTypeDef::sizeGraph))
			{
				intervals = std::max(intervals, curve_intervals(size->m_curves, 6));
			}
			if (const auto intensity = source.find(PARTICLE_MODULE_INTENSITY_GRAPH, &ParticleModuleTypeDef::intensityGraph))
			{
				intervals = std::max(intervals, curve_intervals(intensity->m_curves, 2));
			}
			if (const auto emissive = source.find(PARTICLE_MODULE_EMISSIVE_GRAPH, &ParticleModuleTypeDef::emissiveGraph))
			{
				intervals = std::max(intervals, curve_intervals(emissive->m_curves, 2));
			}
			if (const auto rotation = source.find(PARTICLE_MODULE_ROTATION_GRAPH, &ParticleModuleTypeDef::rotationGraph))
			{
				intervals = std::max(intervals, curve_intervals(rotation->m_curves, 2));
			}

			return std::min(intervals, 31);
		}

		void set_color(const emitter_source& source, const float time, target::FxElemVisStateSample& sample)
		{
			sample_range color[4]{{1.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 0.0f}};
			if (const auto graph = source.find(PARTICLE_MODULE_COLOR_GRAPH, &ParticleModuleTypeDef::colorGraph))
			{
				for (auto channel = 0; channel < 4; channel++)
				{
					color[channel] = curve_range(graph->m_curves[channel], graph->m_curves[channel + 4], graph->m_flags, time);
				}
			}
			else if (const auto lerp = source.find(PARTICLE_MODULE_COLOR_LERP, &ParticleModuleTypeDef::colorLerp))
			{
				for (auto channel = 0; channel < 4; channel++)
				{
					color[channel] = {lerp->m_colorBegin.v[channel] + (lerp->m_colorEnd.v[channel] - lerp->m_colorBegin.v[channel]) * time, 0.0f};
				}
			}
			else if (const auto attributes = source.find(PARTICLE_MODULE_INIT_ATTRIBUTES, &ParticleModuleTypeDef::initAttributes))
			{
				for (auto channel = 0; channel < 4; channel++)
				{
					color[channel] = {attributes->m_colorMin.v[channel], attributes->m_colorMax.v[channel] - attributes->m_colorMin.v[channel]};
				}
			}

			for (auto channel = 0; channel < 4; channel++)
			{
				if (channel == 3)
				{
					sample.base.color[3] = color[3].base;
					sample.amplitude.color[3] = color[3].base + color[3].amplitude; // lerp target (FX_EvaluateVisualState 0x140302800)
					continue;
				}

				const auto low = color[channel].base;
				const auto high = color[channel].base + color[channel].amplitude;
				sample.base.color[channel] = low;
				sample.amplitude.color[channel] = high;
			}
		}

		void set_intensity(const emitter_source& source, const float time, target::FxElemVisStateSample& sample)
		{
			sample_range intensity{1.0f, 0.0f};
			if (const auto graph = source.find(PARTICLE_MODULE_INTENSITY_GRAPH, &ParticleModuleTypeDef::intensityGraph))
			{
				intensity = curve_range(graph->m_curves[0], graph->m_curves[1], graph->m_flags, time);
			}

			for (auto channel = 0; channel < 3; channel++)
			{
				sample.base.emissiveScale[channel] = intensity.base;
				sample.amplitude.emissiveScale[channel] = intensity.base + intensity.amplitude;
			}
		}

		void set_sprite_light(const emitter_source& source, const sprite_shading& shading, const bool lit, const float time, target::FxElemVisStateSample& sample)
		{
			sample_range glow{};
			if (const auto graph = source.find(PARTICLE_MODULE_EMISSIVE_GRAPH, &ParticleModuleTypeDef::emissiveGraph))
			{
				glow = curve_range(graph->m_curves[0], graph->m_curves[1], graph->m_flags, time);
			}

			const auto set = [&](target::FxElemVisualState& state, const float glow_value)
			{
				for (auto channel = 0; channel < 3; channel++)
				{
					auto& color = state.color[channel];
					auto& emissive = state.emissiveScale[channel];
					const auto intensity = emissive * emissive;
					color *= color; // the IW7 pixel shader squares it, H1's does not
					if (!lit)
					{
						emissive = intensity * shading.glow_scale;
						continue;
					}

					color *= intensity;
					emissive = shading.glow == sprite_glow::none ? 0.0f : glow_value * shading.glow_scale;
					if (shading.glow == sprite_glow::color)
					{
						emissive = color > 0.0001f ? emissive / color : 0.0f;
					}
				}
			};
			set(sample.base, glow.base);
			set(sample.amplitude, glow.base + glow.amplitude);
		}

		void set_size(const emitter_source& source, const target::FxElemType type, const float time, target::FxElemVisStateSample& sample)
		{
			sample_range axes[3]{};
			if (const auto graph = source.find(PARTICLE_MODULE_SIZE_GRAPH, &ParticleModuleTypeDef::sizeGraph))
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					axes[axis] = curve_range(graph->m_curves[axis], graph->m_curves[axis + 3], graph->m_flags, time);
				}
			}
			else if (const auto lerp = source.find(PARTICLE_MODULE_SIZE_LERP, &ParticleModuleTypeDef::sizeLerp))
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					axes[axis] = {lerp->m_sizeBegin.v[axis] + (lerp->m_sizeEnd.v[axis] - lerp->m_sizeBegin.v[axis]) * time, 0.0f};
				}
			}
			else if (const auto attributes = source.find(PARTICLE_MODULE_INIT_ATTRIBUTES, &ParticleModuleTypeDef::initAttributes))
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					axes[axis] = {attributes->m_sizeMin.v[axis], attributes->m_sizeMax.v[axis] - attributes->m_sizeMin.v[axis]};
				}
			}

			switch (type)
			{
			case target::FX_ELEM_TYPE_MODEL:
				sample.base.scale = axes[0].base;
				sample.amplitude.scale = axes[0].amplitude;
				break;
			case target::FX_ELEM_TYPE_OMNI_LIGHT:
				sample.base.size[0] = axes[0].base;
				sample.amplitude.size[0] = axes[0].amplitude;
				sample.base.scale = axes[1].base;
				sample.amplitude.scale = axes[1].amplitude;
				break;
			default:
				sample.base.size[0] = axes[0].base;
				sample.amplitude.size[0] = axes[0].amplitude;
				sample.base.size[1] = axes[1].base;
				sample.amplitude.size[1] = axes[1].amplitude;
				break;
			}
		}

		void set_rotation(const emitter_source& source, const int intervals, const float time, target::FxElemVisStateSample& sample)
		{
			sample_range rate{};
			if (const auto graph = source.find(PARTICLE_MODULE_ROTATION_GRAPH, &ParticleModuleTypeDef::rotationGraph))
			{
				rate = curve_range(graph->m_curves[0], graph->m_curves[1], graph->m_flags, time);
			}
			else if (const auto init = source.find(PARTICLE_MODULE_INIT_ROTATION, &ParticleModuleTypeDef::initRotation))
			{
				rate = {init->m_rotationRate.min, init->m_rotationRate.max - init->m_rotationRate.min};
			}

			sample.base.rotationDelta = rate.base / (static_cast<float>(intervals) * 1000.0f);
			sample.amplitude.rotationDelta = rate.amplitude / (static_cast<float>(intervals) * 1000.0f);
		}

		void set_visual_samples(const emitter_source& source, target::FxElemDef* elem, utils::memory::allocator& allocator)
		{
			const auto shading = get_shading(source);
			const auto lit = (source.state->flags & PARTICLE_STATE_DEF_FLAG_GPU_LIGHTING) != 0;
			const auto intervals = visual_intervals(source);
			elem->visStateIntervalCount = static_cast<unsigned char>(intervals);
			elem->visSamples = allocator.allocate_array<target::FxElemVisStateSample>(intervals + 1);
			for (auto i = 0; i <= intervals; i++)
			{
				const auto time = static_cast<float>(i) / static_cast<float>(intervals);
				auto& sample = elem->visSamples[i];
				set_color(source, time, sample);
				set_intensity(source, time, sample);
				if (is_sprite(elem->elemType))
				{
					set_sprite_light(source, shading, lit, time, sample);
				}
				set_size(source, elem->elemType, time, sample);
				set_rotation(source, intervals, time, sample);
				if (i)
				{
					const auto& previous = elem->visSamples[i - 1];
					sample.base.rotationTotal = previous.base.rotationTotal + previous.base.rotationDelta;
					sample.amplitude.rotationTotal = previous.amplitude.rotationTotal + previous.amplitude.rotationDelta;
				}

				if (elem->elemType != target::FX_ELEM_TYPE_MODEL && elem->elemType != target::FX_ELEM_TYPE_OMNI_LIGHT
					&& (sample.base.size[0] != sample.base.size[1] || sample.amplitude.size[0] != sample.amplitude.size[1]))
				{
					elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | target::FX_ELEM_NONUNIFORM_SCALE); // size[1] read (sub_140302740)
				}
			}
		}

		void set_child_effects(const emitter_source& source, target::FxElemDef* elem, utils::memory::allocator& allocator)
		{
			const auto first_effect = [&](const ParticleModuleTest* test) -> target::FxEffectDef*
			{
				const auto& list = test->m_eventHandlerData.m_linkedAssetList;
				return list.assetList && list.numAssets > 0 ? effect_reference(list.assetList[0].particleSystem, allocator) : nullptr;
			};

			if (const auto death = source.find(PARTICLE_MODULE_TEST_DEATH, &ParticleModuleTypeDef::testDeath))
			{
				elem->effectOnDeath.handle = first_effect(death);
			}
			if (const auto birth = source.find(PARTICLE_MODULE_TEST_BIRTH, &ParticleModuleTypeDef::testBirth))
			{
				elem->effectEmitted.handle = first_effect(birth);
			}
			if (const auto impact = source.find(PARTICLE_MODULE_TEST_IMPACT, &ParticleModuleTypeDef::testImpact))
			{
				elem->effectOnImpact.handle = first_effect(impact);
			}

			if (const auto ray_cast = source.find(PARTICLE_MODULE_PHYSICS_RAY_CAST, &ParticleModuleTypeDef::physicsRayCast))
			{
				elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | target::FX_ELEM_USE_COLLISION);
				elem->reflectionFactor = {ray_cast->m_bounce.min, ray_cast->m_bounce.max - ray_cast->m_bounce.min};
				std::memcpy(&elem->collBounds, &ray_cast->m_bounds, sizeof(elem->collBounds));
				elem->useItemClip = ray_cast->m_useItemClip;
			}
		}

		void set_spawn(const emitter_source& source, target::FxElemDef* elem, const bool looping)
		{
			const auto emitter = source.emitter;
			if (!looping)
			{
				elem->spawn.oneShot.count = {emitter->particleBurstCount.min, emitter->particleBurstCount.max - emitter->particleBurstCount.min};
				return;
			}

			const auto rate = std::max(emitter->particleSpawnRate.max, 0.001f);
			elem->spawn.looping.intervalMsec = std::max(static_cast<int>(std::round(1000.0f / rate)), 1);
			elem->spawn.looping.count = emitter->emitterLife.max > 0.0f
				? std::max(static_cast<int>(std::round(emitter->emitterLife.max * rate)), 1)
				: 0x7FFFFFFF;
		}

		bool convert_elem(const ParticleSystemDef* asset, const emitter_source& source, const bool looping, target::FxElemDef* elem, utils::memory::allocator& allocator)
		{
			const auto emitter = source.emitter;
			if (!source.state || (emitter->flags & PARTICLE_EMITTER_DEF_FLAG_DISABLED))
			{
				return false;
			}

			const auto type = convert_elem_type(source.state->elementType);
			if (!type)
			{
				skipped_elements[element_type_name(source.state->elementType)]++;
				return false;
			}

			elem->elemType = *type;
			if (!set_visuals(source, elem, allocator))
			{
				ZONETOOL_WARNING("vfx \"%s\": emitter without visuals is not converted", asset->name);
				return false;
			}

			for (const auto& [module_type, _] : source.modules)
			{
				switch (module_type)
				{
				case PARTICLE_MODULE_INIT_ATLAS: case PARTICLE_MODULE_INIT_ATTRIBUTES: case PARTICLE_MODULE_INIT_DECAL:
				case PARTICLE_MODULE_INIT_MATERIAL: case PARTICLE_MODULE_INIT_MODEL: case PARTICLE_MODULE_INIT_RELATIVE_VELOCITY:
				case PARTICLE_MODULE_INIT_ROTATION: case PARTICLE_MODULE_INIT_RUNNER: case PARTICLE_MODULE_INIT_SPAWN:
				case PARTICLE_MODULE_INIT_SPAWN_SHAPE_BOX: case PARTICLE_MODULE_INIT_SPAWN_SHAPE_CYLINDER: case PARTICLE_MODULE_INIT_SPAWN_SHAPE_SPHERE:
				case PARTICLE_MODULE_INIT_ORIENTED_SPRITE: case PARTICLE_MODULE_INIT_TAIL: case PARTICLE_MODULE_INIT_CLOUD: case PARTICLE_MODULE_INIT_LIGHT_OMNI:
				case PARTICLE_MODULE_COLOR_GRAPH: case PARTICLE_MODULE_COLOR_LERP: case PARTICLE_MODULE_INTENSITY_GRAPH: case PARTICLE_MODULE_EMISSIVE_GRAPH: case PARTICLE_MODULE_SIZE_GRAPH:
				case PARTICLE_MODULE_SIZE_LERP: case PARTICLE_MODULE_ROTATION_GRAPH: case PARTICLE_MODULE_VELOCITY_GRAPH: case PARTICLE_MODULE_GRAVITY:
				case PARTICLE_MODULE_PHYSICS_RAY_CAST: case PARTICLE_MODULE_TEST_BIRTH: case PARTICLE_MODULE_TEST_DEATH: case PARTICLE_MODULE_TEST_IMPACT:
					break;
				default:
					skipped_modules[module_type]++;
					break;
				}
			}

			elem->lifeSpanMsec = {static_cast<int>(emitter->particleLife.min * 1000.0f), static_cast<int>((emitter->particleLife.max - emitter->particleLife.min) * 1000.0f)};
			elem->spawnDelayMsec = {static_cast<int>((emitter->particleDelay.min + emitter->emitterDelay.min) * 1000.0f),
				static_cast<int>((emitter->particleDelay.max - emitter->particleDelay.min + emitter->emitterDelay.max - emitter->emitterDelay.min) * 1000.0f)};
			const auto range_min = std::sqrt(std::max(emitter->spawnRangeSq.min, 0.0f));
			const auto range_max = std::sqrt(std::max(emitter->spawnRangeSq.max, 0.0f));
			elem->spawnRange = {range_min, range_max - range_min};
			elem->spawnFrustumCullRadius = emitter->spawnFrustumCullRadius;
			elem->randomSeed = emitter->randomSeed;
			set_spawn(source, elem, looping);

			if (emitter->flags & PARTICLE_EMITTER_DEF_FLAG_DRAW_PAST_FOG)
			{
				elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | target::FX_ELEM_DRAW_PAST_FOG);
			}
			if (source.state->flags & PARTICLE_STATE_DEF_FLAG_BLOCKS_SIGHT)
			{
				elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | target::FX_ELEM_BLOCK_SIGHT);
			}
			elem->shadowDensityScale = 1.0f;
			elem->volumetricTrailFadeStart = -1.0f;
			if ((source.state->flags & PARTICLE_STATE_DEF_FLAG_GPU_LIGHTING) && is_sprite(elem->elemType))
			{
				elem->elemLitType = target::FX_ELEM_LIT_TYPE_LIGHTGRID_SPAWN_SINGLE;
				elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | target::FX_ELEM_RECEIVE_DYNAMIC_LIGHT);
				elem->lightingFrac = 255;
				elem->hdrLightingFrac = 2.0f * std::numbers::pi_v<float>;
				elem->emissiveScaleScale = source.modules.contains(PARTICLE_MODULE_EMISSIVE_GRAPH) ? 1.0f : 0.0f;
			}
			else if (is_sprite(elem->elemType))
			{
				elem->hdrLightingFrac = 0.0f;
				elem->emissiveScaleScale = 1.0f;
			}

			if (const auto rotation = source.find(PARTICLE_MODULE_INIT_ROTATION, &ParticleModuleTypeDef::initRotation))
			{
				elem->initialRotation = {rotation->m_rotationAngle.min, rotation->m_rotationAngle.max - rotation->m_rotationAngle.min};
			}
			if (const auto gravity = source.find(PARTICLE_MODULE_GRAVITY, &ParticleModuleTypeDef::gravity))
			{
				elem->gravity = {gravity->m_gravityPercentage.min, gravity->m_gravityPercentage.max - gravity->m_gravityPercentage.min};
				elem->flags = static_cast<target::FxElemDefFlags>(elem->flags | target::FX_ELEM_HAS_GRAVITY);
			}
			if (elem->elemType == target::FX_ELEM_TYPE_OMNI_LIGHT)
			{
				elem->extended.omniLightDef = allocator.allocate<target::FxOmniLightDef>();
			}

			set_atlas(source, elem);
			set_spawn_shape(source, elem);
			set_run_relative(source, elem);
			set_velocity_samples(source, elem, allocator);
			set_visual_samples(source, elem, allocator);
			set_child_effects(source, elem, allocator);
			return true;
		}

		int effect_size(const target::FxEffectDef* effect, const int elem_count)
		{
			auto size = static_cast<int>(sizeof(target::FxEffectDef) + std::strlen(effect->name) + 1);
			for (auto i = 0; i < elem_count; i++)
			{
				const auto& elem = effect->elemDefs[i];
				size += sizeof(target::FxElemDef);
				size += (elem.velIntervalCount + 1) * sizeof(target::FxElemVelStateSample);
				size += (elem.visStateIntervalCount + 1) * sizeof(target::FxElemVisStateSample);
				if (elem.elemType == target::FX_ELEM_TYPE_DECAL)
				{
					size += elem.visualCount * sizeof(target::FxElemMarkVisuals);
				}
				else if (elem.visualCount > 1)
				{
					size += elem.visualCount * sizeof(target::FxElemVisuals);
				}

				if (elem.elemType == target::FX_ELEM_TYPE_OMNI_LIGHT && elem.extended.omniLightDef)
				{
					size += sizeof(target::FxOmniLightDef);
				}
			}

			return size;
		}

		target::FxEffectDef* convert(const ParticleSystemDef* asset, utils::memory::allocator& allocator)
		{
			std::vector<target::FxElemDef> looping;
			std::vector<target::FxElemDef> one_shot;
			for (auto i = 0; i < asset->numEmitters; i++)
			{
				const auto source = read_emitter(&asset->emitterDefs[i]);
				const auto is_looping = (asset->emitterDefs[i].flags & PARTICLE_EMITTER_DEF_FLAG_USE_BURST_MODE) == 0;
				target::FxElemDef elem{};
				if (convert_elem(asset, source, is_looping, &elem, allocator))
				{
					(is_looping ? looping : one_shot).push_back(elem);
				}
			}

			const auto effect = allocator.allocate<target::FxEffectDef>();
			effect->name = allocator.duplicate_string(asset->name);
			effect->elemDefCountLooping = static_cast<int>(looping.size());
			effect->elemDefCountOneShot = static_cast<int>(one_shot.size());
			effect->msecLoopingLife = looping.empty() ? 0 : 0x7FFFFFFF;

			const auto count = effect->elemDefCountLooping + effect->elemDefCountOneShot;
			effect->elemDefs = allocator.allocate_array<target::FxElemDef>(std::max(count, 1));
			std::ranges::copy(looping, effect->elemDefs);
			std::ranges::copy(one_shot, effect->elemDefs + looping.size());
			for (auto i = 0; i < count; i++)
			{
				if (effect->elemDefs[i].elemLitType != target::FX_ELEM_LIT_TYPE_NONE)
				{
					effect->flags |= target::FX_EFFECT_NEEDS_LIGHT_GRID_LIGHTING_AT_SPAWN;
				}
			}

			effect->totalSize = effect_size(effect, count);
			return effect;
		}
	}

	void dump(ParticleSystemDef* asset)
	{
		if (!asset || !asset->name || dumped_effects.contains(asset->name))
		{
			return;
		}

		if (!asset->emitterDefs || asset->numEmitters <= 0)
		{
			ZONETOOL_WARNING("vfx \"%s\" has no emitters, it is not converted", asset->name);
			return;
		}

		dumped_effects.insert(asset->name);

		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::fx_effect_def::dump(converted);
		add_csv_row("fx", asset->name);
	}

	bool dump_used(const std::string& name)
	{
		if (dumped_effects.contains(name))
		{
			return true;
		}

		if (const auto asset = static_cast<ParticleSystemDef*>(db_find_asset(ASSET_TYPE_VFX, name)); asset && asset->numEmitters > 0)
		{
			dump(asset);
			return true;
		}

		ZONETOOL_WARNING("vfx \"%s\" is not loaded", name.data());
		return false;
	}

	void finish()
	{
		for (const auto& [type, count] : skipped_elements)
		{
			ZONETOOL_WARNING("vfx: %d %s emitters are not converted, H1 has no such element", count, type.data());
		}

		for (const auto& [type, count] : skipped_modules)
		{
			ZONETOOL_WARNING("vfx: module type %d is not converted (%d emitters)", type, count);
		}

		skipped_elements.clear();
		skipped_modules.clear();
		dumped_effects.clear();
	}
}
