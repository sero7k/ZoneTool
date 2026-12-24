#include <std_include.hpp>
#include "store.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_game_type_table_unknown18(zone_reader& reader, GameTypeTableUnknown18& value)
		{
			reader.read_string(value.unknown0);
			reader.read_string(value.unknown8);
			reader.read_string(value.unknown10);
			reader.read_string(value.unknown88);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown90);
			reader.read_string(value.unknownB0);

			const auto unknown_b8 = reader.read_array(value.unknownB8, 7, value.unknownB8Count);
			for (auto i = 0ull; unknown_b8 && i < value.unknownB8Count; i++)
			{
				reader.read_string(unknown_b8[i].unknown0);
				reader.read_string(unknown_b8[i].unknown8);
			}

			read_script_bundle_object(reader, value.unknownC8);
			reader.read_array(value.unknownF0, 0, value.unknownF0Count);
		}
	}

	void entitlement::read(zone_reader& reader, Entitlement* asset)
	{
		reader.read_asset(ASSET_TYPE_FIRSTPARTYENTITLEMENT, asset->unknown18);
		reader.read_string(asset->unknown48);
		reader.read_array(asset->unknown58, 3, asset->unknown58Count);
	}

	void entitlement_list::read(zone_reader& reader, EntitlementList* asset)
	{
		reader.read_asset_array(ASSET_TYPE_ENTITLEMENT, asset->unknown18, asset->unknown18Count);
	}

	void first_party_entitlement::read(zone_reader& reader, FirstPartyEntitlement* asset)
	{
		reader.read_string(asset->unknown10);

		const auto unknown20 = reader.read_array(asset->unknown20, 7, asset->unknown20Count);
		for (auto i = 0ull; unknown20 && i < asset->unknown20Count; i++)
		{
			reader.read_string(unknown20[i]);
		}
	}

	void first_party_entitlement_list::read(zone_reader& reader, FirstPartyEntitlementList* asset)
	{
		reader.read_asset_array(ASSET_TYPE_FIRSTPARTYENTITLEMENT, asset->unknown18, asset->unknown18Count);
	}

	void game_type_table::read(zone_reader& reader, GameTypeTable* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			read_game_type_table_unknown18(reader, unknown18[i]);
		}
	}

	void label_store::read(zone_reader& reader, LabelStore* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			reader.read_array(unknown18[i].unknown0, 7);
		}
	}

	void label_store_list::read(zone_reader& reader, LabelStoreList* asset)
	{
		reader.read_asset_array(ASSET_TYPE_LABELSTORE, asset->unknown18, asset->unknown18Count);
	}

	void prestige::read(zone_reader& reader, Prestige* asset)
	{
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown30);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown38);
	}

	void prestige_table::read(zone_reader& reader, PrestigeTable* asset)
	{
		reader.read_asset_array(ASSET_TYPE_PRESTIGE, asset->unknown18, asset->unknown18Count);
	}

	void rank::read(zone_reader& reader, Rank* asset)
	{
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown50);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown58);
		reader.read_array(asset->unknown68, 7, asset->unknown68Count);
	}

	void rank_table::read(zone_reader& reader, RankTable* asset)
	{
		reader.read_asset_array(ASSET_TYPE_RANK, asset->unknown18, asset->unknown18Count);
	}

	void sku::read(zone_reader& reader, Sku* asset)
	{

	}

	void storage_file::read(zone_reader& reader, StorageFile* asset)
	{
		reader.read_string(asset->unknown0);

		const auto unknown28 = reader.read_array(asset->unknown28, 7, asset->unknown28Count);
		for (auto i = 0ull; unknown28 && i < asset->unknown28Count; i++)
		{
			reader.read_string(unknown28[i]);
		}

		reader.read_asset_array(ASSET_TYPE_RAWFILE, asset->unknown30, asset->unknown28Count);
	}

	void storage_file_list::read(zone_reader& reader, StorageFileList* asset)
	{
		reader.read_asset_array(ASSET_TYPE_STORAGEFILE, asset->unknown18, asset->unknown18Count);
	}

	void store_category::read(zone_reader& reader, StoreCategory* asset)
	{
		reader.read_string(asset->unknown0);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown18);
		reader.read_asset_array(ASSET_TYPE_STOREPRODUCT, asset->unknown38, asset->unknown38Count);
	}

	void store_category_list::read(zone_reader& reader, StoreCategoryList* asset)
	{
		reader.read_asset_array(ASSET_TYPE_STORECATEGORY, asset->unknown18, asset->unknown18Count);
	}

	void store_product::read(zone_reader& reader, StoreProduct* asset)
	{
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown10);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown18);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown20);
		reader.read_string(asset->unknown28);
		reader.read_string(asset->unknown30);
		reader.read_string(asset->unknown38);
		reader.read_string(asset->unknown70);
		reader.read_string(asset->unknown78);
		reader.read_string(asset->unknownA8);
		reader.read_string(asset->unknownB0);
		reader.read_string(asset->unknownB8);
		reader.read_string(asset->unknownC0);
	}

	void unlockable_item::read(zone_reader& reader, UnlockableItem* asset)
	{
		reader.read_string(asset->unknown0);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown68);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown70);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown78);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown80);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown88);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown90);
		reader.read_array(asset->unknownF8, 3, asset->unknownF8Count);
		reader.read_array(asset->unknown108, 3, asset->unknown108Count);
		reader.read_array(asset->unknown118, 3, asset->unknown118Count);
		read_script_bundle_object(reader, asset->unknown120);
	}

	void unlockable_item_table::read(zone_reader& reader, UnlockableItemTable* asset)
	{
		reader.read_asset_array(ASSET_TYPE_UNLOCKABLEITEM, asset->unknown18, asset->unknown18Count);
		reader.read_asset_array(ASSET_TYPE_UNLOCKABLEITEM, asset->unknown48, asset->unknown48Count);
	}
}
