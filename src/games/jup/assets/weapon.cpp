#include <std_include.hpp>
#include "weapon.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_vfx(Walk& walk, FxCombinedDef& effect)
		{
			walk.asset(ASSET_TYPE_VFX, effect.particleSystemDef);
		}

		template <typename Walk>
		void walk_sound(Walk& walk, SndAliasLookup& sound)
		{
			walk.string(sound.name);
		}

		template <typename Walk>
		void walk_override_bindings(Walk& walk, OverrideBinding*& field, const unsigned int count)
		{
			if (const auto bindings = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.array(bindings[i].bindingLists, bindings[i].numBindingLists, 3);
				}
			}
		}

		template <typename Walk>
		void walk_overlay(Walk& walk, ADSOverlay& overlay)
		{
			walk.asset(ASSET_TYPE_MATERIAL, overlay.shaderMat);
			walk.asset(ASSET_TYPE_MATERIAL, overlay.shaderLowResMat);
			walk.asset(ASSET_TYPE_MATERIAL, overlay.shaderEMPMat);
			walk.asset(ASSET_TYPE_MATERIAL, overlay.shaderEMPLowResMat);
			walk.asset(ASSET_TYPE_IMAGE, overlay.shaderImg);
			walk.asset(ASSET_TYPE_IMAGE, overlay.shaderLowResImg);
			walk.asset(ASSET_TYPE_IMAGE, overlay.shaderEMPImg);
			walk.asset(ASSET_TYPE_IMAGE, overlay.shaderEMPLowResImg);
			walk.string(overlay.visionSetName);
		}

		template <typename Walk>
		void walk_offset_pattern(Walk& walk, WeaponOffsetPatternDescription& pattern)
		{
			walk.script_string(pattern.patternKey);
		}

		template <typename Walk>
		void walk_pattern_scales(Walk& walk, WeaponOffsetPatternScaleInfo& info)
		{
			if (const auto scales = walk.array(info.patternScales, info.numPatternScales, 3))
			{
				for (auto i = 0; i < info.numPatternScales; i++)
				{
					walk.script_string(scales[i].patternKey);
				}
			}
		}

		template <typename Walk>
		void walk_ballistic_info(Walk& walk, BallisticInfo& info)
		{
			if (const auto calculated = walk.array(info.calculated, 1, 7))
			{
				walk.array(calculated->distances, calculated->numDistanceEntries, 3);
			}
		}

		template <typename Walk, typename T>
		void walk_overrides(Walk& walk, T*& field, const unsigned int count, const XAssetType type)
		{
			if (const auto overrides = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_override_bindings(walk, overrides[i].bindings, overrides[i].numBindings);
					walk.asset(type, overrides[i].overrides);
					walk.asset(type, overrides[i].overridesAlt);
				}
			}
		}

		void write_vfx(zone_base* zone, FxCombinedDef& effect)
		{
			write_asset(zone, ASSET_TYPE_VFX, effect.particleSystemDef);
		}

		void write_sound(zone_buffer* buf, SndAliasLookup& sound)
		{
			write_string(buf, sound.name);
		}

		void write_override_bindings(zone_buffer* buf, OverrideBinding*& field, const unsigned int count)
		{
			if (const auto bindings = write_shared_array(buf, field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					write_shared_array(buf, bindings[i].bindingLists, bindings[i].numBindingLists, 3);
				}
			}
		}

		void write_overlay(zone_base* zone, zone_buffer* buf, ADSOverlay& overlay)
		{
			write_asset(zone, ASSET_TYPE_MATERIAL, overlay.shaderMat);
			write_asset(zone, ASSET_TYPE_MATERIAL, overlay.shaderLowResMat);
			write_asset(zone, ASSET_TYPE_MATERIAL, overlay.shaderEMPMat);
			write_asset(zone, ASSET_TYPE_MATERIAL, overlay.shaderEMPLowResMat);
			write_asset(zone, ASSET_TYPE_IMAGE, overlay.shaderImg);
			write_asset(zone, ASSET_TYPE_IMAGE, overlay.shaderLowResImg);
			write_asset(zone, ASSET_TYPE_IMAGE, overlay.shaderEMPImg);
			write_asset(zone, ASSET_TYPE_IMAGE, overlay.shaderEMPLowResImg);
			write_string(buf, overlay.visionSetName);
		}

		void write_pattern_scales(zone_buffer* buf, WeaponOffsetPatternScaleInfo& info)
		{
			write_shared_array(buf, info.patternScales, info.numPatternScales, 3);
		}

		void write_ballistic_info(zone_buffer* buf, BallisticInfo& info)
		{
			if (const auto calculated = write_shared_array(buf, info.calculated, 1, 7))
			{
				write_shared_array(buf, calculated->distances, calculated->numDistanceEntries, 3);
			}
		}

		template <typename T>
		void write_overrides(zone_base* zone, zone_buffer* buf, T*& field, const unsigned int count, const XAssetType type)
		{
			if (const auto overrides = write_shared_array(buf, field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					write_override_bindings(buf, overrides[i].bindings, overrides[i].numBindings);
					write_asset(zone, type, overrides[i].overrides);
					write_asset(zone, type, overrides[i].overridesAlt);
				}
			}
		}

		void dump_override_bindings(assetmanager::dumper& dump, OverrideBinding* bindings, const unsigned int count)
		{
			dump.dump_array(bindings, count);
			if (bindings)
			{
				for (auto i = 0u; i < count; i++)
				{
					dump.dump_array(bindings[i].bindingLists, bindings[i].numBindingLists);
				}
			}
		}

		void dump_overlay(assetmanager::dumper& dump, const ADSOverlay& overlay)
		{
			dump.dump_asset(overlay.shaderMat);
			dump.dump_asset(overlay.shaderLowResMat);
			dump.dump_asset(overlay.shaderEMPMat);
			dump.dump_asset(overlay.shaderEMPLowResMat);
			dump.dump_asset(overlay.shaderImg);
			dump.dump_asset(overlay.shaderLowResImg);
			dump.dump_asset(overlay.shaderEMPImg);
			dump.dump_asset(overlay.shaderEMPLowResImg);
			dump.dump_string(overlay.visionSetName);
		}

		void dump_pattern_scales(assetmanager::dumper& dump, const WeaponOffsetPatternScaleInfo& info)
		{
			dump.dump_array(info.patternScales, info.numPatternScales);
			if (info.patternScales)
			{
				for (auto i = 0; i < info.numPatternScales; i++)
				{
					dump_script_string(dump, info.patternScales[i].patternKey);
				}
			}
		}

		void dump_ballistic_info(assetmanager::dumper& dump, const BallisticInfo& info)
		{
			dump.dump_single(info.calculated);
			if (info.calculated)
			{
				dump.dump_array(info.calculated->distances, info.calculated->numDistanceEntries);
			}
		}

		template <typename T>
		void dump_overrides(assetmanager::dumper& dump, T* overrides, const unsigned int count)
		{
			dump.dump_array(overrides, count);
			if (overrides)
			{
				for (auto i = 0u; i < count; i++)
				{
					dump_override_bindings(dump, overrides[i].bindings, overrides[i].numBindings);
					dump.dump_asset(overrides[i].overrides);
					dump.dump_asset(overrides[i].overridesAlt);
				}
			}
		}

		WeaponAttachment* parse_attachment(assetmanager::reader& read, zone_memory* mem)
		{
			const auto name = read.read_string();
			if (!name)
			{
				return nullptr;
			}

			auto* attachment = mem->allocate<WeaponAttachment>();
			attachment->szInternalName = name;
			return attachment;
		}

		void parse_override_bindings(assetmanager::reader& read, OverrideBinding*& bindings, const unsigned int count)
		{
			if ((bindings = read.read_array<OverrideBinding>()))
			{
				for (auto i = 0u; i < count; i++)
				{
					bindings[i].bindingLists = read.read_array<OverrideBindingList>();
				}
			}
		}

		void parse_overlay(assetmanager::reader& read, ADSOverlay& overlay)
		{
			overlay.shaderMat = read.read_asset<Material>();
			overlay.shaderLowResMat = read.read_asset<Material>();
			overlay.shaderEMPMat = read.read_asset<Material>();
			overlay.shaderEMPLowResMat = read.read_asset<Material>();
			overlay.shaderImg = read.read_asset<GfxImage>();
			overlay.shaderLowResImg = read.read_asset<GfxImage>();
			overlay.shaderEMPImg = read.read_asset<GfxImage>();
			overlay.shaderEMPLowResImg = read.read_asset<GfxImage>();
			overlay.visionSetName = read.read_string();
		}

		void parse_vfx(assetmanager::reader& read, FxCombinedDef& effect)
		{
			effect.particleSystemDef = read.read_asset<ParticleSystemDef>();
		}

		void parse_sound(assetmanager::reader& read, SndAliasLookup& sound)
		{
			sound.name = read.read_string();
		}

		void parse_ballistic_info(assetmanager::reader& read, BallisticInfo& info)
		{
			if ((info.calculated = read.read_single<BallisticInfoCalculated>()))
			{
				info.calculated->distances = read.read_array<float>();
			}
		}

		template <typename T, typename Package>
		void parse_overrides(assetmanager::reader& read, T*& overrides, const unsigned int count)
		{
			if ((overrides = read.read_array<T>()))
			{
				for (auto i = 0u; i < count; i++)
				{
					parse_override_bindings(read, overrides[i].bindings, overrides[i].numBindings);
					overrides[i].overrides = read.read_asset<Package>();
					overrides[i].overridesAlt = read.read_asset<Package>();
				}
			}
		}

		template <typename T>
		void add_overrides(zone_base* zone, const T* overrides, const unsigned int count, const XAssetType type)
		{
			if (overrides)
			{
				for (auto i = 0u; i < count; i++)
				{
					add_asset(zone, type, overrides[i].overrides);
					add_asset(zone, type, overrides[i].overridesAlt);
				}
			}
		}

		void add_overlay(zone_base* zone, const ADSOverlay& overlay)
		{
			add_asset(zone, ASSET_TYPE_MATERIAL, overlay.shaderMat);
			add_asset(zone, ASSET_TYPE_MATERIAL, overlay.shaderLowResMat);
			add_asset(zone, ASSET_TYPE_MATERIAL, overlay.shaderEMPMat);
			add_asset(zone, ASSET_TYPE_MATERIAL, overlay.shaderEMPLowResMat);
			add_asset(zone, ASSET_TYPE_IMAGE, overlay.shaderImg);
			add_asset(zone, ASSET_TYPE_IMAGE, overlay.shaderLowResImg);
			add_asset(zone, ASSET_TYPE_IMAGE, overlay.shaderEMPImg);
			add_asset(zone, ASSET_TYPE_IMAGE, overlay.shaderEMPLowResImg);
		}

		void parse_pattern_scales(assetmanager::reader& read, script_string_map& strings, WeaponOffsetPatternScaleInfo& info)
		{
			if ((info.patternScales = read.read_array<WeaponOffsetPatternScale>()))
			{
				for (auto i = 0; i < info.numPatternScales; i++)
				{
					strings.parse(read, info.patternScales[i].patternKey);
				}
			}
		}

		void prepare_pattern_scales(zone_buffer* buf, script_string_map& strings, WeaponOffsetPatternScaleInfo& info)
		{
			if (info.patternScales)
			{
				for (auto i = 0; i < info.numPatternScales; i++)
				{
					strings.prepare(buf, info.patternScales[i].patternKey);
				}
			}
		}


		template <typename Walk>
		void walk_attachment_slots(Walk& walk, WeaponAttachmentSlot* slots)
		{
			for (auto i = 0; i < 17; i++)
			{
				walk_asset_array(walk, ASSET_TYPE_ATTACHMENT, slots[i].attachments, slots[i].numAttachments);
			}
		}

		template <typename Walk>
		void walk_script_string_maps(Walk& walk, WeaponScriptStringMap*& field, const unsigned int count, const bool read_unknown4)
		{
			if (const auto maps = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					if (read_unknown4)
					{
						walk.script_string(maps[i].unknown4);
					}
					walk.script_strings(maps[i].keys, maps[i].numEntries);
					walk.script_strings(maps[i].values, maps[i].numEntries);
				}
			}
		}

		template <typename Walk>
		void walk_rumble_entry(Walk& walk, WeaponDefRumbleEntry& entry)
		{
			walk.script_string(entry.unknown0);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, entry.unknown88);
			walk.asset(ASSET_TYPE_CURVE, entry.unknown90);
		}

		template <typename Walk>
		void walk_counted_arrays(Walk& walk, WeaponDefCountedArrays& arrays)
		{
			walk.array(arrays.unknown18, arrays.numUnknown18, 3);
			walk.array(arrays.unknown28, arrays.numUnknown28, 3);
		}

		template <typename Walk>
		void walk_anim_data_lists(Walk& walk, WeaponDefAnimDataList*& field, const unsigned int count)
		{
			if (const auto lists = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.array(lists[i].data, lists[i].numData, 3);
				}
			}
		}

		template <typename Walk>
		void walk_script_string_entries(Walk& walk, WeaponDefScriptStringEntry* entries)
		{
			for (auto i = 0; i < 30; i++)
			{
				walk.script_string(entries[i].name);
			}
		}

		template <typename Walk>
		void walk_int_arrays(Walk& walk, WeaponDefIntArrays*& field)
		{
			if (const auto arrays = walk.array(field, 1, 7))
			{
				walk.array(arrays->unknown8, arrays->numUnknown8, 3);
				walk.array(arrays->unknown10, arrays->numUnknown8, 3);
			}
		}

		template <typename Walk>
		void walk_weapon_def(Walk& walk, WeaponDef* def)
		{
			walk.string(def->szInternalName);
			for (auto& model : def->models)
			{
				walk.asset(ASSET_TYPE_XMODEL, model);
			}
			walk.asset(ASSET_TYPE_XMODEL, def->unknown98);
			walk.asset(ASSET_TYPE_XMODEL, def->unknownA0);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownB8);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownC0);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownC8);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownD0);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownD8);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownE0);
			walk.asset(ASSET_TYPE_XANIMPARTS, def->unknownE8);
			walk.asset(ASSET_TYPE_XANIMPARTS, def->unknownF0);
			walk.asset(ASSET_TYPE_XANIMPARTS, def->unknownF8);
			walk.asset(ASSET_TYPE_XANIMPARTS, def->unknown100);
			walk.string(def->unknown350);
			walk.string(def->unknown358);
			walk.script_strings(def->unknown360, 16);
			walk.script_strings(def->unknown368, 16);
			walk.array(def->unknown370, 16, 3);
			walk_asset_array(walk, ASSET_TYPE_VFX, def->unknown378, 16);
			walk.array(def->unknown380, 16, 3);
			walk.asset(ASSET_TYPE_IMAGE, def->unknown3B8);
			walk.asset(ASSET_TYPE_VFX_PACKAGE, def->vfxPackage);
			walk.asset(ASSET_TYPE_SFX_PACKAGE, def->sfxPackage);
			walk.asset(ASSET_TYPE_SCRIPTABLEVARIANT, def->unknown448);
			walk.asset(ASSET_TYPE_MATERIAL, def->unknown458);
			walk.asset(ASSET_TYPE_MATERIAL, def->unknown460);
			walk.asset(ASSET_TYPE_MATERIAL, def->unknown468);
			walk.asset(ASSET_TYPE_XMODEL, def->unknown590);
			walk.asset(ASSET_TYPE_XMODEL, def->unknown598);
			walk.asset(ASSET_TYPE_IMAGE, def->unknown5A0);
			walk.asset(ASSET_TYPE_IMAGE, def->unknown5A8);
			walk.asset(ASSET_TYPE_IMAGE, def->unknown5B0);
			walk.asset(ASSET_TYPE_IMAGE, def->unknown5B8);
			walk.asset(ASSET_TYPE_MATERIAL, def->unknown5C0);
			walk.asset(ASSET_TYPE_MATERIAL, def->unknown5C8);
			walk.string(def->unknown688);

			for (auto& material : def->overlay.materials)
			{
				walk.asset(ASSET_TYPE_MATERIAL, material);
			}
			for (auto& image : def->overlay.images)
			{
				walk.asset(ASSET_TYPE_IMAGE, image);
			}
			walk.string(def->overlay.unknown58);

			walk.asset(ASSET_TYPE_ATTACHMENT, def->unknown9A0);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, def->unknownAB8);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, def->unknownAF0);
			walk.asset(ASSET_TYPE_XANIMPARTS, def->unknownC40);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, def->unknownCC0);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, def->unknownCC8);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, def->unknownD58);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, def->unknownD60);

			walk.asset(ASSET_TYPE_XMODEL, def->unknown1B28);
			walk.asset(ASSET_TYPE_VFX, def->unknown1B38);
			walk.asset(ASSET_TYPE_VFX, def->unknown1B40);
			walk.asset(ASSET_TYPE_VFX, def->unknown1B48);
			walk.asset(ASSET_TYPE_VFX, def->unknown1B50);
			walk.asset(ASSET_TYPE_VFX, def->unknown1B58);
			walk.array(def->unknown1BB8, 0x40, 3);
			walk.array(def->unknown1BC0, 0x40, 3);
			walk.asset(ASSET_TYPE_VFX, def->unknown1BC8);
			walk.asset(ASSET_TYPE_VFX, def->unknown1BD0);
			walk.asset(ASSET_TYPE_VFX, def->unknown1BD8);
			walk.asset(ASSET_TYPE_VFX, def->unknown1BE0);
			walk.asset(ASSET_TYPE_VFX, def->unknown1BE8);
			walk.asset(ASSET_TYPE_VFX, def->unknown1BF0);
			walk.asset(ASSET_TYPE_VFX, def->unknown1C10);

			for (auto& pair : def->unknown21A8)
			{
				walk.asset(ASSET_TYPE_CURVE, pair.unknown0);
				walk.asset(ASSET_TYPE_CURVE, pair.unknown8);
			}
			for (auto& block : def->unknown2568)
			{
				walk_counted_arrays(walk, block.unknown8);
				walk_counted_arrays(walk, block.unknown38);
			}

			if (const auto entries = walk.array(def->unknown2708, 30, 7))
			{
				for (auto i = 0; i < 30; i++)
				{
					walk_rumble_entry(walk, entries[i]);
				}
			}
			if (const auto entries = walk.array(def->unknown2718, def->numUnknown2718, 7))
			{
				for (auto i = 0; i < def->numUnknown2718; i++)
				{
					if (const auto entry = walk.array(entries[i], 1, 7))
					{
						walk_rumble_entry(walk, *entry);
					}
				}
			}

			for (auto& accuracy : def->accuracy)
			{
				walk.asset(ASSET_TYPE_WEAPONACCURACY, accuracy);
			}
			walk.string(def->unknown2798);
			walk.string(def->unknown27A0);
			walk.string(def->unknown27D8);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown29E0);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown29E8);
			walk.asset(ASSET_TYPE_TRIGGEREFFECT, def->unknown29F0);
			walk.asset(ASSET_TYPE_TRIGGEREFFECT, def->unknown29F8);
			walk.asset(ASSET_TYPE_TRACER, def->unknown2A18);
			walk.asset(ASSET_TYPE_TRACER, def->unknown2A20);
			walk.asset(ASSET_TYPE_LASER, def->unknown2A28);
			walk.asset(ASSET_TYPE_LASER, def->unknown2A30);
			walk.asset(ASSET_TYPE_LASER, def->unknown2A38);
			walk.asset(ASSET_TYPE_LASER, def->unknown2A40);
			walk.asset(ASSET_TYPE_VFX, def->unknown2A68);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown2A70);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2B00);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2B08);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2B10);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2B18);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2B20);
			walk.asset(ASSET_TYPE_VFX, def->unknown2B28);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown2B40);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown2B58);
			walk.asset(ASSET_TYPE_XMODEL, def->unknown2C30);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2D28);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2D30);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2D40);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2D48);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2D60);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2D68);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2D78);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2D80);
			walk.asset(ASSET_TYPE_VFX, def->unknown2D90);
			walk.asset(ASSET_TYPE_VFX, def->unknown2DD8);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown2DE8);
			walk.asset(ASSET_TYPE_CURVE, def->unknown2DF0);
			walk.asset(ASSET_TYPE_CURVE, def->unknown2DF8);
			walk.asset(ASSET_TYPE_XMODEL, def->unknown2E08);
			walk.asset(ASSET_TYPE_VFX, def->unknown2E98);

			if (const auto overrides = walk.array(def->animOverrides, def->numAnimOverrides, 7))
			{
				for (auto i = 0u; i < def->numAnimOverrides; i++)
				{
					walk_anim_data_lists(walk, overrides[i].lists, overrides[i].numLists);
					for (auto& package : overrides[i].packages)
					{
						walk.asset(ASSET_TYPE_ANIM_PACKAGE, package);
					}
				}
			}
			for (auto& pair : def->unknown2EC0)
			{
				walk.asset(ASSET_TYPE_ANIM_PACKAGE, pair.unknown8);
				walk.asset(ASSET_TYPE_ANIM_PACKAGE, pair.unknown10);
			}
			if (const auto overrides = walk.array(def->sfxOverrides, def->numSfxOverrides, 7))
			{
				for (auto i = 0u; i < def->numSfxOverrides; i++)
				{
					walk_anim_data_lists(walk, overrides[i].lists, overrides[i].numLists);
					walk.asset(ASSET_TYPE_SFX_PACKAGE, overrides[i].unknown10);
					walk.asset(ASSET_TYPE_SFX_PACKAGE, overrides[i].unknown18);
				}
			}
			if (const auto overrides = walk.array(def->vfxOverrides, def->numVfxOverrides, 7))
			{
				for (auto i = 0u; i < def->numVfxOverrides; i++)
				{
					walk_anim_data_lists(walk, overrides[i].lists, overrides[i].numLists);
					walk.asset(ASSET_TYPE_VFX_PACKAGE, overrides[i].unknown10);
					walk.asset(ASSET_TYPE_VFX_PACKAGE, overrides[i].unknown18);
				}
			}

			walk.asset(ASSET_TYPE_RUMBLE, def->unknown3028);
			walk_script_string_entries(walk, def->unknown3030);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown33D8);
			walk_script_string_entries(walk, def->unknown33E0);
			walk_script_string_entries(walk, def->unknown37FC);
			walk_script_string_entries(walk, def->unknown3B44);
			walk_int_arrays(walk, def->unknown3EB0);
			walk_int_arrays(walk, def->unknown3EE0);
			for (auto& data : def->unknown3F00)
			{
				walk.array(data, 1, 3);
			}
			walk.asset(ASSET_TYPE_REACTIVESTAGESET, def->unknown4000);
			walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, def->unknown4040);
			walk.array(def->unknown4050, def->numUnknown4050, 3);
		}

		template <typename Walk>
		void walk_weapon(Walk walk, WeaponCompleteDef& asset)
		{
			walk.string(asset.szInternalName);
			if (const auto def = walk.array(asset.weapDef, 1, 7))
			{
				walk_weapon_def(walk, def);
			}
			walk.asset(ASSET_TYPE_WEAPON, asset.unknown28);
			walk.string(asset.szDisplayName);
			walk.string(asset.unknown48);
			walk.array(asset.unknown50, 0x20, 3);
			walk_attachment_slots(walk, asset.attachments);
			for (auto& list : asset.curveSets)
			{
				if (const auto sets = walk.array(list.sets, list.numSets, 7))
				{
					for (auto i = 0u; i < list.numSets; i++)
					{
						for (auto& curve : sets[i].curves)
						{
							walk.asset(ASSET_TYPE_CURVE, curve);
						}
					}
				}
			}
			walk_attachment_slots(walk, asset.unknown2C0);
			walk_asset_array(walk, ASSET_TYPE_WEAPONBLUEPRINT, asset.blueprints.blueprints, asset.blueprints.numBlueprints);
			if (const auto data = walk.array(asset.blueprints.data, asset.blueprints.numBlueprints, 7))
			{
				for (auto i = 0u; i < asset.blueprints.numBlueprints; i++)
				{
					walk.array(data[i], 1, 3);
				}
			}
			walk.script_strings(asset.notetrackSoundMapKeys, asset.numNotetrackSoundMappings);
			walk.script_strings(asset.notetrackSoundMapValues, asset.numNotetrackSoundMappings);
			walk_script_string_maps(walk, asset.notetrackOverrides, asset.numNotetrackOverrides, true);
			walk_script_string_maps(walk, asset.unknown418, asset.numUnknown418, false);
			walk.array(asset.unknown428, asset.numUnknown428, 7);
			walk.asset(ASSET_TYPE_MATERIAL, asset.killIconMat);
			walk.asset(ASSET_TYPE_MATERIAL, asset.dpadIconMat);
			walk.asset(ASSET_TYPE_MATERIAL, asset.dpadIconInactiveMat);
			walk.asset(ASSET_TYPE_IMAGE, asset.killIconImg);
			walk.asset(ASSET_TYPE_IMAGE, asset.dpadIconImg);
			walk.asset(ASSET_TYPE_IMAGE, asset.dpadIconInactiveImg);
			walk.string(asset.unknown540);
			walk.string(asset.unknown548);
			walk.string(asset.unknown558);
			walk.string(asset.unknown560);
			walk.string(asset.unknown568);
			if (const auto list = walk.array(asset.unknown570, 1, 7))
			{
				walk_asset_array(walk, ASSET_TYPE_IMAGE, list->images, list->numImages);
			}
		}
	}

	template <typename Walk>
	void weapon_attachment::walk(Walk walk, WeaponAttachment& asset)
	{
		walk.string(asset.szInternalName);
		walk.string(asset.szDisplayName);
		walk.script_string(asset.internalName);
		walk.script_string(asset.overrideCategoryName);
		if (const auto modifiers = walk.array(asset.modifiers, 1, 7))
		{
			const std::size_t sizes[42] =
			{
				0x20, 0x30, 0x10, 0xC, 0x10, 0xC, 0x10, 0x10, 0x20, 0x20, 0x20, 0x20, 0x18, 0x8,
				0xC, 0xC, 0x10, 0xC, 0x14, 0x14, 0x20, 0x40, 0x40, 0x7C, 0x7C, 0x18, 0x8, 0x8,
				0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8,
			};
			for (auto i = 0; i < 42; i++)
			{
				walk_bytes(walk, modifiers->blocks[i], sizes[i], 3);
			}
		}
		walk_asset_array(walk, ASSET_TYPE_ATTACHMENTBLUEPRINT, asset.blueprints, asset.numBlueprints);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown118);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.unknown120);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.unknown128);
		walk.script_string(asset.attachPoint);
		walk.script_string(asset.unknown18C);
		walk.script_strings(asset.hideTags, asset.numHideTags);
		walk.script_strings(asset.hideTagsNonViewModel, asset.numHideTagsNonViewModel);
		walk.script_strings(asset.showTags, asset.numShowTags);
		for (auto& attachment : asset.unknown1C8)
		{
			walk.asset(ASSET_TYPE_ATTACHMENT, attachment);
		}
		if (const auto pairs = walk.array(asset.unknown270, 20, 7))
		{
			for (auto i = 0; i < 20; i++)
			{
				walk.string(pairs[i].unknown0);
				walk.string(pairs[i].unknown8);
			}
		}
		walk.asset(ASSET_TYPE_XMODEL, asset.unknown158);
		walk.asset(ASSET_TYPE_XMODEL, asset.unknown160);
		walk.asset(ASSET_TYPE_XMODEL, asset.unknown168);
		walk_asset_array(walk, ASSET_TYPE_XMODEL, asset.worldModelVariations, asset.numModelVariations);
		walk_asset_array(walk, ASSET_TYPE_XMODEL, asset.viewModelVariations, asset.numModelVariations);
		walk.array(asset.unknown288, asset.numUnknown288, 3);
		walk.array(asset.unknown298, asset.numUnknown298, 3);
		walk.array(asset.unknown2A8, asset.numUnknown2A8, 3);
		walk_asset_array(walk, ASSET_TYPE_RETICLE, asset.reticles, asset.numReticles);
		walk_asset_array(walk, ASSET_TYPE_RETICLE, asset.altReticles, asset.numAltReticles);

		walk_bytes(walk, asset.unknown2C0, 0xC, 3);
		walk_bytes(walk, asset.unknown2C8, 0x1, 0);
		walk_bytes(walk, asset.unknown2D0, 0x1, 0);
		walk_bytes(walk, asset.unknown2D8, 0x10, 7);
		if (const auto impact = walk.array(asset.impact, 1, 7))
		{
			walk.asset(ASSET_TYPE_IMPACTFXTABLE, impact->impactFxTable);
		}
		walk_bytes(walk, asset.unknown2E8, 0x4, 3);
		walk_bytes(walk, asset.unknown2F0, 0x2, 0);
		walk_bytes(walk, asset.unknown2F8, 0x10, 3);
		walk.string(asset.unknown308);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown310);
		walk.asset(ASSET_TYPE_ATTACHMENT, asset.unknown320);
		walk.asset(ASSET_TYPE_ATTACHMENT, asset.unknown328);
		if (const auto tracer = walk.array(asset.tracer, 1, 7))
		{
			walk.asset(ASSET_TYPE_TRACER, tracer->tracerType);
		}
		walk_bytes(walk, asset.unknown340, 0xC, 3);
		walk_bytes(walk, asset.unknown348, 0xC0, 3);
		walk_bytes(walk, asset.unknown350, 0x1, 0);
		walk_bytes(walk, asset.unknown358, 0x1, 0);
		walk_bytes(walk, asset.unknown360, 0x4, 0);
		walk_bytes(walk, asset.unknown368, 0x8, 7);
		walk_bytes(walk, asset.unknown370, 0x7, 0);
		if (const auto general = walk.array(asset.general, 1, 7))
		{
			walk.asset(ASSET_TYPE_MATERIAL, general->reticleCenter);
			walk.asset(ASSET_TYPE_MATERIAL, general->reticleSide);
			walk.asset(ASSET_TYPE_MATERIAL, general->reticleOnePiece);
			walk.string(general->szLUICrosshairWidget);
			if (const auto list = walk.array(general->images, 1, 7))
			{
				walk_asset_array(walk, ASSET_TYPE_IMAGE, list->images, list->numImages);
			}
		}
		if (const auto lasers = walk.array(asset.lasers, 1, 7))
		{
			for (auto& laser : lasers->lasers)
			{
				walk.asset(ASSET_TYPE_LASER, laser);
			}
		}
		walk_bytes(walk, asset.unknown380, 0x34, 3);
		walk_bytes(walk, asset.unknown388, 0x2, 0);
		walk_bytes(walk, asset.unknown398, 0x20, 3);
		walk_bytes(walk, asset.unknown3A0, 0x20, 3);
		walk_bytes(walk, asset.unknown3A8, 0x28, 3);
		walk_bytes(walk, asset.unknown3B0, 0x188, 3);
		walk_bytes(walk, asset.unknown3B8, 0x54, 3);
		walk_bytes(walk, asset.unknown3C0, 0x16C, 3);
		walk_bytes(walk, asset.unknown3C8, 0x6, 0);
		walk_bytes(walk, asset.unknown3D0, 0x5C, 3);
		walk_bytes(walk, asset.unknown3D8, 0x1C, 3);
		walk_bytes(walk, asset.unknown3E0, 0xA8, 3);
		walk_bytes(walk, asset.unknown3E8, 0xE4, 3);
		walk_bytes(walk, asset.unknown3F0, 0xE4, 3);
		walk_bytes(walk, asset.unknown3F8, 0x40, 3);
		walk_bytes(walk, asset.unknown400, 0x40, 3);
		walk_bytes(walk, asset.unknown408, 0xD0, 3);
		walk_bytes(walk, asset.unknown410, 0x1C, 3);
		walk_bytes(walk, asset.unknown418, 0xC, 3);
		walk_bytes(walk, asset.unknown420, 0x8, 3);
		walk_bytes(walk, asset.unknown428, 0x54, 3);
		walk_bytes(walk, asset.unknown430, 0x1, 0);
		walk_bytes(walk, asset.unknown438, 0x18, 3);
		walk_bytes(walk, asset.unknown440, 0x18, 3);
		if (const auto strings = walk.array(asset.scriptStrings, 1, 3))
		{
			walk_script_string_entries(walk, strings->unknown0);
			walk_script_string_entries(walk, strings->unknown348);
		}
		walk_bytes(walk, asset.unknown450, 0x5C, 3);
		walk_bytes(walk, asset.unknown458, 0x20, 3);
		walk_bytes(walk, asset.unknown460, 0x20, 3);
		walk_bytes(walk, asset.unknown468, 0x18, 3);
		walk_bytes(walk, asset.unknown470, 0x1F0, 3);
		walk_bytes(walk, asset.unknown478, 0x20, 3);
		walk_bytes(walk, asset.unknown480, 0x28, 3);
		walk_bytes(walk, asset.unknown488, 0x1AC, 3);
		if (const auto overlay = walk.array(asset.adsOverlay, 1, 7))
		{
			for (auto& material : overlay->overlay.materials)
			{
				walk.asset(ASSET_TYPE_MATERIAL, material);
			}
			for (auto& image : overlay->overlay.images)
			{
				walk.asset(ASSET_TYPE_IMAGE, image);
			}
			walk.string(overlay->overlay.unknown58);
			walk.asset(ASSET_TYPE_ATTACHMENT, overlay->hybridScopeAttachment);
		}
		if (const auto reference = walk.array(asset.unknown498, 1, 7))
		{
			walk.asset(ASSET_TYPE_ATTACHMENT, reference->attachment);
		}
		walk_bytes(walk, asset.unknown4A0, 0x80, 3);
		if (const auto ui = walk.array(asset.ui, 1, 7))
		{
			walk.asset(ASSET_TYPE_IMAGE, ui->hudIcon);
			walk.asset(ASSET_TYPE_IMAGE, ui->pickupIcon);
			walk.asset(ASSET_TYPE_IMAGE, ui->dangerIconImg);
			walk.asset(ASSET_TYPE_IMAGE, ui->throwBackIconImg);
			walk.asset(ASSET_TYPE_MATERIAL, ui->dangerIconMat);
			walk.asset(ASSET_TYPE_MATERIAL, ui->throwBackIconMat);
			walk.asset(ASSET_TYPE_IMAGE, ui->dpadIconImg);
			walk.asset(ASSET_TYPE_IMAGE, ui->dpadIconInactiveImg);
			walk.asset(ASSET_TYPE_MATERIAL, ui->dpadIconMat);
			walk.asset(ASSET_TYPE_MATERIAL, ui->dpadIconInactiveMat);
		}
		if (const auto rumbles = walk.array(asset.rumbles, 1, 7))
		{
			walk.asset(ASSET_TYPE_RUMBLE, rumbles->fireRumble);
			walk.asset(ASSET_TYPE_RUMBLE, rumbles->meleeImpactRumble);
			walk.asset(ASSET_TYPE_TRIGGEREFFECT, rumbles->unknown10);
			walk.asset(ASSET_TYPE_TRIGGEREFFECT, rumbles->unknown18);
		}
		walk_bytes(walk, asset.unknown4B8, 0x58, 3);
		if (const auto projectile = walk.array(asset.projectile, 1, 7))
		{
			walk.asset(ASSET_TYPE_XMODEL, projectile->projectileModel);
			walk.asset(ASSET_TYPE_ATTACHMENT, projectile->unknown20);
			walk.asset(ASSET_TYPE_VFX, projectile->unknown30);
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, projectile->unknown48);
			walk.asset(ASSET_TYPE_VFX, projectile->unknown58);
			walk.asset(ASSET_TYPE_VFX, projectile->unknown60);
			walk.asset(ASSET_TYPE_VFX, projectile->unknown68);
			walk.asset(ASSET_TYPE_VFX, projectile->unknown70);
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, projectile->unknown80);
			walk.asset(ASSET_TYPE_VFX, projectile->unknownA0);
			walk.asset(ASSET_TYPE_VFX, projectile->unknownA8);
			walk.asset(ASSET_TYPE_VFX, projectile->unknownB0);
			walk.asset(ASSET_TYPE_VFX, projectile->unknownB8);
			walk.asset(ASSET_TYPE_VFX, projectile->unknownC8);
		}
		if (const auto charged = walk.array(asset.charged, 1, 7))
		{
			walk.asset(ASSET_TYPE_VFX, charged->chargeMeterEffect);
			walk.asset(ASSET_TYPE_RUMBLE, charged->chargeRumble);
			walk.asset(ASSET_TYPE_CURVE, charged->unknownB0);
			walk.asset(ASSET_TYPE_CURVE, charged->unknownC0);
		}
		walk_bytes(walk, asset.unknown4D0, 0x20, 3);
		walk_bytes(walk, asset.unknown4D8, 0x14, 3);
		walk_bytes(walk, asset.unknown4E0, 0x10, 3);
		walk_bytes(walk, asset.unknown4E8, 0x20, 3);
		walk_bytes(walk, asset.unknown4F0, 0x20, 3);
		walk_bytes(walk, asset.unknown4F8, 0x20, 3);
		walk_bytes(walk, asset.unknown500, 0x20, 3);
		walk_bytes(walk, asset.unknown508, 0x8, 3);
		walk_bytes(walk, asset.unknown510, 0x4, 3);
		walk_bytes(walk, asset.unknown518, 0xC, 3);
		if (const auto reference = walk.array(asset.unknown520, 1, 7))
		{
			if (const auto arrays = walk.array(reference->arrays, 1, 7))
			{
				walk.array(arrays->unknown8, arrays->count, 3);
				walk.array(arrays->unknown10, arrays->count, 3);
			}
		}
		walk_bytes(walk, asset.unknown528, 0x1C, 3);
		walk_bytes(walk, asset.unknown530, 0x8, 3);
		walk_bytes(walk, asset.unknown538, 0xA0, 3);
		walk_bytes(walk, asset.unknown540, 0x10, 3);
		walk_bytes(walk, asset.unknown548, 0xC, 3);
		if (const auto graphs = walk.array(asset.unknown550, 1, 7))
		{
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, graphs->unknown68);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, graphs->unknownA0);
		}
		if (const auto graphs = walk.array(asset.unknown558, 1, 7))
		{
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, graphs->unknown70);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, graphs->unknown78);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, graphs->unknown108);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, graphs->unknown110);
		}
		walk_bytes(walk, asset.unknown560, 0x3B0, 3);
		walk_bytes(walk, asset.unknown568, 0x70, 3);
		walk_bytes(walk, asset.unknown570, 0x14C, 3);
		walk_bytes(walk, asset.unknown578, 0x20, 3);
		walk_bytes(walk, asset.unknown580, 0x18, 3);
		if (const auto entries = walk.array(asset.unknown588, 30, 3))
		{
			walk_script_string_entries(walk, entries);
		}
		for (auto& pair : asset.curvePairs)
		{
			if (const auto curves = walk.array(pair, 1, 7))
			{
				walk.asset(ASSET_TYPE_CURVE, curves->unknown0);
				walk.asset(ASSET_TYPE_CURVE, curves->unknown8);
			}
		}
		for (auto& block : asset.unknown5F0)
		{
			walk_counted_arrays(walk, block.unknown8);
			walk_counted_arrays(walk, block.unknown38);
		}
		if (const auto entries = walk.array(asset.unknown790, 30, 7))
		{
			for (auto i = 0; i < 30; i++)
			{
				walk_rumble_entry(walk, entries[i]);
			}
		}
		if (const auto slots = walk.array(asset.unknown798, 17, 7))
		{
			walk_attachment_slots(walk, slots);
		}
		walk_bytes(walk, asset.unknown7A0, 0x14, 3);
		walk_bytes(walk, asset.unknown7B0, 0x14, 3);
		walk_bytes(walk, asset.unknown7B8, 0x14, 3);
		walk_bytes(walk, asset.unknown7C0, 0xE4, 3);
		walk_bytes(walk, asset.unknown7C8, 0xE4, 3);
		walk_bytes(walk, asset.unknown7D0, 0xB4, 3);
		walk_bytes(walk, asset.unknown7D8, 0x1, 0);
		walk_bytes(walk, asset.unknown7E0, 0x1, 0);
		walk.string(asset.szAltModeName);
		walk.string(asset.szAltModeInactiveName);
		walk.string(asset.szLUIWeaponInfoWidgetName);
		walk.string(asset.szLUIWeaponInfoWidgetTag);
		walk.asset(ASSET_TYPE_IMAGE, asset.altModeIcon);
		walk_bytes(walk, asset.unknown980, 0x28, 3);
		walk_bytes(walk, asset.unknown988, 0x20, 3);
		walk_bytes(walk, asset.unknown998, 0x10 * asset.numUnknown998, 3);
		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.unknownA20);
	}

	template class walked_asset<weapon_attachment, WeaponAttachment, ASSET_TYPE_ATTACHMENT>;

	template <typename Walk>
	void vfx_package::walk(Walk walk, WeaponVFXPackage& asset)
	{
		if (const auto defs = walk.array(asset.vfx, 1, 7))
		{
			for (auto& effect : defs->effects)
			{
				walk_vfx(walk, effect);
			}
			if (const auto reactive = walk.array(defs->reactive, 1, 7))
			{
				for (auto& package : reactive->packages)
				{
					walk.asset(ASSET_TYPE_REACTIVEVFXPACKAGE, package);
				}
				for (auto& package : reactive->unknown80)
				{
					walk.asset(ASSET_TYPE_REACTIVEVFXPACKAGE, package);
				}
			}
			for (auto& effect : defs->unknownC0)
			{
				walk_vfx(walk, effect);
			}
			walk.asset(ASSET_TYPE_VFX_PACKAGE, defs->unknown180);
		}
	}

	template class walked_asset<vfx_package, WeaponVFXPackage, ASSET_TYPE_VFX_PACKAGE>;

	void weapon::read(zone_reader& reader, WeaponCompleteDef* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_weapon(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void weapon::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_weapon(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void weapon::dump(WeaponCompleteDef* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("weapon\\"s + asset_file_name(xhash_name(asset->name)) + ".weaponb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_weapon(dump_walk{dump}, *asset);
		dump.close();
	}

	WeaponCompleteDef* weapon::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("weapon\\"s + asset_file_name(name) + ".weaponb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing weapon \"%s\"...", name.data());

		auto* asset = read.read_single<WeaponCompleteDef>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_weapon(parse_script_walk{{read, mem}, this->script_strings_}, *asset);
		read.close();
		return asset;
	}

	void weapon::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<WeaponCompleteDef>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void weapon::prepare(zone_buffer* buf, zone_memory*)
	{
		if (!this->referenced())
		{
			walk_weapon(prepare_walk{buf, this->script_strings_}, *this->asset_);
		}
	}

	void weapon::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_weapon(depend_walk{zone}, *this->asset_);
		}
	}

	std::string weapon::name()
	{
		return this->name_;
	}

	std::int32_t weapon::type()
	{
		return ASSET_TYPE_WEAPON;
	}
}
