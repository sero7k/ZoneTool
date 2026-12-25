#include <std_include.hpp>
#include "reticle.hpp"
#include "../material.hpp"
#include "../techset.hpp"

#include <iw7_h1/assets/gfximage.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/material_texture.hpp>

namespace zonetool::t7::converter::h1::reticle
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;
		namespace gfximage = zonetool::iw7::converter::h1::gfximage;

		constexpr auto stock_techset = "m_reflexsight_hss";
		constexpr auto color_map_hash = 2695565377u;
		constexpr auto detail_scale_hash = 148072969u;

		struct values // $Globals from 0xA0, reticle_dynamic_post_blur
		{
			std::array<float, 3> glow_color;
			float noise_scale;
			float color_map_scale; // in the vertex shader's buffer
			float glow_falloff;
			float noise;
			float background;
			std::array<float, 3> color;
			float multiplier;
			float glow_multiplier;
		};

		constexpr auto values_offset = 0xA0u;

		std::unordered_set<std::string> materials;

		const Material* find_material(const Material* asset)
		{
			return asset && asset->name && asset->name[0] == ',' ? stage::find_asset<Material>(ASSET_TYPE_MATERIAL, asset->name + 1) : asset;
		}

		std::optional<values> read_values(MaterialStaticConstantBuffer* const (&buffers)[2])
		{
			for (const auto* buffer : buffers)
			{
				if (buffer && buffer->deviceSlot == 0 && buffer->data.loadDef.initData && buffer->data.loadDef.initDataSize >= values_offset + offsetof(values, multiplier))
				{
					values result{};
					const auto is_whole = buffer->data.loadDef.initDataSize >= values_offset + sizeof(values);
					std::memcpy(&result, reinterpret_cast<const char*>(buffer->data.loadDef.initData) + values_offset, is_whole ? sizeof(result) : offsetof(values, multiplier));
					result.multiplier = is_whole ? result.multiplier : 1.0f; // reticle_dynamic has none
					result.glow_multiplier = is_whole ? result.glow_multiplier : 1.0f;
					return result;
				}
			}

			return {};
		}

		std::optional<values> read_values(const Material* asset)
		{
			std::optional<values> result;
			for (const auto& technique : asset->constantBufferInfo.constantBuffers)
			{
				const auto pixel = read_values(technique.psStatic);
				const auto vertex = read_values(technique.vsStatic);
				if (pixel && vertex && vertex->color_map_scale > 0.0f)
				{
					result = pixel;
					result->color_map_scale = vertex->color_map_scale;
				}
			}

			return result;
		}

		std::array<float, 3> shade(const values& source, const float color, const float glow) // without the noise
		{
			std::array<float, 3> result{};
			const auto falloff = std::pow(std::abs(glow), source.glow_falloff) * source.glow_multiplier;
			for (auto i = 0; i < 3; i++)
			{
				result[i] = color * source.color[i] * source.multiplier + falloff * source.glow_color[i];
			}

			return result;
		}

		std::optional<std::string> dump_image(const Material* asset, const values& source, const std::string& name)
		{
			const auto* texture = material::find_texture(asset, "Color_Map");
			const auto image = texture ? stage::material_texture::decode(texture->image) : nullptr;
			if (!image)
			{
				return {};
			}

			auto peak = 0.0f;
			std::vector<float> texels;
			texels.reserve(static_cast<std::size_t>(image->width) * image->height * 4);
			for (auto x = 0u; x < image->width; x++) // H1 swaps the axes (reflexsight.hlsl)
			{
				for (auto y = 0u; y < image->height; y++)
				{
					float texel[4]{};
					image->fetch(0, x, y, texel);
					const auto color = shade(source, texel[0], texel[1]);
					peak = std::max({peak, color[0], color[1], color[2]});
					texels.insert(texels.end(), color.begin(), color.end());
					texels.emplace_back(1.0f);
				}
			}

			for (auto i = 0u; i < texels.size() && peak > 0.0f; i++)
			{
				texels[i] = i % 4 == 3 ? 1.0f : texels[i] / peak;
			}

			return gfximage::dump_rgba(name, image->height, image->width, texels, DXGI_FORMAT_BC6H_UF16, target::TS_COLOR_MAP, false);
		}

		std::optional<std::string> dump_white(const std::string& name)
		{
			constexpr auto size = 16u;
			return gfximage::dump_rgba(name, size, size, std::vector(size * size * 4, 1.0f), DXGI_FORMAT_BC2_UNORM, target::TS_COLOR_MAP, false);
		}

		void convert(const Material* asset, const std::string& name)
		{
			const auto source = read_values(asset);
			if (!source)
			{
				throw std::runtime_error("it has no reticle scale");
			}

			const auto* stock = techset::get_zones().find_material(stock_techset);
			if (!stock)
			{
				throw std::runtime_error(std::format("H1 techset \"{}\" is missing", stock_techset));
			}

			const auto base_name = name.substr(name.find('/') + 1);
			const auto image = dump_image(asset, *source, base_name + "_ret");
			const auto mask = dump_white(base_name + "_ret_mask");
			if (!image || !mask)
			{
				throw std::runtime_error("its image is not loaded");
			}

			utils::memory::allocator allocator;
			auto* material = allocator.allocate<target::Material>();
			*material = *stock;
			material->info.name = allocator.duplicate_string(name);
			material->textureTable = allocator.allocate_array<target::MaterialTextureDef>(stock->textureCount);
			for (auto i = 0; i < stock->textureCount; i++)
			{
				auto& texture = material->textureTable[i];
				texture = stock->textureTable[i];
				texture.u.image = allocator.allocate<target::GfxImage>();
				texture.u.image->name = allocator.duplicate_string(texture.nameHash == color_map_hash ? *image : *mask);
			}

			material->constantTable = allocator.allocate_array<target::MaterialConstantDef>(stock->constantCount);
			std::copy_n(stock->constantTable, stock->constantCount, material->constantTable);
			for (auto& constant : std::span(material->constantTable, material->constantCount))
			{
				if (constant.nameHash == detail_scale_hash)
				{
					constant.literal[0] = source->color_map_scale;
					constant.literal[1] = source->color_map_scale;
				}
			}

			techset::get_zones().dump_material(material, stock_techset);
			add_csv_row("techset", stock_techset, true);
			add_csv_row("material", name);
		}
	}

	bool is_reticle(const Material* asset)
	{
		asset = find_material(asset);
		return asset && asset->techniqueSet && asset->techniqueSet->name && std::string_view(asset->techniqueSet->name).contains("mc/reticle_dynamic");
	}

	void use(const Material* asset, const std::string& name)
	{
		if (!materials.insert(name).second)
		{
			return;
		}

		try
		{
			convert(find_material(asset), name);
			material::set_dumped(name);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("Reticle \"%s\" is not converted: %s", name.data(), e.what());
			material::use_invisible(name);
		}
	}

	void finish()
	{
		materials.clear();
	}
}
