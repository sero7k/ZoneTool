#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class entitlement
	{
	public:
		static void read(zone_reader& reader, Entitlement* asset);
	};

	class entitlement_list
	{
	public:
		static void read(zone_reader& reader, EntitlementList* asset);
	};

	class first_party_entitlement
	{
	public:
		static void read(zone_reader& reader, FirstPartyEntitlement* asset);
	};

	class first_party_entitlement_list
	{
	public:
		static void read(zone_reader& reader, FirstPartyEntitlementList* asset);
	};

	class game_type_table
	{
	public:
		static void read(zone_reader& reader, GameTypeTable* asset);
	};

	class label_store
	{
	public:
		static void read(zone_reader& reader, LabelStore* asset);
	};

	class label_store_list
	{
	public:
		static void read(zone_reader& reader, LabelStoreList* asset);
	};

	class prestige
	{
	public:
		static void read(zone_reader& reader, Prestige* asset);
	};

	class prestige_table
	{
	public:
		static void read(zone_reader& reader, PrestigeTable* asset);
	};

	class rank
	{
	public:
		static void read(zone_reader& reader, Rank* asset);
	};

	class rank_table
	{
	public:
		static void read(zone_reader& reader, RankTable* asset);
	};

	class sku
	{
	public:
		static void read(zone_reader& reader, Sku* asset);
	};

	class storage_file
	{
	public:
		static void read(zone_reader& reader, StorageFile* asset);
	};

	class storage_file_list
	{
	public:
		static void read(zone_reader& reader, StorageFileList* asset);
	};

	class store_category
	{
	public:
		static void read(zone_reader& reader, StoreCategory* asset);
	};

	class store_category_list
	{
	public:
		static void read(zone_reader& reader, StoreCategoryList* asset);
	};

	class store_product
	{
	public:
		static void read(zone_reader& reader, StoreProduct* asset);
	};

	class unlockable_item
	{
	public:
		static void read(zone_reader& reader, UnlockableItem* asset);
	};

	class unlockable_item_table
	{
	public:
		static void read(zone_reader& reader, UnlockableItemTable* asset);
	};
}
