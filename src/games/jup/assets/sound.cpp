#include <std_include.hpp>
#include "sound.hpp"
#include "sndasset.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_curve(Walk& walk, SndCurve& curve)
		{
			if (const auto keys = walk.array(curve.keys, curve.keyCount, 7))
			{
				for (auto i = 0u; i < curve.keyCount; i++)
				{
					walk.array(keys[i].values, keys[i].valueCount, 3);
					walk.array(keys[i].data, keys[i].dataSize, 0);
				}
			}
		}

		template <typename Walk>
		void walk_tables(Walk& walk, SndBankTables& tables)
		{
			walk.array(tables.unknown8, tables.unknown8Count, 7);
			walk.array(tables.unknown18, tables.unknown18Count, 7);
			walk.array(tables.unknown28, tables.unknown28Count, 7);
			walk.array(tables.unknown38, tables.unknown38Count, 7);
			walk.array(tables.unknown48, tables.unknown48Count, 7);
			walk.array(tables.unknown58, tables.unknown58Count, 7);
			if (const auto entries = walk.array(tables.unknown68, tables.unknown68Count, 7))
			{
				for (auto i = 0u; i < tables.unknown68Count; i++)
				{
					walk.string(entries[i].name);
				}
			}
			walk.array(tables.unknown78, tables.unknown78Count, 7);
			if (const auto entries = walk.array(tables.unknown88, tables.unknown88Count, 7))
			{
				for (auto i = 0u; i < tables.unknown88Count; i++)
				{
					walk.string(entries[i].name);
				}
			}
			walk.array(tables.unknown98, tables.unknown98Count, 7);
			walk.array(tables.unknownA8, tables.unknownA8Count, 7);
			walk.array(tables.unknownB8, tables.unknownB8Count, 7);
			walk.array(tables.unknownC8, tables.unknownC8Count, 7);
			walk.array(tables.unknownD8, tables.unknownD8Count, 7);
		}

		template <typename Walk>
		void walk_unknown138(Walk& walk, SndBankUnknown138& data)
		{
			if (const auto entries = walk.array(data.entries, data.entryCount, 7))
			{
				for (auto i = 0u; i < data.entryCount; i++)
				{
					walk.array(entries[i].unknown8, entries[i].unknown8Count, 7);
					walk.array(entries[i].unknown10, entries[i].unknown10Count, 7);
					walk.array(entries[i].unknown18, entries[i].unknown18Count, 7);
					walk.array(entries[i].unknown20, entries[i].unknown10Count, 0);
				}
			}
		}

		template <typename Walk>
		void walk_stream_info(Walk& walk, SndBankStreamInfo& info)
		{
			walk.string(info.unknown8);
			if (const auto entries = walk.array(info.entries, info.entryCount, 7))
			{
				for (auto i = 0u; i < info.entryCount; i++)
				{
					auto& entry = entries[i];
					walk.array(entry.unknown8, entry.unknown8Size, 0);
					if (const auto data = walk.array(entry.data, entry.dataCount, 15))
					{
						for (auto j = 0; j < entry.dataCount; j++)
						{
							walk.array(data[j].data, data[j].dataSize, 0);
						}
					}
					walk.array(entry.unknown28, entry.unknown28Size, 0);
				}
			}

			walk_snd_stream_assets(walk, info.assets);

			for (const auto curve : {&SndBankStreamInfo::unknown58, &SndBankStreamInfo::unknown80,
				&SndBankStreamInfo::unknownA0, &SndBankStreamInfo::unknownC8, &SndBankStreamInfo::unknownD8})
			{
				walk_curve(walk, info.*curve);
			}
		}
	}

	template <typename Walk>
	void sound_bank::walk(Walk walk, SndBank& asset)
	{
		if (const auto lists = walk.array(asset.alias, asset.aliasCount, 7))
		{
			for (auto i = 0u; i < asset.aliasCount; i++)
			{
				walk_alias_list(walk, lists[i]);
			}
		}
		walk.array(asset.aliasIndex, asset.aliasCount, 1);
		walk_tables(walk, asset.tables);

		if (const auto entries = walk.array(asset.unknown128, asset.unknown128Count, 7))
		{
			for (auto i = 0u; i < asset.unknown128Count; i++)
			{
				walk_unknown138(walk, entries[i]);
			}
		}

		if (const auto entries = walk.array(asset.unknown138, asset.unknown138Count, 7))
		{
			for (auto i = 0u; i < asset.unknown138Count; i++)
			{
				walk.string(entries[i].unknown8);
				walk.string(entries[i].unknown18);
			}
		}

		walk_asset_array(walk, ASSET_TYPE_SNDASSET, asset.assets, asset.assetCount);
		if (const auto info = walk.array(asset.streamInfo, 1, 7))
		{
			walk_stream_info(walk, *info);
		}
	}

	template <typename Walk>
	void sound_bank_transient::walk(Walk walk, SndBankTransient& asset)
	{
		sound_bank::walk(walk, asset);
	}

	template <typename Walk>
	void snd_modifier::walk(Walk walk, SndModifier& asset)
	{
		walk_curve(walk, asset.curve);
		if (const auto links = walk.array(asset.links, 1, 7))
		{
			walk_asset_array(walk, ASSET_TYPE_SNDMODIFIER, links->modifiers, links->modifierCount);
			for (auto& values : links->values)
			{
				walk.array(values.values, values.valueCount, 3);
			}
		}
	}

	template <typename Walk>
	void reverb_preset::walk(Walk, SndReverbPreset&)
	{
	}

	template <typename Walk>
	void sound_event::walk(Walk, SoundEvent&)
	{
	}

	template <typename Walk>
	void sound_submix::walk(Walk walk, SoundSubmix& asset)
	{
		walk.array(asset.unknown10, asset.unknown10Count, 7);

		for (auto& data : asset.unknown68)
		{
			walk_bytes(walk, data, 0x280, 31);
		}

		for (auto& data : asset.unknown98)
		{
			walk_bytes(walk, data, 0xA0, 0);
		}
	}

	template <typename Walk>
	void sfx_package::walk(Walk walk, WeaponSFXPackage& asset)
	{
		if (const auto sounds = walk.array(asset.sounds, 1, 7))
		{
			walk.string(sounds->name);
			walk.asset(ASSET_TYPE_IMPACTSFXTABLE, sounds->impactSfxTable);
			for (const auto index : {0, 1, 2, 3, 4, 6, 7, 5, 8, 9, 10, 11, 12, 13, 14, 15})
			{
				walk.asset(ASSET_TYPE_MATERIALSFXTABLE, sounds->materialSfxTables[index]);
			}
		}

		walk.asset(ASSET_TYPE_SFX_PACKAGE, asset.transientFallbackPackage);
		walk.asset(ASSET_TYPE_SFX_PACKAGE, asset.unknown18);
		if (const auto reactive_audio = walk.array(asset.reactiveAudio, 1, 7))
		{
			for (auto& package : reactive_audio->packages)
			{
				walk.asset(ASSET_TYPE_REACTIVEAUDIOPACKAGE, package);
			}
			for (auto& package : reactive_audio->unknown80)
			{
				walk.asset(ASSET_TYPE_REACTIVEAUDIOPACKAGE, package);
			}
		}

		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.detailSoundBankNPC);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.detailSoundBankPlayer);
		walk.string(asset.unknown50);
		walk.string(asset.unknown58);
		walk.string(asset.unknown60);
		walk.string(asset.unknownA8);
		walk.string(asset.unknownB0);
		walk.string(asset.unknownE8);
		for (auto& params : asset.reactiveAudioParams)
		{
			walk.asset(ASSET_TYPE_REACTIVEAUDIOPARAMS, params);
		}
	}


	template <typename Walk>
	void sound_bank_list::walk(Walk walk, SoundBankListDef& asset)
	{
		walk.array(asset.soundBankNames, asset.soundBankCount, 7);
	}

	template <typename Walk>
	void snd_curve::walk(Walk walk, SndCurveAsset& asset)
	{
		walk_curve(walk, asset.curve);
	}

	template <typename Walk>
	void snd_modifier_set::walk(Walk, SndModifierSet&)
	{
	}

	template <typename Walk>
	void sound_global_ent_channel::walk(Walk walk, SoundGlobalEntChannel& asset)
	{
		walk.array(asset.channels, asset.numChannels, 7);
	}

	template <typename Walk>
	void sound_global_vol_mod::walk(Walk walk, SoundGlobalVolMod& asset)
	{
		walk.array(asset.entries, asset.numEntries, 7);
	}

	template <typename Walk>
	void sound_global_whizby::walk(Walk walk, SoundGlobalWhizby& asset)
	{
		walk.array(asset.entries, asset.numEntries, 7);
	}

	namespace
	{
		template <typename Walk>
		void walk_table(Walk& walk, SoundGlobalTableEntry*& entries_field, std::uint64_t*& hashes, const unsigned int count)
		{
			if (const auto entries = walk.array(entries_field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					auto& entry = entries[i];
					walk.string(entry.unknown8);
					walk.string(entry.unknown10);
					walk.string(entry.unknown18);

					if (const auto groups = walk.array(entry.groups, entry.numGroups, 7))
					{
						for (auto j = 0u; j < entry.numGroups; j++)
						{
							walk.string(groups[j].name);
							if (const auto names = walk.array(groups[j].names, groups[j].numNames, 7))
							{
								for (auto k = 0u; k < groups[j].numNames; k++)
								{
									walk.string(names[k]);
								}
							}
							walk.array(groups[j].nameHashes, groups[j].numNames, 7);
						}
					}

					walk.array(entry.unknown30, entry.numGroups, 7);
					walk.array(entry.unknown38, entry.numGroups, 3);
				}
			}

			walk.array(hashes, count, 7);
		}
	}

	template <typename Walk>
	void sound_global_bullet_crack::walk(Walk walk, SoundGlobalBulletCrack& asset)
	{
		walk.array(asset.entries, asset.numEntries, 7);
	}

	template <typename Walk>
	void sound_global_perk::walk(Walk walk, SoundGlobalPerk& asset)
	{
		walk.array(asset.entries, asset.numEntries, 7);
	}

	template <typename Walk>
	void sound_global_surface_info::walk(Walk, SoundGlobalSurfaceInfo&)
	{
	}

	template <typename Walk>
	void sound_global_futz::walk(Walk walk, SoundGlobalFutz& asset)
	{
		walk.array(asset.entries, asset.numEntries, 7);
	}

	template <typename Walk>
	void sound_global_send_effect::walk(Walk walk, SoundGlobalSendEffect& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0u; i < asset.numEntries; i++)
			{
				walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, entries[i].bank);
			}
		}
	}

	template <typename Walk>
	void sound_global_name_table::walk(Walk walk, SoundGlobalNameTable& asset)
	{
		walk_table(walk, asset.entries, asset.entryHashes, asset.numEntries);
	}

	template <typename Walk>
	void sound_global_faction_table::walk(Walk walk, SoundGlobalFactionTable& asset)
	{
		walk_table(walk, asset.entries, asset.entryHashes, asset.numEntries);
	}

	template <typename Walk>
	void sound_global_context::walk(Walk walk, SoundGlobalContext& asset)
	{
		walk.array(asset.unknown0, asset.numUnknown0, 7);
		walk.array(asset.unknown8, asset.numUnknown8, 7);
	}

	template <typename Walk>
	void sound_global_occlusion::walk(Walk walk, SoundGlobalOcclusion& asset)
	{
		walk.array(asset.entries, asset.numEntries, 7);
	}

	template <typename Walk>
	void sound_global_curve::walk(Walk walk, SoundGlobalCurve& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_SNDCURVE, asset.curves, asset.numCurves);
	}

	template <typename Walk>
	void sound_global_doppler::walk(Walk walk, SoundGlobalDoppler& asset)
	{
		walk.array(asset.entries, asset.numEntries, 7);
	}

	template <typename Walk>
	void sound_global_shape_cone::walk(Walk walk, SoundGlobalShapeCone& asset)
	{
		walk.array(asset.entries, asset.numEntries, 7);
	}

	template class walked_asset<sfx_package, WeaponSFXPackage, ASSET_TYPE_SFX_PACKAGE>;
	template class walked_asset<sound_bank, SndBank, ASSET_TYPE_SOUND_BANK>;
	template class walked_asset<sound_bank_transient, SndBankTransient, ASSET_TYPE_SOUND_BANK_TRANSIENT>;
	template class walked_asset<snd_modifier, SndModifier, ASSET_TYPE_SNDMODIFIER>;
	template class walked_asset<reverb_preset, SndReverbPreset, ASSET_TYPE_REVERBPRESET>;
	template class walked_asset<sound_event, SoundEvent, ASSET_TYPE_SOUNDEVENT>;
	template class walked_asset<sound_submix, SoundSubmix, ASSET_TYPE_SOUNDSUBMIX>;
	template class walked_asset<sound_bank_list, SoundBankListDef, ASSET_TYPE_SOUND_BANK_LIST>;
	template class walked_asset<snd_curve, SndCurveAsset, ASSET_TYPE_SNDCURVE>;
	template class walked_asset<snd_modifier_set, SndModifierSet, ASSET_TYPE_SNDMODIFIERSET>;
	template class walked_global_asset<sound_global_ent_channel, SoundGlobalEntChannel, ASSET_TYPE_SOUNDGLOBALENTCHANNEL>;
	template class walked_global_asset<sound_global_vol_mod, SoundGlobalVolMod, ASSET_TYPE_SOUNDGLOBALVOLMOD>;
	template class walked_global_asset<sound_global_whizby, SoundGlobalWhizby, ASSET_TYPE_SOUNDGLOBALWHIZBY>;
	template class walked_global_asset<sound_global_bullet_crack, SoundGlobalBulletCrack, ASSET_TYPE_SOUNDGLOBALBULLETCRACK>;
	template class walked_global_asset<sound_global_perk, SoundGlobalPerk, ASSET_TYPE_SOUNDGLOBALPERK>;
	template class walked_global_asset<sound_global_surface_info, SoundGlobalSurfaceInfo, ASSET_TYPE_SOUNDGLOBALSURFACEINFO>;
	template class walked_global_asset<sound_global_futz, SoundGlobalFutz, ASSET_TYPE_SOUNDGLOBALFUTZ>;
	template class walked_global_asset<sound_global_send_effect, SoundGlobalSendEffect, ASSET_TYPE_SOUNDGLOBALSENDEFFECT>;
	template class walked_global_asset<sound_global_name_table, SoundGlobalNameTable, ASSET_TYPE_SOUNDGLOBALNAMETABLE>;
	template class walked_global_asset<sound_global_faction_table, SoundGlobalFactionTable, ASSET_TYPE_SOUNDGLOBALFACTIONTABLE>;
	template class walked_global_asset<sound_global_context, SoundGlobalContext, ASSET_TYPE_SOUNDGLOBALCONTEXT>;
	template class walked_global_asset<sound_global_occlusion, SoundGlobalOcclusion, ASSET_TYPE_SOUNDGLOBALOCCLUSION>;
	template class walked_global_asset<sound_global_curve, SoundGlobalCurve, ASSET_TYPE_SOUNDGLOBALCURVE>;
	template class walked_global_asset<sound_global_doppler, SoundGlobalDoppler, ASSET_TYPE_SOUNDGLOBALDOPPLER>;
	template class walked_global_asset<sound_global_shape_cone, SoundGlobalShapeCone, ASSET_TYPE_SOUNDGLOBALSHAPECONE>;
}
