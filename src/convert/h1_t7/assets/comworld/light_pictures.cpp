#include <std_include.hpp>
#include "light_pictures.hpp"
#include "../image.hpp"

namespace zonetool::h1::converter::t7::comworld::light_pictures
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto size = 512u; // stock
		constexpr auto level_count = 10u;

		struct layer
		{
			float peak;
			DirectX::ScratchImage levels;
		};

		std::map<std::string, std::optional<picture>> known;
		std::vector<layer> layers;

		template <typename T>
		const T* find_loaded(const XAssetType type, const char* name)
		{
			return name ? static_cast<const T*>(db_find_asset(type, name + (name[0] == ',' ? 1 : 0))) : nullptr;
		}

		std::optional<layer> load(const GfxImage* asset)
		{
			auto texels = image::load(asset, DXGI_FORMAT_R32G32B32A32_FLOAT);
			if (!texels)
			{
				return {};
			}

			const auto format = static_cast<DXGI_FORMAT>(asset->imageFormat);
			const auto is_gray = format == DXGI_FORMAT_BC4_UNORM || format == DXGI_FORMAT_R8_UNORM || format == DXGI_FORMAT_R16_UNORM || format == DXGI_FORMAT_R16_FLOAT;
			auto peak = 1.0f;
			auto* values = reinterpret_cast<float*>(texels->GetPixels());
			for (auto i = 0u; i < texels->GetPixelsSize() / sizeof(float); i += 4)
			{
				if (is_gray)
				{
					values[i + 1] = values[i + 2] = values[i];
				}

				peak = std::max({peak, values[i], values[i + 1], values[i + 2]});
			}

			const auto filter = DirectX::TEX_FILTER_FORCE_NON_WIC | DirectX::TEX_FILTER_WRAP;
			DirectX::ScratchImage resized;
			layer result{.peak = peak, .levels = {}};
			if (FAILED(DirectX::Resize(*texels->GetImage(0, 0, 0), size, size, filter, resized))
				|| FAILED(DirectX::GenerateMipMaps(*resized.GetImage(0, 0, 0), filter, level_count, result.levels)))
			{
				return {};
			}

			return result;
		}
	}

	std::optional<picture> add(const ComPrimaryLight& light)
	{
		const auto [entry, inserted] = known.try_emplace(light.defName ? light.defName : "");
		if (inserted)
		{
			const auto* def = find_loaded<GfxLightDef>(ASSET_TYPE_LIGHT_DEF, light.defName);
			const auto* source = def && def->cucoloris.image ? find_loaded<GfxImage>(ASSET_TYPE_IMAGE, def->cucoloris.image->name) : nullptr;
			if (auto loaded = source ? load(source) : std::nullopt)
			{
				entry->second = picture{.index = static_cast<int>(layers.size()) + 1, .peak = loaded->peak};
				layers.push_back(std::move(*loaded));
				ZONETOOL_INFO("light picture \"%s\": image \"%s\", peak %g", light.defName, source->name, entry->second->peak);
			}
		}

		return entry->second;
	}

	target::GfxImage* dump(utils::memory::allocator& allocator)
	{
		const std::string name = "*cookie_array"; // stock name, bound without a null check
		const auto count = std::max<std::size_t>(layers.size(), 1);
		auto* array = allocator.allocate<target::GfxImage>();
		array->name = allocator.duplicate_string(name);
		array->hash = image::hash_name(name);
		array->mapType = target::MAPTYPE_2D_ARRAY;
		array->category = target::IMG_CATEGORY_LIGHTMAP;
		array->width = array->width1 = size;
		array->height = array->height1 = size;
		array->depth = static_cast<std::uint16_t>(count);
		array->levelCount = array->levelCount1 = level_count;
		array->alignment = 16;
		array->format = DXGI_FORMAT_R8G8B8A8_UNORM;
		for (auto level = 0u; level < level_count; level++)
		{
			array->totalSize += static_cast<std::uint32_t>((size >> level) * (size >> level) * count * 4);
		}

		array->pixels = allocator.allocate_array<target::byte>(array->totalSize);
		std::memset(array->pixels, 0xFF, array->totalSize);
		auto* pixels = array->pixels;
		for (auto level = 0u; level < level_count; level++) // the layers of one level are neighbours
		{
			for (const auto& layer : layers)
			{
				const auto& surface = *layer.levels.GetImage(level, 0, 0);
				const auto* values = reinterpret_cast<const float*>(surface.pixels);
				for (auto i = 0u; i < surface.width * surface.height * 4; i++)
				{
					pixels[i] = i % 4 == 3 ? 0xFF : static_cast<target::byte>(std::lround(std::clamp(values[i] / layer.peak, 0.0f, 1.0f) * 255.0f));
				}

				pixels += surface.width * surface.height * 4;
			}
		}

		write_asset(target::ASSET_TYPE_IMAGE, array, name);
		return array;
	}
}
