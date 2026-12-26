#include <std_include.hpp>
#include "ui_sight.hpp"
#include "sight_material.hpp"
#include "ui_widget.hpp"
#include "../material.hpp"

#include <iw7_h1/assets/gfximage.hpp>

namespace zonetool::t7::converter::h1::ui_sight
{
	namespace
	{
		namespace target = zonetool::h1;
		namespace stage = zonetool::iw7::converter::h1;
		using sight_material::kind;

		std::string widget;
		std::unordered_set<std::string> materials;

		void convert(const Material* asset, const std::string& name)
		{
			if (widget.empty())
			{
				throw std::runtime_error("the gun names no widget");
			}

			const auto picture = ui_widget::draw(widget);
			if (!picture)
			{
				throw std::runtime_error(std::format("widget \"{}\" shows no picture", widget));
			}

			const auto image = stage::gfximage::dump_rgba(name.substr(name.find('/') + 1) + "_ui", picture->size, picture->size, picture->texels, DXGI_FORMAT_BC7_UNORM,
				target::TS_COLOR_MAP, false);
			if (!image)
			{
				throw std::runtime_error("its picture is not written");
			}

			const std::string_view techset = asset->techniqueSet->name;
			const auto adds = techset.contains("ui_3d_viewmodel_add");
			const auto is_solid = techset.contains("ui_3d_viewmodel_solid");
			sight_material::dump(name, adds ? "mc_t7_ui_sight_add" : is_solid ? "mc_t7_ui_sight_solid" : "mc_t7_ui_sight",
				adds ? kind::added_picture : is_solid ? kind::solid_picture : kind::picture, *image);
			ZONETOOL_INFO("UI sight \"%s\" shows widget \"%s\"", name.data(), widget.data());
		}
	}

	bool is_sight(const Material* asset)
	{
		return asset->techniqueSet && asset->techniqueSet->name && std::string_view(asset->techniqueSet->name).contains("/ui_3d_viewmodel");
	}

	void set_widget(const char* name)
	{
		widget = name ? name : "";
	}

	void use(const Material* asset, const std::string& name)
	{
		if (!materials.insert(name).second)
		{
			return;
		}

		try
		{
			convert(asset, name);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("UI sight \"%s\" is not converted: %s", name.data(), e.what());
			material::use_invisible(name);
		}
	}

	void finish()
	{
		widget.clear();
		materials.clear();
	}
}
