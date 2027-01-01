#include <std_include.hpp>
#include "image.hpp"
#include "minimap.hpp"
#include "stock.hpp"

#include <formats/images/image_compress.hpp>

namespace zonetool::h1::converter::t7::minimap
{
	namespace
	{
		namespace target = zonetool::t7;

		struct compass_shell
		{
			std::string suffix; // after the name of the map
			const target::Material* material;
		};

		struct compass_picture
		{
			std::string name;
			DirectX::ScratchImage texels;
		};

		std::optional<compass_picture> read_picture(const std::string& name)
		{
			const auto* material = static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, name));
			const auto* from_material = material && material->textureTable && material->textureCount ? material->textureTable[0].u.image : nullptr;
			for (const auto& image_name : {std::string(from_material && from_material->name ? from_material->name : ""), "h1_og_" + name, name}) // the zone of Shipment only names the material
			{
				const auto* source = image_name.empty() ? nullptr : static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, image_name));
				if (auto texels = source ? image::load(source, DXGI_FORMAT_R8G8B8A8_UNORM) : std::nullopt)
				{
					return compass_picture{image_name, std::move(*texels)};
				}
			}

			return {};
		}

		void apply_opacity(DirectX::ScratchImage& picture) // the HUD of both games adds the picture to the screen
		{
			auto* pixels = picture.GetPixels();
			for (std::size_t i = 0; i + 4 <= picture.GetPixelsSize(); i += 4)
			{
				for (auto channel = 0; channel < 3; channel++)
				{
					pixels[i + channel] = static_cast<std::uint8_t>(pixels[i + channel] * pixels[i + 3] / 255);
				}

				pixels[i + 3] = 255;
			}
		}

		bool dump_image(const std::string& name, const DirectX::ScratchImage& picture)
		{
			const auto compressed = image_compress::compress(picture, DXGI_FORMAT_BC7_UNORM, DirectX::TEX_COMPRESS_DEFAULT); // stock compass images (mp_nuketown_x, mp_dome)
			utils::memory::allocator allocator;
			auto* image = compressed ? image::convert(name, *compressed, target::IMG_SEMANTIC_2D, allocator) : nullptr;
			if (!image)
			{
				return false;
			}

			write_asset(target::ASSET_TYPE_IMAGE, image, name);
			return true;
		}

		std::vector<compass_shell> find_shells() // the compass materials of one stock map
		{
			constexpr auto count_of_a_map = 5u; // mp_nuketown_x
			constexpr std::string_view hud_suffix = "_t7";
			const auto starts_with = [](const void* header, const std::string_view start)
			{
				const auto* material = static_cast<const target::Material*>(header);
				return material->info.name && std::string_view(material->info.name).starts_with(start) && material->techniqueSet && material->textureTable;
			};

			const auto* hud = static_cast<const target::Material*>(stock::find_first(target::ASSET_TYPE_MATERIAL, [&](const void* header)
			{
				return starts_with(header, "compass_map_") && std::string_view(static_cast<const target::Material*>(header)->info.name).ends_with(hud_suffix);
			}));
			if (!hud)
			{
				return {};
			}

			std::set<std::string> names;
			std::vector<compass_shell> shells;
			const std::string_view hud_name = hud->info.name;
			const auto start = std::string(hud_name.substr(0, hud_name.size() - hud_suffix.size())) + "_";
			stock::find_first(target::ASSET_TYPE_MATERIAL, [&](const void* header)
			{
				const auto* material = static_cast<const target::Material*>(header);
				if (starts_with(header, start) && names.insert(material->info.name).second)
				{
					shells.push_back({std::string(material->info.name).substr(start.size() - 1), material});
				}

				return shells.size() == count_of_a_map;
			});
			return shells;
		}

		std::string use_techset(const std::string& reference)
		{
			const auto name = reference.substr(reference.starts_with(','));
			if (stock::find_asset(target::ASSET_TYPE_TECHNIQUE_SET, name))
			{
				return "," + name;
			}

			const auto shell = stock::find_shell(name);
			if (shell && mark_written(target::ASSET_TYPE_TECHNIQUE_SET, name))
			{
				write_asset(target::ASSET_TYPE_TECHNIQUE_SET, const_cast<target::MaterialTechniqueSet*>(shell->techset), name);
			}

			return shell ? name : "," + name;
		}

		void dump_material(const target::Material& shell, const std::string& name, const std::string& own_image)
		{
			utils::memory::allocator allocator;
			auto material = shell;
			material.info.name = name.data();
			material.enemyMaterial = nullptr;
			material.techniqueSet = allocator.allocate<target::MaterialTechniqueSet>();
			material.techniqueSet->name = allocator.duplicate_string(use_techset(shell.techniqueSet->name));
			material.textureTable = allocator.allocate_array<target::MaterialTextureDef>(shell.textureCount);
			for (auto i = 0; i < shell.textureCount; i++)
			{
				auto& texture = material.textureTable[i];
				texture = shell.textureTable[i];
				const std::string image = texture.image && texture.image->name ? texture.image->name : "";
				const auto is_map = image.find("compass_map_") != std::string::npos;
				texture.image = allocator.allocate<target::GfxImage>();
				texture.image->name = allocator.duplicate_string(is_map ? own_image : image.starts_with(',') ? image : "," + image);
			}

			write_asset(target::ASSET_TYPE_MATERIAL, &material, name);
		}
	}

	void dump(const map_source& map)
	{
		const auto name = "compass_map_" + map.name;
		auto picture = read_picture(name);
		const auto hud_image = std::format("i_{}_t7", name);
		const auto full_image = std::format("i_{}_full", name);
		if (!picture)
		{
			ZONETOOL_WARNING("minimap \"%s\": MWR's picture is not readable", name.data());
			return;
		}

		apply_opacity(picture->texels);
		if (!dump_image(hud_image, picture->texels) || !dump_image(full_image, picture->texels))
		{
			ZONETOOL_WARNING("minimap \"%s\": the picture \"%s\" cannot be compressed", name.data(), picture->name.data());
			return;
		}

		const auto shells = find_shells();
		for (const auto& [suffix, shell] : shells)
		{
			const auto is_hud = suffix == "_t7";
			dump_material(*shell, name + suffix, is_hud ? hud_image : full_image);
			if (is_hud)
			{
				dump_material(*shell, name, hud_image); // stock usermaps also hold the base name (mp_dome)
			}

			ZONETOOL_INFO("minimap \"%s\": material \"%s%s\" with the draw states of \"%s\" (%s)", name.data(), name.data(), suffix.data(), shell->info.name, shell->techniqueSet->name);
		}

		if (shells.empty())
		{
			ZONETOOL_WARNING("minimap \"%s\": BO3 has no compass material in the loaded zones", name.data());
		}

		ZONETOOL_INFO("minimap \"%s\": picture \"%s\", %zu materials", name.data(), picture->name.data(), shells.size());
	}
}
