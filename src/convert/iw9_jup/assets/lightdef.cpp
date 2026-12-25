#include <std_include.hpp>

#include "../include.hpp"
#include "lightdef.hpp"

namespace zonetool::iw9::converter::jup::lightdef
{
	namespace
	{
		namespace target = zonetool::jup;

		constexpr auto half_profile_width = 128u;
		constexpr auto profile_width = half_profile_width * 2;

		const GfxWorldIesProfiles* find_ies_profiles(const int index)
		{
			const GfxWorldIesProfiles* result = nullptr;
			db_enum_assets(ASSET_TYPE_GFXWORLD, [&](void* header)
			{
				const auto& profiles = static_cast<const GfxWorld*>(header)->iesProfiles;
				if (index >= 0 && static_cast<unsigned int>(index) < profiles.profileCount && profiles.lookupImage)
				{
					result = &profiles;
				}
			});

			return result;
		}

		std::string copy_profile_mips(const char* atlas, const unsigned int atlas_width, const unsigned int first_pixel)
		{
			std::string result;
			for (auto mip = 0u; half_profile_width >> mip; mip++)
			{
				result.append(atlas + (first_pixel >> mip), half_profile_width >> mip);
				result.append(half_profile_width >> mip, '\0');
				atlas += atlas_width >> mip;
			}

			return result;
		}

		target::GfxLightIesProfile* convert_ies_profile(const GfxLightDef* asset, utils::memory::allocator& allocator)
		{
			const auto profiles = find_ies_profiles(asset->iesIndex);
			const auto image = profiles ? static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(profiles->lookupImage->name))) : nullptr;
			if (!image || !image->pixels.residentData || image->format != GFX_PF_R8)
			{
				ZONETOOL_WARNING("lightdef \"%s\": IES profile \"%s\" has no pixels", xhash_name(asset->name).data(), asset->iesProfile);
				return nullptr;
			}

			const auto data = copy_profile_mips(image->pixels.residentData, image->width, profiles->profiles[asset->iesIndex].firstPixel);
			const auto last_lit_pixel = data.find_last_not_of('\0', half_profile_width);
			const ies_profile_range range{0.0f, static_cast<float>(last_lit_pixel + 1) * 180.0f / static_cast<float>(profile_width), profile_width};

			const auto result = allocator.allocate<target::GfxLightIesProfile>();
			static_assert(sizeof(range) == sizeof(result->unknown8));
			result->name.value = asset->name.value;
			std::memcpy(result->unknown8, &range, sizeof(range));
			result->dataSize = static_cast<unsigned int>(data.size());
			result->data = allocator.allocate_array<char>(data.size());
			std::memcpy(result->data, data.data(), data.size());
			std::memset(result->unknown20 + 8, 0xFF, sizeof(int));

			target::ies_profile::dump(result);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_IESPROFILE), target::get_asset_name(target::ASSET_TYPE_IESPROFILE, result));
			return result;
		}
	}

	void dump(GfxLightDef* asset)
	{
		utils::memory::allocator allocator;
		target::GfxLightDef converted{};
		converted.name.value = asset->name.value;
		if (asset->iesProfile)
		{
			converted.iesProfile = convert_ies_profile(asset, allocator);
		}

		target::light_def::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_LIGHT_DEF), target::get_asset_name(target::ASSET_TYPE_LIGHT_DEF, &converted));
	}
}
