#include <std_include.hpp>

#include "../include.hpp"
#include "fxworld.hpp"

namespace zonetool::iw9::converter::jup::fxworld
{
	namespace
	{
		namespace target = zonetool::jup;

		void convert_glass_system(const FxGlassSystem& system, target::FxGlassSystem& result)
		{
			static_assert(offsetof(target::FxGlassSystem, unknown60) - offsetof(target::FxGlassSystem, unknown20) == offsetof(FxGlassSystem, unknown68) - offsetof(FxGlassSystem, unknown28));

			result.pieceLimit = system.pieceLimit;
			result.pieceWordCount = system.pieceWordCount;
			result.activePieceCount = system.activePieceCount;
			result.firstFreePiece = system.firstFreePiece;
			result.geoDataLimit = system.geoDataLimit;
			result.geoDataCount = system.geoDataCount;
			result.initGeoDataCount = system.initGeoDataCount;
			result.unknown1C = system.unknown24;
			std::memcpy(&result.unknown20, &system.unknown28, offsetof(FxGlassSystem, unknown68) + sizeof(system.unknown68) - offsetof(FxGlassSystem, unknown28));
			result.needToCompactData = system.needToCompactData;
			result.initCount = system.initCount;
			result.effectChanceAccum = system.effectChanceAccum;
			result.initPieceCount = system.initPieceCount;
			result.unknown78 = system.unknown80;
			result.unknown80 = system.unknown88;
		}
	}

	void dump(FxWorld* asset)
	{
		utils::memory::allocator allocator;
		const auto result = allocator.allocate<target::FxWorld>();
		result->name.value = asset->name.value;
		result->unknown8 = asset->unknown8;
		result->unknownC = asset->unknownC;
		std::memcpy(&result->glassGlob, &asset->glassGlob, sizeof(result->glassGlob));
		convert_glass_system(asset->glassSys, result->glassSys);
		result->transientZoneCount = asset->transientZoneCount;
		std::memcpy(result->transientZones, asset->transientZones, sizeof(result->transientZones));
		std::memcpy(result->unknown30D0, asset->unknown30D0, sizeof(asset->unknown30D0));

		target::fx_world::dump(result);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_FXWORLD), target::get_asset_name(target::ASSET_TYPE_FXWORLD, result));
	}

	void dump(FxWorldTransientZone* asset)
	{
		utils::memory::allocator allocator;
		const auto result = allocator.allocate<target::FxWorldTransientZone>();
		result->name.value = asset->name.value;
		result->unknown8 = allocator.allocate_array<char>(0x10);
		result->unknown10 = asset->unknown8;
		result->transientZoneIndex = asset->transientZoneIndex;
		convert_glass_system(asset->glassSys, result->glassSys);

		target::fx_world_transient_zone::dump(result);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_FXWORLD_TRANSIENT_ZONE), target::get_asset_name(target::ASSET_TYPE_FXWORLD_TRANSIENT_ZONE, result));
	}

	void dump(WaterVis* asset)
	{
		static_assert(sizeof(target::FxCombinedDef) == sizeof(FxCombinedDef));

		constexpr auto split = 0x54;
		constexpr float stock_wake_values[] = {0.0f, 1000.0f, 1.0f, 1.0f, 0.0f};

		target::WaterVis converted{};
		converted.name.value = asset->name.value;
		const auto settings = reinterpret_cast<char*>(&converted) + offsetof(target::WaterVis, unknown8);
		std::memcpy(settings, asset->unknown8, split);
		std::memcpy(settings + split, stock_wake_values, sizeof(stock_wake_values));
		std::memcpy(settings + split + sizeof(stock_wake_values), asset->unknown8 + split, offsetof(target::WaterVis, images) - offsetof(target::WaterVis, unknown8) - split - sizeof(stock_wake_values));
		std::memcpy(converted.images, asset->images, sizeof(converted.images));
		std::memcpy(converted.effects, asset->effects, sizeof(converted.effects));
		std::memcpy(converted.unknown1D0, asset->unknown1C0, sizeof(converted.unknown1D0));

		target::water_vis::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_WATERVIS), target::get_asset_name(target::ASSET_TYPE_WATERVIS, &converted));
	}
}
