#include <std_include.hpp>
#include "fx.hpp"

namespace zonetool::t9
{
	void read_gfx_buffer(auto& reader, GfxBuffer* buffer)
	{
		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_array(buffer->data, 255, static_cast<std::size_t>(buffer->count) * buffer->stride);
		reader.pop_stream();
	}

	namespace
	{
		void read_light_def(auto& reader, FxLightDef*& field)
		{
			if (const auto light = reader.read_array(field, 15))
			{
				reader.read_asset(ASSET_TYPE_IMAGE, light->light.image);
			}
		}

		void read_visual(auto& reader, FxElemVisual* visual, const FxElemType type)
		{
			switch (type)
			{
			case FX_ELEM_TYPE_MODEL:
				reader.read_asset(ASSET_TYPE_XMODEL, visual->model);
				break;
			case FX_ELEM_TYPE_RUNNER:
				reader.read_asset(ASSET_TYPE_FX, visual->effectDef);
				break;
			case FX_ELEM_TYPE_LIGHT:
				read_light_def(reader, visual->lightDef);
				break;
			case FX_ELEM_TYPE_VECTOR_FIELD:
				reader.read_asset(ASSET_TYPE_VECTORFIELD, visual->vectorField);
				break;
			case FX_ELEM_TYPE_UNKNOWN_9:
			case FX_ELEM_TYPE_SOUND:
			case FX_ELEM_TYPE_KLF:
			case FX_ELEM_TYPE_UNKNOWN_15:
			case FX_ELEM_TYPE_UNKNOWN_16:
				break;
			default:
				reader.read_asset(ASSET_TYPE_MATERIAL, visual->material);
				break;
			}
		}

		void read_visuals(auto& reader, FxElemVisuals* visuals, const FxElemDef* elem)
		{
			if (elem->elemType == FX_ELEM_TYPE_DECAL)
			{
				if (const auto decals = reader.read_array(visuals->decalArray, 7, elem->visualCount))
				{
					for (auto i = 0u; i < elem->visualCount; i++)
					{
						for (auto& material : decals[i].materials)
						{
							reader.read_asset(ASSET_TYPE_MATERIAL, material);
						}
					}
				}
			}
			else if (elem->visualCount <= 1)
			{
				read_visual(reader, &visuals->instance, elem->elemType);
			}
			else if (const auto entries = reader.read_array(visuals->array, 7, elem->visualCount))
			{
				for (auto i = 0u; i < elem->visualCount; i++)
				{
					read_visual(reader, &entries[i].visual, elem->elemType);
				}
			}
		}

		void read_extended(auto& reader, FxElemDef* elem)
		{
			switch (elem->elemType)
			{
			case FX_ELEM_TYPE_TRAIL:
				if (const auto trail = reader.read_array(elem->extended.trailDef, 7))
				{
					reader.read_array(trail->verts, 3, trail->vertCount);
					reader.read_array(trail->inds, 1, trail->indCount);
				}
				break;
			case FX_ELEM_TYPE_LIGHT:
				read_light_def(reader, elem->extended.lightDef);
				break;
			case FX_ELEM_TYPE_KLF:
				reader.read_asset(ASSET_TYPE_KLF, elem->extended.klf);
				break;
			default:
				break;
			}
		}

		void read_elem_def(auto& reader, FxElemDef* elem)
		{
			read_visuals(reader, &elem->visuals, elem);
			read_visuals(reader, &elem->secondaryVisuals, elem);
			read_extended(reader, elem);

			reader.read_array(elem->velSamples, 3, elem->velSampleCount + 1);
			reader.read_array(elem->samples2, 3, elem->sample2Count + 1);
			reader.read_array(elem->samples3, 3, elem->sample3Count + 1);
			reader.read_array(elem->visSamples, 3, elem->visSampleCount + 1);
			reader.read_array(elem->values, 3, elem->valueCount);
			reader.read_array(elem->records, 3, elem->recordCount + 1);

			for (auto& effect : elem->effects)
			{
				reader.read_asset(ASSET_TYPE_FX, effect);
			}

			reader.read_asset(ASSET_TYPE_SURFACEFXTABLE, elem->surfaceFxTable);
		}
	}

	void fx::read(auto& reader, FxEffectDef* asset)
	{
		const auto count = asset->elemDefCounts[0] + asset->elemDefCounts[1] + asset->elemDefCounts[2];
		if (const auto elems = reader.read_array(asset->elemDefs, 7, count))
		{
			for (auto i = 0; i < count; i++)
			{
				read_elem_def(reader, &elems[i]);
			}
		}
	}

	namespace
	{
		std::string visual_name(const FxElemVisual& visual, const FxElemType type)
		{
			if (!visual.anonymous)
			{
				return "";
			}

			switch (type)
			{
			case FX_ELEM_TYPE_MODEL:
				return xhash_name(visual.model->name);
			case FX_ELEM_TYPE_RUNNER:
				return xhash_name(visual.effectDef->name);
			case FX_ELEM_TYPE_LIGHT:
				return "light";
			case FX_ELEM_TYPE_VECTOR_FIELD:
			case FX_ELEM_TYPE_UNKNOWN_9:
			case FX_ELEM_TYPE_SOUND:
			case FX_ELEM_TYPE_KLF:
			case FX_ELEM_TYPE_UNKNOWN_15:
			case FX_ELEM_TYPE_UNKNOWN_16:
				return "";
			default:
				return xhash_name(visual.material->name);
			}
		}

		std::string visual_names(const FxElemVisuals& visuals, const FxElemDef& elem)
		{
			std::string names;
			if (elem.elemType == FX_ELEM_TYPE_DECAL)
			{
				for (auto i = 0u; visuals.decalArray && i < elem.visualCount; i++)
				{
					for (const auto* material : visuals.decalArray[i].materials)
					{
						names += std::format("{} ", material ? xhash_name(material->name) : "");
					}
				}
			}
			else if (elem.visualCount <= 1)
			{
				names = visual_name(visuals.instance, elem.elemType);
			}
			else
			{
				for (auto i = 0u; visuals.array && i < elem.visualCount; i++)
				{
					names += visual_name(visuals.array[i].visual, elem.elemType) + " ";
				}
			}

			return names;
		}

		void write_raw(const std::string& path, const void* data, const std::size_t size) // TODO: research dump, remove
		{
			if (!data || !size)
			{
				return;
			}

			filesystem::file file(path);
			file.open("wb");
			file.write(data, size, 1);
			file.close();
		}
	}

	void fx::dump(FxEffectDef* asset)
	{
		const auto name = xhash_name(asset->name);
		const auto count = asset->elemDefCounts[0] + asset->elemDefCounts[1] + asset->elemDefCounts[2];
		auto text = std::format("counts {} {} {}\n", asset->elemDefCounts[0], asset->elemDefCounts[1], asset->elemDefCounts[2]);
		for (auto i = 0; asset->elemDefs && i < count; i++)
		{
			const auto& elem = asset->elemDefs[i];
			text += std::format("elem {} type {} visuals {} [{}] secondary [{}] effects", i, static_cast<std::uint32_t>(elem.elemType), elem.visualCount,
				visual_names(elem.visuals, elem), visual_names(elem.secondaryVisuals, elem));
			for (const auto* effect : elem.effects)
			{
				text += std::format(" {}", effect ? xhash_name(effect->name) : "-");
			}

			text += "\n";
		}

		filesystem::file file("fx/" + name + ".txt");
		file.open("wb");
		file.write(text);
		file.close();

		write_raw("fx/" + name + ".header", asset, sizeof(FxEffectDef));
		write_raw("fx/" + name + ".elems", asset->elemDefs, sizeof(FxElemDef) * count);
	}

	void klf::read(auto& reader, Klf* asset)
	{
		reader.read_string(asset->name);

		if (const auto entries = reader.read_array(asset->entries, 7, asset->entryCount))
		{
			for (auto i = 0u; i < asset->entryCount; i++)
			{
				reader.read_string(entries[i].name);
				if (const auto buffer = reader.read_array(entries[i].buffer, 15))
				{
					read_gfx_buffer(reader, buffer);
				}

				reader.read_asset(ASSET_TYPE_IMAGE, entries[i].image);
			}
		}

		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_array(asset->records, 15, asset->entryCount);
		reader.pop_stream();

		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_array(asset->values, 15, asset->valueCount);
		reader.pop_stream();

		if (const auto buffer = reader.read_array(asset->buffer1, 15))
		{
			read_gfx_buffer(reader, buffer);
		}

		if (const auto buffer = reader.read_array(asset->buffer2, 15))
		{
			read_gfx_buffer(reader, buffer);
		}

		reader.read_asset(ASSET_TYPE_IMAGE, asset->image);
	}

	void vector_field::read(auto& reader, VectorField* asset)
	{
		reader.read_array(asset->data, 15, asset->dataSize);
	}

	void fx_library_volume::read(auto& reader, FxLibraryVolume* asset)
	{
		reader.read_array(asset->values1, 7, asset->count1);
		reader.read_array(asset->values2, 7, asset->count2);
		reader.read_array(asset->values3, 7, asset->count3);
		reader.read_array(asset->values4, 3, asset->count4);
		reader.read_array(asset->values5, 3, asset->count5);
		reader.read_array(asset->values6, 255, asset->count6);
		reader.read_array(asset->values7, 3, asset->count7);
		reader.read_array(asset->values8, 3, asset->count8);
		reader.read_asset_array(ASSET_TYPE_MATERIAL, asset->materials, asset->materialCount);
		reader.read_asset_array(ASSET_TYPE_IMAGE, asset->images, asset->imageCount);
		reader.read_array(asset->values11, 255, asset->count11);
		reader.read_array(asset->values12, 255, asset->count12);

		for (auto i = 0; i < 4; i++)
		{
			reader.push_stream(XFILE_BLOCK_PHYSICAL);
			reader.read_array(asset->buffers[i], 255, asset->bufferSizes[i]);
			reader.pop_stream();
		}
	}
}

namespace zonetool::t9
{
	template void read_gfx_buffer(zone_reader&, GfxBuffer*);
	template void fx::read(zone_reader&, FxEffectDef*);
	template void klf::read(zone_reader&, Klf*);
	template void vector_field::read(zone_reader&, VectorField*);
	template void fx_library_volume::read(zone_reader&, FxLibraryVolume*);
	template void read_gfx_buffer(zone_writer&, GfxBuffer*);
	template void fx::read(zone_writer&, FxEffectDef*);
	template void klf::read(zone_writer&, Klf*);
	template void vector_field::read(zone_writer&, VectorField*);
	template void fx_library_volume::read(zone_writer&, FxLibraryVolume*);
}
