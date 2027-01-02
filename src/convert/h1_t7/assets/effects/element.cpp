#include <std_include.hpp>
#include "element.hpp"
#include "../comworld/light_shape.hpp"
#include "../geometry.hpp"
#include "../material.hpp"
#include "../particle_light.hpp"
#include "../xmodel.hpp"

namespace zonetool::h1::converter::t7::effects
{
	namespace
	{
		namespace target = zonetool::t7;

		target::FxFloatRange convert_range(const FxFloatRange& range)
		{
			return {range.base, range.amplitude};
		}

		target::FxIntRange convert_range(const FxIntRange& range)
		{
			return {range.base, range.amplitude};
		}

		bool has_angles(const FxElemDef& elem)
		{
			return std::ranges::any_of(elem.spawnAngles, [](const FxFloatRange& angle) { return angle.base != 0.0f || angle.amplitude != 0.0f; });
		}

		std::optional<std::uint8_t> convert_type(const FxElemDef& elem)
		{
			switch (elem.elemType)
			{
			case FX_ELEM_TYPE_SPRITE_BILLBOARD: return target::FX_ELEM_TYPE_SPRITE_BILLBOARD;
			case FX_ELEM_TYPE_SPRITE_ORIENTED: return has_angles(elem) ? target::FX_ELEM_TYPE_SPRITE_ROTATED : target::FX_ELEM_TYPE_SPRITE_ORIENTED; // only type 2 reads the angles (0x1414AECC0)
			case FX_ELEM_TYPE_SPRITE_ROTATED: return target::FX_ELEM_TYPE_SPRITE_BILLBOARD; // faces the camera in MWR
			case FX_ELEM_TYPE_TAIL: return target::FX_ELEM_TYPE_TAIL;
			case FX_ELEM_TYPE_LINE: return target::FX_ELEM_TYPE_LINE;
			case FX_ELEM_TYPE_TRAIL: return target::FX_ELEM_TYPE_TRAIL;
			case FX_ELEM_TYPE_FLARE: return target::FX_ELEM_TYPE_SPRITE_BILLBOARD; // TODO: the size over the distance and the fade at the edge of the screen are lost
			case FX_ELEM_TYPE_CLOUD: return target::FX_ELEM_TYPE_CLOUD;
			case FX_ELEM_TYPE_MODEL: return target::FX_ELEM_TYPE_MODEL;
			case FX_ELEM_TYPE_DECAL: return target::FX_ELEM_TYPE_DECAL;
			case FX_ELEM_TYPE_RUNNER: return target::FX_ELEM_TYPE_RUNNER;
			default: return {}; // TODO: lights, sounds, spark fountains and clouds, particle simulations, vector fields
			}
		}

		bool is_sprite(const std::uint8_t type)
		{
			return type == target::FX_ELEM_TYPE_SPRITE_BILLBOARD || type == target::FX_ELEM_TYPE_SPRITE_ORIENTED || type == target::FX_ELEM_TYPE_SPRITE_ROTATED
				|| type == target::FX_ELEM_TYPE_TAIL || type == target::FX_ELEM_TYPE_LINE;
		}

		std::int32_t convert_flags(const FxElemDef& elem, const std::uint8_t type)
		{
			constexpr auto shared = FX_ELEM_SPAWN_RELATIVE_TO_EFFECT | FX_ELEM_SPAWN_FRUSTUM_CULL | FX_ELEM_RUNNER_USES_RAND_ROT | FX_ELEM_SPAWN_OFFSET_MASK
				| FX_ELEM_RUN_RELATIVE_TO_OFFSET | FX_ELEM_HAS_VELOCITY_GRAPH_LOCAL | FX_ELEM_HAS_VELOCITY_GRAPH_WORLD | FX_ELEM_HAS_GRAVITY | FX_ELEM_USE_MODEL_PHYSICS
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

			const auto source = static_cast<std::uint32_t>(elem.flags);
			auto flags = source & shared;
			for (const auto& [from, to] : moved)
			{
				flags |= source & from ? to : 0;
			}

			flags |= elem.useItemClip ? target::FX_ELEM_USE_ITEM_CLIP : 0;
			flags |= is_sprite(type) || type == target::FX_ELEM_TYPE_DECAL ? 0 : target::FX_ELEM_UNKNOWN_20000000;
			return static_cast<std::int32_t>(flags);
		}

		float find_color_scale(const FxElemDef& elem) // BO3 keeps 8 bits, dark colours of bright sprites move into the glow
		{
			if (elem.elemLitType != FX_ELEM_LIT_TYPE_NONE && elem.hdrLightingFrac > 0.0f)
			{
				return 1.0f;
			}

			auto brightest = 0.0f;
			for (const auto& sample : std::span(elem.visSamples, elem.visStateIntervalCount + 1))
			{
				brightest = std::max({brightest, std::ranges::max(std::span(sample.base.color, 3)), std::ranges::max(std::span(sample.amplitude.color, 3))});
			}

			return brightest > 0.0f ? brightest : 1.0f;
		}

		float find_brightest(const FxElemDef& elem)
		{
			auto brightest = 0.0f;
			for (const auto& sample : std::span(elem.visSamples, elem.visStateIntervalCount + 1))
			{
				brightest = std::max({brightest, std::ranges::max(sample.base.emissiveScale), std::ranges::max(sample.amplitude.emissiveScale)});
			}

			return brightest;
		}

		target::FxElemVisualState convert_state(const FxElemVisualState& source, const float brightest, const float color_scale)
		{
			target::FxElemVisualState state{};
			const auto glow = std::ranges::max(source.emissiveScale);
			for (auto i = 0; i < 4; i++)
			{
				const auto tint = (i < 3 && glow > 0.0f ? source.emissiveScale[i] / glow : 1.0f) / (i < 3 ? color_scale : 1.0f);
				state.color[i] = static_cast<std::uint8_t>(std::lround(std::clamp(source.color[i] * tint, 0.0f, 1.0f) * 255.0f));
			}

			state.rotationDelta = source.rotationDelta;
			state.rotationTotal = source.rotationTotal;
			state.size[0] = source.size[0];
			state.size[1] = source.size[1];
			state.scale = source.scale;
			state.intensity = brightest > 0.0f ? glow / brightest : 0.0f;
			return state;
		}

		void set_look(const FxElemDef& source, target::FxElemDef& result, utils::memory::allocator& allocator) // colour x (emissiveScale + light x hdrLightingFrac) (h1_1.4 0x140302470)
		{
			const auto brightest = find_brightest(source);
			const auto color_scale = find_color_scale(source);
			result.visStateIntervalCount = source.visStateIntervalCount;
			result.visSamples = allocator.allocate_array<target::FxElemVisStateSample>(source.visStateIntervalCount + 1);
			for (auto i = 0; i <= source.visStateIntervalCount; i++)
			{
				auto& sample = result.visSamples[i];
				sample.base = convert_state(source.visSamples[i].base, brightest, color_scale);
				sample.amplitude = convert_state(source.visSamples[i].amplitude, brightest, color_scale);
				sample.amplitude.intensity -= sample.base.intensity; // MWR keeps the other end, BO3 the way to it
				sample.base.childScale = 1.0f;
			}

			result.billboardPivot[0] = -source.visSamples->base.pivot[0]; // MWR left (0x1402D7BF0), BO3 right (0x1414B335E)
			result.billboardPivot[1] = source.visSamples->base.pivot[1];
			result.hdrScale = brightest * color_scale / comworld::light_shape::bo3_light_scale;
			result.useOldHDRScale = true; // absolute light
			result.levelsInputMax = 1.0f; // these five: all stock sprites
			result.levelsOutputMax = 1.0f;
			result.alphaDissolve = 1.0f;
			result.falloffBeginAngle = 65;
			result.falloffEndAngle = 85;
		}

		void set_atlas(const FxElemDef& source, target::FxElemDef& result)
		{
			const auto& atlas = source.atlas;
			if (!atlas.colIndexBits && !atlas.rowIndexBits)
			{
				return;
			}

			constexpr auto shared = target::FX_ATLAS_PLAY_OVER_LIFE | target::FX_ATLAS_LOOP_ONLY_N_TIMES | target::FX_ATLAS_BLEND_FRAMES | target::FX_ATLAS_START_MASK;
			result.atlas.behavior = static_cast<std::uint8_t>((atlas.behavior & shared) | target::FX_ATLAS_ENABLED);
			result.atlas.index = atlas.index;
			result.atlas.fps = atlas.fps;
			result.atlas.loopCount = atlas.loopCount;
			result.atlas.colIndexBits = atlas.colIndexBits;
			result.atlas.rowIndexBits = atlas.rowIndexBits;
			result.atlas.indexRange = static_cast<std::uint8_t>(std::min<int>(atlas.entryCount, 255));
		}

		void set_motion(const FxElemDef& source, target::FxElemDef& result, utils::memory::allocator& allocator)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				result.spawnOrigin[axis] = convert_range(source.spawnOrigin[axis]);
				result.spawnAngles[axis] = convert_range(source.spawnAngles[axis]);
				result.angularVelocity[axis] = convert_range(source.angularVelocity[axis]);
				result.collMins[axis] = source.collBounds.midPoint[axis] - source.collBounds.halfSize[axis];
				result.collMaxs[axis] = source.collBounds.midPoint[axis] + source.collBounds.halfSize[axis];
			}

			result.spawnOffsetRadius = convert_range(source.spawnOffsetRadius);
			result.spawnOffsetHeight = convert_range(source.spawnOffsetHeight);
			result.initialRotation = convert_range(source.initialRotation);
			result.gravity = convert_range(source.gravity);
			result.reflectionFactor = convert_range(source.reflectionFactor);

			static_assert(sizeof(target::FxElemVelStateSample) == sizeof(FxElemVelStateSample));
			result.velIntervalCount = source.velIntervalCount;
			result.velSamples = allocator.allocate_array<target::FxElemVelStateSample>(source.velIntervalCount + 1);
			std::memcpy(result.velSamples, source.velSamples, sizeof(FxElemVelStateSample) * (source.velIntervalCount + 1));

			result.inhIntervalCount = 1;
			result.inheritSamples = allocator.allocate_array<target::FxFloatRange>(result.inhIntervalCount + 1);
			result.attIntervalCount = 1;
			result.attSamples = allocator.allocate_array<std::uint64_t>(result.attIntervalCount + 1);
			if (const auto share = (source.flags2 & FX_ELEM2_EFFECT_VELOCITY_MASK) >> FX_ELEM2_EFFECT_VELOCITY_SHIFT)
			{
				constexpr auto whole_velocity = 15.0f;
				result.flags |= target::FX_ELEM_INHERIT_EFFECT_MOVEMENT;
				std::ranges::fill(std::span(result.inheritSamples, result.inhIntervalCount + 1), target::FxFloatRange{static_cast<float>(share) / whole_velocity, 0.0f});
			}
		}

		void set_times(const element_source& source, target::FxElemDef& result)
		{
			const auto& elem = *source.elem;
			if (source.looping)
			{
				result.spawn.looping = {elem.spawn.looping.intervalMsec, elem.spawn.looping.count, {1, 0}};
			}
			else
			{
				result.spawn.oneShot.count = convert_range(elem.spawn.oneShot.count);
			}

			result.spawnRange = convert_range(elem.spawnRange);
			result.fadeInRange = convert_range(elem.fadeInRange);
			result.fadeOutRange = convert_range(elem.fadeOutRange);
			result.spawnFrustumCullRadius = elem.spawnFrustumCullRadius;
			result.spawnDelayMsec = convert_range(elem.spawnDelayMsec);
			result.lifeSpanMsec = convert_range(elem.lifeSpanMsec);
			result.emitDist = convert_range(elem.emitDist);
			result.emitDistVariance = convert_range(elem.emitDistVariance);
		}

		target::FxTrailDef* convert_trail(const FxTrailDef* source, utils::memory::allocator& allocator)
		{
			if (!source || !source->verts || !source->inds)
			{
				return nullptr;
			}

			const auto get_fade = [&](const float factor) { return factor > 0.0f ? static_cast<float>(source->repeatDist) / factor : 0.0f; };
			auto* trail = allocator.allocate<target::FxTrailDef>();
			trail->scrollTimeMsec = source->scrollTimeMsec;
			trail->repeatDist = source->repeatDist;
			trail->splitDist = source->invSplitDist > 0.0f ? static_cast<int>(std::lround(1.0f / source->invSplitDist)) : 0;
			trail->fadeInDist = get_fade(source->tailFadingFactor);
			trail->fadeOutDist = get_fade(source->headFadingFactor); // the newest point (0x1414B0210)
			trail->vertCount = static_cast<std::uint32_t>(source->vertCount);
			trail->verts = allocator.allocate_array<target::FxTrailVertex>(trail->vertCount);
			for (auto i = 0; i < source->vertCount; i++)
			{
				std::ranges::copy(source->verts[i].pos, trail->verts[i].pos);
				std::ranges::copy(source->verts[i].normal, trail->verts[i].normal);
				trail->verts[i].texCoord = source->verts[i].texCoord[0];
			}

			trail->indCount = static_cast<std::uint32_t>(source->indCount);
			trail->inds = allocator.allocate_array<std::uint16_t>(trail->indCount);
			std::copy_n(source->inds, source->indCount, trail->inds);
			return trail;
		}

		material::effect_shape get_shape(const std::uint8_t type)
		{
			switch (type)
			{
			case target::FX_ELEM_TYPE_CLOUD: return material::effect_shape::cloud;
			case target::FX_ELEM_TYPE_TRAIL: return material::effect_shape::tail;
			default: return material::effect_shape::sprite;
			}
		}

		material::effect_light get_light(const element_source& source, const target::FxElemDef& result) // BO3 has no field for hdrLightingFrac
		{
			const auto& elem = *source.elem;
			const auto is_lit = elem.elemLitType != FX_ELEM_LIT_TYPE_NONE && elem.hdrLightingFrac > 0.0f;
			return {is_lit ? geometry::scale(particle_light::find(source.effect->name), elem.hdrLightingFrac) : geometry::vec3{}, result.hdrScale};
		}

		target::Material* convert_material(const Material* source, const material::effect_shape shape, const material::effect_light& light, utils::memory::allocator& allocator)
		{
			if (source && source->name && source->name[0] == ',')
			{
				source = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, source->name + 1));
			}

			const auto name = source ? material::dump_effect(source, shape, light) : "";
			if (name.empty())
			{
				return nullptr;
			}

			auto* result = allocator.allocate<target::Material>();
			result->info.name = allocator.duplicate_string(name);
			return result;
		}

		std::span<const FxElemVisuals> get_visuals(const FxElemDef& elem)
		{
			return {elem.visualCount > 1 ? elem.visuals.array : &elem.visuals.instance, static_cast<std::size_t>(elem.visualCount)};
		}

		bool throws_models(const FxElemDef& elem) // BO3 needs the physics preset of each model (0x14146FE90)
		{
			return elem.elemType == FX_ELEM_TYPE_MODEL && elem.flags & FX_ELEM_USE_MODEL_PHYSICS && std::ranges::all_of(get_visuals(elem), [](const FxElemVisuals& visual)
			{
				const auto* model = visual.model ? xmodel::find_loaded(visual.model) : nullptr;
				return model && !xmodel::dump_thrown(model).empty();
			});
		}

		std::optional<target::FxElemVisuals> convert_visual(const FxElemVisuals& source, const std::uint8_t type, const bool is_thrown, const material::effect_light& light, utils::memory::allocator& allocator)
		{
			target::FxElemVisuals result{};
			if (type == target::FX_ELEM_TYPE_MODEL)
			{
				const auto* model = source.model ? xmodel::find_loaded(source.model) : nullptr;
				const auto name = !model ? "" : is_thrown ? xmodel::dump_thrown(model) : xmodel::dump(model);
				if (!name.empty())
				{
					result.model = allocator.allocate<target::XModel>();
					result.model->name = allocator.duplicate_string(name);
				}
			}
			else if (type == target::FX_ELEM_TYPE_RUNNER)
			{
				const auto name = source.effectDef.handle ? effects::dump(source.effectDef.handle->name) : "";
				result.effectDef.name = name.empty() ? nullptr : allocator.duplicate_string(name);
			}
			else
			{
				result.material = convert_material(source.material, get_shape(type), light, allocator);
			}

			return result.anonymous ? std::optional(result) : std::nullopt;
		}

		bool set_marks(const FxElemDef& source, target::FxElemDef& result, const material::effect_light& light, utils::memory::allocator& allocator)
		{
			std::vector<target::FxElemMarkVisuals> marks;
			for (auto i = 0; source.visuals.markArray && i < source.visualCount; i++)
			{
				const auto& materials = source.visuals.markArray[i].materials; // on models, on the world, on the world with displacement
				target::FxElemMarkVisuals mark{};
				mark.materials[0] = convert_material(materials[0], material::effect_shape::decal, light, allocator);
				mark.materials[1] = convert_material(materials[1], material::effect_shape::decal, light, allocator);
				if (mark.materials[0] || mark.materials[1])
				{
					marks.push_back(mark);
				}
			}

			result.visualCount = static_cast<std::uint8_t>(marks.size());
			result.visuals.markArray = allocator.allocate_array<target::FxElemMarkVisuals>(marks.size());
			result.computeVisuals.markArray = allocator.allocate_array<target::FxElemMarkVisuals>(marks.size());
			std::ranges::copy(marks, result.visuals.markArray);
			std::ranges::copy(marks, result.computeVisuals.markArray);
			return !marks.empty();
		}

		bool set_visuals(const element_source& source, target::FxElemDef& result, utils::memory::allocator& allocator)
		{
			const auto& elem = *source.elem;
			if (elem.elemType == FX_ELEM_TYPE_DECAL)
			{
				return set_marks(elem, result, get_light(source, result), allocator);
			}

			const auto light = get_light(source, result);
			const auto is_thrown = throws_models(elem);
			if (!is_thrown)
			{
				result.flags &= ~target::FX_ELEM_USE_MODEL_PHYSICS;
			}

			std::vector<target::FxElemVisuals> visuals;
			for (const auto& visual : get_visuals(elem))
			{
				if (const auto converted = convert_visual(visual, result.elemType, is_thrown, light, allocator))
				{
					visuals.push_back(*converted);
				}
			}

			if (!visuals.empty() && visuals.size() < elem.visualCount)
			{
				ZONETOOL_WARNING("effect \"%s\": %zu of %u visuals of element %d are left out", source.effect->name, elem.visualCount - visuals.size(), elem.visualCount, source.index);
			}

			result.visualCount = static_cast<std::uint8_t>(visuals.size());
			for (auto* visual_set : {&result.visuals, &result.computeVisuals}) // equal in every stock effect
			{
				if (visuals.size() == 1)
				{
					visual_set->instance = visuals.front();
				}
				else if (!visuals.empty())
				{
					visual_set->array = allocator.allocate_array<target::FxElemVisuals>(visuals.size());
					std::ranges::copy(visuals, visual_set->array);
				}
			}

			return !visuals.empty() || !elem.visualCount; // without visuals it carries other effects
		}

		target::FxEffectDefRef convert_child(const FxEffectDefRef& source, utils::memory::allocator& allocator)
		{
			const auto name = source.handle ? effects::dump(source.handle->name) : "";
			return {.name = name.empty() ? nullptr : allocator.duplicate_string(name)};
		}

		FxElemDef fill_runner_samples(const FxElemDef& source, utils::memory::allocator& allocator)
		{
			auto result = source;
			if (!result.velSamples)
			{
				result.velIntervalCount = 1;
				result.velSamples = allocator.allocate_array<FxElemVelStateSample>(2);
			}

			if (!result.visSamples)
			{
				result.visStateIntervalCount = 1;
				result.visSamples = allocator.allocate_array<FxElemVisStateSample>(2);
				for (auto& sample : std::span(result.visSamples, 2))
				{
					std::ranges::fill(sample.base.color, 1.0f);
					sample.base.scale = 1.0f;
				}
			}

			return result;
		}
	}

	std::optional<target::FxElemDef> convert_element(const element_source& original, utils::memory::allocator& allocator)
	{
		const auto elem = original.elem->elemType == FX_ELEM_TYPE_RUNNER ? fill_runner_samples(*original.elem, allocator) : *original.elem;
		auto source = original;
		source.elem = &elem;
		const auto type = convert_type(elem);
		if (!type || !elem.velSamples || !elem.visSamples)
		{
			ZONETOOL_WARNING("effect \"%s\": element %d of type %d is not converted", source.effect->name, source.index, elem.elemType);
			return {};
		}

		if ((elem.flags & FX_ELEM_RUN_MASK) == FX_ELEM_RUN_RELATIVE_TO_CAMERA)
		{
			ZONETOOL_WARNING("effect \"%s\": element %d moves with the camera, BO3 has no such element", source.effect->name, source.index);
		}

		target::FxElemDef result{};
		result.elemType = *type;
		result.flags = convert_flags(elem, *type);
		result.displacement = elem.sortOrder;
		set_times(source, result);
		set_motion(elem, result, allocator);
		set_look(elem, result, allocator);
		set_atlas(elem, result);
		if (elem.elemType == FX_ELEM_TYPE_TRAIL)
		{
			result.extended.trailDef = convert_trail(elem.extended.trailDef, allocator);
		}

		const auto is_lost_trail = elem.elemType == FX_ELEM_TYPE_TRAIL && !result.extended.trailDef;
		if (is_lost_trail || !set_visuals(source, result, allocator))
		{
			ZONETOOL_WARNING("effect \"%s\": element %d has no %s", source.effect->name, source.index, is_lost_trail ? "trail" : "converted visual");
			return {};
		}

		result.effectOnImpact = convert_child(elem.effectOnImpact, allocator);
		result.effectOnDeath = convert_child(elem.effectOnDeath, allocator);
		auto& moving_child = elem.flags & FX_ELEM_EMIT_BOLT ? result.effectAttached : result.effectEmitted; // one effect that stays on the element (0x1403063FC)
		moving_child = convert_child(elem.effectEmitted, allocator);
		if (result.effectEmitted.name && result.emitDist.base + result.emitDistVariance.base <= 0.0f)
		{
			ZONETOOL_WARNING("effect \"%s\": element %d emits without a distance, its effect \"%s\" is left out", source.effect->name, source.index, result.effectEmitted.name);
			result.effectEmitted = {}; // endless loop (0x1415079C3)
		}

		result.libDefIndex = 0xFFFF;
		result.libVisualIndex = 0xFFFF;
		return result;
	}

	float find_extent(const target::FxElemDef& elem)
	{
		const auto find_largest = [](const target::FxFloatRange& range) { return std::max(std::abs(range.base), std::abs(range.base + range.amplitude)); };
		auto extent = find_largest(elem.spawnOffsetRadius) + find_largest(elem.spawnOffsetHeight);
		for (const auto& origin : elem.spawnOrigin)
		{
			extent += find_largest(origin);
		}

		auto way = 0.0f;
		const auto life = static_cast<float>(elem.lifeSpanMsec.base + elem.lifeSpanMsec.amplitude);
		for (const auto& sample : std::span(elem.velSamples, elem.velIntervalCount + 1))
		{
			for (const auto* frame : {&sample.local, &sample.world})
			{
				const auto& delta = frame->totalDelta;
				way = std::max(way, std::hypot(std::abs(delta.base[0]) + std::abs(delta.amplitude[0]), std::abs(delta.base[1]) + std::abs(delta.amplitude[1]),
					std::abs(delta.base[2]) + std::abs(delta.amplitude[2])) * life);
			}
		}

		auto size = 0.0f;
		for (const auto& sample : std::span(elem.visSamples, elem.visStateIntervalCount + 1))
		{
			for (auto i = 0; i < 2; i++)
			{
				size = std::max(size, std::abs(sample.base.size[i]) + std::abs(sample.amplitude.size[i]));
			}
		}

		return extent + way + size;
	}
}
