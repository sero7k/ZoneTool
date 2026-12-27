#include <std_include.hpp>
#include "sound.hpp"
#include "sndasset.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_curve(Walk& walk, SndCurve& curve)
		{
			if (const auto keys = walk.shared_array(curve.keys, curve.keyCount, 7))
			{
				for (auto i = 0u; i < curve.keyCount; i++)
				{
					walk.shared_array(keys[i].values, keys[i].valueCount, 3);
					walk.array(keys[i].data, keys[i].dataSize, 0);
				}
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

		walk.shared_array(asset.aliasIndex, asset.aliasCount, 1);
	}

	template <typename Walk>
	void sound_bank_transient::walk(Walk walk, SndBankTransient& asset)
	{
		sound_bank::walk(walk, asset);
	}

	template <typename Walk>
	void snd_music_set::walk(Walk walk, SndMusicSet& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				walk.array(entries[i].unknown8, entries[i].unknown8Count, 7);
				walk.array(entries[i].unknown10, entries[i].unknown10Count, 7);
				walk.array(entries[i].unknown18, entries[i].unknown18Count, 7);
				walk.array(entries[i].unknown20, entries[i].unknown10Count, 0);
			}
		}
	}

	template <typename Walk>
	void snd_modifier::walk(Walk walk, SndModifier& asset)
	{
		for (auto& curve : asset.curves)
		{
			walk_keyed_curve(walk, curve);
		}

		walk.array(asset.entries, asset.entryCount, 7);
		if (const auto links = walk.array(asset.links, 1, 7))
		{
			walk_asset_array(walk, ASSET_TYPE_SNDMODIFIER, links->modifiers, links->modifierCount);
			for (auto& values : links->values)
			{
				walk.array(values.values, values.valueCount, 3);
			}
		}

		if (const auto data = walk.array(asset.unknownC0, 1, 7))
		{
			walk.array(data->entries, data->entryCount, 7);
		}
	}

	template <typename Walk>
	void reverb_preset::walk(Walk walk, SndReverbPreset& asset)
	{
		walk.asset(ASSET_TYPE_SNDASSET, asset.impulse);
	}

	template <typename Walk>
	void sound_event::walk(Walk walk, SoundEvent& asset)
	{
		walk.asset(ASSET_TYPE_SOUNDEVENT, asset.unknown8);
	}

	template <typename Walk>
	void sound_submix::walk(Walk walk, SoundSubmix& asset)
	{
		walk.array(asset.unknown8, asset.unknown8Count, 7);
		walk.asset(ASSET_TYPE_SNDFUTZ, asset.futz);
		walk.asset(ASSET_TYPE_SNDMODIFIER, asset.modifier);

		for (auto& values : asset.unknown30)
		{
			walk.shared_array(values, 248, 31);
		}

		walk_asset_array(walk, ASSET_TYPE_SOUNDCONE, asset.cones, 248);
		walk.array(asset.unknown68, 248, 0);
		walk.array(asset.unknown70, 248, 0);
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

			if (const auto notifies = walk.array(sounds->notifies, 1, 7))
			{
				if (const auto entries = walk.shared_array(notifies->notifies, notifies->notifyCount, 7))
				{
					for (auto i = 0u; i < notifies->notifyCount; i++)
					{
						walk.script_string(entries[i].unknown18);
					}
				}
			}

			if (const auto modifiers = walk.array(sounds->modifiers, 1, 7))
			{
				if (const auto pairs = walk.array(modifiers->modifiers, modifiers->modifierCount, 7))
				{
					for (auto i = 0u; i < modifiers->modifierCount; i++)
					{
						walk.asset(ASSET_TYPE_SNDMODIFIER, pairs[i].unknown0);
						walk.asset(ASSET_TYPE_SNDMODIFIER, pairs[i].unknown8);
					}
				}

				walk.array(modifiers->unknown8, modifiers->modifierCount, 7);
			}
		}

		walk.asset(ASSET_TYPE_SFX_PACKAGE, asset.transientFallbackPackage);
		walk.asset(ASSET_TYPE_SFX_PACKAGE, asset.unknown80);
		if (const auto reactive_audio = walk.array(asset.reactiveAudio, 1, 7))
		{
			for (auto& package : reactive_audio->packages)
			{
				walk.asset(ASSET_TYPE_REACTIVEAUDIOPACKAGE, package);
			}
			for (auto& package : reactive_audio->unknown88)
			{
				walk.asset(ASSET_TYPE_REACTIVEAUDIOPACKAGE, package);
			}
		}

		walk.string(asset.unknownA8);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.detailSoundBankNPC);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.detailSoundBankPlayer);
		walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.unknownC0);
		walk.asset(ASSET_TYPE_SOUNDBANKPACKAGE, asset.soundBankPackage);
		walk.string(asset.unknown50);
		walk.string(asset.unknown58);
		walk.string(asset.unknown60);
		walk.asset(ASSET_TYPE_SNDWEAPONREFLECTIONDELTATWEAKS, asset.reflectionDeltaTweaks);
		walk.string(asset.unknown90);
		walk.string(asset.unknown98);
		walk.asset(ASSET_TYPE_WHIZBYSFX, asset.whizbySfx);
		walk.asset(ASSET_TYPE_BULLETCRACKSFX, asset.bulletCrackSfx);
		walk.string(asset.unknownA0);
		for (auto& params : asset.reactiveAudioParams)
		{
			walk.asset(ASSET_TYPE_REACTIVEAUDIOPARAMS, params);
		}
	}

	template <typename Walk>
	void sound_bank_list::walk(Walk walk, SoundBankListDef& asset)
	{
		walk.shared_array(asset.soundBankNames, asset.soundBankCount, 7);
	}

	template <typename Walk>
	void snd_curve::walk(Walk walk, SndCurveAsset& asset)
	{
		walk_curve(walk, asset.curve);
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
	void sound_global_surface_info::walk(Walk, SoundGlobalSurfaceInfo&)
	{
	}

	template <typename Walk>
	void sound_global_name_table::walk(Walk walk, SoundGlobalNameTable& asset)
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
	void sound_global_occlusion::walk(Walk, SoundGlobalOcclusion&)
	{
	}

	template <typename Walk>
	void sound_global_curve::walk(Walk walk, SoundGlobalCurve& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_SNDCURVE, asset.curves, asset.numCurves);
		walk_asset_array(walk, ASSET_TYPE_SNDCURVE, asset.unknown8, asset.numUnknown8);
		walk_asset_array(walk, ASSET_TYPE_SNDCURVE, asset.unknown10, asset.numUnknown10);
		walk_asset_array(walk, ASSET_TYPE_SNDCURVE, asset.unknown18, asset.numUnknown18);
		walk_asset_array(walk, ASSET_TYPE_SNDCURVE, asset.unknown20, asset.numUnknown20);
	}

	template <typename Walk>
	void sound_global_doppler::walk(Walk walk, SoundGlobalDoppler& asset)
	{
		walk.array(asset.entries, asset.numEntries, 7);
	}

	template class walked_asset<sfx_package, WeaponSFXPackage, ASSET_TYPE_SFX_PACKAGE>;
	template class walked_asset<sound_bank, SndBank, ASSET_TYPE_SOUND_BANK>;
	template class walked_asset<sound_bank_transient, SndBankTransient, ASSET_TYPE_SOUND_BANK_TRANSIENT>;
	template class walked_asset<snd_music_set, SndMusicSet, ASSET_TYPE_SNDMUSICSET>;
	template class walked_asset<snd_modifier, SndModifier, ASSET_TYPE_SNDMODIFIER>;
	template class walked_asset<reverb_preset, SndReverbPreset, ASSET_TYPE_REVERBPRESET>;
	template class walked_asset<sound_event, SoundEvent, ASSET_TYPE_SOUNDEVENT>;
	template class walked_asset<sound_submix, SoundSubmix, ASSET_TYPE_SOUNDSUBMIX>;
	template class walked_asset<sound_bank_list, SoundBankListDef, ASSET_TYPE_SOUND_BANK_LIST>;
	template class walked_asset<snd_curve, SndCurveAsset, ASSET_TYPE_SNDCURVE>;
	template class walked_global_asset<sound_global_ent_channel, SoundGlobalEntChannel, ASSET_TYPE_SOUNDGLOBALENTCHANNEL>;
	template class walked_global_asset<sound_global_vol_mod, SoundGlobalVolMod, ASSET_TYPE_SOUNDGLOBALVOLMOD>;
	template class walked_global_asset<sound_global_whizby, SoundGlobalWhizby, ASSET_TYPE_SOUNDGLOBALWHIZBY>;
	template class walked_global_asset<sound_global_bullet_crack, SoundGlobalBulletCrack, ASSET_TYPE_SOUNDGLOBALBULLETCRACK>;
	template class walked_global_asset<sound_global_surface_info, SoundGlobalSurfaceInfo, ASSET_TYPE_SOUNDGLOBALSURFACEINFO>;
	template class walked_global_asset<sound_global_name_table, SoundGlobalNameTable, ASSET_TYPE_SOUNDGLOBALNAMETABLE>;
	template class walked_global_asset<sound_global_context, SoundGlobalContext, ASSET_TYPE_SOUNDGLOBALCONTEXT>;
	template class walked_global_asset<sound_global_occlusion, SoundGlobalOcclusion, ASSET_TYPE_SOUNDGLOBALOCCLUSION>;
	template class walked_global_asset<sound_global_curve, SoundGlobalCurve, ASSET_TYPE_SOUNDGLOBALCURVE>;
	template class walked_global_asset<sound_global_doppler, SoundGlobalDoppler, ASSET_TYPE_SOUNDGLOBALDOPPLER>;
}
