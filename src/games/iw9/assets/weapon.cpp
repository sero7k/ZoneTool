#include <std_include.hpp>
#include "weapon.hpp"

namespace zonetool::iw9
{
	namespace
	{
		constexpr std::array vfx_package_effects
		{
			&WeaponVFXPackageDefs::viewFlashEffect, &WeaponVFXPackageDefs::worldFlashEffect, &WeaponVFXPackageDefs::viewFlashADSEffect,
			&WeaponVFXPackageDefs::viewFlashFirstEffect, &WeaponVFXPackageDefs::worldFlashFirstEffect,
			&WeaponVFXPackageDefs::viewFlashFirstADSEffect, &WeaponVFXPackageDefs::viewFlashOverchargeEffect,
			&WeaponVFXPackageDefs::viewFlashOverchargeADSEffect, &WeaponVFXPackageDefs::worldFlashOverchargeEffect,
			&WeaponVFXPackageDefs::viewShellEjectEffect, &WeaponVFXPackageDefs::worldShellEjectEffect,
			&WeaponVFXPackageDefs::viewLastShotEjectEffect, &WeaponVFXPackageDefs::worldLastShotEjectEffect,
			&WeaponVFXPackageDefs::viewMagEjectEffect, &WeaponVFXPackageDefs::viewMuzzleSmokeEffect,
			&WeaponVFXPackageDefs::worldMuzzleSmokeEffect, &WeaponVFXPackageDefs::viewBarrelSmokeEffect,
			&WeaponVFXPackageDefs::worldBarrelSmokeEffect, &WeaponVFXPackageDefs::viewEjectionPortSmokeEffect,
			&WeaponVFXPackageDefs::worldEjectionPortSmokeEffect, &WeaponVFXPackageDefs::viewDlcEffect0,
			&WeaponVFXPackageDefs::worldDlcEffect0, &WeaponVFXPackageDefs::viewDlcEffect1, &WeaponVFXPackageDefs::worldDlcEffect1,
			&WeaponVFXPackageDefs::viewDlcEffect2, &WeaponVFXPackageDefs::worldDlcEffect2, &WeaponVFXPackageDefs::viewDlcEffect3,
			&WeaponVFXPackageDefs::worldDlcEffect3,
		};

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
			for (auto i = 0; i < 15; i++)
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
			for (auto i = 0; i < 19; i++)
			{
				walk.script_string(entries[i].name);
			}
		}

		template <typename Walk>
		void walk_int_array_block(Walk& walk, WeaponDefIntArrayBlock& block)
		{
			if (const auto arrays = walk.array(block.unknown20, 1, 7))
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
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownB0);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownB8);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownC0);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownC8);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownD0);
			walk.asset(ASSET_TYPE_ANIM_PACKAGE, def->unknownD8);
			walk.asset(ASSET_TYPE_XANIMPARTS, def->unknownE0);
			walk.asset(ASSET_TYPE_XANIMPARTS, def->unknownE8);
			walk.asset(ASSET_TYPE_XANIMPARTS, def->unknownF0);
			walk.asset(ASSET_TYPE_XANIMPARTS, def->unknownF8);
			walk.string(def->unknown2A0);
			walk.string(def->unknown2A8);
			walk.script_strings(def->unknown2B0, 16);
			walk.script_strings(def->unknown2B8, 16);
			walk.array(def->unknown2C0, 16, 3);
			walk_asset_array(walk, ASSET_TYPE_VFX, def->unknown2C8, 16);
			walk.array(def->unknown2D0, 16, 3);
			walk.asset(ASSET_TYPE_IMAGE, def->unknown308);
			walk.asset(ASSET_TYPE_VFX_PACKAGE, def->vfxPackage);
			walk.asset(ASSET_TYPE_SFX_PACKAGE, def->sfxPackage);
			walk.asset(ASSET_TYPE_SCRIPTABLEVARIANT, def->unknown398);
			walk.asset(ASSET_TYPE_MATERIAL, def->unknown3A8);
			walk.asset(ASSET_TYPE_MATERIAL, def->unknown3B0);
			walk.asset(ASSET_TYPE_MATERIAL, def->unknown3B8);
			walk.asset(ASSET_TYPE_XMODEL, def->unknown4E0);
			walk.asset(ASSET_TYPE_XMODEL, def->unknown4E8);
			walk.asset(ASSET_TYPE_IMAGE, def->unknown4F0);
			walk.asset(ASSET_TYPE_IMAGE, def->unknown4F8);
			walk.asset(ASSET_TYPE_IMAGE, def->unknown500);
			walk.asset(ASSET_TYPE_IMAGE, def->unknown508);
			walk.asset(ASSET_TYPE_MATERIAL, def->unknown510);
			walk.asset(ASSET_TYPE_MATERIAL, def->unknown518);
			walk.string(def->unknown558);

			for (auto& material : def->overlay.materials)
			{
				walk.asset(ASSET_TYPE_MATERIAL, material);
			}
			for (auto& image : def->overlay.images)
			{
				walk.asset(ASSET_TYPE_IMAGE, image);
			}
			walk.string(def->overlay.unknown58);

			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, def->unknown8F8.graphs.unknown18);
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, def->unknown8F8.graphs.unknown50);
			walk.asset(ASSET_TYPE_XANIMPARTS, def->unknownAA0.anim);
			for (auto& pair : def->unknownAC8)
			{
				walk.asset(ASSET_TYPE_RUMBLE_GRAPH, pair.unknown70);
				walk.asset(ASSET_TYPE_RUMBLE_GRAPH, pair.unknown78);
			}

			walk.asset(ASSET_TYPE_XMODEL, def->unknown1828);
			walk.asset(ASSET_TYPE_VFX, def->unknown1838);
			walk.asset(ASSET_TYPE_VFX, def->unknown1840);
			walk.asset(ASSET_TYPE_VFX, def->unknown1848);
			walk.asset(ASSET_TYPE_VFX, def->unknown1850);
			walk.asset(ASSET_TYPE_VFX, def->unknown1858);
			walk.array(def->unknown18A8, 0x40, 3);
			walk.array(def->unknown18B0, 0x40, 3);
			walk.asset(ASSET_TYPE_VFX, def->unknown18B8);
			walk.asset(ASSET_TYPE_VFX, def->unknown18C0);
			walk.asset(ASSET_TYPE_VFX, def->unknown18C8);
			walk.asset(ASSET_TYPE_VFX, def->unknown18D0);
			walk.asset(ASSET_TYPE_VFX, def->unknown18D8);
			walk.asset(ASSET_TYPE_VFX, def->unknown18F8);

			for (auto& pair : def->unknown1E80)
			{
				walk.asset(ASSET_TYPE_CURVE, pair.unknown0);
				walk.asset(ASSET_TYPE_CURVE, pair.unknown8);
			}
			for (auto& block : def->unknown2100)
			{
				walk_counted_arrays(walk, block.unknown8);
				walk_counted_arrays(walk, block.unknown38);
			}

			if (const auto entries = walk.array(def->unknown22A0, 0x13, 7))
			{
				for (auto i = 0; i < 0x13; i++)
				{
					walk_rumble_entry(walk, entries[i]);
				}
			}
			if (const auto entries = walk.array(def->unknown22B0, def->numUnknown22B0, 7))
			{
				for (auto i = 0; i < def->numUnknown22B0; i++)
				{
					if (const auto entry = walk.array(entries[i], 1, 7))
					{
						walk_rumble_entry(walk, *entry);
					}
				}
			}

			walk.asset(ASSET_TYPE_WEAPONACCURACY, def->accuracy);
			walk.string(def->unknown2338);
			walk.string(def->unknown2340);
			walk.string(def->unknown2378);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown24A0);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown24A8);
			walk.asset(ASSET_TYPE_TRIGGEREFFECT, def->unknown24B0);
			walk.asset(ASSET_TYPE_TRIGGEREFFECT, def->unknown24B8);
			walk.asset(ASSET_TYPE_TRACER, def->unknown24D8);
			walk.asset(ASSET_TYPE_TRACER, def->unknown24E0);
			walk.asset(ASSET_TYPE_LASER, def->unknown24E8);
			walk.asset(ASSET_TYPE_LASER, def->unknown24F0);
			walk.asset(ASSET_TYPE_LASER, def->unknown24F8);
			walk.asset(ASSET_TYPE_LASER, def->unknown2500);
			walk.asset(ASSET_TYPE_VFX, def->unknown2530);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown2538);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2620);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2628);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2630);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2638);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2640);
			walk.asset(ASSET_TYPE_VFX, def->unknown2648);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown2660);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown2678);
			walk.asset(ASSET_TYPE_XMODEL, def->unknown2740);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2828);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2830);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2840);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2848);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2860);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2868);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2878);
			walk.asset(ASSET_TYPE_GESTURE, def->unknown2880);
			walk.asset(ASSET_TYPE_VFX, def->unknown2890);
			walk.asset(ASSET_TYPE_VFX, def->unknown28C8);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown2928);
			walk.asset(ASSET_TYPE_XMODEL, def->unknown2938);
			walk.asset(ASSET_TYPE_VFX, def->unknown29C0);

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
			for (auto& pair : def->unknown29E8)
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

			walk.asset(ASSET_TYPE_RUMBLE, def->unknown2B40.rumble);
			walk_script_string_entries(walk, def->unknown2B40.entries);
			walk.asset(ASSET_TYPE_RUMBLE, def->unknown2DC0.rumble);
			walk_script_string_entries(walk, def->unknown2DC0.entries);
			walk_script_string_entries(walk, def->unknown30C4);
			walk_script_string_entries(walk, def->unknown32D8);
			walk_int_array_block(walk, def->unknown34F0);
			walk_int_array_block(walk, def->unknown3520);
			for (auto& data : def->unknown3560)
			{
				walk.array(data, 1, 3);
			}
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
			walk_attachment_slots(walk, asset.unknown240);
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
			walk_script_string_maps(walk, asset.unknown378, asset.numUnknown378, false);
			walk.array(asset.unknown388, asset.numUnknown388, 7);
			walk.asset(ASSET_TYPE_MATERIAL, asset.killIconMat);
			walk.asset(ASSET_TYPE_MATERIAL, asset.dpadIconMat);
			walk.asset(ASSET_TYPE_MATERIAL, asset.dpadIconInactiveMat);
			walk.asset(ASSET_TYPE_IMAGE, asset.killIconImg);
			walk.asset(ASSET_TYPE_IMAGE, asset.dpadIconImg);
			walk.asset(ASSET_TYPE_IMAGE, asset.dpadIconInactiveImg);
			walk.string(asset.unknown488);
			walk.string(asset.unknown490);
			walk.string(asset.unknown4A0);
			walk.string(asset.unknown4A8);
			walk.string(asset.unknown4B0);
			if (const auto list = walk.array(asset.unknown4B8, 1, 7))
			{
				walk_asset_array(walk, ASSET_TYPE_IMAGE, list->images, list->numImages);
			}
		}
	}

	void weapon_attachment::read(zone_reader& reader, WeaponAttachment* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		read_walk walk{reader};
		reader.read_string(asset->szInternalName);
		reader.read_string(asset->szDisplayName);
		reader.read_script_string(asset->internalName);
		reader.read_script_string(asset->overrideCategoryName);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->fallbackWorldModel);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->fallbackViewModel);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->worldModelVariations, asset->numModelVariations);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->viewModelVariations, asset->numModelVariations);
		reader.read_script_string(asset->attachPoint);
		reader.read_script_string_array(asset->hideTags, asset->numHideTags);
		reader.read_script_string_array(asset->hideTagsNonViewModel, asset->numHideTagsNonViewModel);
		reader.read_script_string_array(asset->showTags, asset->numShowTags);
		reader.read_asset_array(ASSET_TYPE_RETICLE, asset->reticles, asset->numReticles);
		reader.read_asset_array(ASSET_TYPE_RETICLE, asset->altReticles, asset->numAltReticles);

		reader.read_single(asset->ammogeneral, 3);
		if (const auto ammo_type = reader.read_single(asset->ammotype, 7))
		{
			reader.read_string(ammo_type->szAmmoName);
		}
		reader.read_single(asset->impact, 3);
		reader.read_string(asset->dynamicAttachmentAnimateSeq);
		reader.read_string(asset->dynamicAttachmentIcon);
		if (const auto tracer = reader.read_single(asset->tracer, 7))
		{
			reader.read_asset(ASSET_TYPE_TRACER, tracer->tracerType);
		}
		reader.read_single(asset->penetration, 3);
		reader.read_single(asset->sight, 3);
		reader.read_single(asset->holdBreath, 0);
		reader.read_single(asset->reload, 0);
		reader.read_single(asset->addOns, 0);
		if (const auto general = reader.read_single(asset->general, 7))
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, general->reticleCenter);
			reader.read_asset(ASSET_TYPE_MATERIAL, general->reticleSide);
			reader.read_asset(ASSET_TYPE_MATERIAL, general->reticleOnePiece);
			reader.read_string(general->szLUICrosshairWidget);
		}
		if (const auto laser = reader.read_single(asset->laser, 7))
		{
			reader.read_asset(ASSET_TYPE_LASER, laser->laserTypeViewModel);
			reader.read_asset(ASSET_TYPE_LASER, laser->laserTypeViewModelAlt);
			reader.read_asset(ASSET_TYPE_LASER, laser->laserTypeFriendly);
			reader.read_asset(ASSET_TYPE_LASER, laser->laserTypeEnemy);
		}
		reader.read_single(asset->post, 3);
		reader.read_single(asset->aimAssist, 3);
		reader.read_single(asset->targetAssist, 3);
		reader.read_single(asset->ammunition, 3);
		reader.read_single(asset->damage, 3);
		reader.read_single(asset->melee, 3);
		reader.read_single(asset->idleSettings, 3);
		reader.read_single(asset->adsSettings, 3);
		reader.read_single(asset->adsSettingsMain, 3);
		reader.read_single(asset->adsGunBobSettings, 3);
		reader.read_single(asset->adsGunBobSettingsMain, 3);
		reader.read_single(asset->adsReloadSettings, 0);
		reader.read_single(asset->scopeDriftSettings, 3);
		reader.read_single(asset->scopeDriftSettingsMain, 3);
		if (const auto scales = reader.read_single(asset->adsStanceScales, 7))
		{
			walk_pattern_scales(walk, scales->crouchedWeaponOffsetPatternScales);
			walk_pattern_scales(walk, scales->proneWeaponOffsetPatternScales);
		}
		reader.read_single(asset->hipSpread, 3);
		reader.read_single(asset->slideSpread, 3);
		reader.read_single(asset->gunKick, 3);
		reader.read_single(asset->gunTilt, 3);
		reader.read_single(asset->kickScaling, 3);
		reader.read_single(asset->viewKick, 3);
		if (const auto overlay = reader.read_single(asset->adsOverlay, 7))
		{
			walk_overlay(walk, overlay->overlay);
			reader.read_asset(ASSET_TYPE_ATTACHMENT, overlay->hybridScopeAttachment);
		}
		reader.read_single(asset->outline, 3);
		if (const auto ui = reader.read_single(asset->ui, 7))
		{
			reader.read_asset(ASSET_TYPE_IMAGE, ui->hudIcon);
			reader.read_asset(ASSET_TYPE_IMAGE, ui->pickupIcon);
			reader.read_asset(ASSET_TYPE_IMAGE, ui->dangerIconImg);
			reader.read_asset(ASSET_TYPE_IMAGE, ui->throwBackIconImg);
			reader.read_asset(ASSET_TYPE_MATERIAL, ui->dangerIconMat);
			reader.read_asset(ASSET_TYPE_MATERIAL, ui->throwBackIconMat);
			reader.read_asset(ASSET_TYPE_IMAGE, ui->dpadIconImg);
			reader.read_asset(ASSET_TYPE_IMAGE, ui->dpadIconInactiveImg);
			reader.read_asset(ASSET_TYPE_MATERIAL, ui->dpadIconMat);
			reader.read_asset(ASSET_TYPE_MATERIAL, ui->dpadIconInactiveMat);
		}
		if (const auto rumbles = reader.read_single(asset->rumbles, 7))
		{
			reader.read_asset(ASSET_TYPE_RUMBLE, rumbles->fireRumble);
			reader.read_asset(ASSET_TYPE_RUMBLE, rumbles->meleeImpactRumble);
		}
		if (const auto projectile = reader.read_single(asset->projectile, 7))
		{
			reader.read_asset(ASSET_TYPE_XMODEL, projectile->projectileModel);
			walk_vfx(walk, projectile->projExplosionEffect);
			walk_sound(walk, projectile->projExplosionSound);
			walk_vfx(walk, projectile->projDudEffect);
			walk_vfx(walk, projectile->projTimeoutEffect);
			walk_sound(walk, projectile->projDudSound);
			walk_sound(walk, projectile->projTimeoutSound);
			walk_vfx(walk, projectile->vmProjBodyEffect);
			walk_vfx(walk, projectile->projBodyEffect);
			walk_vfx(walk, projectile->projTrailEffect);
			walk_vfx(walk, projectile->projBeaconEffect);
			walk_vfx(walk, projectile->projIgnitionEffect);
			walk_sound(walk, projectile->projIgnitionSound);
		}
		if (const auto charged = reader.read_single(asset->charged, 7))
		{
			walk_vfx(walk, charged->chargeMeterEffect);
			walk_sound(walk, charged->chargeUpSound);
			walk_sound(walk, charged->chargeDownSound);
			walk_sound(walk, charged->chargeDownToUpSound);
			walk_sound(walk, charged->chargeUpToDownSound);
			walk_sound(walk, charged->chargeMaxSound);
			walk_sound(walk, charged->chargeUpSoundPlayer);
			walk_sound(walk, charged->chargeDownSoundPlayer);
			walk_sound(walk, charged->chargeDownToUpSoundPlayer);
			walk_sound(walk, charged->chargeUpToDownSoundPlayer);
			walk_sound(walk, charged->chargeMaxSoundPlayer);
			reader.read_asset(ASSET_TYPE_RUMBLE, charged->chargeRumble);
		}
		reader.read_single(asset->adsAltSwitch, 3);
		reader.read_single(asset->regeneration, 3);
		reader.read_single(asset->heat, 3);
		reader.read_single(asset->movement, 3);
		reader.read_single(asset->movementScale, 3);
		reader.read_single(asset->movementScaleMain, 3);
		reader.read_single(asset->burst, 3);
		reader.read_single(asset->hitmarker, 3);
		reader.read_single(asset->adsMovement, 3);
		if (const auto ballistic_info = reader.read_single(asset->ballisticInfo, 7))
		{
			walk_ballistic_info(walk, *ballistic_info);
		}
		if (const auto sway = reader.read_single(asset->swaySettings, 7))
		{
			reader.read_asset(ASSET_TYPE_RUMBLE_GRAPH, sway->adv.torsoGoalViewSpeedToMaxDeadzone_graph);
			reader.read_asset(ASSET_TYPE_RUMBLE_GRAPH, sway->adv.gunGoalViewSpeedToOffset_graph);
		}
		if (const auto scales = reader.read_single(asset->weaponOffsetPatternScaleInfo, 7))
		{
			walk_pattern_scales(walk, *scales);
		}
		reader.read_array(asset->locationDamage, 3, 22);
		reader.read_string(asset->szAltModeName);
		reader.read_string(asset->szAltModeInactiveName);
		reader.read_string(asset->szLUIWeaponInfoWidgetName);
		reader.read_string(asset->szLUIWeaponInfoWidgetTag);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->altModeIcon);
		reader.read_single(asset->dlcOverrides, 3);
		reader.read_single(asset->dlcScalars, 3);
		reader.pop_stream();
	}

	void weapon_attachment::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		dest->szInternalName = buf->write_str(this->name());
		write_string(buf, dest->szDisplayName);
		write_asset(zone, ASSET_TYPE_XMODEL, dest->fallbackWorldModel);
		write_asset(zone, ASSET_TYPE_XMODEL, dest->fallbackViewModel);
		write_asset_array(zone, buf, ASSET_TYPE_XMODEL, dest->worldModelVariations, data->numModelVariations);
		write_asset_array(zone, buf, ASSET_TYPE_XMODEL, dest->viewModelVariations, data->numModelVariations);
		write_shared_array(buf, dest->hideTags, data->numHideTags, 3);
		write_shared_array(buf, dest->hideTagsNonViewModel, data->numHideTagsNonViewModel, 3);
		write_shared_array(buf, dest->showTags, data->numShowTags, 3);
		write_asset_array(zone, buf, ASSET_TYPE_RETICLE, dest->reticles, data->numReticles);
		write_asset_array(zone, buf, ASSET_TYPE_RETICLE, dest->altReticles, data->numAltReticles);

		write_shared_array(buf, dest->ammogeneral, 1, 3);
		if (const auto ammo_type = write_shared_array(buf, dest->ammotype, 1, 7))
		{
			write_string(buf, ammo_type->szAmmoName);
		}
		write_shared_array(buf, dest->impact, 1, 3);
		write_string(buf, dest->dynamicAttachmentAnimateSeq);
		write_string(buf, dest->dynamicAttachmentIcon);
		if (const auto tracer = write_shared_array(buf, dest->tracer, 1, 7))
		{
			write_asset(zone, ASSET_TYPE_TRACER, tracer->tracerType);
		}
		write_shared_array(buf, dest->penetration, 1, 3);
		write_shared_array(buf, dest->sight, 1, 3);
		write_shared_array(buf, dest->holdBreath, 1, 0);
		write_shared_array(buf, dest->reload, 1, 0);
		write_shared_array(buf, dest->addOns, 1, 0);
		if (const auto general = write_shared_array(buf, dest->general, 1, 7))
		{
			write_asset(zone, ASSET_TYPE_MATERIAL, general->reticleCenter);
			write_asset(zone, ASSET_TYPE_MATERIAL, general->reticleSide);
			write_asset(zone, ASSET_TYPE_MATERIAL, general->reticleOnePiece);
			write_string(buf, general->szLUICrosshairWidget);
		}
		if (const auto laser = write_shared_array(buf, dest->laser, 1, 7))
		{
			write_asset(zone, ASSET_TYPE_LASER, laser->laserTypeViewModel);
			write_asset(zone, ASSET_TYPE_LASER, laser->laserTypeViewModelAlt);
			write_asset(zone, ASSET_TYPE_LASER, laser->laserTypeFriendly);
			write_asset(zone, ASSET_TYPE_LASER, laser->laserTypeEnemy);
		}
		write_shared_array(buf, dest->post, 1, 3);
		write_shared_array(buf, dest->aimAssist, 1, 3);
		write_shared_array(buf, dest->targetAssist, 1, 3);
		write_shared_array(buf, dest->ammunition, 1, 3);
		write_shared_array(buf, dest->damage, 1, 3);
		write_shared_array(buf, dest->melee, 1, 3);
		write_shared_array(buf, dest->idleSettings, 1, 3);
		write_shared_array(buf, dest->adsSettings, 1, 3);
		write_shared_array(buf, dest->adsSettingsMain, 1, 3);
		write_shared_array(buf, dest->adsGunBobSettings, 1, 3);
		write_shared_array(buf, dest->adsGunBobSettingsMain, 1, 3);
		write_shared_array(buf, dest->adsReloadSettings, 1, 0);
		write_shared_array(buf, dest->scopeDriftSettings, 1, 3);
		write_shared_array(buf, dest->scopeDriftSettingsMain, 1, 3);
		if (const auto scales = write_shared_array(buf, dest->adsStanceScales, 1, 7))
		{
			write_pattern_scales(buf, scales->crouchedWeaponOffsetPatternScales);
			write_pattern_scales(buf, scales->proneWeaponOffsetPatternScales);
		}
		write_shared_array(buf, dest->hipSpread, 1, 3);
		write_shared_array(buf, dest->slideSpread, 1, 3);
		write_shared_array(buf, dest->gunKick, 1, 3);
		write_shared_array(buf, dest->gunTilt, 1, 3);
		write_shared_array(buf, dest->kickScaling, 1, 3);
		write_shared_array(buf, dest->viewKick, 1, 3);
		if (const auto overlay = write_shared_array(buf, dest->adsOverlay, 1, 7))
		{
			write_overlay(zone, buf, overlay->overlay);
			write_asset(zone, ASSET_TYPE_ATTACHMENT, overlay->hybridScopeAttachment);
		}
		write_shared_array(buf, dest->outline, 1, 3);
		if (const auto ui = write_shared_array(buf, dest->ui, 1, 7))
		{
			write_asset(zone, ASSET_TYPE_IMAGE, ui->hudIcon);
			write_asset(zone, ASSET_TYPE_IMAGE, ui->pickupIcon);
			write_asset(zone, ASSET_TYPE_IMAGE, ui->dangerIconImg);
			write_asset(zone, ASSET_TYPE_IMAGE, ui->throwBackIconImg);
			write_asset(zone, ASSET_TYPE_MATERIAL, ui->dangerIconMat);
			write_asset(zone, ASSET_TYPE_MATERIAL, ui->throwBackIconMat);
			write_asset(zone, ASSET_TYPE_IMAGE, ui->dpadIconImg);
			write_asset(zone, ASSET_TYPE_IMAGE, ui->dpadIconInactiveImg);
			write_asset(zone, ASSET_TYPE_MATERIAL, ui->dpadIconMat);
			write_asset(zone, ASSET_TYPE_MATERIAL, ui->dpadIconInactiveMat);
		}
		if (const auto rumbles = write_shared_array(buf, dest->rumbles, 1, 7))
		{
			write_asset(zone, ASSET_TYPE_RUMBLE, rumbles->fireRumble);
			write_asset(zone, ASSET_TYPE_RUMBLE, rumbles->meleeImpactRumble);
		}
		if (const auto projectile = write_shared_array(buf, dest->projectile, 1, 7))
		{
			write_asset(zone, ASSET_TYPE_XMODEL, projectile->projectileModel);
			write_vfx(zone, projectile->projExplosionEffect);
			write_sound(buf, projectile->projExplosionSound);
			write_vfx(zone, projectile->projDudEffect);
			write_vfx(zone, projectile->projTimeoutEffect);
			write_sound(buf, projectile->projDudSound);
			write_sound(buf, projectile->projTimeoutSound);
			write_vfx(zone, projectile->vmProjBodyEffect);
			write_vfx(zone, projectile->projBodyEffect);
			write_vfx(zone, projectile->projTrailEffect);
			write_vfx(zone, projectile->projBeaconEffect);
			write_vfx(zone, projectile->projIgnitionEffect);
			write_sound(buf, projectile->projIgnitionSound);
		}
		if (const auto charged = write_shared_array(buf, dest->charged, 1, 7))
		{
			write_vfx(zone, charged->chargeMeterEffect);
			write_sound(buf, charged->chargeUpSound);
			write_sound(buf, charged->chargeDownSound);
			write_sound(buf, charged->chargeDownToUpSound);
			write_sound(buf, charged->chargeUpToDownSound);
			write_sound(buf, charged->chargeMaxSound);
			write_sound(buf, charged->chargeUpSoundPlayer);
			write_sound(buf, charged->chargeDownSoundPlayer);
			write_sound(buf, charged->chargeDownToUpSoundPlayer);
			write_sound(buf, charged->chargeUpToDownSoundPlayer);
			write_sound(buf, charged->chargeMaxSoundPlayer);
			write_asset(zone, ASSET_TYPE_RUMBLE, charged->chargeRumble);
		}
		write_shared_array(buf, dest->adsAltSwitch, 1, 3);
		write_shared_array(buf, dest->regeneration, 1, 3);
		write_shared_array(buf, dest->heat, 1, 3);
		write_shared_array(buf, dest->movement, 1, 3);
		write_shared_array(buf, dest->movementScale, 1, 3);
		write_shared_array(buf, dest->movementScaleMain, 1, 3);
		write_shared_array(buf, dest->burst, 1, 3);
		write_shared_array(buf, dest->hitmarker, 1, 3);
		write_shared_array(buf, dest->adsMovement, 1, 3);
		if (const auto ballistic_info = write_shared_array(buf, dest->ballisticInfo, 1, 7))
		{
			write_ballistic_info(buf, *ballistic_info);
		}
		if (const auto sway = write_shared_array(buf, dest->swaySettings, 1, 7))
		{
			write_asset(zone, ASSET_TYPE_RUMBLE_GRAPH, sway->adv.torsoGoalViewSpeedToMaxDeadzone_graph);
			write_asset(zone, ASSET_TYPE_RUMBLE_GRAPH, sway->adv.gunGoalViewSpeedToOffset_graph);
		}
		if (const auto scales = write_shared_array(buf, dest->weaponOffsetPatternScaleInfo, 1, 7))
		{
			write_pattern_scales(buf, *scales);
		}
		write_shared_array(buf, dest->locationDamage, 22, 3);
		write_string(buf, dest->szAltModeName);
		write_string(buf, dest->szAltModeInactiveName);
		write_string(buf, dest->szLUIWeaponInfoWidgetName);
		write_string(buf, dest->szLUIWeaponInfoWidgetTag);
		write_asset(zone, ASSET_TYPE_IMAGE, dest->altModeIcon);
		write_shared_array(buf, dest->dlcOverrides, 1, 3);
		write_shared_array(buf, dest->dlcScalars, 1, 3);
		buf->pop_stream();
	}

	void weapon_attachment::dump(WeaponAttachment* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("attachments\\"s + asset->szInternalName + ".attb"))
		{
			return;
		}

		dump.dump_single(asset);
		dump.dump_string(asset->szInternalName);
		dump.dump_string(asset->szDisplayName);
		dump_script_string(dump, asset->internalName);
		dump_script_string(dump, asset->overrideCategoryName);
		dump.dump_asset(asset->fallbackWorldModel);
		dump.dump_asset(asset->fallbackViewModel);
		dump_asset_array(dump, asset->worldModelVariations, asset->numModelVariations);
		dump_asset_array(dump, asset->viewModelVariations, asset->numModelVariations);
		dump_script_string(dump, asset->attachPoint);
		dump_script_strings(dump, asset->hideTags, asset->numHideTags);
		dump_script_strings(dump, asset->hideTagsNonViewModel, asset->numHideTagsNonViewModel);
		dump_script_strings(dump, asset->showTags, asset->numShowTags);
		dump_asset_array(dump, asset->reticles, asset->numReticles);
		dump_asset_array(dump, asset->altReticles, asset->numAltReticles);

		dump.dump_single(asset->ammogeneral);
		dump.dump_single(asset->ammotype);
		if (asset->ammotype)
		{
			dump.dump_string(asset->ammotype->szAmmoName);
		}
		dump.dump_single(asset->impact);
		dump.dump_string(asset->dynamicAttachmentAnimateSeq);
		dump.dump_string(asset->dynamicAttachmentIcon);
		dump.dump_single(asset->tracer);
		if (asset->tracer)
		{
			dump.dump_asset(asset->tracer->tracerType);
		}
		dump.dump_single(asset->penetration);
		dump.dump_single(asset->sight);
		dump.dump_single(asset->holdBreath);
		dump.dump_single(asset->reload);
		dump.dump_single(asset->addOns);
		dump.dump_single(asset->general);
		if (const auto general = asset->general)
		{
			dump.dump_asset(general->reticleCenter);
			dump.dump_asset(general->reticleSide);
			dump.dump_asset(general->reticleOnePiece);
			dump.dump_string(general->szLUICrosshairWidget);
		}
		dump.dump_single(asset->laser);
		if (const auto laser = asset->laser)
		{
			dump.dump_asset(laser->laserTypeViewModel);
			dump.dump_asset(laser->laserTypeViewModelAlt);
			dump.dump_asset(laser->laserTypeFriendly);
			dump.dump_asset(laser->laserTypeEnemy);
		}
		dump.dump_single(asset->post);
		dump.dump_single(asset->aimAssist);
		dump.dump_single(asset->targetAssist);
		dump.dump_single(asset->ammunition);
		dump.dump_single(asset->damage);
		dump.dump_single(asset->melee);
		dump.dump_single(asset->idleSettings);
		dump.dump_single(asset->adsSettings);
		dump.dump_single(asset->adsSettingsMain);
		dump.dump_single(asset->adsGunBobSettings);
		dump.dump_single(asset->adsGunBobSettingsMain);
		dump.dump_single(asset->adsReloadSettings);
		dump.dump_single(asset->scopeDriftSettings);
		dump.dump_single(asset->scopeDriftSettingsMain);
		dump.dump_single(asset->adsStanceScales);
		if (const auto scales = asset->adsStanceScales)
		{
			dump_pattern_scales(dump, scales->crouchedWeaponOffsetPatternScales);
			dump_pattern_scales(dump, scales->proneWeaponOffsetPatternScales);
		}
		dump.dump_single(asset->hipSpread);
		dump.dump_single(asset->slideSpread);
		dump.dump_single(asset->gunKick);
		dump.dump_single(asset->gunTilt);
		dump.dump_single(asset->kickScaling);
		dump.dump_single(asset->viewKick);
		dump.dump_single(asset->adsOverlay);
		if (const auto overlay = asset->adsOverlay)
		{
			dump_overlay(dump, overlay->overlay);
			dump.dump_string(overlay->hybridScopeAttachment ? overlay->hybridScopeAttachment->szInternalName : nullptr);
		}
		dump.dump_single(asset->outline);
		dump.dump_single(asset->ui);
		if (const auto ui = asset->ui)
		{
			dump.dump_asset(ui->hudIcon);
			dump.dump_asset(ui->pickupIcon);
			dump.dump_asset(ui->dangerIconImg);
			dump.dump_asset(ui->throwBackIconImg);
			dump.dump_asset(ui->dangerIconMat);
			dump.dump_asset(ui->throwBackIconMat);
			dump.dump_asset(ui->dpadIconImg);
			dump.dump_asset(ui->dpadIconInactiveImg);
			dump.dump_asset(ui->dpadIconMat);
			dump.dump_asset(ui->dpadIconInactiveMat);
		}
		dump.dump_single(asset->rumbles);
		if (const auto rumbles = asset->rumbles)
		{
			dump.dump_asset(rumbles->fireRumble);
			dump.dump_asset(rumbles->meleeImpactRumble);
		}
		dump.dump_single(asset->projectile);
		if (const auto projectile = asset->projectile)
		{
			dump.dump_asset(projectile->projectileModel);
			dump.dump_asset(projectile->projExplosionEffect.particleSystemDef);
			dump.dump_string(projectile->projExplosionSound.name);
			dump.dump_asset(projectile->projDudEffect.particleSystemDef);
			dump.dump_asset(projectile->projTimeoutEffect.particleSystemDef);
			dump.dump_string(projectile->projDudSound.name);
			dump.dump_string(projectile->projTimeoutSound.name);
			dump.dump_asset(projectile->vmProjBodyEffect.particleSystemDef);
			dump.dump_asset(projectile->projBodyEffect.particleSystemDef);
			dump.dump_asset(projectile->projTrailEffect.particleSystemDef);
			dump.dump_asset(projectile->projBeaconEffect.particleSystemDef);
			dump.dump_asset(projectile->projIgnitionEffect.particleSystemDef);
			dump.dump_string(projectile->projIgnitionSound.name);
		}
		dump.dump_single(asset->charged);
		if (const auto charged = asset->charged)
		{
			dump.dump_asset(charged->chargeMeterEffect.particleSystemDef);
			dump.dump_string(charged->chargeUpSound.name);
			dump.dump_string(charged->chargeDownSound.name);
			dump.dump_string(charged->chargeDownToUpSound.name);
			dump.dump_string(charged->chargeUpToDownSound.name);
			dump.dump_string(charged->chargeMaxSound.name);
			dump.dump_string(charged->chargeUpSoundPlayer.name);
			dump.dump_string(charged->chargeDownSoundPlayer.name);
			dump.dump_string(charged->chargeDownToUpSoundPlayer.name);
			dump.dump_string(charged->chargeUpToDownSoundPlayer.name);
			dump.dump_string(charged->chargeMaxSoundPlayer.name);
			dump.dump_asset(charged->chargeRumble);
		}
		dump.dump_single(asset->adsAltSwitch);
		dump.dump_single(asset->regeneration);
		dump.dump_single(asset->heat);
		dump.dump_single(asset->movement);
		dump.dump_single(asset->movementScale);
		dump.dump_single(asset->movementScaleMain);
		dump.dump_single(asset->burst);
		dump.dump_single(asset->hitmarker);
		dump.dump_single(asset->adsMovement);
		dump.dump_single(asset->ballisticInfo);
		if (asset->ballisticInfo)
		{
			dump_ballistic_info(dump, *asset->ballisticInfo);
		}
		dump.dump_single(asset->swaySettings);
		if (const auto sway = asset->swaySettings)
		{
			dump.dump_asset(sway->adv.torsoGoalViewSpeedToMaxDeadzone_graph);
			dump.dump_asset(sway->adv.gunGoalViewSpeedToOffset_graph);
		}
		dump.dump_single(asset->weaponOffsetPatternScaleInfo);
		if (asset->weaponOffsetPatternScaleInfo)
		{
			dump_pattern_scales(dump, *asset->weaponOffsetPatternScaleInfo);
		}
		dump.dump_array(asset->locationDamage, 22);
		dump.dump_string(asset->szAltModeName);
		dump.dump_string(asset->szAltModeInactiveName);
		dump.dump_string(asset->szLUIWeaponInfoWidgetName);
		dump.dump_string(asset->szLUIWeaponInfoWidgetTag);
		dump.dump_asset(asset->altModeIcon);
		dump.dump_single(asset->dlcOverrides);
		dump.dump_single(asset->dlcScalars);
		dump.close();
	}

	WeaponAttachment* weapon_attachment::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("attachments\\"s + name + ".attb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing attachment \"%s\"...", name.data());

		auto& strings = this->script_strings_;
		auto* asset = read.read_single<WeaponAttachment>();
		asset->szInternalName = read.read_string();
		asset->szDisplayName = read.read_string();
		strings.parse(read, asset->internalName);
		strings.parse(read, asset->overrideCategoryName);
		parse_asset(read, asset->fallbackWorldModel);
		parse_asset(read, asset->fallbackViewModel);
		parse_asset_array(read, asset->worldModelVariations, asset->numModelVariations);
		parse_asset_array(read, asset->viewModelVariations, asset->numModelVariations);
		strings.parse(read, asset->attachPoint);
		strings.parse(read, asset->hideTags, asset->numHideTags);
		strings.parse(read, asset->hideTagsNonViewModel, asset->numHideTagsNonViewModel);
		strings.parse(read, asset->showTags, asset->numShowTags);
		parse_asset_array(read, asset->reticles, asset->numReticles);
		parse_asset_array(read, asset->altReticles, asset->numAltReticles);

		parse_single(read, asset->ammogeneral);
		if (const auto ammo_type = parse_single(read, asset->ammotype))
		{
			ammo_type->szAmmoName = read.read_string();
		}
		parse_single(read, asset->impact);
		asset->dynamicAttachmentAnimateSeq = read.read_string();
		asset->dynamicAttachmentIcon = read.read_string();
		if (const auto tracer = parse_single(read, asset->tracer))
		{
			parse_asset(read, tracer->tracerType);
		}
		parse_single(read, asset->penetration);
		parse_single(read, asset->sight);
		parse_single(read, asset->holdBreath);
		parse_single(read, asset->reload);
		parse_single(read, asset->addOns);
		if (const auto general = parse_single(read, asset->general))
		{
			parse_asset(read, general->reticleCenter);
			parse_asset(read, general->reticleSide);
			parse_asset(read, general->reticleOnePiece);
			general->szLUICrosshairWidget = read.read_string();
		}
		if (const auto laser = parse_single(read, asset->laser))
		{
			parse_asset(read, laser->laserTypeViewModel);
			parse_asset(read, laser->laserTypeViewModelAlt);
			parse_asset(read, laser->laserTypeFriendly);
			parse_asset(read, laser->laserTypeEnemy);
		}
		parse_single(read, asset->post);
		parse_single(read, asset->aimAssist);
		parse_single(read, asset->targetAssist);
		parse_single(read, asset->ammunition);
		parse_single(read, asset->damage);
		parse_single(read, asset->melee);
		parse_single(read, asset->idleSettings);
		parse_single(read, asset->adsSettings);
		parse_single(read, asset->adsSettingsMain);
		parse_single(read, asset->adsGunBobSettings);
		parse_single(read, asset->adsGunBobSettingsMain);
		parse_single(read, asset->adsReloadSettings);
		parse_single(read, asset->scopeDriftSettings);
		parse_single(read, asset->scopeDriftSettingsMain);
		if (const auto scales = parse_single(read, asset->adsStanceScales))
		{
			parse_pattern_scales(read, strings, scales->crouchedWeaponOffsetPatternScales);
			parse_pattern_scales(read, strings, scales->proneWeaponOffsetPatternScales);
		}
		parse_single(read, asset->hipSpread);
		parse_single(read, asset->slideSpread);
		parse_single(read, asset->gunKick);
		parse_single(read, asset->gunTilt);
		parse_single(read, asset->kickScaling);
		parse_single(read, asset->viewKick);
		if (const auto overlay = parse_single(read, asset->adsOverlay))
		{
			parse_overlay(read, overlay->overlay);
			overlay->hybridScopeAttachment = parse_attachment(read, mem);
		}
		parse_single(read, asset->outline);
		if (const auto ui = parse_single(read, asset->ui))
		{
			parse_asset(read, ui->hudIcon);
			parse_asset(read, ui->pickupIcon);
			parse_asset(read, ui->dangerIconImg);
			parse_asset(read, ui->throwBackIconImg);
			parse_asset(read, ui->dangerIconMat);
			parse_asset(read, ui->throwBackIconMat);
			parse_asset(read, ui->dpadIconImg);
			parse_asset(read, ui->dpadIconInactiveImg);
			parse_asset(read, ui->dpadIconMat);
			parse_asset(read, ui->dpadIconInactiveMat);
		}
		if (const auto rumbles = parse_single(read, asset->rumbles))
		{
			parse_asset(read, rumbles->fireRumble);
			parse_asset(read, rumbles->meleeImpactRumble);
		}
		if (const auto projectile = parse_single(read, asset->projectile))
		{
			parse_asset(read, projectile->projectileModel);
			parse_vfx(read, projectile->projExplosionEffect);
			parse_sound(read, projectile->projExplosionSound);
			parse_vfx(read, projectile->projDudEffect);
			parse_vfx(read, projectile->projTimeoutEffect);
			parse_sound(read, projectile->projDudSound);
			parse_sound(read, projectile->projTimeoutSound);
			parse_vfx(read, projectile->vmProjBodyEffect);
			parse_vfx(read, projectile->projBodyEffect);
			parse_vfx(read, projectile->projTrailEffect);
			parse_vfx(read, projectile->projBeaconEffect);
			parse_vfx(read, projectile->projIgnitionEffect);
			parse_sound(read, projectile->projIgnitionSound);
		}
		if (const auto charged = parse_single(read, asset->charged))
		{
			parse_vfx(read, charged->chargeMeterEffect);
			parse_sound(read, charged->chargeUpSound);
			parse_sound(read, charged->chargeDownSound);
			parse_sound(read, charged->chargeDownToUpSound);
			parse_sound(read, charged->chargeUpToDownSound);
			parse_sound(read, charged->chargeMaxSound);
			parse_sound(read, charged->chargeUpSoundPlayer);
			parse_sound(read, charged->chargeDownSoundPlayer);
			parse_sound(read, charged->chargeDownToUpSoundPlayer);
			parse_sound(read, charged->chargeUpToDownSoundPlayer);
			parse_sound(read, charged->chargeMaxSoundPlayer);
			parse_asset(read, charged->chargeRumble);
		}
		parse_single(read, asset->adsAltSwitch);
		parse_single(read, asset->regeneration);
		parse_single(read, asset->heat);
		parse_single(read, asset->movement);
		parse_single(read, asset->movementScale);
		parse_single(read, asset->movementScaleMain);
		parse_single(read, asset->burst);
		parse_single(read, asset->hitmarker);
		parse_single(read, asset->adsMovement);
		if (const auto ballistic_info = parse_single(read, asset->ballisticInfo))
		{
			parse_ballistic_info(read, *ballistic_info);
		}
		if (const auto sway = parse_single(read, asset->swaySettings))
		{
			parse_asset(read, sway->adv.torsoGoalViewSpeedToMaxDeadzone_graph);
			parse_asset(read, sway->adv.gunGoalViewSpeedToOffset_graph);
		}
		if (const auto scales = parse_single(read, asset->weaponOffsetPatternScaleInfo))
		{
			parse_pattern_scales(read, strings, *scales);
		}
		asset->locationDamage = read.read_array<float>();
		asset->szAltModeName = read.read_string();
		asset->szAltModeInactiveName = read.read_string();
		asset->szLUIWeaponInfoWidgetName = read.read_string();
		asset->szLUIWeaponInfoWidgetTag = read.read_string();
		parse_asset(read, asset->altModeIcon);
		parse_single(read, asset->dlcOverrides);
		parse_single(read, asset->dlcScalars);
		read.close();
		return asset;
	}

	void weapon_attachment::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<WeaponAttachment>();
			this->asset_->szInternalName = mem->duplicate_string(name);
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void weapon_attachment::prepare(zone_buffer* buf, zone_memory* mem)
	{
		if (this->referenced())
		{
			return;
		}

		auto& strings = this->script_strings_;
		auto* data = this->asset_;
		strings.prepare(buf, data->internalName);
		strings.prepare(buf, data->overrideCategoryName);
		strings.prepare(buf, data->attachPoint);
		strings.prepare(buf, data->hideTags, data->numHideTags);
		strings.prepare(buf, data->hideTagsNonViewModel, data->numHideTagsNonViewModel);
		strings.prepare(buf, data->showTags, data->numShowTags);

		if (const auto scales = data->adsStanceScales)
		{
			prepare_pattern_scales(buf, strings, scales->crouchedWeaponOffsetPatternScales);
			prepare_pattern_scales(buf, strings, scales->proneWeaponOffsetPatternScales);
		}

		if (data->weaponOffsetPatternScaleInfo)
		{
			prepare_pattern_scales(buf, strings, *data->weaponOffsetPatternScaleInfo);
		}
	}

	void weapon_attachment::load_depending(zone_base* zone)
	{
		if (this->referenced())
		{
			return;
		}

		auto* data = this->asset_;
		add_asset(zone, ASSET_TYPE_XMODEL, data->fallbackWorldModel);
		add_asset(zone, ASSET_TYPE_XMODEL, data->fallbackViewModel);

		for (auto i = 0u; i < data->numModelVariations; i++)
		{
			add_asset(zone, ASSET_TYPE_XMODEL, data->worldModelVariations ? data->worldModelVariations[i] : nullptr);
			add_asset(zone, ASSET_TYPE_XMODEL, data->viewModelVariations ? data->viewModelVariations[i] : nullptr);
		}

		for (auto i = 0u; data->reticles && i < data->numReticles; i++)
		{
			add_asset(zone, ASSET_TYPE_RETICLE, data->reticles[i]);
		}

		for (auto i = 0u; data->altReticles && i < data->numAltReticles; i++)
		{
			add_asset(zone, ASSET_TYPE_RETICLE, data->altReticles[i]);
		}

		if (data->tracer)
		{
			add_asset(zone, ASSET_TYPE_TRACER, data->tracer->tracerType);
		}

		if (const auto general = data->general)
		{
			add_asset(zone, ASSET_TYPE_MATERIAL, general->reticleCenter);
			add_asset(zone, ASSET_TYPE_MATERIAL, general->reticleSide);
			add_asset(zone, ASSET_TYPE_MATERIAL, general->reticleOnePiece);
		}

		if (const auto laser = data->laser)
		{
			add_asset(zone, ASSET_TYPE_LASER, laser->laserTypeViewModel);
			add_asset(zone, ASSET_TYPE_LASER, laser->laserTypeViewModelAlt);
			add_asset(zone, ASSET_TYPE_LASER, laser->laserTypeFriendly);
			add_asset(zone, ASSET_TYPE_LASER, laser->laserTypeEnemy);
		}

		if (const auto overlay = data->adsOverlay)
		{
			add_overlay(zone, overlay->overlay);
			add_asset(zone, ASSET_TYPE_ATTACHMENT, overlay->hybridScopeAttachment);
		}

		if (const auto ui = data->ui)
		{
			add_asset(zone, ASSET_TYPE_IMAGE, ui->hudIcon);
			add_asset(zone, ASSET_TYPE_IMAGE, ui->pickupIcon);
			add_asset(zone, ASSET_TYPE_IMAGE, ui->dangerIconImg);
			add_asset(zone, ASSET_TYPE_IMAGE, ui->throwBackIconImg);
			add_asset(zone, ASSET_TYPE_MATERIAL, ui->dangerIconMat);
			add_asset(zone, ASSET_TYPE_MATERIAL, ui->throwBackIconMat);
			add_asset(zone, ASSET_TYPE_IMAGE, ui->dpadIconImg);
			add_asset(zone, ASSET_TYPE_IMAGE, ui->dpadIconInactiveImg);
			add_asset(zone, ASSET_TYPE_MATERIAL, ui->dpadIconMat);
			add_asset(zone, ASSET_TYPE_MATERIAL, ui->dpadIconInactiveMat);
		}

		if (const auto rumbles = data->rumbles)
		{
			add_asset(zone, ASSET_TYPE_RUMBLE, rumbles->fireRumble);
			add_asset(zone, ASSET_TYPE_RUMBLE, rumbles->meleeImpactRumble);
		}

		if (const auto projectile = data->projectile)
		{
			add_asset(zone, ASSET_TYPE_XMODEL, projectile->projectileModel);
			for (const auto effect : {&projectile->projExplosionEffect, &projectile->projDudEffect, &projectile->projTimeoutEffect,
				&projectile->vmProjBodyEffect, &projectile->projBodyEffect, &projectile->projTrailEffect, &projectile->projBeaconEffect,
				&projectile->projIgnitionEffect})
			{
				add_asset(zone, ASSET_TYPE_VFX, effect->particleSystemDef);
			}
		}

		if (const auto charged = data->charged)
		{
			add_asset(zone, ASSET_TYPE_VFX, charged->chargeMeterEffect.particleSystemDef);
			add_asset(zone, ASSET_TYPE_RUMBLE, charged->chargeRumble);
		}

		if (const auto sway = data->swaySettings)
		{
			add_asset(zone, ASSET_TYPE_RUMBLE_GRAPH, sway->adv.torsoGoalViewSpeedToMaxDeadzone_graph);
			add_asset(zone, ASSET_TYPE_RUMBLE_GRAPH, sway->adv.gunGoalViewSpeedToOffset_graph);
		}

		add_asset(zone, ASSET_TYPE_IMAGE, data->altModeIcon);
	}

	std::string weapon_attachment::name()
	{
		return this->name_;
	}

	std::int32_t weapon_attachment::type()
	{
		return ASSET_TYPE_ATTACHMENT;
	}

	void vfx_package::read(zone_reader& reader, WeaponVFXPackage* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		read_walk walk{reader};
		reader.read_string(asset->name);

		if (const auto defs = reader.read_single(asset->vfx, 7))
		{
			for (const auto effect : vfx_package_effects)
			{
				walk_vfx(walk, defs->*effect);
			}
		}
		reader.pop_stream();
	}

	void vfx_package::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		dest->name = buf->write_str(this->name());

		if (const auto defs = write_shared_array(buf, dest->vfx, 1, 7))
		{
			for (const auto effect : vfx_package_effects)
			{
				write_vfx(zone, defs->*effect);
			}
		}
		buf->pop_stream();
	}

	void vfx_package::dump(WeaponVFXPackage* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("vfxpkg\\"s + asset->name + ".vfxpkgb"))
		{
			return;
		}

		dump.dump_single(asset);
		dump.dump_string(asset->name);
		dump.dump_single(asset->vfx);
		if (asset->vfx)
		{
			for (const auto effect : vfx_package_effects)
			{
				dump.dump_asset((asset->vfx->*effect).particleSystemDef);
			}
		}
		dump.close();
	}

	WeaponVFXPackage* vfx_package::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("vfxpkg\\"s + name + ".vfxpkgb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing vfxpkg \"%s\"...", name.data());

		auto* asset = read.read_single<WeaponVFXPackage>();
		asset->name = read.read_string();
		if (const auto defs = parse_single(read, asset->vfx))
		{
			for (const auto effect : vfx_package_effects)
			{
				parse_vfx(read, defs->*effect);
			}
		}
		read.close();
		return asset;
	}

	void vfx_package::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<WeaponVFXPackage>();
			this->asset_->name = mem->duplicate_string(name);
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void vfx_package::load_depending(zone_base* zone)
	{
		if (this->referenced() || !this->asset_->vfx)
		{
			return;
		}

		for (const auto effect : vfx_package_effects)
		{
			add_asset(zone, ASSET_TYPE_VFX, (this->asset_->vfx->*effect).particleSystemDef);
		}
	}

	std::string vfx_package::name()
	{
		return this->name_;
	}

	std::int32_t vfx_package::type()
	{
		return ASSET_TYPE_VFX_PACKAGE;
	}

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
