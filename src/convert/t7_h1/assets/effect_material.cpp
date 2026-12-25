#include <std_include.hpp>
#include "effect_techset.hpp"
#include "material.hpp"

#include <iw7_h1/assets/gfximage.hpp>
#include <t7_iw7/include.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/probe.hpp>
#include <t7_iw7/assets/probe_lighting.hpp>
#include <t7_iw7/assets/world_material_bake.hpp>

#include <d3d11.h>
#include <utils/cryptography.hpp>

namespace zonetool::t7::converter::h1::material
{
	namespace
	{
		namespace bake = iw7::world_material::bake;

		constexpr auto hard_edge = 60000.0f; // zFeather 0 (pixel shader 8dc131107e)

		std::unordered_map<std::string, bool> written;
		std::unordered_map<const Material*, std::optional<bake::effect_globals>> globals;

		std::string probe_map;
		const GfxWorld* probe_world{};
		std::optional<std::string> probe_image;

		std::string dump_probe()
		{
			const auto& probes = probe_world->sunVolumes[iw7::map::main_sun_volume(probe_world)].reflectionProbes[iw7::map::lighting_state()];
			const auto data = iw7::probe_lighting::read_stream_buffer(probes.pixelData, "effect probe cube");
			const auto cube = iw7::probe_lighting::decode_probe_cube(probes.probeImages, data.data(), data.size(), 0);
			DirectX::ScratchImage image;
			if (FAILED(image.InitializeCube(DXGI_FORMAT_R32G32B32A32_FLOAT, cube.size, cube.size, 1, cube.levels.size())))
			{
				throw std::runtime_error("cannot make the cube image");
			}

			for (auto level = 0u; level < cube.levels.size(); level++)
			{
				const auto size = std::max(1u, cube.size >> level);
				for (auto face = 0u; face < 6; face++)
				{
					auto* pixel = reinterpret_cast<float*>(image.GetImage(level, face, 0)->pixels);
					const auto* source = &cube.levels[level][static_cast<std::size_t>(face) * size * size * 3];
					for (auto i = 0u; i < size * size; i++, pixel += 4, source += 3)
					{
						std::copy_n(source, 3, pixel);
						pixel[3] = 1.0f;
					}
				}
			}

			const auto name = probe_map + "_effect_probe";
			return zonetool::iw7::converter::h1::gfximage::dump_chain(name, image, DXGI_FORMAT_R11G11B10_FLOAT, zonetool::h1::TS_FUNCTION,
				zonetool::h1::IMG_CATEGORY_LOAD_FROM_FILE) ? name : "";
		}

		std::string get_probe()
		{
			if (!probe_image)
			{
				probe_image = "";
				try
				{
					probe_image = probe_world ? dump_probe() : "";
				}
				catch (const std::exception& e)
				{
					ZONETOOL_WARNING("Effect probe of \"%s\": %s", probe_map.data(), e.what());
				}
			}

			return *probe_image;
		}

		const bake::effect_globals* get_globals(const Material* asset)
		{
			const auto [entry, inserted] = globals.try_emplace(asset);
			if (inserted)
			{
				try
				{
					entry->second = bake::read_effect_globals(asset);
				}
				catch (const std::exception& e)
				{
					ZONETOOL_WARNING("Effect material \"%s\": %s", asset->name, e.what());
				}
			}

			return entry->second ? &*entry->second : nullptr;
		}

		const Material* get_loaded(const Material* asset)
		{
			const auto* loaded = asset && asset->name ? iw7::find_asset<Material>(ASSET_TYPE_MATERIAL, asset->name) : nullptr;
			const auto* result = loaded ? loaded : asset;
			return result && result->techniqueSet && result->techniqueSet->name ? result : nullptr;
		}

		const GfxStateMap* find_state(const Material* asset)
		{
			for (const auto* technique : asset->techniqueSet->techniques)
			{
				const std::string_view name = technique && technique->name ? technique->name : "";
				if (technique && technique->stateMap && name.substr(name.find('.') + 1) == "lit")
				{
					return technique->stateMap;
				}
			}

			return nullptr;
		}

		std::array<float, 4> get_falloff(const FxElemDef* elem)
		{
			const auto squared_cosine = [](const std::uint32_t degrees)
			{
				const auto cosine = std::cos(static_cast<float>(degrees) * std::numbers::pi_v<float> / 180.0f);
				return cosine * cosine;
			};

			const auto begin = squared_cosine(elem->falloffBeginAngle);
			const auto range = begin - squared_cosine(elem->falloffEndAngle);
			if (std::abs(range) < 1e-6f)
			{
				return {0.0f, 0.0f, 0.0f, 1.0f};
			}

			const auto scale = 1.0f / range;
			return {0.0f, 0.0f, scale, 1.0f - begin * scale};
		}

		std::array<float, 4> get_feather(const FxElemDef* elem)
		{
			const auto scale = elem->zFeather > 0.0f ? 1.0f / elem->zFeather : hard_edge;
			return {scale, 1.0f / scale, 1.0f / scale, 0.0f};
		}

		std::array<float, 4> get_levels(const std::array<float, 4>& levels)
		{
			return {levels[0], 1.0f / std::max(levels[1] - levels[0], 0.0001f), levels[3] - levels[2], levels[2]};
		}

		float get_dissolve(const FxElemDef* elem) // 0x1414B40DA
		{
			return 1.0f / std::max(elem->alphaDissolve, 1.0f / 256.0f);
		}

		float peak_intensity(const FxElemDef* elem)
		{
			auto peak = 0.0f;
			for (auto i = 0; i <= elem->visStateIntervalCount; i++)
			{
				const auto& sample = elem->visSamples[i];
				peak = std::max({peak, sample.base.intensity, sample.base.intensity + sample.amplitude.intensity});
			}

			return peak;
		}

		float mean_color(const FxElemDef* elem) // the weights of BO3's relative glow
		{
			auto sum = 0.0f, weight = 0.0f;
			for (auto i = 0; i <= elem->visStateIntervalCount; i++)
			{
				const auto& sample = elem->visSamples[i];
				const auto mean = [&](const int channel) { return static_cast<float>(sample.base.color[channel] + sample.amplitude.color[channel]) / 510.0f; };
				sum += (mean(0) * 0.299f + mean(1) * 0.587f + mean(2) * 0.114f) * mean(3);
				weight += mean(3);
			}

			return weight > 0.0f ? sum / weight : 0.0f;
		}

		void set_glow(const Material* asset, const FxElemDef* elem, const bake::effect_globals& source, const float placed_light, effect_material& result, float& share)
		{
			const auto relative_exposure = bake::get_rel_hdr_exposure(asset) * iw7::map::bo3_light_scale;
			const auto light = placed_light > 0.0f ? placed_light : relative_exposure;
			result.glow_uses_intensity = !source.old_hdr_scale;
			result.glow = source.old_hdr_scale ? source.hdr_scale * iw7::map::bo3_light_scale : source.hdr_scale * std::max(relative_exposure, light * mean_color(elem));
			share = result.glow * (result.glow_uses_intensity ? peak_intensity(elem) : 1.0f) / light;
			if (share <= 0.0f)
			{
				result.glow = 0.0f;
				share = 0.0f;
				return;
			}

			share = std::exp2(std::round(std::log2(share) * 8.0f) / 8.0f); // one material for places with nearly the same light
		}

		bool has_atlas(const FxElemDef* elem) // H1 sets no atlas constant for one frame (0x1402D32D4)
		{
			return (elem->atlas.behavior & FX_ATLAS_ENABLED) && elem->atlas.colIndexBits + elem->atlas.rowIndexBits > 0;
		}

		bool fades_along_trail(const FxElemDef* elem)
		{
			const auto* trail = elem->elemType == FX_ELEM_TYPE_TRAIL ? elem->extended.trailDef : nullptr;
			return trail && (trail->fadeInDist > 0.0f || trail->fadeOutDist > 0.0f);
		}

		std::string get_sprite_techset(const FxElemDef* elem, const bool frame_blend, const bool reflection)
		{
			if (elem->elemType == FX_ELEM_TYPE_CLOUD)
			{
				return has_atlas(elem) ? "particle_cloud_atlas_replace_ga" : "particle_cloud_replace_ga";
			}

			const auto falloff = elem->falloffBeginAngle != elem->falloffEndAngle;
			return std::format("effect_zf{}_blend{}_ndw{}", falloff ? "_falloff" : "", frame_blend ? "_tab" : "", reflection && !frame_blend ? "_fl" : "");
		}

		bool is_reversed(const FxElemDef* elem)
		{
			return has_atlas(elem) && (elem->atlas.behavior & FX_ATLAS_REVERSE);
		}

		effect_techset::texture make_texture(const Material* asset, const FxElemDef* elem, const std::uint32_t name_hash, const MaterialTextureDef* def)
		{
			const auto image = !def ? "$white" : is_reversed(elem) ? use_reversed_image(def, 1u << elem->atlas.colIndexBits, 1u << elem->atlas.rowIndexBits) : use_image(def);
			return {name_hash, image, find_sampler_state(asset, "colorSampler")};
		}

		std::string make_name(const std::string& base, const effect_techset::look& look, const effect_techset::values& values)
		{
			auto key = values.reversed ? std::string("reversed|") : std::string();
			key += std::format("{}|{}{}{}{}{}{}|{}x{}{}|{}", look.stock, look.srgb_color, look.srgb_mask, look.mask, look.levels, look.dissolve, look.additive,
				values.atlas_columns, values.atlas_rows, values.frame_blend, values.two_sided);
			for (const auto& [hash, value] : values.constants)
			{
				key += std::format("|{:x} {} {} {} {}", hash, value[0], value[1], value[2], value[3]);
			}

			return std::format("{}_{:08x}", base, utils::cryptography::crc32::compute(reinterpret_cast<const std::uint8_t*>(key.data()), key.size()));
		}

		std::string write(const std::string& base, const effect_techset::look& look, effect_techset::values& values)
		{
			values.material = make_name(base, look, values);
			const auto [entry, inserted] = written.try_emplace(values.material, false);
			if (inserted)
			{
				try
				{
					entry->second = effect_techset::dump(look, values);
				}
				catch (const std::exception& e)
				{
					ZONETOOL_WARNING("Effect material \"%s\": %s", values.material.data(), e.what());
				}
			}

			return entry->second ? values.material : "";
		}
	}

	cloud_size get_cloud_size(const FxElemDef* elem)
	{
		const auto& range = elem->u.cloudDensityRange;
		cloud_size result{static_cast<std::uint32_t>(std::clamp(range.base + range.amplitude / 2, 1, 1024)), 0};
		while (result.shape < 3 && (1024u >> (result.shape + 1)) >= result.particles)
		{
			result.shape++;
		}

		return result;
	}

	void set_effect_world(const std::string& map, const GfxWorld* world)
	{
		probe_map = map;
		probe_world = world;
		probe_image.reset();
	}

	effect_material use_effect(const Material* asset, const FxElemDef* elem, const float light)
	{
		effect_material result{};
		const auto* source = get_loaded(asset);
		if (!source)
		{
			ZONETOOL_WARNING("Effect material \"%s\" is not loaded", asset && asset->name ? asset->name : "");
			return result;
		}

		const auto name = bake::bo3_template(source);
		const auto is_distortion = name == "effect_distortion";
		const auto is_cloud = name.starts_with("effect_cloud");
		if (!is_distortion && !is_cloud && !name.starts_with("effect_lit"))
		{
			ZONETOOL_WARNING("Effect material \"%s\": BO3 template \"%s\" has no H1 effect shader", source->name, name.data());
			return result;
		}

		if (is_cloud != (elem->elemType == FX_ELEM_TYPE_CLOUD))
		{
			ZONETOOL_WARNING("Effect material \"%s\" (%s) does not fit its element type %u", source->name, name.data(), elem->elemType);
			return result;
		}

		const auto* constants = get_globals(source);
		if (!constants)
		{
			return result;
		}

		const auto* state = find_state(source);
		const auto* color = find_texture(source, "colorMap");
		effect_techset::look look{};
		effect_techset::values values{};
		look.srgb_color = is_srgb_image(color);
		values.reversed = is_reversed(elem);
		values.textures.push_back(make_texture(source, elem, effect_techset::color_map, color));
		values.two_sided = state && state->primitive.cullMode == 0;
		values.atlas_columns = static_cast<std::uint8_t>(has_atlas(elem) ? 1u << elem->atlas.colIndexBits : 1u);
		values.atlas_rows = static_cast<std::uint8_t>(has_atlas(elem) ? 1u << elem->atlas.rowIndexBits : 1u);
		values.frame_blend = has_atlas(elem) && (elem->atlas.behavior & FX_ATLAS_BLEND_FRAMES);
		values.constants[effect_techset::feather_parms] = get_feather(elem);
		if (is_distortion)
		{
			look.type = effect_techset::kind::distortion;
			look.stock = "distortion_scale_legacydst_zf_dat";
			const auto [x, y] = constants->distortion_scale;
			values.frame_blend = false;
			values.constants[effect_techset::feather_parms] = {hard_edge, 1.0f / hard_edge, 1.0f / hard_edge, 0.0f};
			values.constants[effect_techset::distortion_scale] = {std::abs(x), std::abs(y), 0.0f, 0.0f};
			values.constants[effect_techset::effect_look] = {std::copysign(1.0f, x), std::copysign(1.0f, y), 0.0f, 0.0f};
			result.shading = effect_shading::distortion;
			result.name = write(source->name, look, values);
			return result;
		}

		auto share = 0.0f;
		result.shading = is_cloud ? effect_shading::cloud : effect_shading::lit;
		if (name.contains("emissive"))
		{
			const auto* mask = find_texture(source, "emissiveMap");
			set_glow(source, elem, *constants, light, result, share);
			look.mask = share > 0.0f;
			look.srgb_mask = is_srgb_image(mask);
			result.shading = is_cloud ? effect_shading::cloud : effect_shading::emissive;
			if (look.mask)
			{
				values.textures.push_back(make_texture(source, elem, effect_techset::emissive_map, mask));
			}
		}

		if (name.contains("specular"))
		{
			const auto* normal = find_texture(source, "normalMap");
			look.reflection = normal && !is_cloud && !get_probe().empty();
			if (look.reflection)
			{
				constexpr auto reflectance = 0.014f;
				values.textures.push_back(make_texture(source, elem, effect_techset::normal_map, normal));
				values.textures.push_back({effect_techset::reflection_probe, get_probe(), zonetool::h1::SAMPLER_FILTER_LINEAR | zonetool::h1::SAMPLER_MIPMAP_LINEAR
					| zonetool::h1::SAMPLER_CLAMP_U | zonetool::h1::SAMPLER_CLAMP_V});
				values.constants[effect_techset::reflection_parms] = {std::exp2(-17.0f * constants->gloss), reflectance * mean_color(elem),
					bake::get_rel_hdr_exposure(source) * iw7::map::bo3_light_scale, 0.0f};
			}
			else
			{
				ZONETOOL_WARNING("Effect material \"%s\": the reflection of BO3 is not converted, %s", source->name,
					!normal ? "it has no normal map" : is_cloud ? "it is a cloud" : "the map has no probe cube");
			}
		}

		look.stock = get_sprite_techset(elem, values.frame_blend, look.reflection);
		if (is_cloud)
		{
			const auto size = get_cloud_size(elem);
			look.drawn_particles = 1024u >> size.shape;
			look.particles = size.particles < look.drawn_particles ? size.particles : 0;
		}
		look.trail_fade = fades_along_trail(elem) && !values.frame_blend && !look.reflection;
		if (look.trail_fade)
		{
			look.stock = "effect_zf_gtfalloff_trailfade_blend_ndw";
		}
		else if (fades_along_trail(elem))
		{
			ZONETOOL_WARNING("Effect material \"%s\": its trail fades at its ends and %s, H1 has no such techset", source->name,
				values.frame_blend ? "blends frames" : "reflects");
		}

		look.levels = constants->levels != std::array{0.0f, 1.0f, 0.0f, 1.0f};
		look.dissolve = !is_cloud && elem->alphaDissolve != 1.0f;
		look.additive = state && state->blend[0].rgbOp && state->blend[0].rgbDst == D3D11_BLEND_ONE;
		result.additive = look.additive;
		values.constants[effect_techset::effect_look] = {constants->desaturation, share, 1.0f / (share + 1.0f), get_dissolve(elem)};
		values.constants[effect_techset::effect_levels] = get_levels(constants->levels);
		if (look.trail_fade || elem->falloffBeginAngle != elem->falloffEndAngle)
		{
			values.constants[effect_techset::falloff_parms] = get_falloff(elem);
			values.constants[effect_techset::falloff_begin_color] = {1.0f, 1.0f, 1.0f, 1.0f};
			values.constants[effect_techset::falloff_end_color] = {1.0f, 1.0f, 1.0f, 1.0f};
		}

		result.name = write(source->name, look, values);
		return result;
	}

	std::string use_flare(const GfxImage* image)
	{
		const auto* loaded = image && image->name ? iw7::find_asset<GfxImage>(ASSET_TYPE_IMAGE, image->name) : nullptr;
		if (!loaded)
		{
			return "";
		}

		MaterialTextureDef def{};
		def.image = const_cast<GfxImage*>(loaded);
		const auto converted = use_image(&def);
		effect_techset::look look{};
		look.type = effect_techset::kind::flare;
		look.stock = "effect_add_nofog_ndw";
		look.srgb_color = is_srgb_image(&def);
		effect_techset::values values{};
		values.textures.push_back({effect_techset::color_map, converted, zonetool::h1::SAMPLER_FILTER_LINEAR | zonetool::h1::SAMPLER_MIPMAP_LINEAR
			| zonetool::h1::SAMPLER_CLAMP_U | zonetool::h1::SAMPLER_CLAMP_V});
		values.atlas_columns = 1;
		values.atlas_rows = 1;
		values.no_depth_test = true;
		values.two_sided = true;
		return write("el/" + converted, look, values);
	}

	void clear_effects()
	{
		written.clear();
		globals.clear();
		set_effect_world("", nullptr);
		effect_techset::clear();
	}
}
