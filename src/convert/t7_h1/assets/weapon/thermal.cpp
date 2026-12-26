#include <std_include.hpp>
#include "thermal.hpp"
#include "sight_material.hpp"
#include "../material.hpp"

#include <iw7_h1/assets/gfximage.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/material_texture.hpp>
#include <t7_iw7/assets/xmodel.hpp>

namespace zonetool::t7::converter::h1::thermal
{
	namespace
	{
		namespace target = zonetool::h1;
		namespace stage = zonetool::iw7::converter::h1;
		namespace source = zonetool::t7::converter::iw7;
		using sight_material::kind;

		constexpr auto body_material = "mo/t7_thermal_body"; // drawn by the client over the players

		std::unordered_set<std::string> materials;

		std::string dump_gradient(const Material* asset, const std::string& parameter, const std::string& name)
		{
			const auto* texture = material::find_texture(asset, parameter);
			const auto image = texture ? source::material_texture::decode(texture->image) : nullptr;
			if (!image)
			{
				throw std::runtime_error(std::format("its image {} is not loaded", parameter));
			}

			constexpr auto height = 4u;
			std::vector<float> texels;
			for (auto y = 0u; y < height; y++)
			{
				for (auto x = 0u; x < image->width; x++)
				{
					float texel[4]{};
					image->fetch(0, x, 0, texel);
					texels.insert(texels.end(), {texel[0], texel[1], texel[2], 1.0f});
				}
			}

			const auto result = stage::gfximage::dump_rgba(name, image->width, height, texels, DXGI_FORMAT_BC6H_UF16, target::TS_COLOR_MAP, false);
			if (!result)
			{
				throw std::runtime_error(std::format("its image {} is not written", parameter));
			}

			return *result;
		}
	}

	bool is_screen(const Material* asset)
	{
		return asset->techniqueSet && asset->techniqueSet->name && std::string_view(asset->techniqueSet->name).contains("/thermal_scope#");
	}

	bool has_screen(const XModel* asset)
	{
		asset = asset && asset->name[0] == ',' ? source::find_asset<XModel>(ASSET_TYPE_XMODEL, asset->name + 1) : asset;
		return asset && std::ranges::any_of(source::xmodel::materials(asset), [](const Material* material) { return material && is_screen(material); });
	}

	void use_screen(const Material* asset, const std::string& name)
	{
		if (!materials.insert(name).second)
		{
			return;
		}

		try
		{
			sight_material::dump(name, "mc_t7_thermal_screen", kind::screen, dump_gradient(asset, "sceneLookup", "t7_thermal_scene"));
			sight_material::dump(body_material, "mc_t7_thermal_body", kind::body, dump_gradient(asset, "heatLookup", "t7_thermal_heat"));
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("Thermal screen \"%s\" is not converted: %s", name.data(), e.what());
			material::use_invisible(name);
		}
	}

	void finish()
	{
		materials.clear();
	}
}
