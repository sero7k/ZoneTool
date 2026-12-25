#include <std_include.hpp>
#include "element.hpp"
#include "lens_flare.hpp"
#include "light_element.hpp"
#include "orientation.hpp"
#include "../material.hpp"
#include "../sound.hpp"
#include "../xmodel.hpp"

#include <t7_iw7/probe.hpp>
#include <t7_iw7/assets/material.hpp>
#include <t7/surface_shader.hpp>

namespace zonetool::t7::converter::h1::effects
{
	namespace
	{
		namespace probe = iw7::probe;

		target::FxFloatRange convert_range(const FxFloatRange& range)
		{
			return {range.base, range.amplitude};
		}

		target::FxIntRange convert_range(const FxIntRange& range)
		{
			return {range.base, range.amplitude};
		}

		std::span<const FxElemVisuals> visuals(const FxElemDef* elem)
		{
			return {elem->visualCount > 1 ? elem->visuals.array : &elem->visuals.instance, elem->visualCount};
		}

		target::FxElemDefFlags convert_flags(const FxElemDef* elem)
		{
			constexpr auto shared = FX_ELEM_SPAWN_RELATIVE_TO_EFFECT | FX_ELEM_SPAWN_FRUSTUM_CULL | FX_ELEM_RUNNER_USES_RAND_ROT | FX_ELEM_SPAWN_OFFSET_MASK
				| FX_ELEM_RUN_MASK | FX_ELEM_HAS_VELOCITY_GRAPH_LOCAL | FX_ELEM_HAS_VELOCITY_GRAPH_WORLD | FX_ELEM_HAS_GRAVITY | FX_ELEM_USE_MODEL_PHYSICS
				| FX_ELEM_NONUNIFORM_SCALE;
			constexpr std::pair<std::uint32_t, std::uint32_t> moved[]
			{
				{FX_ELEM_USE_COLLISION, target::FX_ELEM_USE_COLLISION},
				{FX_ELEM_DIE_ON_TOUCH, target::FX_ELEM_DIE_ON_TOUCH},
				{FX_ELEM_DRAW_PAST_FOG, target::FX_ELEM_DRAW_PAST_FOG},
				{FX_ELEM_DRAW_WITH_VIEWMODEL, target::FX_ELEM_DRAW_WITH_VIEWMODEL},
				{FX_ELEM_BLOCK_SIGHT, target::FX_ELEM_BLOCK_SIGHT},
				{FX_ELEM_USE_OCCLUSION_QUERY, target::FX_ELEM_USE_OCCLUSION_QUERY},
			};

			const auto source = static_cast<std::uint32_t>(elem->flags);
			auto flags = source & shared;
			for (const auto& [from, to] : moved)
			{
				flags |= source & from ? to : 0;
			}

			return static_cast<target::FxElemDefFlags>(flags);
		}

		constexpr auto identity_rotation = 0u; // w is the largest part

		void report_lost_features(const element_context& context)
		{
			const auto* elem = context.elem;
			const std::pair<const char*, bool> features[]
			{
				{"a rotation axis of a light or runner", (elem->elemType == FX_ELEM_TYPE_SPOT_LIGHT || elem->elemType == FX_ELEM_TYPE_RUNNER)
					&& (elem->flags & FX_ELEM_USE_ROTATION_AXIS) && elem->rotationAxis != identity_rotation},
				{"an attractor", (elem->flags & FX_ELEM_USE_ATTRACTOR) != 0},
				{"an attached effect by density", probe::name(elem->effectAttached.name) && (elem->extraFlags & FX_ELEM_ATTACHED_BY_DENSITY)},
				{"an attached and an emitted effect", probe::name(elem->effectAttached.name) && probe::name(elem->effectEmitted.name)},
			};

			for (const auto& [name, used] : features)
			{
				if (used)
				{
					ZONETOOL_WARNING("effect \"%s\": element %d uses %s, H1 has no such feature", context.effect->name, context.index, name);
				}
			}
		}

		float middle(const FxFloatRange& range)
		{
			return range.base + range.amplitude * 0.5f;
		}

		void limit_trail_points(const FxElemDef* elem, target::FxElemDef& result) // H1 draws 256 points of a trail (0x1402D42CD), split points count too
		{
			constexpr auto most_points = 200;
			auto& spawn = result.spawn.looping;
			const auto life = elem->lifeSpanMsec.base + elem->lifeSpanMsec.amplitude;
			const auto interval = (life + most_points - 1) / most_points;
			if (elem->elemType != FX_ELEM_TYPE_TRAIL || spawn.count <= most_points || spawn.intervalMsec >= interval)
			{
				return;
			}

			if (spawn.count != std::numeric_limits<int>::max())
			{
				spawn.count = static_cast<int>(static_cast<std::int64_t>(spawn.count) * spawn.intervalMsec / interval);
			}

			spawn.intervalMsec = interval;
		}

		void set_looping_spawn(const FxElemDef* elem, const float each_time, target::FxElemDef& result)
		{
			const auto& spawn = elem->spawn.looping;
			const auto rate = each_time > 0.0f ? each_time : 1.0f;
			result.spawn.looping.intervalMsec = std::max(static_cast<int>(std::lround(static_cast<float>(spawn.intervalMsec) / rate)), 1);
			result.spawn.looping.count = spawn.count == std::numeric_limits<int>::max() ? spawn.count
				: std::max(static_cast<int>(std::lround(static_cast<float>(spawn.count) * rate)), 1);
			limit_trail_points(elem, result);
		}

		std::vector<target::FxElemDef> spawn_together(const element_context& context, const target::FxElemDef& converted) // H1 spawns one at a time
		{
			constexpr auto seed_step = 1009;
			constexpr auto shortest_burst_msec = 50; // three frames
			const auto& spawn = context.elem->spawn.looping;
			const auto extra = static_cast<float>(spawn.spawnCount.amplitude) * 0.5f;
			const auto together = std::clamp(spawn.spawnCount.base, 0, spawn.intervalMsec < shortest_burst_msec ? 1 : std::max(context.max_copies, 1));
			const auto others = static_cast<float>(spawn.spawnCount.base - together) + extra;
			std::vector<target::FxElemDef> result;
			for (auto i = 0; i < together; i++)
			{
				set_looping_spawn(context.elem, together == 1 ? 1.0f + others : 1.0f, result.emplace_back(converted));
				result.back().randomSeed = i * seed_step;
			}

			if (together != 1 && others > 0.0f)
			{
				set_looping_spawn(context.elem, others, result.emplace_back(converted));
				result.back().randomSeed = together * seed_step;
			}

			return result;
		}

		float mean_child_scale(const FxElemDef* elem)
		{
			auto sum = 0.0f;
			for (auto i = 0; elem->visSamples && i < elem->visStateIntervalCount; i++)
			{
				const auto& from = elem->visSamples[i];
				const auto& to = elem->visSamples[i + 1];
				sum += (from.base.childScale + from.amplitude.childScale * 0.5f + to.base.childScale + to.amplitude.childScale * 0.5f) * 0.5f;
			}

			return elem->visSamples && elem->visStateIntervalCount ? sum / static_cast<float>(elem->visStateIntervalCount) : 1.0f;
		}

		void set_emission(const FxElemDef* elem, target::FxElemDef& result)
		{
			result.emitDist = convert_range(elem->emitDist);
			result.emitDistVariance = convert_range(elem->emitDistVariance);
			if (!(elem->extraFlags & FX_ELEM_EMIT_BY_DENSITY))
			{
				return;
			}

			constexpr auto min_distance = 0.1f; // 0x14150792A
			const auto distance = [&](const float density)
			{
				return std::max(elem->emitSizeForDensity * mean_child_scale(elem) / (density > 0.0f ? density : 1.0f), min_distance);
			};

			result.emitDist.base = distance(elem->emitDensity.base);
			result.emitDist.amplitude = distance(elem->emitDensity.base + elem->emitDensity.amplitude) - result.emitDist.base;
			result.emitDistVariance = {};
		}

		void set_effect_movement(const FxElemDef* elem, target::FxElemDef& result) // BO3 moves the element with the effect, H1 gives it the velocity at the spawn
		{
			if (!(elem->flags & FX_ELEM_INHERIT_EFFECT_MOVEMENT) || !elem->inheritSamples)
			{
				return;
			}

			constexpr auto whole_velocity = 15;
			auto share = 0.0f;
			for (const auto& sample : std::span(elem->inheritSamples, elem->inhIntervalCount + 1))
			{
				share += middle(sample) / static_cast<float>(elem->inhIntervalCount + 1);
			}

			const auto steps = static_cast<int>(std::lround(std::clamp(share, 0.0f, 1.0f) * whole_velocity));
			const auto follows = (elem->flags & FX_ELEM_RUN_MASK) == FX_ELEM_RUN_RELATIVE_TO_EFFECT;
			if (follows && steps == whole_velocity)
			{
				return;
			}

			if (follows)
			{
				result.flags = static_cast<target::FxElemDefFlags>((result.flags & ~target::FX_ELEM_RUN_MASK) | target::FX_ELEM_RUN_RELATIVE_TO_SPAWN);
			}

			result.flags2 |= steps << target::FX_ELEM2_EFFECT_VELOCITY_SHIFT;
		}

		void set_orientation(const element_context& context, target::FxElemDef& result)
		{
			const auto* elem = context.elem;
			const auto type = static_cast<FxElemType>(elem->elemType);
			const auto is_turned = type == FX_ELEM_TYPE_SPRITE_ORIENTED || type == FX_ELEM_TYPE_SPRITE_ROTATED || type == FX_ELEM_TYPE_MODEL || type == FX_ELEM_TYPE_CLOUD;
			if (!is_turned || !(elem->flags & FX_ELEM_USE_ROTATION_AXIS))
			{
				return;
			}

			const auto has_any_direction = std::ranges::all_of(elem->spawnAngles, [](const FxFloatRange& angle) { return std::abs(angle.amplitude) > 6.28f; });
			if (!rotate_spawn_angles(elem->rotationAxis, result) && !has_any_direction)
			{
				ZONETOOL_WARNING("effect \"%s\": element %d (type %u) turns around its rotation axis, H1 turns it around its own axes, random pitch %g yaw %g roll %g, "
					"speed %g %g %g", context.effect->name, context.index, elem->elemType, elem->spawnAngles[0].amplitude, elem->spawnAngles[1].amplitude,
					elem->spawnAngles[2].amplitude, elem->angularVelocity[0].base, elem->angularVelocity[1].base, elem->angularVelocity[2].base);
			}
		}

		void set_motion(const FxElemDef* elem, target::FxElemDef& result, utils::memory::allocator& allocator)
		{
			const auto is_flat = elem->elemType == FX_ELEM_TYPE_SPRITE_ORIENTED || elem->elemType == FX_ELEM_TYPE_SPRITE_ROTATED; // 0x1414AECC0 reads no velocity
			for (auto axis = 0; axis < 3; axis++)
			{
				result.spawnOrigin[axis] = convert_range(elem->spawnOrigin[axis]);
				result.spawnAngles[axis] = elem->elemType != FX_ELEM_TYPE_SPRITE_ORIENTED ? convert_range(elem->spawnAngles[axis]) : target::FxFloatRange{}; // 0x1414A9620
				result.angularVelocity[axis] = is_flat ? target::FxFloatRange{} : convert_range(elem->angularVelocity[axis]);
				result.collBounds.midPoint[axis] = (elem->collMins[axis] + elem->collMaxs[axis]) * 0.5f;
				result.collBounds.halfSize[axis] = (elem->collMaxs[axis] - elem->collMins[axis]) * 0.5f;
			}

			result.spawnOffsetRadius = convert_range(elem->spawnOffsetRadius);
			result.spawnOffsetHeight = convert_range(elem->spawnOffsetHeight);
			result.initialRotation = convert_range(elem->initialRotation);
			result.gravity = convert_range(elem->gravity);
			result.reflectionFactor = convert_range(elem->reflectionFactor);
			result.useItemClip = (elem->flags & FX_ELEM_USE_ITEM_CLIP) != 0;

			static_assert(sizeof(target::FxElemVelStateSample) == sizeof(FxElemVelStateSample));
			result.velIntervalCount = elem->velSamples ? elem->velIntervalCount : 1;
			result.velSamples = allocator.allocate_array<target::FxElemVelStateSample>(result.velIntervalCount + 1);
			if (!elem->velSamples)
			{
				return;
			}

			std::memcpy(result.velSamples, elem->velSamples, sizeof(FxElemVelStateSample) * (elem->velIntervalCount + 1));
		}

		void set_visual_state(const FxElemVisualState& source, target::FxElemVisualState& state)
		{
			for (auto channel = 0; channel < 4; channel++)
			{
				state.color[channel] = static_cast<float>(source.color[channel]) / 255.0f;
			}

			state.rotationDelta = source.rotationDelta;
			state.rotationTotal = source.rotationTotal;
			state.size[0] = source.size[0];
			state.size[1] = source.size[1];
			state.scale = source.scale;
		}

		void set_visual_samples(const element_context& context, target::FxElemDef& result)
		{
			const auto* elem = context.elem;
			const auto scale = static_cast<float>(context.variant.size_percent) / 100.0f;
			result.visStateIntervalCount = elem->visSamples ? elem->visStateIntervalCount : 1;
			result.visSamples = context.allocator.allocate_array<target::FxElemVisStateSample>(result.visStateIntervalCount + 1);
			for (auto i = 0; elem->visSamples && i <= elem->visStateIntervalCount; i++)
			{
				auto& sample = result.visSamples[i];
				set_visual_state(elem->visSamples[i].base, sample.base);
				set_visual_state(elem->visSamples[i].amplitude, sample.amplitude);
				for (auto axis = 0; axis < 2; axis++)
				{
					sample.base.size[axis] *= scale;
					sample.amplitude.size[axis] *= scale;
				}

				sample.base.pivot[0] = -elem->billboardPivot[0]; // T7 right (0x1414B335E), H1 left (0x1402D7BF0)
				sample.base.pivot[1] = elem->billboardPivot[1];
			}
		}

		void set_atlas(const FxElemDef* elem, target::FxElemDef& result)
		{
			const auto& atlas = elem->atlas;
			result.atlas.entryCount = 1;
			if (!(atlas.behavior & FX_ATLAS_ENABLED))
			{
				return;
			}

			constexpr auto shared = FX_ATLAS_START_MASK | FX_ATLAS_PLAY_OVER_LIFE | FX_ATLAS_LOOP_ONLY_N_TIMES | FX_ATLAS_BLEND_FRAMES;
			const auto ranged = (atlas.behavior & FX_ATLAS_START_MASK) == FX_ATLAS_START_RANGE && atlas.indexRange;
			result.atlas.behavior = static_cast<unsigned char>(atlas.behavior & shared);
			result.atlas.index = atlas.index;
			result.atlas.fps = atlas.fps;
			result.atlas.loopCount = atlas.loopCount;
			result.atlas.colIndexBits = atlas.colIndexBits;
			result.atlas.rowIndexBits = atlas.rowIndexBits;
			result.atlas.entryCount = static_cast<short>(ranged ? atlas.indexRange : 1 << (atlas.colIndexBits + atlas.rowIndexBits)); // plays entryCount frames from index (0x1402DA8C0)
		}

		void set_glow(const FxElemDef* elem, const material::effect_material& look, target::FxElemDef& result)
		{
			for (auto i = 0; i <= elem->visStateIntervalCount; i++)
			{
				const auto& source = elem->visSamples[i];
				const auto base = look.glow_uses_intensity ? source.base.intensity : 1.0f;
				const auto other = look.glow_uses_intensity ? source.base.intensity + source.amplitude.intensity : 1.0f;
				for (auto channel = 0; channel < 3; channel++)
				{
					result.visSamples[i].base.emissiveScale[channel] = look.glow * base;
					result.visSamples[i].amplitude.emissiveScale[channel] = look.glow * other;
				}
			}
		}

		void set_light(const element_context& context, const material::effect_material& look, target::FxElemDef& result)
		{
			switch (look.shading)
			{
			case material::effect_shading::emissive:
				result.elemLitType = target::FX_ELEM_LIT_TYPE_LIGHTGRID_SPAWN_SINGLE;
				result.lightingFrac = 255;
				result.hdrLightingFrac = context.light_scale;
				break;
			case material::effect_shading::lit:
			case material::effect_shading::cloud:
				result.elemLitType = target::FX_ELEM_LIT_TYPE_LIGHTGRID_FRAME_SPRITE;
				result.flags = static_cast<target::FxElemDefFlags>(result.flags | target::FX_ELEM_RECEIVE_DYNAMIC_LIGHT);
				result.lightingFrac = 255;
				result.hdrLightingFrac = context.light_scale;
				break;
			case material::effect_shading::distortion:
				result.flags2 |= target::FX_ELEM2_USE_EMISSIVE_DRAW;
				for (auto i = 0; i <= result.visStateIntervalCount; i++)
				{
					std::ranges::fill(result.visSamples[i].base.emissiveScale, 1.0f);
					std::ranges::fill(result.visSamples[i].amplitude.emissiveScale, 1.0f);
				}
				break;
			}

			if (look.glow > 0.0f)
			{
				set_glow(context.elem, look, result);
			}
		}

		void store_visuals(const element_context& context, const std::vector<target::FxElemVisuals>& converted, target::FxElemDef& result)
		{
			if (converted.size() < context.elem->visualCount)
			{
				ZONETOOL_WARNING("effect \"%s\": %zu of %u visuals of element %d are left out", context.effect->name, context.elem->visualCount - converted.size(),
					context.elem->visualCount, context.index);
			}

			result.visualCount = static_cast<unsigned char>(converted.size());
			if (converted.size() == 1)
			{
				result.visuals.instance = converted.front();
				return;
			}

			result.visuals.array = context.allocator.allocate_array<target::FxElemVisuals>(converted.size());
			std::ranges::copy(converted, result.visuals.array);
		}

		bool convert_sprite(const element_context& context, target::FxElemDef& result)
		{
			std::vector<target::FxElemVisuals> converted;
			std::optional<material::effect_material> look;
			for (const auto& visual : visuals(context.elem))
			{
				const auto one = visual.material ? material::use_effect(visual.material, context.elem, context.light_level) : material::effect_material{};
				if (one.name.empty())
				{
					continue;
				}

				if (look && look->shading != one.shading)
				{
					ZONETOOL_WARNING("effect \"%s\": the materials of element %d are lit in different ways", context.effect->name, context.index);
				}

				look = look.value_or(one);
				converted.push_back({.material = name_reference<target::Material>(one.name, context.allocator)});
			}

			if (!look)
			{
				return false;
			}

			if (result.elemType == target::FX_ELEM_TYPE_CLOUD && look->shading != material::effect_shading::cloud)
			{
				result.elemType = target::FX_ELEM_TYPE_SPRITE_BILLBOARD;
			}

			store_visuals(context, converted, result);
			set_atlas(context.elem, result);
			set_light(context, *look, result);
			return true;
		}

		bool convert_models(const element_context& context, target::FxElemDef& result)
		{
			std::vector<target::FxElemVisuals> converted;
			for (const auto& visual : visuals(context.elem))
			{
				const auto* model = visual.model ? iw7::find_asset<XModel>(ASSET_TYPE_XMODEL, visual.model->name) : nullptr;
				if (const auto name = model ? xmodel::use(model) : ""; !name.empty())
				{
					converted.push_back({.model = name_reference<target::XModel>(name, context.allocator)});
				}
			}

			if (converted.empty())
			{
				return false;
			}

			store_visuals(context, converted, result);
			return true;
		}

		bool convert_runner(const element_context& context, target::FxElemDef& result)
		{
			std::vector<target::FxElemVisuals> converted;
			for (const auto& visual : visuals(context.elem))
			{
				if (const auto name = use(visual.effectDef.name, whole_size(context.variant)); !name.empty())
				{
					target::FxElemVisuals runner{};
					runner.effectDef.handle = name_reference<target::FxEffectDef>(name, context.allocator);
					converted.push_back(runner);
				}
			}

			if (converted.empty())
			{
				return false;
			}

			store_visuals(context, converted, result);
			return true;
		}

		bool add_sound(const std::string& name, std::vector<target::FxElemVisuals>& converted, utils::memory::allocator& allocator)
		{
			if (name.empty())
			{
				return false;
			}

			target::FxElemVisuals sound{};
			sound.soundName = allocator.duplicate_string(name);
			converted.push_back(sound);
			return true;
		}

		bool convert_sounds(const element_context& context, target::FxElemDef& result)
		{
			std::vector<target::FxElemVisuals> converted;
			for (const auto& visual : visuals(context.elem))
			{
				add_sound(probe::name(visual.soundName.sound) ? sound::use(visual.soundName.sound) : "", converted, context.allocator);
			}

			if (converted.empty())
			{
				return false;
			}

			store_visuals(context, converted, result);
			return true;
		}

		bool convert_marks(const element_context& context, target::FxElemDef& result)
		{
			const auto* elem = context.elem;
			if (!elem->visualCount || !elem->visuals.markArray)
			{
				return false;
			}

			result.visualCount = elem->visualCount;
			result.visuals.markArray = context.allocator.allocate_array<target::FxElemMarkVisuals>(elem->visualCount);
			for (auto i = 0; i < elem->visualCount; i++)
			{
				const auto& source = elem->visuals.markArray[i].materials;
				auto& materials = result.visuals.markArray[i].materials;
				const auto* world_mark = source[0] && source[1] && !surface_shader::find(source[1]) ? source[0] : source[1]; // no mesh shader of its own
				const auto convert = [&](const Material* mark, const std::string& name, const bool model)
				{
					return mark ? name_reference<target::Material>(material::use(mark, name, model), context.allocator) : nullptr;
				};

				materials[0] = convert(source[0], source[0] ? iw7::material::get_converted_name(source[0]) : "", true);
				materials[1] = convert(world_mark, source[1] ? source[1]->name : "", false);
				materials[2] = materials[1];
			}

			return true;
		}

		void set_trail(const element_context& context, target::FxElemDef& result)
		{
			const auto* source = context.elem->extended.trailDef;
			if (!source)
			{
				return;
			}

			const auto trail = context.allocator.allocate<target::FxTrailDef>();
			trail->scrollTimeMsec = source->scrollTimeMsec;
			trail->repeatDist = source->repeatDist;
			trail->invSplitDist = source->splitDist > 0 ? 1.0f / static_cast<float>(source->splitDist) : 0.0f;
			trail->vertCount = static_cast<int>(source->vertCount);
			trail->verts = context.allocator.allocate_array<target::FxTrailVertex>(source->vertCount);
			for (auto i = 0u; i < source->vertCount; i++)
			{
				std::ranges::copy(source->verts[i].pos, trail->verts[i].pos);
				std::ranges::copy(source->verts[i].normal, trail->verts[i].normal);
				trail->verts[i].texCoord[0] = source->verts[i].texCoord;
			}

			trail->indCount = static_cast<int>(source->indCount);
			trail->inds = context.allocator.allocate_array<unsigned short>(source->indCount);
			std::copy_n(source->inds, source->indCount, trail->inds);
			result.extended.trailDef = trail;
			if (source->fadeInDist > 0.0f || source->fadeOutDist > 0.0f)
			{
				constexpr auto no_fade = 1.0e4f;
				const auto get_factor = [&](const float distance) { return distance > 0.0f ? static_cast<float>(source->repeatDist) / distance : no_fade; };
				trail->headFadingFactor = get_factor(source->fadeOutDist); // the newest point (0x1414B0210, zfeather_l0s_flf_gtfo_tfa_fog)
				trail->tailFadingFactor = get_factor(source->fadeInDist);
			}
		}

		std::optional<target::FxElemType> convert_type(const FxElemType type)
		{
			switch (type)
			{
			case FX_ELEM_TYPE_SPRITE_BILLBOARD: return target::FX_ELEM_TYPE_SPRITE_BILLBOARD;
			case FX_ELEM_TYPE_SPRITE_ORIENTED: return target::FX_ELEM_TYPE_SPRITE_ORIENTED;
			case FX_ELEM_TYPE_SPRITE_ROTATED: return target::FX_ELEM_TYPE_SPRITE_ORIENTED; // spawn angles (0x1414AECC0), H1's type 2 faces the camera
			case FX_ELEM_TYPE_TAIL: return target::FX_ELEM_TYPE_TAIL;
			case FX_ELEM_TYPE_LINE: return target::FX_ELEM_TYPE_LINE;
			case FX_ELEM_TYPE_TRAIL: return target::FX_ELEM_TYPE_TRAIL;
			case FX_ELEM_TYPE_CLOUD: return target::FX_ELEM_TYPE_CLOUD;
			case FX_ELEM_TYPE_MODEL: return target::FX_ELEM_TYPE_MODEL;
			case FX_ELEM_TYPE_OMNI_LIGHT: return target::FX_ELEM_TYPE_OMNI_LIGHT;
			case FX_ELEM_TYPE_SPOT_LIGHT: return target::FX_ELEM_TYPE_SPOT_LIGHT;
			case FX_ELEM_TYPE_SOUND: return target::FX_ELEM_TYPE_SOUND;
			case FX_ELEM_TYPE_LENS_FLARE: return target::FX_ELEM_TYPE_FLARE;
			case FX_ELEM_TYPE_DECAL: return target::FX_ELEM_TYPE_DECAL;
			case FX_ELEM_TYPE_RUNNER: return target::FX_ELEM_TYPE_RUNNER;
			default: return std::nullopt;
			}
		}

		bool has_children(const FxElemDef* elem)
		{
			return probe::name(elem->effectOnImpact.name) || probe::name(elem->effectOnDeath.name) || probe::name(elem->effectEmitted.name)
				|| probe::name(elem->effectAttached.name);
		}

		bool convert_visuals(const element_context& context, target::FxElemDef& result)
		{
			const auto type = static_cast<FxElemType>(context.elem->elemType);
			switch (type)
			{
			case FX_ELEM_TYPE_MODEL: return convert_models(context, result);
			case FX_ELEM_TYPE_OMNI_LIGHT:
			case FX_ELEM_TYPE_SPOT_LIGHT: return convert_light(context, result);
			case FX_ELEM_TYPE_SOUND: return convert_sounds(context, result);
			case FX_ELEM_TYPE_DECAL: return convert_marks(context, result);
			case FX_ELEM_TYPE_RUNNER: return convert_runner(context, result);
			case FX_ELEM_TYPE_TRAIL: set_trail(context, result); return convert_sprite(context, result);
			default: return convert_sprite(context, result);
			}
		}

		target::FxElemDef make_element(const element_context& context, const target::FxElemType type, const bool looping)
		{
			const auto* elem = context.elem;
			target::FxElemDef result{};
			result.elemType = type;
			result.flags = convert_flags(elem);
			if (looping)
			{
				set_looping_spawn(elem, static_cast<float>(elem->spawn.looping.spawnCount.base) + static_cast<float>(elem->spawn.looping.spawnCount.amplitude) * 0.5f, result);
			}
			else
			{
				result.spawn.oneShot.count = convert_range(elem->spawn.oneShot.count);
			}

			set_motion(elem, result, context.allocator);
			set_orientation(context, result);
			set_effect_movement(elem, result);
			set_visual_samples(context, result);
			result.spawnRange = convert_range(elem->spawnRange);
			result.fadeInRange = convert_range(elem->fadeInRange);
			result.fadeOutRange = convert_range(elem->fadeOutRange);
			result.spawnFrustumCullRadius = elem->spawnFrustumCullRadius;
			result.spawnDelayMsec = convert_range(elem->spawnDelayMsec);
			result.lifeSpanMsec = convert_range(elem->lifeSpanMsec);
			set_emission(elem, result);
			result.atlas.entryCount = 1;
			result.sortOrder = elem->displacement;
			result.shadowDensityScale = 1.0f;
			result.volumetricTrailFadeStart = -1.0f;
			return result;
		}

		void set_cloud_particles(const element_context& context, target::FxElemDef& result)
		{
			if (result.elemType != target::FX_ELEM_TYPE_CLOUD)
			{
				return;
			}

			constexpr std::array shapes
			{
				target::FX_ELEM_CLOUD_SHAPE_CUBE, target::FX_ELEM_CLOUD_SHAPE_SPHERE_LARGE, target::FX_ELEM_CLOUD_SHAPE_SPHERE_MEDIUM, target::FX_ELEM_CLOUD_SHAPE_SPHERE_SMALL,
			};
			result.flags = static_cast<target::FxElemDefFlags>(result.flags | shapes[material::get_cloud_size(context.elem).shape]);
		}

		void set_children(const element_context& context, target::FxElemDef& result)
		{
			const auto* elem = context.elem;
			const auto convert = [&](const FxEffectDefRef& effect, const effect_variant& variant)
			{
				return name_reference<target::FxEffectDef>(use(effect.name, variant), context.allocator);
			};

			const auto inner = child_variant(elem, context.variant);
			result.effectOnImpact.handle = convert(elem->effectOnImpact, whole_size(context.variant));
			result.effectOnDeath.handle = convert(elem->effectOnDeath, whole_size(context.variant));
			result.effectEmitted.handle = convert(elem->effectEmitted, inner);
			if (!result.effectEmitted.handle && probe::name(elem->effectAttached.name))
			{
				result.effectEmitted.handle = convert(elem->effectAttached, inner);
				result.flags = static_cast<target::FxElemDefFlags>(result.flags | target::FX_ELEM_EMIT_BOLT | target::FX_ELEM_EMIT_ORIENT_BY_ELEM); // 0x1403063FC
				result.flags2 |= target::FX_ELEM2_EMIT_TRAILS; // starts at the element (0x1402FC3DC)
			}
		}

		void add_spawn_sound(const element_context& context, const std::string& name, const bool looping, std::vector<target::FxElemDef>& result)
		{
			std::vector<target::FxElemVisuals> converted;
			if (!add_sound(name, converted, context.allocator))
			{
				return;
			}

			auto sound = make_element(context, target::FX_ELEM_TYPE_SOUND, looping);
			sound.visualCount = 1;
			sound.visuals.instance = converted.front();
			result.push_back(sound);
		}
	}

	bool is_always_there(const FxElemDef* elem)
	{
		return elem->spawn.looping.count == std::numeric_limits<int>::max() && elem->spawn.looping.intervalMsec <= elem->lifeSpanMsec.base;
	}

	bool is_played(const FxElemDef* elem, const effect_variant& variant)
	{
		constexpr auto team = FX_ELEM_DRAW_FOR_FRIENDS | FX_ELEM_DRAW_FOR_ENEMIES;
		if ((elem->extraFlags & team) && !(elem->extraFlags & (variant.friendly ? FX_ELEM_DRAW_FOR_FRIENDS : FX_ELEM_DRAW_FOR_ENEMIES)))
		{
			return false;
		}

		return elem->extraFlags & FX_ELEM_UNDERWATER ? variant.underwater : !(elem->extraFlags & FX_ELEM_ABOVE_WATER) || !variant.underwater;
	}

	effect_variant whole_size(const effect_variant& variant)
	{
		return {variant.underwater, variant.friendly, 100, variant.light_step};
	}

	effect_variant child_variant(const FxElemDef* elem, const effect_variant& variant)
	{
		constexpr auto size_step = 5;
		auto result = variant;
		result.size_percent = std::max(static_cast<int>(std::lround(mean_child_scale(elem) * 100.0f / size_step)) * size_step, size_step);
		return result;
	}

	bool is_sprite(const FxElemType type)
	{
		return type <= FX_ELEM_TYPE_CLOUD;
	}

	std::vector<target::FxElemDef> convert_element(const element_context& context, const bool looping)
	{
		std::vector<target::FxElemDef> result;
		const auto* elem = context.elem;
		const auto type = convert_type(static_cast<FxElemType>(elem->elemType));
		const auto is_drawn = type != target::FX_ELEM_TYPE_RUNNER && type != target::FX_ELEM_TYPE_SOUND && type != target::FX_ELEM_TYPE_DECAL && type != target::FX_ELEM_TYPE_MODEL;
		if (!type || (is_drawn && !elem->visSamples))
		{
			ZONETOOL_WARNING("effect \"%s\": element %d of type %u is not converted", context.effect->name, context.index, elem->elemType);
			return result;
		}

		report_lost_features(context);
		if (const auto* alias = elem->spawnSound.sound; probe::name(alias))
		{
			add_spawn_sound(context, sound::use(alias), looping, result);
		}

		if (const auto* alias = elem->followSound.sound; probe::name(alias) && !is_always_there(elem))
		{
			add_spawn_sound(context, sound::use_once(alias), looping, result); // stays where the element starts
		}

		auto converted = make_element(context, *type, looping);
		if (type == target::FX_ELEM_TYPE_FLARE)
		{
			std::ranges::move(convert_lens_flare(context, converted), std::back_inserter(result));
			return result;
		}

		if (!convert_visuals(context, converted))
		{
			if (elem->visualCount)
			{
				ZONETOOL_WARNING("effect \"%s\": element %d of type %u is not drawn, its %u visuals do not convert", context.effect->name, context.index,
					static_cast<std::uint32_t>(elem->elemType), elem->visualCount);
			}

			if (!has_children(elem))
			{
				return result;
			}

			converted.elemType = target::FX_ELEM_TYPE_SPRITE_BILLBOARD; // without visuals it moves and is not drawn (0x1402D7670)
			converted.visualCount = 0;
			converted.visuals = {};
			converted.extended = {};
		}

		set_cloud_particles(context, converted);
		set_children(context, converted);
		if (!looping)
		{
			result.push_back(converted);
			return result;
		}

		std::ranges::move(spawn_together(context, converted), std::back_inserter(result));
		return result;
	}

	int extended_size(const target::FxElemDef& elem)
	{
		if (!elem.extended.unknownDef)
		{
			return 0;
		}

		switch (elem.elemType)
		{
		case target::FX_ELEM_TYPE_TRAIL:
			return static_cast<int>(sizeof(target::FxTrailDef) + elem.extended.trailDef->vertCount * sizeof(target::FxTrailVertex)
				+ elem.extended.trailDef->indCount * sizeof(unsigned short));
		case target::FX_ELEM_TYPE_OMNI_LIGHT:
			return static_cast<int>(sizeof(target::FxOmniLightDef));
		case target::FX_ELEM_TYPE_SPOT_LIGHT:
			return static_cast<int>(sizeof(target::FxSpotLightDef));
		case target::FX_ELEM_TYPE_FLARE:
			return lens_flare_size(elem.extended.flareDef);
		default:
			return 0;
		}
	}
}
