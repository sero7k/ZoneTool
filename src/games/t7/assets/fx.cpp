#include <std_include.hpp>
#include "fx.hpp"

namespace zonetool::t7
{
	namespace
	{
		void read_dynamic_buffer(auto& reader, GfxDynamicBuffer* buffer)
		{
			reader.push_stream(XFILE_BLOCK_PHYSICAL);
			reader.read_array(buffer->data, 0xFF, buffer->stride * buffer->count);
			reader.pop_stream();
		}

		void read_visual(auto& reader, FxElemVisuals& visual, const std::uint8_t elem_type)
		{
			switch (elem_type)
			{
			case FX_ELEM_TYPE_MODEL:
				reader.read_asset(ASSET_TYPE_XMODEL, visual.model);
				break;
			case FX_ELEM_TYPE_RUNNER:
				reader.read_string(visual.effectDef.name);
				break;
			case FX_ELEM_TYPE_SOUND:
				reader.read_string(visual.soundName.sound);
				break;
			case FX_ELEM_TYPE_OMNI_LIGHT:
				reader.read_asset(ASSET_TYPE_LIGHT_DESCRIPTION, visual.lightDescription);
				break;
			case FX_ELEM_TYPE_SPOT_LIGHT:
				reader.read_asset(ASSET_TYPE_LIGHT_DEF, visual.lightDef);
				break;
			case FX_ELEM_TYPE_UNKNOWN_9:
			case FX_ELEM_TYPE_LENS_FLARE:
			case FX_ELEM_TYPE_UNKNOWN_15:
			case FX_ELEM_TYPE_UNKNOWN_16:
				break;
			default:
				reader.read_asset(ASSET_TYPE_MATERIAL, visual.material);
				break;
			}
		}

		void read_visuals(auto& reader, FxElemDefVisuals& visuals, const FxElemDef* elem)
		{
			if (elem->elemType == FX_ELEM_TYPE_DECAL)
			{
				if (const auto marks = reader.read_array(visuals.markArray, 7, elem->visualCount))
				{
					for (auto i = 0; i < elem->visualCount; i++)
					{
						for (auto& material : marks[i].materials)
						{
							reader.read_asset(ASSET_TYPE_MATERIAL, material);
						}
					}
				}
			}
			else if (elem->visualCount <= 1)
			{
				read_visual(reader, visuals.instance, elem->elemType);
			}
			else if (const auto array = reader.read_array(visuals.array, 7, elem->visualCount))
			{
				for (auto i = 0; i < elem->visualCount; i++)
				{
					read_visual(reader, array[i], elem->elemType);
				}
			}
		}

		void read_extended(auto& reader, FxElemDef* elem)
		{
			switch (elem->elemType)
			{
			case FX_ELEM_TYPE_TRAIL:
				if (const auto trail = reader.read_single(elem->extended.trailDef, 7))
				{
					reader.read_array(trail->verts, 3, trail->vertCount);
					reader.read_array(trail->inds, 1, trail->indCount);
				}
				break;
			case FX_ELEM_TYPE_SPOT_LIGHT:
				reader.read_stream(elem->extended.unknownA, 3, 0xC);
				break;
			case FX_ELEM_TYPE_OMNI_LIGHT:
				reader.read_asset(ASSET_TYPE_LIGHT_DESCRIPTION, elem->extended.lightDescription);
				break;
			case FX_ELEM_TYPE_LENS_FLARE:
				reader.read_asset(ASSET_TYPE_NEW_LENSFLARE_DEF, elem->extended.lensflareDef);
				break;
			default:
				reader.read_stream(elem->extended.unknownDef, 0, 1);
				break;
			}
		}

		void read_elem(auto& reader, FxElemDef* elem)
		{
			reader.read_array(elem->velSamples, 3, elem->velIntervalCount + 1);
			reader.read_stream(elem->inheritSamples, 3, 8, elem->inhIntervalCount + 1);
			reader.read_array(elem->visSamples, 3, elem->visStateIntervalCount + 1);
			reader.read_stream(elem->attSamples, 3, 8, elem->attIntervalCount + 1);
			read_visuals(reader, elem->visuals, elem);
			read_visuals(reader, elem->computeVisuals, elem);
			reader.read_string(elem->effectOnImpact.name);
			reader.read_string(elem->effectOnDeath.name);
			reader.read_string(elem->effectEmitted.name);
			reader.read_string(elem->effectAttached.name);
			read_extended(reader, elem);
			reader.read_string(elem->spawnSound.sound);
			reader.read_string(elem->followSound.sound);
		}
	}

	void light_description::read(auto& reader, LightDescription* asset)
	{
		reader.read_string(asset->name);
	}

	void light_def::read(auto& reader, GfxLightDef* asset)
	{
		reader.read_string(asset->name);
	}

	void new_lensflare_def::read(auto& reader, NewLensflareDef* asset)
	{
		reader.read_string(asset->name);
		if (const auto elements = reader.read_array(asset->elements, 15, asset->elementCount))
		{
			for (auto i = 0; i < asset->elementCount; i++)
			{
				reader.read_string(elements[i].name);
				read_dynamic_buffer(reader, &elements[i].buffer);
				reader.read_asset(ASSET_TYPE_IMAGE, elements[i].image);
			}
		}

		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_stream(asset->looks, 3, sizeof(NewLensflareLook), asset->elementCount);
		reader.pop_stream();

		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_stream(asset->quads, 3, sizeof(NewLensflareQuad), asset->quadCount);
		reader.pop_stream();

		read_dynamic_buffer(reader, &asset->quadBuffer);
		read_dynamic_buffer(reader, &asset->lookBuffer);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image);
	}

	void fx::read(auto& reader, FxEffectDef* asset)
	{
		reader.read_string(asset->name);
		const auto elem_count = asset->elemDefCountLooping + asset->elemDefCountOneShot + asset->elemDefCountEmission;
		if (const auto elems = reader.read_array(asset->elemDefs, 7, elem_count))
		{
			for (auto i = 0; i < elem_count; i++)
			{
				read_elem(reader, &elems[i]);
			}
		}

		reader.read_string(asset->loopedSound.sound);
	}
}

namespace zonetool::t7
{
	template void light_description::read(zone_reader&, LightDescription*);
	template void light_description::read(zone_script_writer&, LightDescription*);
	template void new_lensflare_def::read(zone_reader&, NewLensflareDef*);
	template void new_lensflare_def::read(zone_script_writer&, NewLensflareDef*);
	template void light_def::read(zone_reader&, GfxLightDef*);
	template void light_def::read(zone_script_writer&, GfxLightDef*);
	template void fx::read(zone_reader&, FxEffectDef*);
	template void fx::read(zone_script_writer&, FxEffectDef*);
}
