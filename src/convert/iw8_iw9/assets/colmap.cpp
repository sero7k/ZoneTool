#include <std_include.hpp>

#include "../include.hpp"
#include "colmap.hpp"
#include "havok.hpp"
#include "material.hpp"

namespace zonetool::iw8::converter::iw9::colmap
{
	void dump(clipMap_t* asset)
	{
		const auto data = havok::convert_tagfile(std::string_view(asset->havokWorldShapeData, asset->havokWorldShapeDataSize), asset->name, havok::type_storage::inline_types);
		if (!data)
		{
			ZONETOOL_WARNING("col_map \"%s\" has no world collision", asset->name);
		}

		std::string havok_data(data.value_or(std::string{}));
		const auto name = map_name(asset->name);
		utils::memory::allocator allocator;
		auto sky_image = static_cast<GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, ("sky_" + name).data()));
		const Material* sky_material_src = nullptr;
		if (!sky_image)
		{
			if (const auto* world = static_cast<const GfxWorld*>(db_find_asset(ASSET_TYPE_GFXWORLD, asset->name)))
			{
				for (auto i = 0u; world->surfaces.surfaces && i < world->surfaces.count; i++)
				{
					const auto* mat = world->surfaces.surfaces[i].material;
					if (!mat || (mat->surfaceFlags & SURFACE_FLAG_SKY) == 0 || !mat->textureTable)
					{
						continue;
					}

					GfxImage* fallback = nullptr;
					for (auto j = 0; j < mat->textureCount; j++)
					{
						const auto& tex = mat->textureTable[j];
						if (!tex.image || !tex.image->name)
						{
							continue;
						}

						if (tex.index == MATERIAL_TEXTURE_SKY)
						{
							sky_image = tex.image;
							break;
						}

						if (tex.index == MATERIAL_TEXTURE_LAYER_COLOR && !fallback)
						{
							fallback = tex.image;
						}
					}

					if (!sky_image)
					{
						sky_image = fallback;
					}

					if (sky_image)
					{
						sky_material_src = mat;
						break;
					}
				}
			}
		}
		const auto sky_material = material::dump_sky_material(sky_image, allocator, sky_material_src);

		zonetool::iw9::MapEnts map_ents{};
		map_ents.name = zonetool::iw9::xhash_named(name);

		const auto stage_count = asset->stages && asset->stageCount ? static_cast<std::size_t>(asset->stageCount) : std::size_t{1};
		std::vector<zonetool::iw9::ClipMapUnknown18> stages(stage_count);
		for (std::size_t i = 0; i < stage_count; i++)
		{
			auto& out = stages[i];
			std::fill_n(out.bounds.mins, 3, FLT_MAX);
			std::fill_n(out.bounds.maxs, 3, -FLT_MAX);
			out.material = sky_material;
			if (asset->stages && i < asset->stageCount)
			{
				out.sunPrimaryLightIndex = asset->stages[i].sunPrimaryLightIndex;
				std::memcpy(out.skyRotationAngles, asset->stages[i].skyRotationAngles, sizeof(out.skyRotationAngles));
			}
		}

		zonetool::iw9::clipMap_t converted{};
		converted.name = zonetool::iw9::xhash_named(name);
		converted.mapEnts = asset->mapEnts ? &map_ents : nullptr;
		converted.unknown18 = stages.data();
		converted.unknown20 = static_cast<unsigned char>(stages.size()); // 0x4e71f19
		std::memcpy(converted.broadphaseMin, asset->broadphaseMin, sizeof(vec3_t));
		std::memcpy(converted.broadphaseMax, asset->broadphaseMax, sizeof(vec3_t));
		converted.havokWorldShapeDataSize = static_cast<unsigned int>(havok_data.size());
		converted.havokWorldShapeData = havok_data.empty() ? nullptr : havok_data.data();
		converted.visionSetName = asset->visionSetName;
		converted.unknown2208 = asset->checksum; // TODO: checksum, not proven
		zonetool::iw9::clip_map::dump(&converted);

		add_csv_row("col_map", name);
	}
}
