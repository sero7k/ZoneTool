#include <std_include.hpp>
#include "minimap.hpp"
#include "picture.hpp"
#include "../mapents.hpp"

namespace zonetool::t7::converter::h1::scripts::minimap
{
	namespace
	{
		std::string find_north_yaw(const map_source& source)
		{
			const auto entities = mapents::read_source(source);
			const auto* yaw = entities.empty() ? nullptr : entities.front().get("northyaw");
			return yaw ? *yaw : "";
		}

		const GfxImage* find_picture(const std::string& map)
		{
			for (const auto* suffix : {"_t7", "_full", ""})
			{
				const auto name = std::format("compass_map_{}{}", map, suffix);
				const auto* image = iw7::find_asset<GfxImage>(ASSET_TYPE_IMAGE, ("i_" + name).data());
				const auto* material = image ? nullptr : iw7::find_asset<Material>(ASSET_TYPE_MATERIAL, name.data());
				if (material && material->textureTable && material->textureCount)
				{
					image = material->textureTable[0].image;
				}

				if (image)
				{
					return image;
				}
			}

			return nullptr;
		}

		const GfxImage* find_other_picture(const map_source& source) // custom maps can use an older map name
		{
			constexpr std::string_view prefix = "compass_map_";
			std::set<std::string> maps;
			for (const auto* material : source.materials)
			{
				const std::string_view name = material->name;
				if (name.starts_with(prefix) && !name.ends_with("_scrambled"))
				{
					auto map = name.substr(prefix.size());
					map = map.substr(0, map.ends_with("_full") ? map.size() - 5 : map.size());
					maps.emplace(map);
				}
			}

			return maps.size() == 1 ? find_picture(*maps.begin()) : nullptr;
		}
	}

	std::optional<int> quarter_turns(const std::string& north_yaw)
	{
		const auto turns = std::strtof(north_yaw.data(), nullptr) / 90.0f;
		const auto whole = std::lround(turns);
		return std::abs(turns - static_cast<float>(whole)) < 0.01f ? std::optional{static_cast<int>((whole % 4 + 4) % 4)} : std::nullopt;
	}

	std::string dump(const map_source& source)
	{
		const auto* image = find_picture(source.zone);
		image = image ? image : find_other_picture(source);
		const auto pixels = picture::read(image);
		if (!pixels)
		{
			ZONETOOL_WARNING("minimap: no BO3 picture for \"%s\"", source.map.data());
			return "";
		}

		const auto turns = quarter_turns(find_north_yaw(source)).value_or(0);
		const auto name = "compass_map_" + source.map;
		if (!picture::dump_image(name, *pixels, turns))
		{
			return "";
		}

		picture::dump_materials({name}, name);
		const auto& metadata = pixels->GetMetadata();
		ZONETOOL_INFO("minimap: \"%s\" %zux%zu, turned %d degrees", image->name, metadata.width, metadata.height, turns * 90);
		return name;
	}
}
