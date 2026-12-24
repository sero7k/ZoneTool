#include <std_include.hpp>
#include "fx.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void read_gfx_buffer(zone_reader& reader, GfxBuffer& buffer)
	{
		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_array(buffer.data, 255, static_cast<std::size_t>(buffer.count) * buffer.stride);
		reader.pop_stream();
	}

	namespace
	{
		void read_visual(zone_reader& reader, FxElemVisual& visual, const FxElemType type)
		{
			switch (type)
			{
			case FX_ELEM_TYPE_MODEL:
				reader.read_asset(ASSET_TYPE_XMODEL, visual.model);
				break;
			case FX_ELEM_TYPE_LIGHT:
				reader.read_asset(ASSET_TYPE_LIGHTDESCRIPTION, visual.light);
				break;
			case FX_ELEM_TYPE_RUNNER:
			case FX_ELEM_TYPE_UNKNOWN_9:
			case FX_ELEM_TYPE_SOUND:
			case FX_ELEM_TYPE_KLF:
			case FX_ELEM_TYPE_UNKNOWN_15:
			case FX_ELEM_TYPE_UNKNOWN_16:
				break;
			default:
				reader.read_asset(ASSET_TYPE_MATERIAL, visual.material);
				break;
			}
		}

		void read_visuals(zone_reader& reader, FxElemVisuals& visuals, const FxElemDef& elem)
		{
			if (elem.elemType == FX_ELEM_TYPE_DECAL)
			{
				const auto decals = reader.read_array(visuals.decalArray, 7, elem.visualCount);
				for (auto i = 0u; decals && i < elem.visualCount; i++)
				{
					for (auto& material : decals[i].materials)
					{
						reader.read_asset(ASSET_TYPE_MATERIAL, material);
					}
				}
			}
			else if (elem.visualCount <= 1)
			{
				read_visual(reader, visuals.instance, elem.elemType);
			}
			else
			{
				const auto entries = reader.read_array(visuals.array, 7, elem.visualCount);
				for (auto i = 0u; entries && i < elem.visualCount; i++)
				{
					read_visual(reader, entries[i].visual, elem.elemType);
				}
			}
		}

		void read_extended(zone_reader& reader, FxElemDef& elem)
		{
			switch (elem.elemType)
			{
			case FX_ELEM_TYPE_TRAIL:
				if (const auto trail = reader.read_array(elem.extended.trailDef, 7))
				{
					reader.read_array(trail->verts, 3, trail->vertCount);
					reader.read_array(trail->inds, 1, trail->indCount);
				}
				break;
			case FX_ELEM_TYPE_LIGHT:
				reader.read_asset(ASSET_TYPE_LIGHTDESCRIPTION, elem.extended.light);
				break;
			case FX_ELEM_TYPE_KLF:
				reader.read_asset(ASSET_TYPE_KLF, elem.extended.klf);
				break;
			default:
				break;
			}
		}

		void read_elem_def(zone_reader& reader, FxElemDef& elem)
		{
			check_pointers(reader, &elem.extended, sizeof(FxElemDef) - offsetof(FxElemDef, extended), {&elem.extended, &elem.velSamples,
				&elem.samples2, &elem.samples3, &elem.visSamples, &elem.records});

			read_visuals(reader, elem.visuals, elem);
			read_visuals(reader, elem.secondaryVisuals, elem);
			read_extended(reader, elem);

			reader.read_array(elem.velSamples, 3, elem.velSampleCount + 1);
			reader.read_array(elem.samples2, 3, elem.sample2Count + 1);
			reader.read_array(elem.records, 3, elem.recordCount + 1);
			reader.read_array(elem.samples3, 3, elem.sample3Count + 1);
			reader.read_array(elem.visSamples, 3, elem.visSampleCount + 1);
		}
	}

	void fx::read(zone_reader& reader, FxEffectDef* asset)
	{
		check_layout(reader, *asset, {&asset->elemDefs});
		const auto count = asset->elemDefCounts[0] + asset->elemDefCounts[1] + asset->elemDefCounts[2];
		const auto elems = reader.read_array(asset->elemDefs, 7, count);
		for (auto i = 0; elems && i < count; i++)
		{
			read_elem_def(reader, elems[i]);
		}
	}

	void light_description::read(zone_reader& reader, LightDescription* asset)
	{
		check_layout(reader, *asset, {});
	}

	void klf::read(zone_reader& reader, Klf* asset)
	{
		check_layout(reader, *asset, {&asset->name, &asset->entries, &asset->records, &asset->values, &asset->valueBuffer.data,
			&asset->recordBuffer.data, &asset->image});
		reader.read_string(asset->name);

		const auto entries = reader.read_array(asset->entries, 15, asset->entryCount);
		for (auto i = 0u; entries && i < asset->entryCount; i++)
		{
			reader.read_string(entries[i].name);
			read_gfx_buffer(reader, entries[i].buffer);
			reader.read_asset(ASSET_TYPE_IMAGE, entries[i].image);
		}

		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_array(asset->records, 15, asset->entryCount);
		reader.read_array(asset->values, 15, asset->valueCount);
		reader.pop_stream();

		read_gfx_buffer(reader, asset->valueBuffer);
		read_gfx_buffer(reader, asset->recordBuffer);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image);
	}

	void fx_library_volume::read(zone_reader& reader, FxLibraryVolume* asset)
	{
		reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		reader.read_array(asset->unknown28, 7, asset->unknown28Count);
		reader.read_array(asset->unknown38, 7, asset->unknown38Count);
		reader.read_array(asset->unknown48, 3, asset->unknown48Count);
		reader.read_array(asset->unknown58, 1, asset->unknown58Count);
		reader.read_array(asset->unknown68, 0xFF, asset->unknown68Count);
		reader.read_array(asset->unknown78, 3, asset->unknown78Count);
		reader.read_array(asset->unknown88, 3, asset->unknown88Count);
		reader.read_asset_array(ASSET_TYPE_MATERIAL, asset->unknown98, asset->unknown98Count);
		reader.read_asset_array(ASSET_TYPE_IMAGE, asset->unknownA8, asset->unknownA8Count);
		reader.read_array(asset->unknownB8, 0xFF, asset->unknownB8Count);
		reader.read_array(asset->unknownC8, 0xFF, asset->unknownC8Count);
		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_array(asset->unknown240, 0xFF, asset->unknown240Count);
		reader.pop_stream();
		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_array(asset->unknown248, 0xFF, asset->unknown248Count);
		reader.pop_stream();
		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_array(asset->unknown250, 0xFF, asset->unknown250Count);
		reader.pop_stream();
		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_array(asset->unknown258, 0xFF, asset->unknown258Count);
		reader.pop_stream();
	}
}
