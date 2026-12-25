#include <std_include.hpp>
#include "weapon.hpp"

namespace zonetool::sat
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
		void walk_curve_set(Walk& walk, WeaponAttachmentCurves& curves)
		{
			for (auto& curve : curves.curves)
			{
				walk.asset(ASSET_TYPE_CURVE, curve);
			}
		}

		template <typename Walk>
		void walk_overlay_visual(Walk& walk, WeaponAttachmentOverlayVisual& visual)
		{
			for (auto& material : visual.materials)
			{
				walk.asset(ASSET_TYPE_MATERIAL, material);
			}
			for (auto& image : visual.images)
			{
				walk.asset(ASSET_TYPE_IMAGE, image);
			}
			for (auto& bundle : visual.postFx)
			{
				walk.asset(ASSET_TYPE_PBGPOSTFXBUNDLENVT, bundle);
			}
			walk.string(visual.unknown68);
		}

		template <typename Walk>
		void walk_notify_list(Walk& walk, WeaponNotifyList& list)
		{
			walk.asset(ASSET_TYPE_RUMBLE, list.rumble);
			for (auto& notify : list.notifies)
			{
				walk.script_string(notify.name);
			}
		}

		template <typename Walk>
		void walk_curves(Walk& walk, WeaponAttachmentCurves*& field)
		{
			if (const auto curves = walk.array(field, 1, 7))
			{
				walk_curve_set(walk, *curves);
			}
		}

		template <typename Walk>
		void walk_attachment_lists(Walk& walk, WeaponAttachmentAttachmentLists*& field)
		{
			const auto lists = walk.array(field, 1, 7);
			if (!lists)
			{
				return;
			}

			walk_shared_asset_array(walk, ASSET_TYPE_ATTACHMENT, lists->attachments, lists->count);
			if (const auto entries = walk.shared_array(lists->entries, lists->count, 7))
			{
				for (auto i = 0u; i < lists->count; i++)
				{
					walk.array(entries[i].values, entries[i].count, 7);
				}
			}
		}

		template <typename Walk>
		void walk_time_lists(Walk& walk, WeaponAttachmentTimeLists& lists)
		{
			walk.shared_array(lists.unknown0, lists.unknown0Count, 3);
			walk.shared_array(lists.unknown8, lists.unknown8Count, 3);
			walk.shared_array(lists.unknown10, lists.unknown8Count, 3);
		}

		template <typename Walk>
		void walk_image_list(Walk& walk, GfxImageList*& field)
		{
			if (const auto list = walk.array(field, 1, 7))
			{
				walk_shared_asset_array(walk, ASSET_TYPE_IMAGE, list->images, list->numImages);
			}
		}

		template <typename Walk>
		void walk_tunables_list(Walk& walk, WeaponDefTunablesList& list)
		{
			if (const auto tunables = walk.shared_array(list.tunables, list.count, 7))
			{
				for (auto i = 0u; i < list.count; i++)
				{
					walk.asset(ASSET_TYPE_WEAPONTUNABLES, tunables[i]);
				}
			}
			if (const auto entries = walk.shared_array(list.entries, list.count, 7))
			{
				for (auto i = 0u; i < list.count; i++)
				{
					walk.array(entries[i].data, entries[i].count, 7);
				}
			}
		}

		template <typename Walk>
		void walk_weapon_def(Walk& walk, WeaponDef& def)
		{
			walk.string(def.unknown70);
			walk.asset(ASSET_TYPE_XMODEL, def.unknown448);
			for (auto& reference : def.unknown418)
			{
				walk.asset(ASSET_TYPE_XMODEL, reference);
			}
			for (auto& reference : def.unknown3C8)
			{
				walk.asset(ASSET_TYPE_XMODEL, reference);
			}
			walk.asset(ASSET_TYPE_XMODEL, def.unknown3C0);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def.unknown350);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def.unknown360);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def.unknown358);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def.unknown338);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def.unknown348);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def.unknown340);
			walk.asset(ASSET_TYPE_XANIMPARTS, def.unknown3A0);
			walk.asset(ASSET_TYPE_XANIMPARTS, def.unknown3B0);
			walk.asset(ASSET_TYPE_XANIMPARTS, def.unknown3A8);
			walk.asset(ASSET_TYPE_XANIMPARTS, def.unknown398);
			walk.string(def.unknown78);
			walk.string(def.unknown68);
			walk_shared_script_strings(walk, def.unknownA0, 16);
			walk_shared_script_strings(walk, def.unknownA8, 16);
			walk_shared_bytes(walk, def.unknown128, 0x80, 7);
			if (const auto entries = walk.shared_array(def.unknown130, 16, 7))
			{
				for (auto i = 0u; i < 16; i++)
				{
					walk_vfx(walk, entries[i]);
				}
			}
			walk_shared_bytes(walk, def.unknown138, 0x80, 7);
			walk.asset(ASSET_TYPE_IMAGE, def.unknownC0);
			walk.asset(ASSET_TYPE_MATERIAL, def.unknown110);
			walk.asset(ASSET_TYPE_VFX_PACKAGE, def.unknown120);
			walk.asset(ASSET_TYPE_SFX_PACKAGE, def.unknown378);
			walk.asset(ASSET_TYPE_SCRIPTABLEVARIANT, def.unknown300);
			for (auto& reference : def.unknownC8)
			{
				walk.asset(ASSET_TYPE_MATERIAL, reference);
			}
			walk.asset(ASSET_TYPE_XMODEL, def.unknown3E8);
			for (auto& reference : def.unknownE0)
			{
				walk.asset(ASSET_TYPE_IMAGE, reference);
			}
			for (auto& reference : def.unknown100)
			{
				walk.asset(ASSET_TYPE_MATERIAL, reference);
			}
			walk.asset(ASSET_TYPE_CALLOUTMARKERPING, def.unknown1910);
			walk_overlay_visual(walk, def.unknown610);
			walk.asset(ASSET_TYPE_ATTACHMENT, def.unknown460);
			for (auto& reference : def.unknown4F8)
			{
				walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
			}
			walk.asset(ASSET_TYPE_XANIMPARTS, def.unknownBF0);
			walk.asset(ASSET_TYPE_XMODEL, def.unknown3E0);
			for (auto& entry : def.unknown140)
			{
				walk_vfx(walk, entry);
			}
			walk_shared_bytes(walk, def.unknown90, 0x100, 3);
			walk_shared_bytes(walk, def.unknown98, 0x100, 3);
			for (auto& entry : def.unknown168)
			{
				walk_vfx(walk, entry);
			}
			for (auto& reference : def.unknown328)
			{
				walk.asset(ASSET_TYPE_WEAPONACCURACY, reference);
			}
			walk.string(def.unknown80);
			walk_keyed_curve(walk, def.unknownC38);
			for (auto& reference : def.unknown2D0)
			{
				walk.asset(ASSET_TYPE_RUMBLE, reference);
			}
			walk.asset(ASSET_TYPE_TRIGGEREFFECT, def.unknown320);
			walk.asset(ASSET_TYPE_TRIGGEREFFECT, def.unknown318);
			for (auto& reference : def.unknown468)
			{
				walk.asset(ASSET_TYPE_TRACER, reference);
			}
			for (auto& reference : def.unknown260)
			{
				walk.asset(ASSET_TYPE_LASER, reference);
			}
			walk.asset(ASSET_TYPE_LASER, def.unknown250);
			walk.asset(ASSET_TYPE_LASER, def.unknown240);
			walk.asset(ASSET_TYPE_LASER, def.unknown258);
			walk.asset(ASSET_TYPE_LASER, def.unknown248);
			walk_vfx(walk, def.unknown1A0);
			walk.asset(ASSET_TYPE_RUMBLE, def.unknown2F8);
			walk.asset(ASSET_TYPE_GESTURE, def.unknown220);
			walk.asset(ASSET_TYPE_GESTURE, def.unknown230);
			walk.asset(ASSET_TYPE_GESTURE, def.unknown228);
			walk.asset(ASSET_TYPE_GESTURE, def.unknown238);
			walk.asset(ASSET_TYPE_GESTURE, def.unknown218);
			walk_vfx(walk, def.unknown1A8);
			for (auto& reference : def.unknown2E8)
			{
				walk.asset(ASSET_TYPE_RUMBLE, reference);
			}
			walk.asset(ASSET_TYPE_XMODEL, def.unknown3B8);
			for (auto& reference : def.unknown1C0)
			{
				walk.asset(ASSET_TYPE_GESTURE, reference);
			}
			for (auto& reference : def.unknown1E0)
			{
				walk.asset(ASSET_TYPE_GESTURE, reference);
			}
			for (auto& reference : def.unknown1D0)
			{
				walk.asset(ASSET_TYPE_GESTURE, reference);
			}
			for (auto& entry : def.unknown1B0)
			{
				walk_vfx(walk, entry);
			}
			walk.asset(ASSET_TYPE_RUMBLE, def.unknown2C8);
			walk.asset(ASSET_TYPE_DEPLOYABLEWEAPONCONFIG, def.unknown88);
			if (const auto entries = walk.array(def.unknown60, def.numUnknown60, 7))
			{
				for (auto i = 0u; i < def.numUnknown60; i++)
				{
					if (const auto items = walk.array(entries[i].lists, entries[i].numLists, 7))
					{
						for (auto j = 0u; j < entries[i].numLists; j++)
						{
							walk.array(items[j].data, items[j].count * 5, 3);
						}
					}
					for (auto& reference : entries[i].packages)
					{
						walk.asset(ASSET_TYPE_ANIM_PACKAGE, reference);
					}
				}
			}
			for (auto& reference : def.unknown488)
			{
				walk.asset(ASSET_TYPE_ANIM_PACKAGE, reference);
			}
			for (auto& reference : def.unknown4A0)
			{
				walk.asset(ASSET_TYPE_ANIM_PACKAGE, reference);
			}
			for (auto& reference : def.unknown4B8)
			{
				walk.asset(ASSET_TYPE_ANIM_PACKAGE, reference);
			}
			for (auto& reference : def.unknown4D0)
			{
				walk.asset(ASSET_TYPE_ANIM_PACKAGE, reference);
			}
			for (auto& reference : def.unknown4E8)
			{
				walk.asset(ASSET_TYPE_ANIM_PACKAGE, reference);
			}
			if (const auto entries = walk.array(def.unknownB0, def.numUnknownB0, 7))
			{
				for (auto i = 0u; i < def.numUnknownB0; i++)
				{
					if (const auto items = walk.shared_array(entries[i].lists, entries[i].numLists, 7))
					{
						for (auto j = 0u; j < entries[i].numLists; j++)
						{
							walk.array(items[j].data, items[j].count * 5, 3);
						}
					}
					for (auto& reference : entries[i].packages)
					{
						walk.asset(ASSET_TYPE_SFX_PACKAGE, reference);
					}
				}
			}
			if (const auto entries = walk.array(def.unknown118, def.numUnknown118, 7))
			{
				for (auto i = 0u; i < def.numUnknown118; i++)
				{
					if (const auto items = walk.shared_array(entries[i].lists, entries[i].numLists, 7))
					{
						for (auto j = 0u; j < entries[i].numLists; j++)
						{
							walk.array(items[j].data, items[j].count * 5, 3);
						}
					}
					for (auto& reference : entries[i].packages)
					{
						walk.asset(ASSET_TYPE_VFX_PACKAGE, reference);
					}
				}
			}
			walk_notify_list(walk, def.unknown690);
			walk_notify_list(walk, def.unknown11F0);
			walk_shared_bytes(walk, def.unknown368, 0x14, 3);
			walk_shared_bytes(walk, def.unknown370, 0x14, 3);
			walk.asset(ASSET_TYPE_WEAPON, def.unknown478);
			walk.asset(ASSET_TYPE_GRAPPLEWEAPONTUNABLES, def.unknown270);
			for (auto& entry : def.unknown278)
			{
				walk_vfx(walk, entry);
			}
			for (auto& reference : def.unknown288)
			{
				walk.asset(ASSET_TYPE_GESTURE, reference);
			}
			for (auto& reference : def.unknown2A0)
			{
				walk.asset(ASSET_TYPE_RUMBLE, reference);
			}
			walk.asset(ASSET_TYPE_REACTIVESTAGESET, def.unknown2C0);
			walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, def.unknown308);
			walk.asset(ASSET_TYPE_SHOCKWAVE, def.unknown310);
			walk.array(def.unknownB8, def.numUnknownB8 * 6, 7);
			for (auto& reference : def.unknown380)
			{
				walk.asset(ASSET_TYPE_WORLDMODELATTACHMENT, reference);
			}
			walk.asset(ASSET_TYPE_VOLUMETRICSMOKESETTINGS, def.unknown390);
			walk.asset(ASSET_TYPE_GESTURE, def.unknown1700);
			walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, def.unknownC30);
			walk_tunables_list(walk, def.unknown1B18);
			walk.asset(ASSET_TYPE_WEAPONTUNABLES, def.unknown1B30);
		}

		template <typename Walk>
		void walk_weapon(Walk walk, WeaponCompleteDef& asset)
		{
			walk.string(asset.szInternalName);
			if (const auto def = walk.shared_array(asset.weapDef, 1, 7))
			{
				walk_weapon_def(walk, *def);
			}
			walk.asset(ASSET_TYPE_WEAPON, asset.unknown28);
			walk.string(asset.szDisplayName);
			walk_shared_bytes(walk, asset.unknown50, 0x100, 7);
			walk_shared_bytes(walk, asset.unknown58, 0x100, 7);
			walk_shared_asset_array(walk, ASSET_TYPE_GESTURE, asset.gestures.gestures, asset.gestures.numGestures);
			for (auto& entry : asset.attachmentSlots)
			{
				walk_shared_asset_array(walk, ASSET_TYPE_ATTACHMENT, entry.attachments, entry.numAttachments);
			}
			for (auto& entry : asset.curveSets)
			{
				if (const auto entries = walk.array(entry.sets, entry.numSets, 7))
				{
					for (auto i = 0u; i < entry.numSets; i++)
					{
						for (auto& reference : entries[i].curves)
						{
							walk.asset(ASSET_TYPE_CURVE, reference);
						}
					}
				}
			}
			for (auto& entry : asset.unknown2A8)
			{
				walk.array(entry.data, entry.count, 7);
			}
			for (auto& reference : asset.unknown3A0)
			{
				walk.asset(ASSET_TYPE_ATTACHMENT, reference);
			}
			walk_shared_asset_array(walk, ASSET_TYPE_WEAPONBLUEPRINT, asset.blueprints.blueprints, asset.blueprints.numBlueprints);
			walk_shared_script_strings(walk, asset.notetrackSoundMapKeys, asset.numNotetrackSoundMappings);
			walk_shared_script_strings(walk, asset.notetrackSoundMapValues, asset.numNotetrackSoundMappings);
			if (const auto entries = walk.array(asset.notetrackOverrides, asset.numNotetrackOverrides, 7))
			{
				for (auto i = 0u; i < asset.numNotetrackOverrides; i++)
				{
					walk.script_string(entries[i].unknown4);
					walk.script_strings(entries[i].keys, entries[i].numEntries);
					walk.script_strings(entries[i].values, entries[i].numEntries);
				}
			}
			if (const auto entries = walk.array(asset.unknown468, asset.numUnknown468, 7))
			{
				for (auto i = 0u; i < asset.numUnknown468; i++)
				{
					walk.script_strings(entries[i].keys, entries[i].numEntries);
					walk.script_strings(entries[i].values, entries[i].numEntries);
				}
			}
			walk.array(asset.unknown478, asset.numUnknown478, 7);
			walk.asset(ASSET_TYPE_MATERIAL, asset.killIconMat);
			walk.asset(ASSET_TYPE_MATERIAL, asset.dpadIconMat);
			walk.asset(ASSET_TYPE_MATERIAL, asset.dpadIconInactiveMat);
			for (auto& reference : asset.unknown4A8)
			{
				walk.asset(ASSET_TYPE_IMAGE, reference);
			}
			walk.string(asset.unknown4F0);
			for (auto& entry : asset.unknown500)
			{
				walk.string(entry);
			}
			walk_image_list(walk, asset.images);
		}
	}

	template <typename Walk>
	void weapon_attachment::walk(Walk walk, WeaponAttachment& asset)
	{
		walk_curves(walk, asset.curves);
		walk.string(asset.szDisplayName);
		walk.script_string(asset.internalName);
		walk.script_string(asset.overrideCategoryName);
		if (const auto modifiers = walk.array(asset.modifiers, 1, 7))
		{
			walk_bytes(walk, modifiers->unknown0, 0x20, 3);
			walk_bytes(walk, modifiers->unknown8, 0x48, 3);
			walk_bytes(walk, modifiers->unknown10, 0x10, 3);
			walk_bytes(walk, modifiers->unknown18, 0x10, 3);
			walk_bytes(walk, modifiers->unknown20, 0x10, 3);
			walk_bytes(walk, modifiers->unknown28, 0x10, 3);
			walk_bytes(walk, modifiers->unknown30, 0x28, 3);
			walk_bytes(walk, modifiers->unknown38, 0x28, 3);
			walk_bytes(walk, modifiers->unknown40, 0x10, 3);
			walk_bytes(walk, modifiers->unknown48, 0x3C, 3);
			walk_bytes(walk, modifiers->unknown50, 0x3C, 3);
			walk_bytes(walk, modifiers->unknown58, 0x3C, 3);
			walk_bytes(walk, modifiers->unknown60, 0x3C, 3);
			walk_bytes(walk, modifiers->unknown68, 0x8, 3);
			walk_bytes(walk, modifiers->unknown70, 0xC, 3);
			walk_bytes(walk, modifiers->unknown78, 0xC, 3);
			walk_bytes(walk, modifiers->unknown80, 0x10, 3);
			walk_bytes(walk, modifiers->unknown88, 0xC, 3);
			walk_bytes(walk, modifiers->unknown90, 0x14, 3);
			walk_bytes(walk, modifiers->unknown98, 0x14, 3);
			walk_bytes(walk, modifiers->unknownA0, 0x20, 3);
			walk_bytes(walk, modifiers->unknownA8, 0x54, 3);
			walk_bytes(walk, modifiers->unknownB0, 0x54, 3);
			walk_bytes(walk, modifiers->unknownB8, 0x7C, 3);
			walk_bytes(walk, modifiers->unknownC0, 0x18, 3);
			walk_bytes(walk, modifiers->unknownC8, 0xC, 3);
			walk_bytes(walk, modifiers->unknownD0, 0x8, 3);
			walk_bytes(walk, modifiers->unknownD8, 0x8, 3);
			walk_bytes(walk, modifiers->unknownE0, 0x8, 3);
			walk_bytes(walk, modifiers->unknownE8, 0x8, 3);
			walk_bytes(walk, modifiers->unknownF0, 0x8, 3);
			walk_bytes(walk, modifiers->unknownF8, 0x8, 3);
			walk_bytes(walk, modifiers->unknown100, 0x8, 3);
			walk_bytes(walk, modifiers->unknown108, 0x8, 3);
			walk_bytes(walk, modifiers->unknown110, 0x8, 3);
			walk_bytes(walk, modifiers->unknown118, 0x8, 3);
			walk_bytes(walk, modifiers->unknown120, 0x8, 3);
			walk_bytes(walk, modifiers->unknown128, 0x8, 3);
			walk_bytes(walk, modifiers->unknown130, 0x8, 3);
			walk_bytes(walk, modifiers->unknown138, 0x8, 3);
			walk_bytes(walk, modifiers->unknown140, 0x8, 3);
			walk_bytes(walk, modifiers->unknown148, 0x8, 3);
		}
		walk_shared_asset_array(walk, ASSET_TYPE_ATTACHMENTBLUEPRINT, asset.blueprints.blueprints, asset.blueprints.numBlueprints);
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
		walk.asset(ASSET_TYPE_SOUNDBANKPACKAGE, asset.soundBankPackage);
		for (auto& reference : asset.soundBankTransients)
		{
			walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, reference);
		}
		walk_shared_script_strings(walk, asset.hideTags, asset.numHideTags);
		walk_shared_script_strings(walk, asset.hideTagsNonViewModel, asset.numHideTagsNonViewModel);
		walk_shared_script_strings(walk, asset.showTags, asset.numShowTags);
		walk.inline_script_strings(asset.unknown298, 20);
		if (const auto entries = walk.shared_array(asset.stringPairs, 20, 7))
		{
			for (auto i = 0u; i < 20; i++)
			{
				for (auto& entry : entries[i].unknown0)
				{
					walk.string(entry);
				}
			}
		}
		walk.shared_array(asset.unknown2F0, asset.numUnknown2F0, 7);
		walk.shared_array(asset.unknown2F8, asset.numUnknown2F8, 7);
		walk.shared_array(asset.unknown300, asset.numUnknown300, 7);
		walk.script_string(asset.attachPoint);
		walk.inline_script_strings(asset.unknownB4C, 2);
		if (const auto entries = walk.array(asset.attachmentPairs, asset.numAttachmentPairs, 7))
		{
			for (auto i = 0u; i < asset.numAttachmentPairs; i++)
			{
				for (auto& reference : entries[i].unknown8)
				{
					walk.asset(ASSET_TYPE_ATTACHMENT, reference);
				}
			}
		}
		for (auto& reference : asset.models)
		{
			walk.asset(ASSET_TYPE_XMODEL, reference);
		}
		walk_shared_asset_array(walk, ASSET_TYPE_RETICLE, asset.reticles, asset.numReticles);
		walk_shared_asset_array(walk, ASSET_TYPE_RETICLE, asset.altReticles, asset.numAltReticles);
		walk_bytes(walk, asset.unknown318, 0xC, 3);
		walk_bytes(walk, asset.unknown320, 0x1, 0);
		walk_bytes(walk, asset.unknown328, 0x1, 0);
		walk_bytes(walk, asset.unknown330, 0x10, 7);
		if (const auto impact = walk.array(asset.impact, 1, 7))
		{
			walk.asset(ASSET_TYPE_IMPACTFXTABLE, impact->impactFxTable);
		}
		walk_bytes(walk, asset.unknown340, 0x4, 3);
		walk_bytes(walk, asset.unknown348, 0x1, 0);
		walk_bytes(walk, asset.unknown350, 0x2, 0);
		walk_bytes(walk, asset.unknown358, 0x10, 3);
		walk_attachment_lists(walk, asset.attachmentLists);
		for (auto& reference : asset.attachments)
		{
			walk.asset(ASSET_TYPE_ATTACHMENT, reference);
		}
		if (const auto tracer = walk.array(asset.tracer, 1, 7))
		{
			walk.asset(ASSET_TYPE_TRACER, tracer->tracer);
		}
		walk_bytes(walk, asset.unknown368, 0xC, 3);
		walk_bytes(walk, asset.unknown370, 0x1, 0);
		walk_bytes(walk, asset.unknown378, 0x138, 3);
		walk_bytes(walk, asset.unknown380, 0x1, 0);
		walk_bytes(walk, asset.unknown388, 0x1, 0);
		walk_bytes(walk, asset.unknown390, 0x44, 3);
		walk_bytes(walk, asset.unknown398, 0x10, 3);
		walk_bytes(walk, asset.unknown3A0, 0x10, 7);
		if (const auto general = walk.array(asset.general, 1, 7))
		{
			for (auto& reference : general->materials)
			{
				walk.asset(ASSET_TYPE_MATERIAL, reference);
			}
			walk.string(general->szLUICrosshairWidget);
			walk_image_list(walk, general->images);
		}
		walk_bytes(walk, asset.unknown3B0, 0x20, 3);
		walk_bytes(walk, asset.unknown3B8, 0x6, 0);
		if (const auto reticle = walk.array(asset.reticle, 1, 7))
		{
			for (auto& reference : reticle->materials)
			{
				walk.asset(ASSET_TYPE_MATERIAL, reference);
			}
			walk.string(reticle->unknown18);
			walk_image_list(walk, reticle->images);
			for (auto& reference : reticle->curves)
			{
				walk.asset(ASSET_TYPE_CURVE, reference);
			}
		}
		if (const auto lasers = walk.array(asset.lasers, 1, 7))
		{
			for (auto& reference : lasers->lasers)
			{
				walk.asset(ASSET_TYPE_LASER, reference);
			}
		}
		walk_bytes(walk, asset.unknown3C8, 0x34, 3);
		walk_bytes(walk, asset.unknown3D0, 0x2, 0);
		walk_bytes(walk, asset.unknown3E0, 0x20, 3);
		walk_bytes(walk, asset.unknown3E8, 0x24, 3);
		if (const auto material = walk.array(asset.material, 1, 7))
		{
			walk.asset(ASSET_TYPE_MATERIAL, material->material);
		}
		if (const auto weapon = walk.array(asset.weapon, 1, 7))
		{
			walk.asset(ASSET_TYPE_WEAPON, weapon->weapon);
		}
		walk_shared_bytes(walk, asset.unknown400, 0x34, 3);
		walk_bytes(walk, asset.unknown408, 0x4D0, 3);
		walk_shared_bytes(walk, asset.unknown410, 0x16C, 3);
		walk_bytes(walk, asset.unknown418, 0x6, 0);
		for (auto& reference : asset.accuracies)
		{
			walk.asset(ASSET_TYPE_WEAPONACCURACY, reference);
		}
		walk_bytes(walk, asset.unknown430, 0x7C, 3);
		walk_bytes(walk, asset.unknown438, 0x18, 3);
		walk_bytes(walk, asset.unknown440, 0xA8, 3);
		walk_bytes(walk, asset.unknown448, 0x34, 3);
		walk_bytes(walk, asset.unknown450, 0xA0, 3);
		walk_bytes(walk, asset.unknown458, 0x14, 3);
		walk_bytes(walk, asset.unknown460, 0x10, 3);
		walk_bytes(walk, asset.unknown468, 0x34, 3);
		walk_bytes(walk, asset.unknown470, 0xA0, 3);
		walk_bytes(walk, asset.unknown478, 0x14, 3);
		walk_bytes(walk, asset.unknown480, 0x10, 3);
		walk_bytes(walk, asset.unknown488, 0x40, 3);
		walk_bytes(walk, asset.unknown490, 0x40, 3);
		walk_bytes(walk, asset.unknown498, 0x11C, 3);
		walk_bytes(walk, asset.unknown4A0, 0x20, 3);
		walk_bytes(walk, asset.unknown4A8, 0xC, 3);
		walk_bytes(walk, asset.unknown4B0, 0x8, 3);
		walk_bytes(walk, asset.unknown4B8, 0x4, 3);
		walk_bytes(walk, asset.unknown4C0, 0x4, 3);
		if (const auto curves4C8 = walk.array(asset.curves4C8, 1, 7))
		{
			for (auto& reference : curves4C8->curves)
			{
				walk.asset(ASSET_TYPE_CURVE, reference);
			}
		}
		if (const auto curves4D0 = walk.array(asset.curves4D0, 1, 7))
		{
			for (auto& reference : curves4D0->curves)
			{
				walk.asset(ASSET_TYPE_CURVE, reference);
			}
		}
		walk_bytes(walk, asset.unknown4E0, 0x1, 0);
		walk_bytes(walk, asset.unknown4E8, 0x18, 3);
		walk_bytes(walk, asset.unknown4F0, 0x18, 3);
		if (const auto names = walk.array(asset.names, 1, 3))
		{
			for (auto& entry : names->unknown0)
			{
				walk.script_string(entry.name);
			}
			for (auto& entry : names->unknown4C0)
			{
				walk.script_string(entry.name);
			}
			for (auto& entry : names->unknown980)
			{
				walk.script_string(entry.name);
			}
		}
		walk_bytes(walk, asset.unknown500, 0x94, 3);
		walk_bytes(walk, asset.unknown508, 0x20, 3);
		walk_bytes(walk, asset.unknown510, 0x20, 3);
		walk_bytes(walk, asset.unknown518, 0x1C, 3);
		walk_bytes(walk, asset.unknown520, 0x1C, 3);
		walk_bytes(walk, asset.unknown528, 0x228, 3);
		walk_bytes(walk, asset.unknown530, 0x20, 3);
		walk_bytes(walk, asset.unknown538, 0x28, 3);
		walk_bytes(walk, asset.unknown540, 0x1DC, 3);
		walk_bytes(walk, asset.unknown548, 0xC, 3);
		if (const auto overlay = walk.array(asset.overlay, 1, 7))
		{
			walk_overlay_visual(walk, overlay->visual);
			walk.asset(ASSET_TYPE_ATTACHMENT, overlay->attachment);
			for (auto& reference : overlay->curves)
			{
				walk.asset(ASSET_TYPE_CURVE, reference);
			}
		}
		if (const auto attachmentRef = walk.array(asset.attachmentRef, 1, 7))
		{
			walk.asset(ASSET_TYPE_ATTACHMENT, attachmentRef->attachment);
		}
		walk_bytes(walk, asset.unknown560, 0xBC, 3);
		if (const auto visuals = walk.array(asset.visuals, 1, 7))
		{
			for (auto& reference : visuals->unknown0)
			{
				walk.asset(ASSET_TYPE_IMAGE, reference);
			}
			for (auto& reference : visuals->unknown20)
			{
				walk.asset(ASSET_TYPE_MATERIAL, reference);
			}
			for (auto& reference : visuals->unknown38)
			{
				walk.asset(ASSET_TYPE_IMAGE, reference);
			}
			for (auto& reference : visuals->unknown48)
			{
				walk.asset(ASSET_TYPE_MATERIAL, reference);
			}
		}
		if (const auto feedback = walk.array(asset.feedback, 1, 7))
		{
			for (auto& reference : feedback->unknown0)
			{
				walk.asset(ASSET_TYPE_RUMBLE, reference);
			}
			for (auto& reference : feedback->unknown10)
			{
				walk.asset(ASSET_TYPE_TRIGGEREFFECT, reference);
			}
		}
		walk_bytes(walk, asset.unknown578, 0xD4, 3);
		if (const auto effects = walk.array(asset.effects, 1, 7))
		{
			walk.asset(ASSET_TYPE_XMODEL, effects->unknown38);
			walk.asset(ASSET_TYPE_ATTACHMENT, effects->unknown40);
			walk_vfx(walk, effects->unknown48);
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, effects->unknown50);
			for (auto& entry : effects->unknown58)
			{
				walk_vfx(walk, entry);
			}
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, effects->unknown30);
			for (auto& entry : effects->unknown80)
			{
				walk_vfx(walk, entry);
			}
			walk_vfx(walk, effects->unknown78);
		}
		if (const auto fireFeedback = walk.array(asset.fireFeedback, 1, 7))
		{
			walk_vfx(walk, fireFeedback->unknown70);
			walk.asset(ASSET_TYPE_RUMBLE, fireFeedback->unknown78);
			for (auto& reference : fireFeedback->unknown80)
			{
				walk.asset(ASSET_TYPE_CURVE, reference);
			}
			for (auto& entry : fireFeedback->unknownE8)
			{
				walk_vfx(walk, entry);
			}
		}
		walk_bytes(walk, asset.unknown590, 0x20, 3);
		walk_bytes(walk, asset.unknown598, 0x14, 3);
		walk_bytes(walk, asset.unknown5A0, 0x1, 0);
		walk_bytes(walk, asset.unknown5A8, 0x14, 3);
		walk_bytes(walk, asset.unknown5B8, 0xC, 3);
		walk_bytes(walk, asset.unknown5B0, 0x8, 3);
		walk_bytes(walk, asset.unknown5C0, 0x34, 3);
		walk_bytes(walk, asset.unknown5C8, 0x34, 3);
		walk_bytes(walk, asset.unknown5D0, 0x34, 3);
		walk_bytes(walk, asset.unknown5D8, 0x34, 3);
		walk_bytes(walk, asset.unknown5E0, 0x8, 3);
		walk_bytes(walk, asset.unknown5E8, 0x10, 3);
		walk_bytes(walk, asset.unknown5F0, 0x4, 3);
		walk_bytes(walk, asset.unknown5F8, 0x4, 3);
		walk_bytes(walk, asset.unknown600, 0x1, 0);
		walk_bytes(walk, asset.unknown608, 0x1, 0);
		walk_bytes(walk, asset.unknown610, 0x38, 3);
		walk_bytes(walk, asset.unknown618, 0xC, 3);
		if (const auto tunables = walk.array(asset.tunables, 1, 7))
		{
			if (const auto table = walk.array(tunables->table, 1, 7))
			{
				walk.array(table->unknown0, table->numUnknown0, 3);
			}
		}
		walk_bytes(walk, asset.unknown628, 0x4C, 3);
		walk_bytes(walk, asset.unknown630, 0xC, 3);
		walk_bytes(walk, asset.unknown638, 0xA0, 3);
		walk_bytes(walk, asset.unknown640, 0x10, 3);
		walk_bytes(walk, asset.unknown648, 0xC, 3);
		if (const auto rumbleGraphs = walk.array(asset.rumbleGraphs, 1, 7))
		{
			for (auto& reference : rumbleGraphs->unknown0)
			{
				walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
			}
		}
		if (const auto rumbleGraphs2 = walk.array(asset.rumbleGraphs2, 1, 7))
		{
			for (auto& reference : rumbleGraphs2->unknown0)
			{
				walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
			}
			for (auto& reference : rumbleGraphs2->unknown98)
			{
				walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
			}
		}
		walk_bytes(walk, asset.unknown660, 0x5F4, 3);
		walk_bytes(walk, asset.unknown668, 0x24, 3);
		walk_bytes(walk, asset.unknown670, 0x70, 3);
		walk_bytes(walk, asset.unknown678, 0x46C, 3);
		walk_bytes(walk, asset.unknown680, 0x28, 3);
		walk_bytes(walk, asset.unknown688, 0x18, 3);
		walk_bytes(walk, asset.unknown690, 0x8, 3);
		walk_bytes(walk, asset.unknown698, 0xF0, 3);
		walk_bytes(walk, asset.unknown6A0, 0xF0, 3);
		walk_bytes(walk, asset.unknown6A8, 0x330, 3);
		walk_bytes(walk, asset.unknown6B0, 0xC8, 3);
		walk_bytes(walk, asset.unknown6B8, 0xD8, 3);
		walk_bytes(walk, asset.unknown6C0, 0xD8, 3);
		walk_bytes(walk, asset.unknown6C8, 0x210, 3);
		walk_bytes(walk, asset.unknown6D0, 0x2C, 3);
		walk_bytes(walk, asset.unknown6D8, 0x120, 3);
		walk_bytes(walk, asset.unknown6E0, 0x140, 3);
		walk_bytes(walk, asset.unknown6E8, 0x20, 3);
		if (const auto entries = walk.shared_array(asset.notifies, 38, 3))
		{
			for (auto i = 0u; i < 38; i++)
			{
				walk.script_string(entries[i].name);
			}
		}
		walk_curves(walk, asset.unknown6F8);
		walk_curves(walk, asset.unknown700);
		walk_curves(walk, asset.unknown708);
		walk_curves(walk, asset.unknown710);
		walk_curves(walk, asset.unknown718);
		walk_curves(walk, asset.unknown720);
		walk_curves(walk, asset.unknown728);
		walk_curves(walk, asset.unknown758);
		walk_curves(walk, asset.unknown760);
		walk_curves(walk, asset.unknown768);
		walk_curves(walk, asset.unknown770);
		walk_curves(walk, asset.unknown778);
		walk_curves(walk, asset.unknown730);
		walk_curves(walk, asset.unknown738);
		walk_curves(walk, asset.unknown740);
		walk_curves(walk, asset.unknown748);
		walk_curves(walk, asset.unknown750);
		for (auto& entry : asset.unknown788)
		{
			walk_time_lists(walk, entry);
		}
		for (auto& entry : asset.unknown810)
		{
			walk_time_lists(walk, entry);
		}
		for (auto& entry : asset.unknown898)
		{
			walk_time_lists(walk, entry);
		}
		for (auto& entry : asset.unknown920)
		{
			walk_time_lists(walk, entry);
		}
		if (const auto entries = walk.shared_array(asset.rumbleEntries, 38, 7))
		{
			for (auto i = 0u; i < 38; i++)
			{
				walk.inline_script_strings(entries[i].unknown10, 2);
				walk.asset(ASSET_TYPE_RUMBLE_GRAPH, entries[i].graph);
				walk.asset(ASSET_TYPE_CURVE, entries[i].curve);
			}
		}
		if (const auto attachmentList = walk.array(asset.attachmentList, 1, 7))
		{
			for (auto& reference : attachmentList->attachments)
			{
				walk.asset(ASSET_TYPE_ATTACHMENT, reference);
			}
		}
		walk_bytes(walk, asset.unknown9B0, 0x14, 3);
		walk_bytes(walk, asset.unknown9B8, 0x14, 3);
		walk_bytes(walk, asset.unknown9C0, 0x14, 3);
		walk_bytes(walk, asset.unknown9C8, 0x24, 3);
		walk_bytes(walk, asset.unknown9D0, 0x150, 3);
		walk_bytes(walk, asset.unknown9D8, 0xB4, 3);
		walk_bytes(walk, asset.unknown9E0, 0xC8, 3);
		walk_bytes(walk, asset.unknown9E8, 0xB0, 3);
		walk_bytes(walk, asset.unknown9F0, 0x1, 0);
		walk_bytes(walk, asset.unknown9F8, 0x1, 0);
		walk_bytes(walk, asset.unknownA00, 0x10, 3);
		walk_bytes(walk, asset.unknownA08, 0x18, 3);
		walk.asset(ASSET_TYPE_WEAPONWEARABLE, asset.wearable);
		for (auto& entry : asset.unknownA18)
		{
			walk.string(entry);
		}
		for (auto& reference : asset.unknownA38)
		{
			walk.asset(ASSET_TYPE_IMAGE, reference);
		}
		walk_bytes(walk, asset.unknownA48, 0x28, 3);
		walk_bytes(walk, asset.unknownA50, 0x20, 3);
		walk.shared_array(asset.unknownA58, asset.numUnknownA58 * 4, 3);
		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.scriptBundle);
		walk.asset(ASSET_TYPE_WORLDMODELATTACHMENT, asset.worldModelAttachment);
		walk_bytes(walk, asset.unknownD60, 0x188, 3);
		walk_bytes(walk, asset.unknownD68, 0x434, 3);
		walk_bytes(walk, asset.unknownDC8, 0x8, 3);
		walk.array(asset.unknownDD8, asset.numUnknownDD8, 7);
		walk_bytes(walk, asset.unknownDF0, 0x80, 3);
		walk_bytes(walk, asset.unknownDF8, 0x1, 0);
		walk_bytes(walk, asset.unknownE00, 0x1, 0);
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
				for (auto& package : reactive->unknown88)
				{
					walk.asset(ASSET_TYPE_REACTIVEVFXPACKAGE, package);
				}
			}
			for (auto& effect : defs->unknown128)
			{
				walk_vfx(walk, effect);
			}
			walk.asset(ASSET_TYPE_VFX_PACKAGE, defs->unknown1E8);
			for (auto& entry : defs->unknown1F0)
			{
				walk_vfx(walk, entry.effect);
			}
			walk.asset(ASSET_TYPE_IMPACTFXTABLE, defs->impactFxTable);
			walk.asset(ASSET_TYPE_DEATHEFFECT, defs->deathEffect);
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
		walk_weapon(content_walk{}, *dest);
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
