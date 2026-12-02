#include <std_include.hpp>
#include "sound.hpp"
#include "sndasset.hpp"

namespace zonetool::iw9
{
	namespace
	{
		constexpr std::array sfx_package_strings
		{
			&WeaponSFXPackage::szAdsrBaseSetting, &WeaponSFXPackage::szWeapSndReflectionClass,
			&WeaponSFXPackage::szWeapSndReflFrontOverride, &WeaponSFXPackage::szWeapSndReflDistantOverride,
			&WeaponSFXPackage::szMountEnterExitString, &WeaponSFXPackage::szMountImpactString,
		};

		void dump_sound_bank(assetmanager::dumper& dump, SndBankTransient* bank)
		{
			dump.dump_asset(bank);
		}

		void parse_sound_bank(assetmanager::reader& read, SndBankTransient*& bank)
		{
			bank = read.read_asset<SndBankTransient>();
		}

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
		void walk_duck(Walk& walk, SndDuck& duck)
		{
			for (const auto field : {&SndDuck::unknown30, &SndDuck::unknown38, &SndDuck::unknown40,
				&SndDuck::unknown48, &SndDuck::unknown50, &SndDuck::unknown58})
			{
				walk.array(duck.*field, 0x80, 31);
			}
			walk.array(duck.unknown60, 0x80, 0);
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
		walk.string(asset.unknown8);
		walk.string(asset.unknown10);
		walk.string(asset.unknown18);
		if (const auto lists = walk.array(asset.alias, asset.aliasCount, 7))
		{
			for (auto i = 0u; i < asset.aliasCount; i++)
			{
				walk_alias_list(walk, lists[i]);
			}
		}
		walk.array(asset.aliasIndex, asset.aliasCount, 1);
		walk_tables(walk, asset.tables);

		if (const auto ducks = walk.array(asset.ducks, asset.duckCount, 7))
		{
			for (auto i = 0u; i < asset.duckCount; i++)
			{
				walk_duck(walk, ducks[i]);
			}
		}

		if (const auto entries = walk.array(asset.unknown138, asset.unknown138Count, 7))
		{
			for (auto i = 0u; i < asset.unknown138Count; i++)
			{
				walk_unknown138(walk, entries[i]);
			}
		}

		if (const auto entries = walk.array(asset.unknown148, asset.unknown148Count, 7))
		{
			for (auto i = 0u; i < asset.unknown148Count; i++)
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
	}

	void sfx_package::read(zone_reader& reader, WeaponSFXPackage* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		reader.read_string(asset->name);

		if (const auto sounds = reader.read_single(asset->sounds, 7))
		{
			reader.read_string(sounds->name);
			for (auto& sound : sounds->sounds)
			{
				reader.read_string(sound.name);
			}
		}

		reader.read_asset(ASSET_TYPE_SFX_PACKAGE, asset->transientFallbackPackage);
		reader.read_asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset->detailSoundBankNPC);
		reader.read_asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset->detailSoundBankPlayer);
		for (const auto string : sfx_package_strings)
		{
			reader.read_string(asset->*string);
		}
		reader.pop_stream();
	}

	void sfx_package::write(zone_base* zone, zone_buffer* buf)
	{
		auto* dest = buf->write(this->asset_);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		dest->name = buf->write_str(this->name());

		if (const auto sounds = write_array(buf, dest->sounds, 1, 7))
		{
			write_string(buf, sounds->name);
			for (auto& sound : sounds->sounds)
			{
				write_string(buf, sound.name);
			}
		}

		write_asset(zone, ASSET_TYPE_SFX_PACKAGE, dest->transientFallbackPackage);
		write_asset(zone, ASSET_TYPE_SOUND_BANK_TRANSIENT, dest->detailSoundBankNPC);
		write_asset(zone, ASSET_TYPE_SOUND_BANK_TRANSIENT, dest->detailSoundBankPlayer);
		for (const auto string : sfx_package_strings)
		{
			write_string(buf, dest->*string);
		}
		buf->pop_stream();
	}

	void sfx_package::dump(WeaponSFXPackage* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("sfxpkg\\"s + asset->name + ".sfxpkgb"))
		{
			return;
		}

		dump.dump_single(asset);
		dump.dump_string(asset->name);
		dump.dump_single(asset->sounds);
		if (asset->sounds)
		{
			dump.dump_string(asset->sounds->name);
			for (const auto& sound : asset->sounds->sounds)
			{
				dump.dump_string(sound.name);
			}
		}

		dump.dump_asset(asset->transientFallbackPackage);
		dump_sound_bank(dump, asset->detailSoundBankNPC);
		dump_sound_bank(dump, asset->detailSoundBankPlayer);
		for (const auto string : sfx_package_strings)
		{
			dump.dump_string(asset->*string);
		}
		dump.close();
	}

	WeaponSFXPackage* sfx_package::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("sfxpkg\\"s + name + ".sfxpkgb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing sfxpkg \"%s\"...", name.data());

		auto* asset = read.read_single<WeaponSFXPackage>();
		asset->name = read.read_string();
		if (const auto sounds = parse_single(read, asset->sounds))
		{
			sounds->name = read.read_string();
			for (auto& sound : sounds->sounds)
			{
				sound.name = read.read_string();
			}
		}

		parse_asset(read, asset->transientFallbackPackage);
		parse_sound_bank(read, asset->detailSoundBankNPC);
		parse_sound_bank(read, asset->detailSoundBankPlayer);
		for (const auto string : sfx_package_strings)
		{
			asset->*string = read.read_string();
		}
		read.close();
		return asset;
	}

	void sfx_package::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<WeaponSFXPackage>();
			this->asset_->name = mem->duplicate_string(name);
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void sfx_package::load_depending(zone_base* zone)
	{
		if (this->referenced())
		{
			return;
		}

		add_asset(zone, ASSET_TYPE_SFX_PACKAGE, this->asset_->transientFallbackPackage);
		add_asset(zone, ASSET_TYPE_SOUND_BANK_TRANSIENT, this->asset_->detailSoundBankNPC);
		add_asset(zone, ASSET_TYPE_SOUND_BANK_TRANSIENT, this->asset_->detailSoundBankPlayer);
	}

	std::string sfx_package::name()
	{
		return this->name_;
	}

	std::int32_t sfx_package::type()
	{
		return ASSET_TYPE_SFX_PACKAGE;
	}

	template <typename Walk>
	void sound_bank_list::walk(Walk walk, SoundBankListDef& asset)
	{
		walk.array(asset.soundBankNames, asset.soundBankCount, 3);
	}

	template class walked_asset<sound_bank, SndBank, ASSET_TYPE_SOUND_BANK>;
	template class walked_asset<sound_bank_transient, SndBankTransient, ASSET_TYPE_SOUND_BANK_TRANSIENT>;
	template class walked_asset<snd_modifier, SndModifier, ASSET_TYPE_SNDMODIFIER>;
	template class walked_asset<sound_bank_list, SoundBankListDef, ASSET_TYPE_SOUND_BANK_LIST>;
}
