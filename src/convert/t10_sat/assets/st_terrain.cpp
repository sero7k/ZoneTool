#include <std_include.hpp>
#include "st_terrain.hpp"

#include "data_blob.hpp"
#include "streamed_data.hpp"

namespace zonetool::t10::converter::sat::st_terrain
{
	namespace
	{
		float get_image_width(const StTerrain* asset, const unsigned short index)
		{
			const auto* image = index < asset->flattenedImagesCount ? asset->flattenedImages[index] : nullptr;
			if (!image || !image->width)
			{
				ZONETOOL_WARNING("stterrain \"%016llX\": image %u is not loaded, 2048 is used as its width", asset->name.value, index);
				return 2048.0f;
			}
			return image->width;
		}

		unsigned short* convert_image_indices(const unsigned short* source, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate_array<unsigned short>(10);
			std::copy_n(source, 6, result);
			result[6] = 0xFFFF;
			result[7] = source[6];
			result[8] = source[7];
			result[9] = 0xFFFF;
			return result;
		}

		void convert_layer(const StTerrain* asset, const StTerrainLayerMaterial& source, target::StTerrainLayerMaterial& result)
		{
			result.material = reference<target::Material>(source.material);
			copy_field(result.unknown10, source.unknown10);
			copy_field(result.unknown38, source.unknown39);
			if (source.imageIndices)
			{
				result.texelScale = (source.uvScale[0] != 0.0f ? source.uvScale[0] : source.uvScale[1]) * get_image_width(asset, source.imageIndices[0]);
			}

			copy_field(result.unknown40, source.unknown3C);
			copy_field(result.flags, source.flags);
			copy_field(result.uvScale, source.uvScale);
			copy_field(result.unknown70, source.unknown6C);
			std::ranges::fill(result.unknown8C, 1.0f);
			result.unknownA0 = 1.0f;
			std::ranges::fill(result.tint, 1.0f);
			copy_field(result.unknownFC, source.unknownD0);
			result.unknownFC[0] = source.unknownD0[0] == 0.0f ? 1.0f : std::min(source.unknownD0[0], 36.0f);
			result.unknown22C = static_cast<unsigned short>(source.unknown200);
			result.unknown22E = static_cast<unsigned short>(source.unknown204);
			result.unknown230 = source.unknown208;
			result.unknown234 = 0xFFFFFFFF;
		}

		void convert_clutter_material(const StTerrainClutterMaterial& source, target::StTerrainClutterMaterial& result)
		{
			result.material = reference<target::Material>(source.material);
			std::ranges::copy(source.unknown8, result.unknown8);
		}

		void convert_clutter_layer(const StTerrainSurfaceClutterLayer& source, target::StTerrainSurfaceClutterLayer& result)
		{
			copy_field(result, source);
			data_blob::convert(source.blob, result.blob);
		}

		void convert_surface(const StTerrain* asset, target::StTerrainSurface& result, utils::memory::allocator& allocator)
		{
			const auto& source = asset->surface;
			result.blob0Count = source.blob0Count;
			result.blob1Count = source.blob1Count;
			result.blobs0 = convert_array<target::DataBlob>(source.blobs0, source.blob0Count, allocator, data_blob::convert);
			result.blobs1 = convert_array<target::DataBlob>(source.blobs1, source.blob1Count, allocator, data_blob::convert);
			result.unknown18 = same_layout<target::StTerrainSurfaceUnknown18>(source.unknown18);
			result.unknown18Count = source.unknown18Count;
			result.unknown20 = source.unknown20;
			result.unknown20Count = source.unknown20Count;
			result.unknown30 = source.unknown30;
			result.unknown30Count = source.unknown30Count;
			result.unknown38 = source.unknown38;
			result.unknown38Count = source.unknown38Count;
			copy_field(result.unknown48, source.unknown48);
			result.highLODIndices = source.highLODIndices;
			result.highLODIndexCount = source.highLODIndexCount;
			copy_field(result.unknown58, source.unknown58);
			copy_field(result.unknown68, source.unknown68);

			std::unordered_map<const unsigned short*, unsigned short*> image_indices;
			result.layerMaterialCount = source.layerMaterialCount;
			result.layerMaterials = convert_array<target::StTerrainLayerMaterial>(source.layerMaterials, source.layerMaterialCount, allocator,
				[&](const StTerrainLayerMaterial& from, target::StTerrainLayerMaterial& to)
			{
				convert_layer(asset, from, to);
				if (from.imageIndices)
				{
					auto& indices = image_indices[from.imageIndices];
					if (!indices)
					{
						indices = convert_image_indices(from.imageIndices, allocator);
					}
					to.unknown8 = indices;
				}
			});

			if (source.clutterMaterialCount)
			{
				ZONETOOL_WARNING("stterrain \"%016llX\": the last 8 bytes of %u clutter materials are not known", asset->name.value, source.clutterMaterialCount);
			}
			result.clutterMaterialCount = source.clutterMaterialCount;
			result.clutterMaterials = convert_array<target::StTerrainClutterMaterial>(source.clutterMaterials, source.clutterMaterialCount, allocator, convert_clutter_material);

			copy_field(result.unknownF8, source.unknown100);
			result.unknown148 = source.unknown150;
			result.unknown148Count = source.unknown150Count;
			copy_field(result.unknown150, source.unknown158);
			result.unknown158 = source.unknown160;
			result.unknown158Count = source.unknown160Count;
			result.unknown160 = source.unknown168;
			copy_field(result.unknown168, source.unknown170);
			result.unknown170 = source.unknown178;
			result.unknown170BitCount = source.unknown178BitCount;
			copy_field(result.unknown178, source.unknown180);
			result.unknown188 = same_layout<target::StTerrainSurfaceUnknown190>(source.unknown190);
			result.unknown188Count = source.unknown190Count;
			result.clutterLayerCount = source.clutterLayerCount;
			result.clutterLayers = convert_array<target::StTerrainSurfaceClutterLayer>(source.clutterLayers, source.clutterLayerCount, allocator, convert_clutter_layer);
		}

		void convert_material_entry(const StTerrainMaterialEntry& source, target::StTerrainMaterialEntry& result)
		{
			result.loadDef.program = source.data;
			result.loadDef.programSize = source.dataSize;
			result.loadDef.flags = static_cast<target::GfxShaderLoadDefFlags>(source.flags);
			copy_field(result.unknown10, source.unknown10);
			if (source.dataSize && !(source.flags & SHADER_LOAD_DEF_RESIDENT))
			{
				streamed_data::dump_entry(source.dataSize | static_cast<std::uint64_t>(source.flags) << 32);
			}
		}

		void convert_decal(const StTerrainMaterialEntry20& source, target::StTerrainMaterialEntry20& result)
		{
			copy_field(result.unknown0, source.unknown0);
			result.unknownA = source.unknown8;
			result.unknownC = source.unknownA;
			result.unknownD = source.unknown0[1] == 0x3B00; // 0.875
			result.unknownF = source.unknownB;
			result.unknown10 = source.unknownC;
			result.unknown11 = source.unknownD;
			result.unknown12 = source.unknown12;
			result.unknown14 = 0x4200; // 3.0
			result.unknown18 = 0x3C00; // 1.0
			std::ranges::fill(result.imageIndices, static_cast<unsigned short>(0xFFFF));
			std::ranges::copy(source.imageIndices, result.imageIndices);
		}

		void convert_materials(const StTerrainMaterials& source, target::StTerrainMaterials& result, utils::memory::allocator& allocator)
		{
			result.entryCount = source.entryCount;
			result.entries = convert_array<target::StTerrainMaterialEntry>(source.entries, source.entryCount, allocator, convert_material_entry);
			result.materialCount = source.materialCount;
			result.materials = reference<target::Material>(source.materials);
			result.unknown10 = convert_array<target::StTerrainMaterialEntry20>(source.unknown10, source.materialCount, allocator, convert_decal);
			result.unknown1E = source.unknown1E;
		}

		std::uint16_t encode_red(const std::uint16_t color)
		{
			const auto red = static_cast<float>(color >> 11) / 31.0f;
			const auto encoded = red <= 0.0031308f ? red * 12.92f : 1.055f * std::pow(red, 1.0f / 2.4f) - 0.055f;
			return static_cast<std::uint16_t>(std::lround(encoded * 31.0f) << 11 | (color & 0x7FF));
		}

		void encode_red_channel(std::string& data)
		{
			std::vector<bc1_block> blocks(data.size() / sizeof(bc1_block));
			std::memcpy(blocks.data(), data.data(), data.size());
			for (auto& block : blocks)
			{
				const auto is_opaque = block.colors[0] > block.colors[1];
				std::ranges::transform(block.colors, block.colors.begin(), encode_red);
				if (block.colors[0] == block.colors[1])
				{
					block.indices = is_opaque ? 0 : block.indices;
				}
				else if (is_opaque != (block.colors[0] > block.colors[1]))
				{
					std::swap(block.colors[0], block.colors[1]);
					block.indices ^= is_opaque ? 0x55555555 : ~(block.indices >> 1) & 0x55555555;
				}
			}
			std::memcpy(data.data(), blocks.data(), data.size());
		}

		target::StTerrainImageGroup* convert_image_groups(const StTerrain* asset, utils::memory::allocator& allocator)
		{
			std::unordered_map<const DataBlob*, target::DataBlob*> blobs;
			const auto convert_set = [&](const StTerrainBlobSet& source, target::StTerrainBlobSet& result)
			{
				if (!std::ranges::all_of(source.blobs, [](const DataBlob* blob) { return blob; }))
				{
					return;
				}

				auto& blob = blobs[source.blobs[0]];
				if (!blob)
				{
					blob = data_blob::merge(source.blobs, [](const std::size_t page, std::string& data)
					{
						if (page == 2)
						{
							encode_red_channel(data);
						}
					}, allocator);
				}
				result.blobs[0] = blob;
			};

			return convert_array<target::StTerrainImageGroup>(asset->imageGroups, asset->imageGroupCount, allocator,
				[&](const StTerrainImageGroup& source, target::StTerrainImageGroup& result)
			{
				result.sets = convert_array<target::StTerrainBlobSet>(source.sets, source.setCount, allocator, convert_set);
				copy_field(result.images, source.images);
				result.image = reference<target::GfxImage>(source.image);
				result.setCount = source.setCount;
				result.unknown2C = source.unknown2C;
			});
		}

		void set_features(const StTerrain* asset, target::StTerrain& result)
		{
			const std::span layers(result.surface.layerMaterials, result.surface.layerMaterialCount);
			const std::span decals(result.materials.unknown10, result.materials.unknown10 ? result.materials.materialCount : 0);
			result.unknown8 = true;
			result.unknown9 = asset->unknown2E8;
			result.unknownA = true;
			result.unknownC = true;
			result.unknownD = std::ranges::any_of(layers, [](const auto& layer) { return layer.unknown22C || layer.unknown22E; });
			result.unknownF = std::ranges::any_of(layers, [](const auto& layer) { return (layer.flags & target::ST_TERRAIN_LAYER_UNKNOWN200) != 0; });
			result.unknown10 = std::ranges::any_of(decals, [](const auto& decal) { return decal.unknownD != 0; });
			result.unknown12 = true;
		}
	}

	void dump(StTerrain* asset)
	{
		utils::memory::allocator allocator;
		target::StTerrain converted{};
		copy_field(converted.name, asset->name);
		convert_surface(asset, converted.surface, allocator);
		convert_materials(asset->materials, converted.materials, allocator);
		set_features(asset, converted);

		converted.imageGroupCount = asset->imageGroupCount;
		converted.imageGroups = convert_image_groups(asset, allocator);
		converted.unknown1E8 = asset->unknown1F8;
		converted.unknown1E8Count = asset->unknown1F8Count;
		converted.unknown1F8 = same_layout<target::StTerrainUnknownB0>(asset->unknown208);
		converted.unknown1F8Count = asset->unknown208Count;
		copy_field(converted.unknown268, asset->unknown214);
		converted.flattenedImages = reference<target::GfxImage>(asset->flattenedImages);
		converted.flattenedImagesCount = asset->flattenedImagesCount;
		copy_field(converted.clutterSamplePoints, asset->clutterSamplePoints);
		converted.unknown2D8 = same_layout<target::StTerrainUnknownB0>(asset->unknown270);
		converted.unknown2D8Count = asset->unknown270Count;
		copy_field(converted.unknown2E0, asset->unknown278);
		converted.minHeight = asset->minHeight;
		converted.maxHeight = asset->maxHeight;
		converted.unknown350 = same_layout<target::StTerrainUnknown1C>(asset->unknown2E0);
		converted.unknown350Count = asset->unknown2E0Count;
		converted.unknown358 = reference<target::GfxImage>(asset->unknown2F0);
		std::ranges::copy(asset->unknown2F8, converted.unknown360);
		converted.unknown360[2] = -1.0f;
		dump_target<target::st_terrain>(target::ASSET_TYPE_ST_TERRAIN, &converted);
	}
}
