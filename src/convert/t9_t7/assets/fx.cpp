#include <std_include.hpp>

#include "../include.hpp"
#include "../look.hpp"
#include "category_volume.hpp"
#include "comworld.hpp"
#include "dynents.hpp"
#include "fx.hpp"
#include "image.hpp"
#include "lens_flare.hpp"
#include "light_effects.hpp"
#include "map_rules.hpp"
#include "material.hpp"
#include "sound.hpp"
#include "xmodel.hpp"

#include <numeric>

namespace zonetool::t9::converter::t7::fx
{
	namespace
	{
		std::map<std::string, std::uint32_t> missing_sprites;

		namespace target = zonetool::t7;

		struct tint_volume
		{
			category_volume::volume source;
			const GfxWorldEffectTints* tints;
		};

		constexpr auto tint_category = 6u;

		std::map<std::pair<const FxEffectDef*, const GfxWorldEffectTints*>, std::string> converted;
		const GfxWorldEffectTints* tints = nullptr;
		const GfxWorldEffectTints* outdoor_tints = nullptr;
		const GfxWorldEffectTints* first_tints = nullptr;
		std::vector<tint_volume> tint_volumes;
		bool in_weapon_effect = false;

		template <typename T>
		const T* resolve(const XAssetType type, const T* asset)
		{
			if (!asset)
			{
				return nullptr;
			}

			const auto* loaded = static_cast<const T*>(db_find_asset(type, xhash_name(asset->name)));
			return loaded ? loaded : asset;
		}

		std::optional<std::uint8_t> convert_type(const FxElemType type)
		{
			switch (type)
			{
			case FX_ELEM_TYPE_SPRITE_BILLBOARD:
				return target::FX_ELEM_TYPE_SPRITE_BILLBOARD;
			case FX_ELEM_TYPE_SPRITE_ORIENTED:
				return target::FX_ELEM_TYPE_SPRITE_ORIENTED;
			case FX_ELEM_TYPE_SPRITE_ROTATED:
				return target::FX_ELEM_TYPE_SPRITE_ROTATED;
			case FX_ELEM_TYPE_TAIL:
				return target::FX_ELEM_TYPE_TAIL;
			case FX_ELEM_TYPE_LINE:
				return target::FX_ELEM_TYPE_LINE;
			case FX_ELEM_TYPE_TRAIL:
				return target::FX_ELEM_TYPE_TRAIL;
			case FX_ELEM_TYPE_CLOUD:
				return target::FX_ELEM_TYPE_CLOUD;
			case FX_ELEM_TYPE_MODEL:
				return target::FX_ELEM_TYPE_MODEL;
			case FX_ELEM_TYPE_DECAL:
				return target::FX_ELEM_TYPE_DECAL;
			case FX_ELEM_TYPE_RUNNER:
				return target::FX_ELEM_TYPE_RUNNER;
			case FX_ELEM_TYPE_LIGHT:
				return target::FX_ELEM_TYPE_OMNI_LIGHT;
			case FX_ELEM_TYPE_KLF:
				return target::FX_ELEM_TYPE_LENS_FLARE;
			default:
				return {};
			}
		}

		std::string describe_missing(const std::uint32_t type)
		{
			switch (type)
			{
			case FX_ELEM_TYPE_LIGHT_ANIMATION:
				return "light animation, goes to its light";
			case FX_ELEM_TYPE_VECTOR_FIELD:
				return "vector field, BO3 has no such force";
			case FX_ELEM_TYPE_UNKNOWN_15:
				return "beam, BO3 has no such beam";
			default:
				return std::format("type {}", type);
			}
		}

		bool has_material(const FxElemType type)
		{
			switch (type)
			{
			case FX_ELEM_TYPE_SPRITE_BILLBOARD:
			case FX_ELEM_TYPE_SPRITE_ORIENTED:
			case FX_ELEM_TYPE_SPRITE_ROTATED:
			case FX_ELEM_TYPE_TAIL:
			case FX_ELEM_TYPE_LINE:
			case FX_ELEM_TYPE_TRAIL:
			case FX_ELEM_TYPE_CLOUD:
				return true;
			default:
				return false;
			}
		}

		constexpr std::uint32_t physics_flags = target::FX_ELEM_USE_MODEL_PHYSICS | target::FX_ELEM_THROW_MODEL;

		bool throws_models(const FxElemDef& source)
		{
			if (source.elemType != FX_ELEM_TYPE_MODEL || !(static_cast<std::uint32_t>(source.flags) & physics_flags) || !source.visualCount)
			{
				return false;
			}

			for (auto i = 0u; i < source.visualCount; i++)
			{
				const auto* model = resolve(ASSET_TYPE_XMODEL, source.visualCount == 1 ? source.visuals.instance.model : source.visuals.array ? source.visuals.array[i].visual.model : nullptr);
				if (model && dynents::dump_thrown_model(model).empty())
				{
					return false;
				}
			}

			return true;
		}

		std::uint32_t convert_flags(const FxElemDef& source)
		{
			auto flags = static_cast<std::uint32_t>(source.flags) & ~FX_ELEM_SECOND_DISTORTION_SORT;
			if (source.gravity.base != 0.0f || source.gravity.amplitude != 0.0f)
			{
				flags |= target::FX_ELEM_HAS_GRAVITY; // T9 has no bit for it
			}

			if (source.elemType == FX_ELEM_TYPE_MODEL && (flags & physics_flags) && !throws_models(source))
			{
				ZONETOOL_WARNING("effect: %u models have no physics preset, they do not fall", static_cast<std::uint32_t>(source.visualCount));
				flags &= ~physics_flags;
			}

			const auto is_sprite = source.visualCount && has_material(source.elemType) && source.elemType != FX_ELEM_TYPE_TRAIL && source.elemType != FX_ELEM_TYPE_CLOUD;
			return flags | (is_sprite || source.elemType == FX_ELEM_TYPE_DECAL ? 0u : target::FX_ELEM_UNKNOWN_20000000);
		}

		std::int32_t convert_extra_flags(const std::int32_t source)
		{
			const auto flags = static_cast<std::uint32_t>(source);
			return static_cast<std::int32_t>((flags & FX_ELEM_EXTRA_SHARED_MASK) | (flags & FX_ELEM_EXTRA_SHIFTED_MASK) >> 1);
		}

		std::array<std::uint32_t, 3> channel_value(const FxElemDef& elem, const FxCurveChannelIndex channel, const bool curve_b, const std::uint32_t key)
		{
			const auto components = channel == FX_CHANNEL_ROTATION ? 2u : channel == FX_CHANNEL_SCALE ? 3u : 1u;
			const auto& curve = elem.channels[channel];
			const auto start = curve_b ? curve.startB : curve.startA;
			const auto count = curve_b ? curve.keyCountB : curve.keyCountA;

			std::array<std::uint32_t, 3> value{};
			if (!count)
			{
				const auto one = std::bit_cast<std::uint32_t>(1.0f);
				const auto fallback = channel == FX_CHANNEL_COLOR ? 0xFFFFFFFFu : channel == FX_CHANNEL_SCALE && !curve_b ? one : 0u;
				value.fill(fallback);
				return value;
			}

			const auto at = start + std::min(key, count - 1u) * components;
			for (auto i = 0u; i < components; i++)
			{
				value[i] = elem.values && at + i < elem.valueCount ? elem.values[at + i] : 0;
			}

			return value;
		}

		float channel_float(const FxElemDef& elem, const FxCurveChannelIndex channel, const bool curve_b, const std::uint32_t key)
		{
			const auto value = std::bit_cast<float>(channel_value(elem, channel, curve_b, key)[0]);
			return std::isfinite(value) ? value : 0.0f;
		}

		void convert_visual_state(const FxElemDef& elem, const bool curve_b, const std::uint32_t key, target::FxElemVisualState& state)
		{
			const auto color = channel_value(elem, FX_CHANNEL_COLOR, curve_b, key)[0];
			state.color[0] = static_cast<std::uint8_t>(color);
			state.color[1] = static_cast<std::uint8_t>(color >> 8);
			state.color[2] = static_cast<std::uint8_t>(color >> 16);
			state.color[3] = static_cast<std::uint8_t>(color >> 24);

			const auto rotation = channel_value(elem, FX_CHANNEL_ROTATION, curve_b, key);
			state.rotationDelta = std::bit_cast<float>(rotation[0]);
			state.rotationTotal = std::bit_cast<float>(rotation[1]);
			state.size[0] = channel_float(elem, FX_CHANNEL_SIZE0, curve_b, key);
			state.size[1] = channel_float(elem, FX_CHANNEL_SIZE1, curve_b, key);
			state.scale = channel_float(elem, FX_CHANNEL_SCALE, curve_b, key);
			state.emissive = channel_float(elem, FX_CHANNEL_EMISSIVE, curve_b, key);
		}

		target::FxElemVisStateSample* convert_visual_states(const FxElemDef& elem, utils::memory::allocator& allocator)
		{
			auto* samples = allocator.allocate_array<target::FxElemVisStateSample>(elem.recordCount + 1);
			for (auto key = 0u; key <= elem.recordCount; key++)
			{
				convert_visual_state(elem, false, key, samples[key].base);
				samples[key].base.unknown24 = 1.0f; // stock: every base sample of mp_nuketown_x
				convert_visual_state(elem, true, key, samples[key].amplitude);
			}

			return samples;
		}

		void square_emissive(target::FxElemVisStateSample& sample) // BO3 applies the curve once to absolute light, T9 twice
		{
			const auto end = sample.base.emissive + sample.amplitude.emissive;
			sample.base.emissive *= sample.base.emissive;
			sample.amplitude.emissive = end * end - sample.base.emissive;
		}

		std::array<float, 3> convert_color_space(const std::array<float, 3>& color) // BT.709 to BT.2020, vertex shader of all T9 sprite techsets
		{
			if (get_look().wide_scene > 0.0f)
			{
				return color;
			}

			const std::array<std::array<float, 3>, 3> rows{{{0.6274f, 0.3293f, 0.0433f}, {0.0691f, 0.9195f, 0.0114f}, {0.0164f, 0.0880f, 0.8956f}}};
			std::array<float, 3> result{};
			for (auto i = 0u; i < 3u; i++)
			{
				result[i] = rows[i][0] * color[0] + rows[i][1] * color[1] + rows[i][2] * color[2];
			}

			return result;
		}

		void convert_color_space(target::FxElemVisualState& state)
		{
			const auto color = convert_color_space(std::array{static_cast<float>(state.color[0]), static_cast<float>(state.color[1]), static_cast<float>(state.color[2])});
			std::ranges::transform(color, state.color, [](const float value) { return static_cast<std::uint8_t>(std::lround(value)); });
		}

		std::array<float, 3> get_glow_tint(const FxElemDef& elem) // VS of techset 0161530fa8d89f2a
		{
			if (!tints || elem.tintIndex >= std::size(tints->colors))
			{
				return {1.0f, 1.0f, 1.0f};
			}

			const auto& tint = tints->colors[elem.tintIndex];
			return convert_color_space(std::array{std::max(tint[0], 0.0f), std::max(tint[1], 0.0f), std::max(tint[2], 0.0f)});
		}

		std::array<float, 3> get_glow_color(const FxElemDef& elem)
		{
			auto color = get_glow_tint(elem);
			const auto brightness = std::ranges::max(color);
			std::ranges::transform(color, color.begin(), [brightness](const float value) { return brightness > 0.0f ? value / brightness : 1.0f; });
			return color;
		}

		void apply_tint(const FxElemDef& elem, const bool is_absolute, target::FxElemVisualState& state)
		{
			const auto& tint = tints->colors[elem.tintIndex];
			const auto brightness = std::ranges::max(get_glow_tint(elem));
			state.emissive *= is_absolute ? std::min(brightness, 1.0f) : std::sqrt(std::min(brightness, 1.0f)); // BO3 squares it, get_hdr_scale has the part above 1
			const auto is_mist = elem.tintIndex == EFFECT_TINT_MIST;
			const auto density = is_mist ? get_look().mist : 1.0f;
			for (auto i = 0u; is_mist && i < 3u; i++)
			{
				state.color[i] = static_cast<std::uint8_t>(std::lround(state.color[i] * std::clamp(get_look().mist_light, 0.0f, 1.0f)));
			}

			state.color[3] = static_cast<std::uint8_t>(std::lround(state.color[3] * std::clamp(tint[3] * density, 0.0f, 1.0f)));
		}

		template <typename T>
		T* make_reference(const std::string& name, utils::memory::allocator& allocator)
		{
			auto* reference = allocator.allocate<T>();
			reference->name = allocator.duplicate_string(name);
			return reference;
		}

		std::array<float, 3> get_average_color(const FxElemDef& elem)
		{
			std::array<float, 3> color{};
			auto weight = 0.0f;
			for (auto key = 0u; key <= elem.recordCount; key++)
			{
				const auto value = channel_value(elem, FX_CHANNEL_COLOR, false, key)[0];
				const auto alpha = (value >> 24) + 1.0f;
				weight += alpha;
				for (auto i = 0; i < 3; i++)
				{
					color[i] += alpha * ((value >> (i * 8)) & 0xFF) / 255.0f;
				}
			}

			for (auto& value : color)
			{
				value = std::round(value / weight * 16.0f) / 16.0f;
			}

			return color;
		}

		const Material* find_sprite_material(const FxElemDef& elem)
		{
			if (!has_material(elem.elemType))
			{
				return nullptr;
			}

			return resolve(ASSET_TYPE_MATERIAL, elem.visualCount <= 1 ? elem.visuals.instance.material : elem.visuals.array ? elem.visuals.array[0].visual.material : nullptr);
		}

		bool is_absolute_glow(const FxElemDef& elem)
		{
			const auto* material = find_sprite_material(elem);
			return material && (elem.useOldHDRScale || material::get_effect_settings(material).has_ramp);
		}

		float get_brightest_emissive(const FxElemDef& elem) // T9 applies the curve twice
		{
			auto brightest = 0.0f;
			for (auto key = 0u; key <= elem.recordCount; key++)
			{
				const auto start = channel_float(elem, FX_CHANNEL_EMISSIVE, false, key);
				const auto end = start + channel_float(elem, FX_CHANNEL_EMISSIVE, true, key);
				brightest = std::max({brightest, start * start, end * end});
			}

			return brightest;
		}

		bool is_weapon_glow(const FxElemDef& elem) // brighter than white in every scene, follows the exposure as the stock flashes
		{
			return in_weapon_effect && is_absolute_glow(elem) && get_brightest_emissive(elem) > 0.0f;
		}

		float get_peak(const FxElemDef& elem)
		{
			if (!find_sprite_material(elem))
			{
				return 1.0f;
			}

			auto peak = 1.0f;
			for (auto i = 0u; i < elem.visualCount; i++)
			{
				const auto* material = resolve(ASSET_TYPE_MATERIAL, elem.visualCount <= 1 ? elem.visuals.instance.material : elem.visuals.array[i].visual.material);
				peak = material ? std::max(peak, material::get_effect_settings(material).peak) : peak;
			}

			if (is_weapon_glow(elem))
			{
				return peak;
			}

			const auto scale = std::exp2(elem.hdrScale) * std::max(std::ranges::max(get_glow_tint(elem)), 1.0f) * get_brightest_emissive(elem);
			return is_absolute_glow(elem) && scale > 0.0f ? std::clamp(get_look().effect_glow / scale, 1.0f, peak) : peak;
		}

		float get_hdr_scale(const FxElemDef& elem) // stops (sub_7FF6E15EC360)
		{
			if (!find_sprite_material(elem))
			{
				return elem.hdrScale; // 0 on every stock decal and model of both games
			}

			const auto scale = std::exp2(elem.hdrScale) * std::max(std::ranges::max(get_glow_tint(elem)), 1.0f) * get_peak(elem);
			if (is_weapon_glow(elem))
			{
				return get_look().effect_muzzle * std::min(scale * get_brightest_emissive(elem) / get_look().effect_glow, 1.0f);
			}

			if (!is_absolute_glow(elem))
			{
				return std::min(scale / image::get_exposure_ratio(), get_look().effect_flash);
			}

			return std::min(scale, get_look().effect_glow / std::max(get_brightest_emissive(elem), 0.000001f)) * comworld::light_unit_scale;
		}

		material::effect_shape get_shape(const FxElemType type)
		{
			switch (type)
			{
			case FX_ELEM_TYPE_CLOUD:
				return material::effect_shape::cloud;
			case FX_ELEM_TYPE_TRAIL:
				return material::effect_shape::line;
			default:
				return material::effect_shape::sprite;
			}
		}

		target::Material* make_material(const Material* source, const FxElemType type, const FxElemDef& elem, utils::memory::allocator& allocator)
		{
			source = resolve(ASSET_TYPE_MATERIAL, source);
			if (!source)
			{
				return nullptr;
			}

			if (zonetool::t9::material::is_placeholder(source))
			{
				missing_sprites[xhash_name(source->name)]++;
				return nullptr;
			}

			auto* material = allocator.allocate<target::Material>();
			material->info.name = allocator.duplicate_string(material::dump_effect(source, {get_average_color(elem), get_hdr_scale(elem), get_shape(type), get_peak(elem), in_weapon_effect, get_glow_color(elem), elem.alphaDissolve}));
			return material;
		}

		target::Material* make_decal_material(const Material* source, const bool deferred, utils::memory::allocator& allocator)
		{
			const auto* asset = resolve(ASSET_TYPE_MATERIAL, source);
			if (!asset || zonetool::t9::material::is_placeholder(asset))
			{
				return nullptr;
			}

			auto* material = allocator.allocate<target::Material>();
			material->info.name = allocator.duplicate_string(material::dump_effect_decal(asset, deferred));
			return material;
		}

		bool convert_visual(const FxElemVisual& source, const FxElemType type, const FxElemDef& elem, target::FxElemVisuals& visual, utils::memory::allocator& allocator)
		{
			switch (type)
			{
			case FX_ELEM_TYPE_MODEL:
			{
				const auto* model = resolve(ASSET_TYPE_XMODEL, source.model);
				if (model && throws_models(elem))
				{
					visual.model = make_reference<target::XModel>(dynents::dump_thrown_model(model), allocator);
					return true;
				}

				if (!model || !xmodel::dump(model))
				{
					return false;
				}

				visual.model = make_reference<target::XModel>(xhash_name(model->name), allocator);
				return true;
			}
			case FX_ELEM_TYPE_RUNNER:
			{
				const auto* effect = resolve(ASSET_TYPE_FX, source.effectDef);
				const auto name = effect ? dump(effect) : std::string{};
				visual.effectDef.name = name.empty() ? nullptr : allocator.duplicate_string(name);
				return !name.empty();
			}
			default:
				visual.material = make_material(source.material, type, elem, allocator);
				return visual.material != nullptr;
			}
		}

		const Klf* find_klf(const FxElemDef& elem)
		{
			const auto* klf = elem.extended.klf;
			if (klf && klf->entryCount)
			{
				return klf;
			}

			GUID guid{};
			std::memcpy(&guid, &elem.visuals, sizeof(guid));
			const auto name = std::format("{:08x}-{:04x}-{:04x}-{:02x}{:02x}-{:02x}{:02x}{:02x}{:02x}{:02x}{:02x}", guid.Data1, guid.Data2, guid.Data3,
				guid.Data4[0], guid.Data4[1], guid.Data4[2], guid.Data4[3], guid.Data4[4], guid.Data4[5], guid.Data4[6], guid.Data4[7]);
			klf = static_cast<const Klf*>(db_find_asset(ASSET_TYPE_KLF, name));
			if (!klf || !klf->entryCount)
			{
				ZONETOOL_WARNING("lens flare \"%s\" is not in the loaded zones", name.data());
				return nullptr;
			}

			return klf;
		}

		bool convert_lens_flare(const FxElemDef& source, target::FxElemDef& elem, utils::memory::allocator& allocator)
		{
			const auto name = lens_flare::dump(find_klf(source));
			if (name.empty())
			{
				return false;
			}

			auto& flare = elem.visuals.instance.lensFlare;
			std::memcpy(flare.guid, &source.visuals, sizeof(flare.guid));
			std::ranges::copy(source.flareDirection, flare.direction);
			flare.radius = source.flareRadius;
			elem.visualCount = 1;
			elem.extraFlags = target::FX_ELEM_LENSFLARE_OCCLUDED_BY_GEOMETRY;
			elem.extended.lensflareDef = make_reference<target::NewLensflareDef>(name, allocator);
			return true;
		}

		void set_flare_source(target::FxElemDef& elem, const std::uint32_t index) // placed flares with an equal direction share one position (0x141599870)
		{
			const auto angle = static_cast<float>(index) * 0.01f;
			auto* direction = elem.visuals.instance.lensFlare.direction;
			direction[0] = std::cos(angle);
			direction[1] = std::sin(angle);
			direction[2] = 0.0f;
		}

		bool has_lens_flare(const FxEffectDef* effect)
		{
			const auto count = effect->elemDefs ? effect->elemDefCounts[0] + effect->elemDefCounts[1] + effect->elemDefCounts[2] : 0;
			return std::any_of(effect->elemDefs, effect->elemDefs + count, [](const FxElemDef& elem) { return elem.elemType == FX_ELEM_TYPE_KLF; });
		}

		float get_light_radius(const FxElemDef& elem)
		{
			auto radius = 1.0f;
			for (auto key = 0u; key <= elem.recordCount; key++)
			{
				const auto base = channel_float(elem, FX_CHANNEL_LIGHT_RADIUS, false, key);
				radius = std::max({radius, base, base + channel_float(elem, FX_CHANNEL_LIGHT_RADIUS, true, key)});
			}

			return radius;
		}

		std::string get_light_name(const XHash name, const ComPrimaryLight& light) // different lights of T9 effects share one name
		{
			return std::format("light_{}_{:08x}", xhash_name(name), image::hash_name({reinterpret_cast<const char*>(&light), offsetof(ComPrimaryLight, image)}));
		}

		void set_light_color(const FxElemDef& elem, const std::uint32_t key, target::FxElemVisStateSample& sample) // the color of the element, not of the light (0x7FF6E15E3601)
		{
			target::FxElemVisualState state{};
			convert_visual_state(elem, false, key, state);
			std::copy_n(state.color, 3, sample.base.color);
			std::copy_n(state.color, 3, sample.amplitude.color);
		}

		bool convert_light(const FxElemDef& source, target::FxElemDef& elem, utils::memory::allocator& allocator)
		{
			const auto* light = source.visualCount <= 1 ? source.visuals.instance.lightDef : nullptr;
			if (!light)
			{
				return false;
			}

			elem.extraFlags &= ~target::FX_ELEM_EXTRA_CLIENT_BRIGHTNESS; // (0x1414AB871)
			elem.visualCount = 1;
			auto source_light = light->light;
			source_light.radius = get_light_radius(source); // (0x7FF6E15D9B0E)
			elem.visuals.instance.lightDescription = light_effects::dump_description(source_light, get_light_name(light->name, source_light), allocator);
			elem.extended.lightDescription = elem.visuals.instance.lightDescription;
			for (auto key = 0u; key <= elem.visStateIntervalCount; key++)
			{
				light_effects::set_color(elem.visSamples[key], elem.visuals.instance.lightDescription->light.config._color, channel_float(source, FX_CHANNEL_EMISSIVE, false, key), channel_float(source, FX_CHANNEL_EMISSIVE, true, key));
				set_light_color(source, key, elem.visSamples[key]);
				elem.visSamples[key].base.lightRadius = channel_float(source, FX_CHANNEL_LIGHT_RADIUS, false, key);
				elem.visSamples[key].base.lightAngle = channel_float(source, FX_CHANNEL_LIGHT_ANGLE, false, key);
			}

			return true;
		}

		target::FxTrailDef* convert_trail(const FxTrailDef* source, utils::memory::allocator& allocator)
		{
			if (!source || !source->verts || !source->inds)
			{
				return nullptr;
			}

			auto* trail = allocator.allocate<target::FxTrailDef>();
			trail->scrollTimeMsec = source->scrollTimeMsec;
			trail->repeatDist = source->repeatDist;
			trail->splitDist = source->splitDist;
			trail->fadeInDist = source->fadeInDist;
			trail->fadeOutDist = source->fadeOutDist;
			trail->vertCount = static_cast<std::uint32_t>(source->vertCount);
			trail->indCount = static_cast<std::uint32_t>(source->indCount);
			trail->verts = allocator.allocate_array<target::FxTrailVertex>(trail->vertCount);
			trail->inds = allocator.allocate_array<std::uint16_t>(trail->indCount);
			static_assert(sizeof(target::FxTrailVertex) == sizeof(FxTrailVertex));
			std::memcpy(trail->verts, source->verts, sizeof(FxTrailVertex) * trail->vertCount);
			std::copy_n(source->inds, trail->indCount, trail->inds);
			return trail;
		}

		target::FxElemSound convert_sound(const XHash source, const bool looping, utils::memory::allocator& allocator)
		{
			const auto name = sound::add_alias(source, looping);
			return {.sound = name.empty() ? nullptr : allocator.duplicate_string(name)};
		}

		bool convert_visuals(const FxElemDef& source, target::FxElemDef& elem, utils::memory::allocator& allocator)
		{
			if (source.elemType == FX_ELEM_TYPE_TRAIL)
			{
				elem.extended.trailDef = convert_trail(source.extended.trailDef, allocator);
				if (!elem.extended.trailDef)
				{
					return false;
				}
			}

			if (source.elemType == FX_ELEM_TYPE_LIGHT)
			{
				return convert_light(source, elem, allocator);
			}

			if (source.elemType == FX_ELEM_TYPE_KLF)
			{
				return convert_lens_flare(source, elem, allocator);
			}

			if (source.elemType == FX_ELEM_TYPE_DECAL)
			{
				auto* marks = allocator.allocate_array<target::FxElemMarkVisuals>(source.visualCount);
				for (auto i = 0u; source.visuals.decalArray && i < source.visualCount; i++)
				{
					marks[i].materials[0] = make_decal_material(source.visuals.decalArray[i].materials[0], false, allocator);
					marks[i].materials[1] = make_decal_material(source.visuals.decalArray[i].materials[1], true, allocator);
				}

				elem.visuals.markArray = marks;
				return source.visualCount != 0;
			}

			if (!source.visualCount && has_material(source.elemType)) // carries its sounds and other effects
			{
				return true;
			}

			if (source.visualCount <= 1)
			{
				return convert_visual(source.visuals.instance, source.elemType, source, elem.visuals.instance, allocator);
			}

			auto* visuals = allocator.allocate_array<target::FxElemVisuals>(source.visualCount);
			auto count = 0;
			for (auto i = 0u; source.visuals.array && i < source.visualCount; i++)
			{
				if (convert_visual(source.visuals.array[i].visual, source.elemType, source, visuals[count], allocator))
				{
					count++;
				}
			}

			elem.visualCount = static_cast<std::uint8_t>(count);
			if (count == 1)
			{
				elem.visuals.instance = visuals[0];
			}
			else
			{
				elem.visuals.array = visuals;
			}

			return count != 0;
		}

		target::FxElemDefVisuals copy_visuals(const target::FxElemDef& elem, utils::memory::allocator& allocator) // stock: compute visuals equal the visuals, a lens flare has none
		{
			if (elem.elemType == target::FX_ELEM_TYPE_LENS_FLARE)
			{
				return {};
			}

			auto visuals = elem.visuals;
			if (elem.elemType == target::FX_ELEM_TYPE_DECAL)
			{
				visuals.markArray = allocator.allocate_array<target::FxElemMarkVisuals>(elem.visualCount);
				std::copy_n(elem.visuals.markArray, elem.visualCount, visuals.markArray);
			}
			else if (elem.visualCount > 1)
			{
				visuals.array = allocator.allocate_array<target::FxElemVisuals>(elem.visualCount);
				std::copy_n(elem.visuals.array, elem.visualCount, visuals.array);
			}

			return visuals;
		}

		target::FxEffectDefRef convert_effect_reference(const FxEffectDef* source, utils::memory::allocator& allocator)
		{
			const auto* effect = resolve(ASSET_TYPE_FX, source);
			const auto name = effect ? dump(effect) : std::string{};
			return {.name = name.empty() ? nullptr : allocator.duplicate_string(name)};
		}

		std::optional<target::FxElemDef> convert_elem(const FxElemDef& source, utils::memory::allocator& allocator)
		{
			const auto type = convert_type(source.elemType);
			if (!type)
			{
				return {};
			}

			const auto* sprite = find_sprite_material(source);
			const auto settings = sprite ? material::get_effect_settings(sprite) : material::effect_settings{};
			target::FxElemDef elem{};
			elem.elemType = *type;
			elem.visualCount = source.visualCount;
			elem.flags = static_cast<std::int32_t>(convert_flags(source));
			elem.extraFlags = convert_extra_flags(source.extraFlags);
			std::memcpy(&elem.spawn, &source.spawn, sizeof(elem.spawn));
			std::memcpy(&elem.spawnRange, &source.spawnRange, sizeof(elem.spawnRange));
			std::memcpy(&elem.fadeInRange, &source.fadeInRange, sizeof(elem.fadeInRange));
			std::memcpy(&elem.fadeOutRange, &source.fadeOutRange, sizeof(elem.fadeOutRange));
			elem.spawnFrustumCullRadius = source.spawnFrustumCullRadius;
			std::memcpy(&elem.spawnDelayMsec, &source.spawnDelayMsec, sizeof(elem.spawnDelayMsec));
			std::memcpy(&elem.lifeSpanMsec, &source.lifeSpanMsec, sizeof(elem.lifeSpanMsec));
			std::memcpy(elem.spawnOrigin, source.spawnOrigin, sizeof(elem.spawnOrigin));
			std::memcpy(&elem.spawnOffsetRadius, &source.spawnOffsetRadius, sizeof(elem.spawnOffsetRadius));
			std::memcpy(&elem.spawnOffsetHeight, &source.spawnOffsetHeight, sizeof(elem.spawnOffsetHeight));
			std::memcpy(elem.spawnAngles, source.spawnAngles, sizeof(elem.spawnAngles));
			std::memcpy(elem.angularVelocity, source.angularVelocity, sizeof(elem.angularVelocity));
			std::memcpy(&elem.initialRotation, &source.initialRotation, sizeof(elem.initialRotation));
			elem.rotationAxis = source.rotationAxis;
			std::ranges::copy(source.collMins, elem.collMins);
			std::ranges::copy(source.collMaxs, elem.collMaxs);
			std::memcpy(&elem.gravity, &source.gravity, sizeof(elem.gravity));
			std::memcpy(&elem.reflectionFactor, &source.reflectionFactor, sizeof(elem.reflectionFactor));

			elem.atlas.behavior = source.atlas.behavior;
			elem.atlas.index = source.atlas.index;
			elem.atlas.fps = source.atlas.fps;
			elem.atlas.loopCount = source.atlas.loopCount;
			elem.atlas.colIndexBits = source.atlas.colIndexBits;
			elem.atlas.rowIndexBits = source.atlas.rowIndexBits;
			elem.atlas.indexRange = source.atlas.entryCount[1] ? 0xFF : source.atlas.entryCount[0];

			elem.velIntervalCount = source.velSampleCount;
			elem.velSamples = allocator.allocate_array<target::FxElemVelStateSample>(source.velSampleCount + 1);
			if (source.velSamples)
			{
				std::memcpy(elem.velSamples, source.velSamples, sizeof(target::FxElemVelStateSample) * (source.velSampleCount + 1));
			}

			elem.inhIntervalCount = source.sample2Count;
			elem.inheritSamples = allocator.allocate_array<target::FxFloatRange>(source.sample2Count + 1);
			if (source.samples2)
			{
				std::memcpy(elem.inheritSamples, source.samples2, sizeof(std::uint64_t) * (source.sample2Count + 1));
			}

			elem.attIntervalCount = source.sample3Count;
			elem.attSamples = allocator.allocate_array<std::uint64_t>(source.sample3Count + 1);
			if (source.samples3)
			{
				std::memcpy(elem.attSamples, source.samples3, sizeof(std::uint64_t) * (source.sample3Count + 1));
			}

			elem.visStateIntervalCount = source.recordCount;
			elem.visSamples = convert_visual_states(source, allocator);
			const auto is_weapon = is_weapon_glow(source);
			const auto is_absolute = is_absolute_glow(source) && !is_weapon;
			for (auto key = 0u; is_absolute && key <= source.recordCount; key++)
			{
				square_emissive(elem.visSamples[key]);
			}

			for (auto key = 0u; is_weapon && key <= source.recordCount; key++)
			{
				const auto scale = 1.0f / std::sqrt(get_brightest_emissive(source));
				elem.visSamples[key].base.emissive *= scale;
				elem.visSamples[key].amplitude.emissive *= scale;
			}

			for (auto key = 0u; settings.has_ramp && key <= source.recordCount; key++)
			{
				std::fill_n(elem.visSamples[key].base.color, 3, std::uint8_t{0xFF});
				std::fill_n(elem.visSamples[key].amplitude.color, 3, std::uint8_t{0xFF});
			}

			for (auto key = 0u; sprite && key <= source.recordCount; key++)
			{
				convert_color_space(elem.visSamples[key].base);
				convert_color_space(elem.visSamples[key].amplitude);
			}

			for (auto key = 0u; sprite && tints && source.tintIndex < std::size(tints->colors) && key <= source.recordCount; key++)
			{
				apply_tint(source, is_absolute, elem.visSamples[key].base);
				apply_tint(source, is_absolute, elem.visSamples[key].amplitude);
			}

			if (!convert_visuals(source, elem, allocator))
			{
				return {};
			}

			elem.computeVisuals = copy_visuals(elem, allocator);

			elem.effectOnImpact = convert_effect_reference(source.effects[0], allocator);
			elem.effectOnDeath = convert_effect_reference(source.effects[1], allocator);
			elem.effectEmitted = convert_effect_reference(source.effects[2], allocator);
			elem.effectAttached = convert_effect_reference(source.effects[3], allocator);
			elem.spawnSound = convert_sound(source.spawnSound, false, allocator);
			elem.followSound = convert_sound(source.followSound, true, allocator);

			std::ranges::copy(source.billboardPivot, elem.billboardPivot);
			elem.alphaDissolve = settings.has_packed_glow ? 1.0f : source.alphaDissolve; // T9 dissolves the opacity alone
			elem.zFeather = source.zFeather;
			elem.falloffBeginAngle = source.falloffBeginAngle;
			elem.falloffEndAngle = source.falloffEndAngle;
			elem.windInfluence = source.windInfluence;
			elem.displacement = source.displacement;
			elem.lightingFrac = source.lightingFrac;
			elem.depthMultiplier = source.depthMultiplier;
			elem.spawnIntervalAtMaxWind = source.spawnIntervalAtMaxWind;
			elem.lifespanAtMaxWind = source.lifespanAtMaxWind;
			elem.hdrScale = get_hdr_scale(source);
			elem.useOldHDRScale = is_absolute;
			elem.levelsInputMin = source.levelsInputMin;
			elem.levelsInputMax = source.levelsInputMax;
			elem.levelsOutputMin = source.levelsOutputMin;
			elem.levelsOutputMax = source.levelsOutputMax;
			elem.desaturationAmount = source.desaturationAmount;
			elem.alphaFadeTimeMsec = source.alphaFadeTimeMsec;
			std::memcpy(&elem.emitDist, &source.emitDist, sizeof(elem.emitDist));
			std::memcpy(&elem.emitDistVariance, &source.emitDistVariance, sizeof(elem.emitDistVariance));
			std::memcpy(&elem.emitDensity, &source.emitDensity, sizeof(elem.emitDensity));
			elem.emitSizeForDensity = source.emitSizeForDensity;
			if (elem.effectEmitted.name && !(elem.extraFlags & target::FX_ELEM_EMIT_BY_DENSITY) && !(elem.emitDist.base + elem.emitDistVariance.base > 0.0f))
			{
				ZONETOOL_WARNING("fx: an element emits \"%s\" without a distance, it is left out", elem.effectEmitted.name);
				elem.effectEmitted = {}; // endless loop (0x1415079C3)
			}

			std::memcpy(&elem.attachedDensity, &source.attachedDensity, sizeof(elem.attachedDensity));
			elem.attachedSizeForDensity = source.attachedSizeForDensity;
			if (source.elemType == FX_ELEM_TYPE_CLOUD)
			{
				elem.u.cloudDensityRange = {source.cloudDensityRange.base, source.cloudDensityRange.amplitude};
			}

			elem.libDefIndex = 0xFFFF;
			elem.libVisualIndex = 0xFFFF;
			return elem;
		}

		float get_extent(const target::FxElemDef& elem)
		{
			auto extent = elem.spawnOffsetRadius.base + std::abs(elem.spawnOffsetRadius.amplitude);
			for (const auto& origin : elem.spawnOrigin)
			{
				extent += std::max(std::abs(origin.base), std::abs(origin.base + origin.amplitude));
			}

			auto size = 0.0f;
			for (auto i = 0; elem.visSamples && i <= elem.visStateIntervalCount; i++)
			{
				const auto& sample = elem.visSamples[i];
				size = std::max({size, std::abs(sample.base.size[0]) + std::abs(sample.amplitude.size[0]), std::abs(sample.base.size[1]) + std::abs(sample.amplitude.size[1])});
			}

			return extent + size;
		}

		std::int32_t get_life(const target::FxElemDef& elem)
		{
			return elem.spawnDelayMsec.base + elem.spawnDelayMsec.amplitude + elem.lifeSpanMsec.base + elem.lifeSpanMsec.amplitude;
		}

		std::int32_t get_looping_life(const target::FxElemDef& elem)
		{
			const auto& looping = elem.spawn.looping;
			return looping.count == INT_MAX ? INT_MAX : looping.intervalMsec * std::max(looping.count - 1, 0);
		}

		bool is_light_animation(const FxEffectDef* effect)
		{
			const auto count = effect->elemDefs ? effect->elemDefCounts[0] + effect->elemDefCounts[1] + effect->elemDefCounts[2] : 0;
			return count && std::all_of(effect->elemDefs, effect->elemDefs + count, [](const FxElemDef& elem) { return elem.elemType == FX_ELEM_TYPE_LIGHT_ANIMATION; });
		}

		void read_tint_volumes(const GfxWorld& world)
		{
			const auto& cells = world.cellData;
			const auto& category = cells.categories[tint_category];
			const auto count = std::accumulate(std::begin(category.counts), std::end(category.counts), 0u);
			for (auto i = category.start; cells.values1 && i < category.start + count && i < cells.values1Count; i++)
			{
				const auto volume = category_volume::find(cells, cells.values1[i]);
				if (!volume.source)
				{
					ZONETOOL_WARNING("effect tint volume %u of kind %u is not converted", cells.values1[i] >> 2, volume.kind);
					continue;
				}

				const auto record = volume.source->records[tint_category];
				if (volume.source->flags & 1u && volume.source->flags & 0x10u && record < world.effectTints.count)
				{
					tint_volumes.push_back({volume, &world.effectTints.values[record]});
				}
			}
		}

		const GfxWorldEffectTints* find_tints(const float (&origin)[3]) // T9 blends them for the camera, here the room of the effect decides
		{
			const std::array point{origin[0], origin[1], origin[2]};
			std::map<const GfxWorldEffectTints*, float> shares;
			auto rest = 1.0f;
			for (const auto kind : {0u, 1u, 2u, 3u}) // inner volumes go over outer ones (0x7FF6E453B110)
			{
				std::map<const GfxWorldEffectTints*, float> weights;
				auto sum = 0.0f;
				for (const auto& volume : tint_volumes)
				{
					const auto weight = volume.source.kind == kind ? category_volume::get_weight(volume.source, tint_category, point) : 0.0f;
					weights[volume.tints] += weight;
					sum += weight;
				}

				for (const auto& [record, weight] : weights)
				{
					shares[record] += rest * weight / std::max(sum, 1.0f);
				}

				rest *= 1.0f - std::min(sum, 1.0f);
			}

			shares[outdoor_tints] += rest;
			return std::ranges::max_element(shares, {}, [](const auto& entry) { return entry.second; })->first;
		}

		bool has_other_tints(const FxEffectDef* source, std::unordered_set<const FxEffectDef*>& visited) // than outdoors
		{
			const auto* effect = resolve(ASSET_TYPE_FX, source);
			if (!effect || !effect->elemDefs || !visited.emplace(effect).second)
			{
				return false;
			}

			const auto count = effect->elemDefCounts[0] + effect->elemDefCounts[1] + effect->elemDefCounts[2];
			return std::any_of(effect->elemDefs, effect->elemDefs + count, [&visited](const FxElemDef& elem)
			{
				if (has_material(elem.elemType) && elem.visualCount && elem.tintIndex < std::size(tints->colors) && !std::ranges::equal(tints->colors[elem.tintIndex], outdoor_tints->colors[elem.tintIndex]))
				{
					return true;
				}

				for (auto i = 0u; elem.elemType == FX_ELEM_TYPE_RUNNER && i < elem.visualCount; i++)
				{
					if (has_other_tints(elem.visualCount <= 1 ? elem.visuals.instance.effectDef : elem.visuals.array ? elem.visuals.array[i].visual.effectDef : nullptr, visited))
					{
						return true;
					}
				}

				return std::ranges::any_of(elem.effects, [&visited](const FxEffectDef* child) { return has_other_tints(child, visited); });
			});
		}

		std::uint32_t get_effect_flags(const std::vector<target::FxElemDef>& elems)
		{
			std::uint32_t flags{};
			for (const auto& elem : elems)
			{
				flags |= elem.lightingFrac ? target::FX_EFFECT_HAS_LIGHTING_FRAC : 0;
				flags |= elem.extraFlags & 0x20 ? target::FX_EFFECT_HAS_ELEM_EXTRA_20 : 0;
				flags |= elem.elemType == target::FX_ELEM_TYPE_OMNI_LIGHT ? target::FX_EFFECT_HAS_LIGHT : 0;
				flags |= elem.elemType == target::FX_ELEM_TYPE_SOUND ? target::FX_EFFECT_HAS_SOUND : 0;
				flags |= elem.elemType == target::FX_ELEM_TYPE_RUNNER ? target::FX_EFFECT_HAS_RUNNER : 0;
				flags |= elem.elemType == target::FX_ELEM_TYPE_TRAIL ? target::FX_EFFECT_HAS_TRAIL : 0;
			}

			return flags;
		}

		void set_bounds(target::FxEffectDef& effect, const std::vector<const FxEffectDef*>& sources, const std::vector<target::FxElemDef>& elems)
		{
			std::array<float, 3> mins;
			std::array<float, 3> maxs;
			mins.fill(FLT_MAX);
			maxs.fill(-FLT_MAX);
			for (const auto* source : sources)
			{
				for (auto i = 0u; i < mins.size(); i++)
				{
					mins[i] = std::min(mins[i], source->boundingBoxCentre[i] - source->boundingBoxDim[i]);
					maxs[i] = std::max(maxs[i], source->boundingBoxCentre[i] + source->boundingBoxDim[i]);
				}
			}

			if (mins[0] < maxs[0])
			{
				for (auto i = 0u; i < mins.size(); i++)
				{
					effect.boundingBoxDim[i] = (maxs[i] - mins[i]) * 0.5f;
					effect.boundingBoxCentre[i] = (maxs[i] + mins[i]) * 0.5f;
				}

				return;
			}

			auto extent = 32.0f; // T8 effects have no bounds here
			for (const auto& elem : elems)
			{
				extent = std::max(extent, get_extent(elem));
			}

			std::ranges::fill(effect.boundingBoxDim, extent);
		}

		bool dump_effect(const std::vector<const FxEffectDef*>& assets, const std::string& name, const std::uint32_t flare = 0)
		{
			utils::memory::allocator allocator;
			std::vector<target::FxElemDef> elems;
			std::array<short, 3> counts{};
			auto skipped = 0;
			std::map<int, int> skipped_types;
			for (auto group = 0; group < 3; group++)
			{
				for (const auto* asset : assets)
				{
					const auto first = std::accumulate(asset->elemDefCounts, asset->elemDefCounts + group, 0);
					for (auto i = first; asset->elemDefs && i < first + asset->elemDefCounts[group]; i++)
					{
						if (auto elem = convert_elem(asset->elemDefs[i], allocator))
						{
							if (flare && elem->elemType == target::FX_ELEM_TYPE_LENS_FLARE)
							{
								set_flare_source(*elem, flare);
							}

							elems.emplace_back(*elem);
							counts[group]++;
						}
						else
						{
							skipped++;
							skipped_types[asset->elemDefs[i].elemType]++;
						}
					}
				}
			}

			std::string skipped_text;
			for (const auto& [type, count] : skipped_types)
			{
				skipped_text += std::format(" {}x {}", count, describe_missing(static_cast<std::uint32_t>(type)));
			}

			if (elems.empty())
			{
				ZONETOOL_WARNING("fx \"%s\": no element converted (%d skipped:%s)", name.data(), skipped, skipped_text.data());
				return false;
			}

			auto* effect = allocator.allocate<target::FxEffectDef>();
			effect->name = allocator.duplicate_string(name);
			effect->elemDefCountLooping = counts[0];
			effect->elemDefCountOneShot = counts[1];
			effect->elemDefCountEmission = counts[2];
			effect->occlusionQueryScaleRange = {1.0f, 0.0f};
			effect->flags = static_cast<int>(get_effect_flags(elems));
			effect->libDefIndex = 0xFFFF;
			effect->elemDefs = allocator.allocate_array<target::FxElemDef>(elems.size());
			std::ranges::copy(elems, effect->elemDefs);

			for (auto i = 0; i < counts[0]; i++)
			{
				effect->msecLoopingLife = std::max(effect->msecLoopingLife, get_looping_life(elems[i]));
			}

			for (auto i = counts[0]; i < counts[0] + counts[1]; i++)
			{
				effect->msecNonLoopingLife = std::max(effect->msecNonLoopingLife, get_life(elems[i]));
			}

			set_bounds(*effect, assets, elems);

			if (skipped)
			{
				ZONETOOL_WARNING("fx \"%s\": %d of %zu elements not converted (%s)", name.data(), skipped, elems.size() + skipped, skipped_text.data() + 1);
			}

			write_asset(target::ASSET_TYPE_FX, effect, name);
			return true;
		}
	}

	void log_missing_sprites()
	{
		for (const auto& [name, count] : missing_sprites)
		{
			ZONETOOL_WARNING("Effect material \"%s\" has no techset in the loaded zones, %u sprites are left out", name.data(), count);
		}

		missing_sprites.clear();
	}

	void set_world(const GfxWorld* world)
	{
		tints = nullptr;
		outdoor_tints = nullptr;
		tint_volumes.clear();
		if (!world)
		{
			return;
		}

		const auto record = world->cellData.categories[tint_category].defaultRecords[0];
		if (!world->effectTints.values || record >= world->effectTints.count)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": effect tint record %u of %u", world->baseName, record, world->effectTints.count);
			return;
		}

		first_tints = world->effectTints.values;
		outdoor_tints = &world->effectTints.values[record];
		tints = outdoor_tints;
		read_tint_volumes(*world);
		std::map<std::ptrdiff_t, unsigned int> uses;
		for (const auto& volume : tint_volumes)
		{
			uses[volume.tints - first_tints]++;
		}

		ZONETOOL_INFO("effect tints: %u records, outdoor record %u, %zu volumes", world->effectTints.count, record, tint_volumes.size());
		for (const auto& [index, count] : uses)
		{
			std::string text;
			for (auto i = 0u; i < std::size(outdoor_tints->colors); i++)
			{
				const auto& tint = first_tints[index].colors[i];
				text += std::ranges::equal(tint, outdoor_tints->colors[i]) ? "" : std::format(" {}: {:.3g} {:.3g} {:.3g} {:.3g},", i, tint[0], tint[1], tint[2], tint[3]);
			}

			ZONETOOL_INFO("effect tint record %d of %u volumes:%s", static_cast<int>(index), count, text.data());
		}

		for (auto i = 0u; i < std::size(tints->colors); i++)
		{
			const auto& tint = tints->colors[i];
			if (std::ranges::any_of(tint, [](const float value) { return value != 1.0f; }))
			{
				ZONETOOL_INFO("effect tint %u: %g %g %g %g", i, tint[0], tint[1], tint[2], tint[3]);
			}
		}
	}

	std::string dump(const FxEffectDef* source)
	{
		const auto* asset = resolve(ASSET_TYPE_FX, source);
		if (!asset)
		{
			return {};
		}

		const auto _ = gsl::finally([previous = tints] { tints = previous; });
		std::unordered_set<const FxEffectDef*> visited;
		if (tints != outdoor_tints && !has_other_tints(asset, visited))
		{
			tints = outdoor_tints;
		}

		const std::pair key{asset, tints};
		if (const auto found = converted.find(key); found != converted.end())
		{
			return found->second;
		}

		const auto name = xhash_name(asset->name) + (tints != outdoor_tints ? std::format("_t{}", tints - first_tints) : std::string{});
		converted.emplace(key, std::string{});
		if (!dump_effect({asset}, name))
		{
			return {};
		}

		converted[key] = name;
		return name;
	}

	std::string dump_weapon(const FxEffectDef* asset)
	{
		in_weapon_effect = true;
		auto name = dump(asset);
		in_weapon_effect = false;
		return name;
	}

	std::string dump_combined(const std::vector<const FxEffectDef*>& sources)
	{
		std::vector<const FxEffectDef*> assets;
		std::string names;
		for (const auto* source : sources)
		{
			if (const auto* asset = resolve(ASSET_TYPE_FX, source))
			{
				assets.emplace_back(asset);
				names += xhash_name(asset->name);
			}
		}

		if (assets.size() < 2)
		{
			return assets.empty() ? std::string{} : dump_weapon(assets[0]);
		}

		static std::map<std::string, std::string> combined;
		const auto [found, is_new] = combined.emplace(names, std::string{});
		if (is_new)
		{
			const auto name = std::format("combined_{:016x}", xhash(names).value);
			in_weapon_effect = true;
			found->second = dump_effect(assets, name) ? name : std::string{};
			in_weapon_effect = false;
		}

		return found->second;
	}

	std::string dump_rattle(const DynModel* source, const std::uint32_t index) // TODO: T9 picks one of the effects at each explosion, BO3 has one for each point
	{
		const auto* model = resolve(ASSET_TYPE_DYNMODEL, source);
		if (!model || model->model1)
		{
			return {};
		}

		auto at = static_cast<float>(index * 37 % 100);
		for (const auto& state : model->stateEffects)
		{
			at -= state.effect ? state.weight : 0.0f;
			if (state.effect && at < 0.0f)
			{
				return dump(state.effect);
			}
		}

		return {};
	}

	std::map<std::string, std::vector<placed_effect>> dump_exploders(const StaticLevelFxList* asset, const std::string_view prefix) // the names without the prefix
	{
		std::map<std::string, std::vector<placed_effect>> exploders;
		for (auto i = 0u; asset && asset->effects && i < asset->effectCount; i++)
		{
			const auto& source = asset->effects[i];
			for (auto k = 0u; source.targets && k < source.targetCount; k++)
			{
				const std::string_view target = source.targets[k].name ? source.targets[k].name : "";
				const auto* effect = target.starts_with(prefix) ? resolve(ASSET_TYPE_FX, source.effect) : nullptr;
				if (const auto name = effect ? dump(effect) : std::string{}; !name.empty())
				{
					exploders[std::string(target.substr(prefix.size()))].push_back({name, {source.origin[0], source.origin[1], source.origin[2]},
						{source.angles[0], source.angles[1], source.angles[2]}, source.startOffsetMsec, source.scale});
				}
			}
		}

		return exploders;
	}

	std::vector<placed_effect> dump_placed(const StaticLevelFxList* asset, const std::string& map_name)
	{
		std::vector<placed_effect> placed;
		auto waiting = 0u;
		auto missing = 0u;
		auto flares = 0u;
		for (auto i = 0u; asset && asset->effects && i < asset->effectCount; i++)
		{
			const auto& source = asset->effects[i];
			if (source.targetCount && std::none_of(source.targets, source.targets + (source.targets ? source.targetCount : 0), [&map_name](const auto& target)
				{ return target.name && map_rules::is_started_exploder(map_name, target.name); }))
			{
				waiting++; // TODO: exploders
				continue;
			}

			const auto* effect = resolve(ASSET_TYPE_FX, source.effect);
			if (effect && is_light_animation(effect))
			{
				continue;
			}

			tints = outdoor_tints ? find_tints(source.origin) : nullptr;
			const auto _ = gsl::finally([] { tints = outdoor_tints; });
			auto name = effect ? xhash_name(effect->name) : std::string{};
			if (effect && has_lens_flare(effect))
			{
				name += std::format("_flare{}", ++flares);
				name = dump_effect({effect}, name, flares) ? name : std::string{};
			}
			else
			{
				name = dump(effect);
			}

			if (name.empty())
			{
				ZONETOOL_WARNING("fx \"%s\": placed effect \"%s\" at (%g %g %g) has no converted effect", map_name.data(), effect ? xhash_name(effect->name).data() : "null",
					source.origin[0], source.origin[1], source.origin[2]);
				missing++;
				continue;
			}

			placed.push_back({name, {source.origin[0], source.origin[1], source.origin[2]}, {source.angles[0], source.angles[1], source.angles[2]},
				source.startOffsetMsec, source.scale});
		}

		ZONETOOL_INFO("fx \"%s\": %zu placed effects, %u wait for an exploder, %u with no converted effect", map_name.data(), placed.size(), waiting, missing);
		return placed;
	}
}
