#include <std_include.hpp>
#include "../include.hpp"
#include "../probe.hpp"
#include "effect_material.hpp"
#include "world_material.hpp"
#include "world_material_bake.hpp"

#include "../map_common.hpp"

#include <utils/string.hpp>

namespace zonetool::t7
{
	namespace converter::iw7::effect_material
	{
		namespace
		{
			namespace bake = world_material::bake;

			constexpr std::uint32_t slot_colour = 0xA0AB1041;
			constexpr std::uint32_t slot_emissive = 0x34614347;
			constexpr std::uint32_t constant_feather = 1300144692;
			constexpr std::uint32_t constant_emissive = 3944623239;
			constexpr std::uint32_t constant_distortion = 4084951315;

			constexpr unsigned char atlas_start_mask = 0x3;
			constexpr unsigned char atlas_start_range = 0x3;
			constexpr unsigned char atlas_blend = 0x10;
			constexpr unsigned char atlas_reverse = 0x20;
			constexpr unsigned char atlas_enabled = 0x80;

			std::mutex mutex;
			std::map<std::string, bake::effect_material_def> queue;
			std::unordered_map<const Material*, std::optional<bake::effect_globals>> globals;

			std::string effect_template(const Material* material)
			{
				return bake::bo3_template(material);
			}

			float mean_view_distance(const FxElemDef* elem) // keeps the mean of 1 / distance over the visible range
			{
				const auto center = [](const FxFloatRange& range) { return range.base + range.amplitude * 0.5f; };
				const auto first = std::max(elem->fadeOutRange.amplitude != 0.0f ? center(elem->fadeOutRange) : 0.0f, 32.0f);
				const auto last = std::max(elem->fadeInRange.amplitude != 0.0f ? center(elem->fadeInRange) : 1024.0f, first * 2.0f);
				return (last - first) / std::log(last / first);
			}

			std::string clean(const std::string& name)
			{
				auto out = name;
				for (auto& c : out)
				{
					if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_')
					{
						c = '_';
					}
				}
				return out;
			}

			bool grey_vertex_colour(const FxElemDef* elem)
			{
				const auto count = elem->visStateIntervalCount + 1;
				const auto* samples = reinterpret_cast<const std::uint8_t*>(elem->visSamples);
				if (!probe::readable(samples, static_cast<std::size_t>(0x50) * count))
				{
					return false;
				}
				for (auto i = 0; i < count; i++)
				{
					for (const auto half : { 0x00, 0x28 })
					{
						const auto* c = samples + 0x50 * i + half;
						if (std::abs(c[0] - c[1]) > 1 || std::abs(c[1] - c[2]) > 1)
						{
							return false;
						}
					}
				}
				return true;
			}

			std::string feather_suffix(const float depth)
			{
				if (depth <= 0.0f)
				{
					return "_zf0";
				}
				std::string text = utils::string::va("%g", depth);
				for (auto& c : text)
				{
					if (c == '.')
					{
						c = 'p';
					}
				}
				return "_zf" + text;
			}

			std::array<float, 4> feather(const float depth)
			{
				const auto d = depth > 0.0f ? depth : 1.0f / 60000.0f;
				return { 1.0f / d, d, d, std::numeric_limits<float>::quiet_NaN() };
			}

			const Material* loaded_material(const Material* material)
			{
				if (!material || !probe::readable(material, sizeof(Material)) || !probe::terminated(material->name))
				{
					return nullptr;
				}
				const auto* loaded = find_asset<Material>(ASSET_TYPE_MATERIAL, material->info.name);
				return loaded ? loaded : material;
			}

			const bake::effect_globals* globals_of(const Material* material)
			{
				auto found = globals.find(material);
				if (found == globals.end())
				{
					std::optional<bake::effect_globals> g;
					try
					{
						g = bake::read_effect_globals(material);
					}
					catch (const std::exception& e)
					{
						ZONETOOL_WARNING("effect material %s: its constants do not read (%s); its elements are left out", material->name,
							e.what());
					}
					found = globals.emplace(material, g).first;
				}
				return found->second ? &*found->second : nullptr;
			}
		}

		shadow_map shadow_opacity(const Material* material, const FxElemDef* elem, const float alpha)
		{
			shadow_map out{};
			material = loaded_material(material);
			if (!material)
			{
				return out;
			}
			const std::span textures(material->textureTable, material->textureCount);
			const auto colour = std::ranges::find(textures, slot_colour, &MaterialTextureDef::nameHash);
			const auto image = colour != textures.end() ? material_texture::decode(colour->image) : nullptr;
			if (!image)
			{
				return out;
			}

			const auto columns = 1u << elem->atlas.colIndexBits;
			const auto rows = 1u << elem->atlas.rowIndexBits;
			auto level = 0u;
			while (level + 1 < image->level_count() && image->width >> (level + 1) >= columns * 64)
			{
				level++;
			}
			std::uint32_t width, height;
			image->level_size(level, width, height);
			const auto frame_width = std::max(1u, width / columns);
			const auto frame_height = std::max(1u, height / rows);

			const auto scale = bake::read_shadow_opacity(material) * alpha;
			shadow_map texels{};
			for (auto y = 0u; y < height; y++)
			{
				for (auto x = 0u; x < width; x++)
				{
					float texel[4];
					image->fetch(level, x, y, texel);
					const auto cell = y % frame_height * 8 / frame_height * 8 + x % frame_width * 8 / frame_width;
					out[cell] += std::min(texel[3] * scale, 1.0f);
					texels[cell]++;
				}
			}
			for (auto i = 0u; i < out.size(); i++)
			{
				out[i] /= std::max(texels[i], 1.0f);
			}
			return out;
		}

		converted request(const Material* material, const FxElemDef* elem)
		{
			converted out{};
			material = loaded_material(material);
			if (!material)
			{
				return out;
			}
			if (!world_material::readable(material->techniqueSet, sizeof(MaterialTechniqueSet)) || !material->techniqueSet->name)
			{
				ZONETOOL_WARNING("effect material %s: its technique set is not loaded; the element is left out", material->name);
				return out;
			}

			const auto tmpl = effect_template(material);
			const auto base = clean(material->name);
			const auto cloud_element = elem->elemType == FX_ELEM_TYPE_CLOUD;
			if (elem->elemType == FX_ELEM_TYPE_TRAIL)
			{
				ZONETOOL_WARNING("effect material %s: geo trails need IW7's ev_ techsets, which this converter does not write yet; "
					"the element is left out", material->name);
				return out;
			}

			std::lock_guard _(mutex);
			const auto* globals_read = globals_of(material);
			if (!globals_read)
			{
				return out;
			}
			const auto& g = *globals_read;
			bake::effect_material_def def{};
			def.source = material;
			def.frame_blend = (elem->atlas.behavior & atlas_blend) != 0;
			def.old_hdr_scale = g.old_hdr_scale;
			const auto blend_suffix = def.frame_blend ? "_fb"s : ""s;

			auto key = base;
			const auto& atlas = elem->atlas;
			if ((atlas.behavior & atlas_enabled) && ((1u << atlas.colIndexBits) != std::max<unsigned>(1, material->info.textureAtlasColumnCount) ||
				(1u << atlas.rowIndexBits) != std::max<unsigned>(1, material->info.textureAtlasRowCount)))
			{
				ZONETOOL_WARNING("effect material %s: the element's atlas is %ux%u frames, the material's %ux%u", material->name,
					1u << atlas.colIndexBits, 1u << atlas.rowIndexBits, material->info.textureAtlasColumnCount,
					material->info.textureAtlasRowCount);
			}
			if (const auto* cm = static_cast<const Material*>(elem->computeVisuals.instance.anonymous);
				elem->visualCount == 1 && cm && cm != material && probe::readable(cm, sizeof(Material)) && probe::terminated(cm->name) &&
				std::strcmp(cm->name, material->name))
			{
				ZONETOOL_INFO("effect material %s: its element's compute visual is %s", material->name, cm->name);
			}
			if ((atlas.behavior & atlas_enabled) && (atlas.behavior & atlas_start_mask) == atlas_start_range && atlas.indexRange &&
				!cloud_element)
			{
				const auto total = 1u << (atlas.colIndexBits + atlas.rowIndexBits);
				const auto range = static_cast<std::uint32_t>(atlas.indexRange);
				auto slots = 1u;
				while (slots < range)
				{
					slots <<= 1;
				}
				const auto reverse = (atlas.behavior & atlas_reverse) != 0;
				for (auto s = 0u; s < slots; s++)
				{
					const auto frame = (atlas.index + s * range / slots) & (total - 1);
					def.frames.push_back(reverse ? total - 1 - frame : frame);
				}
				def.source_columns = 1u << atlas.colIndexBits;
				def.source_rows = 1u << atlas.rowIndexBits;
				out.atlas_slots = slots;
				out.atlas_range = range;
				key += utils::string::va("_a%u_%u%s", atlas.index, range, reverse ? "r" : "");
			}
			const auto colour = [&](const std::string& image_suffix)
			{
				return bake::effect_image{ slot_colour, key + image_suffix, bake::effect_texel::colour };
			};

			if (tmpl.starts_with("effect_cloud"))
			{
				if (!cloud_element)
				{
					ZONETOOL_WARNING("effect material %s: a cloud material on a sprite element; the element is left out", material->name);
					return out;
				}
				out.shade = shading::cloud;
				def.name = "ec/t7_" + key;
				def.techset = "particle_cloud_blend_lin";
				def.images = { colour("_t7fc") };
			}
			else if (tmpl == "effect_distortion")
			{
				out.shade = shading::distortion;
				const auto distance = mean_view_distance(elem);
				def.name = "eq/t7_" + key + blend_suffix + utils::string::va("_d%d", static_cast<int>(distance));
				def.techset = "eq_distortion_scale_zfeather";
				def.constants.push_back({ constant_distortion, { g.distortion_scale[0] * distance / 960.0f, g.distortion_scale[1] * distance / 540.0f, 0.0f, 0.0f } }); // pixels at 1080p to world units
				ZONETOOL_WARNING("effect material %s: IW7 scales heat haze with the distance, its strength is right only at %.0f units", material->name, distance);
				def.images = { { slot_colour, key + "_t7fd", bake::effect_texel::distortion } };
			}
			else if (tmpl.starts_with("effect_lit_emissive_blend"))
			{
				const auto grey = grey_vertex_colour(elem);
				out.shade = grey ? shading::emissive_colour : shading::emissive_mask;
				out.old_hdr_scale = g.old_hdr_scale;
				out.hdr_scale = g.old_hdr_scale ? g.hdr_scale / bake::get_rel_hdr_exposure() : g.hdr_scale; // oit_apply_ship
				def.name = "eq/t7_" + key + (grey ? "_em" : "_emm") + blend_suffix + feather_suffix(elem->zFeather);
				def.techset = grey ? "eq_effect_zfeather_blend_tab_lin_ndw_nocast_evc_em" : "eq_effect_zfeather_blendadd_tab_lin_ndw_nocast_evc_emm";
				def.constants.push_back({ constant_feather, feather(elem->zFeather) });
				def.constants.push_back({ constant_emissive, { 1.0f, 0.0f, 0.0f, 0.0f } });
				def.images = { colour("_t7fc"), grey
					? bake::effect_image{ slot_emissive, key + "_t7fe", bake::effect_texel::emissive_colour }
					: bake::effect_image{ slot_emissive, key + "_t7fm", bake::effect_texel::emissive_mask } };
			}
			else if (tmpl.starts_with("effect_lit_blend") || tmpl.starts_with("effect_lit_specular_blend"))
			{
				out.shade = shading::lit;
				def.name = "eq/t7_" + key + blend_suffix + feather_suffix(elem->zFeather);
				def.techset = "eq_effect_zfeather_blend_tab_lin_ndw_nocast";
				def.constants.push_back({ constant_feather, feather(elem->zFeather) });
				def.images = { colour("_t7fc") };
			}
			else
			{
				ZONETOOL_WARNING("effect material %s: BO3 template %s has no IW7 mapping; the element is left out", material->name,
					tmpl.data());
				return out;
			}

			out.name = def.name;
			if (queue.emplace(def.name, std::move(def)).second)
			{
				if (tmpl.starts_with("effect_lit_specular_blend"))
				{
					ZONETOOL_WARNING("effect material %s: BO3's reflection-probe specular (normal map, gloss) is left out; lit blend",
						out.name.data());
				}
				if (out.atlas_slots != out.atlas_range)
				{
					ZONETOOL_WARNING("effect material %s: its element plays %u atlas frames, spread over %u (IW7 counts a power of two "
						"of frames); each shows the frame BO3 shows at the start of its share of the loop", out.name.data(),
						out.atlas_range, out.atlas_slots);
				}
			}
			return out;
		}

		converted request_flare(const NewLensflareDef* flare, const std::uint32_t layer)
		{
			converted out{};
			const auto& element = flare->elements[layer];
			const auto* image = probe::readable(element.image, sizeof(GfxImage)) ? element.image : nullptr;
			if (const auto* loaded = image && probe::terminated(image->name) ? find_asset<GfxImage>(ASSET_TYPE_IMAGE, image->name) : nullptr)
			{
				image = loaded;
			}
			if (!image)
			{
				ZONETOOL_WARNING("lens flare %s: layer %u has no image; the layer is left out", flare->name, layer);
				return out;
			}

			bake::effect_material_def def{};
			def.name = "el/t7_lf_" + clean(image->name);
			def.techset = "el_effectunlit_add_lin_nofog_ndw_nocast_evc";
			def.source_image = image;
			def.images = { { slot_colour, clean(image->name) + "_t7lf", bake::effect_texel::flare } };

			out.name = def.name;
			out.shade = shading::additive;
			std::lock_guard _(mutex);
			queue.emplace(def.name, std::move(def));
			return out;
		}

		std::vector<std::string> requested_materials()
		{
			std::lock_guard _(mutex);
			std::vector<std::string> names;
			for (const auto& [name, def] : queue)
			{
				names.push_back(name);
			}
			return names;
		}

		void write_all()
		{
			std::lock_guard _(mutex);
			bake::worker worker;
			auto written = 0u;
			for (const auto& [name, def] : queue)
			{
				try
				{
					bake::write_effect_material(def, worker);
					written++;
				}
				catch (const std::exception& e)
				{
					ZONETOOL_ERROR("effect material %s (%s): not written: %s", name.data(),
						def.source ? def.source->name : def.source_image->name, e.what());
				}
			}
			ZONETOOL_INFO("effect materials: %u of %zu written", written, queue.size());
		}

		void clear()
		{
			std::lock_guard _(mutex);
			queue.clear();
			globals.clear();
		}
	}
}
