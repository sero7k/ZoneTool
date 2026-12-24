#include <std_include.hpp>
#include "fxworld.hpp"

namespace zonetool::t10::converter::sat::fxworld
{
	namespace
	{
		void convert_def(const FxGlassDef& source, target::FxGlassDef& result)
		{
			copy_field(result.unknown0, source.unknown0);
			result.material = reference<target::Material>(source.material);
			result.materialShattered = reference<target::Material>(source.materialShattered);
			result.physicsAsset = reference<target::PhysicsAsset>(source.physicsAsset);
			result.unknown30 = reference<target::Material>(source.unknown30);
			result.unknown38 = reference<target::Material>(source.unknown38);
			copy_field(result.pieceBreakEffect, source.pieceBreakEffect);
			copy_field(result.shatterEffect, source.shatterEffect);
			copy_field(result.shatterSmallEffect, source.shatterSmallEffect);
			copy_field(result.crackDecalEffect, source.crackDecalEffect);
			copy_field(result.unknown60, source.unknown60);
		}

		void convert_init_piece(const FxGlassInitPieceState& source, target::FxGlassInitPieceState& result)
		{
			copy_field(result.frame, source.frame);
			result.radius = source.radius;
			copy_field(result.texCoordOrigin, source.texCoordOrigin);
			result.supportMask = source.supportMask;
			result.areaX2 = source.areaX2;
			result.unknown34 = 0xFFFF;
			result.defIndex = source.defIndex;
			result.vertCount = source.vertCount;
			result.fanDataCount = source.fanDataCount;
			result.unknown39[0] = source.unknown33[0];
		}

		target::FxGlassSystem convert_system(const FxGlassSystem& source, const std::uint64_t name, utils::memory::allocator& allocator)
		{
			if (source.pieceDefCount)
			{
				throw std::runtime_error(std::format("fxworld {:016X}: glass piece defs have no known SAT layout", name));
			}

			target::FxGlassSystem result{};
			result.initPieceStates = convert_array<target::FxGlassInitPieceState>(source.initPieceStates, source.initPieceCount, allocator, convert_init_piece);
			result.unknown8 = source.unknown8;
			result.unknown10 = source.unknown10;
			result.unknown18 = source.unknown18;
			result.unknown20 = source.unknown20;
			result.unknown28 = source.unknown28;
			result.unknown38 = source.unknown38;
			result.unknown40 = source.unknown40;
			result.unknown48 = source.unknown48;
			result.unknown50 = source.unknown50;
			result.unknown58 = source.unknown58;
			result.unknown60 = source.unknown60;
			result.pieceLimit = source.pieceLimit;
			result.pieceWordCount = source.pieceWordCount;
			result.activePieceCount = source.activePieceCount;
			result.firstFreePiece = source.firstFreePiece;
			result.geoDataLimit = source.geoDataLimit;
			result.geoDataCount = source.geoDataCount;
			result.initGeoDataCount = source.initGeoDataCount;
			result.initPieceCount = source.initPieceCount;
			copy_field(result.unknown8C, source.unknown8C);
			return result;
		}

		float get_piece_area(const FxGlassSystem& system)
		{
			auto area = 0.0f;
			for (auto i = 0u; i < system.initPieceCount; i++)
			{
				area += system.initPieceStates[i].areaX2 * 0.5f;
			}
			return area;
		}
	}

	void dump(FxWorld* asset)
	{
		utils::memory::allocator allocator;
		auto& result = *allocator.allocate<target::FxWorld>();

		copy_field(result.name, asset->name);
		result.glassGlob.defs = convert_array<target::FxGlassDef>(asset->glassGlob.defs, asset->glassGlob.defCount, allocator, convert_def);
		result.glassGlob.defCount = asset->glassGlob.defCount;
		result.glassGlob.glassTransientLookup = same_layout<target::FxGlassTransientLookup>(asset->glassGlob.glassTransientLookup);
		result.glassGlob.glassTransientLookupCount = asset->glassGlob.glassTransientLookupCount;
		copy_field(result.glassGlob.unknown24, asset->glassGlob.unknown20);
		result.glassSys = convert_system(asset->glassSys, asset->name.value, allocator);
		result.glassGlob.pieceCount = asset->glassSys.initPieceCount;
		result.glassGlob.pieceArea = get_piece_area(asset->glassSys);

		for (auto i = 0u; i < std::size(asset->transientZones); i++)
		{
			const auto* zone = asset->transientZones[i];
			if (!zone)
			{
				continue;
			}

			result.transientZones[i] = reference<target::FxWorldTransientZone>(asset->transientZones[i]);
			result.glassGlob.pieceCount += zone->glassSys.initPieceCount;
			result.glassGlob.pieceArea += get_piece_area(zone->glassSys);
		}

		copy_field(result.unknown3FE0, asset->unknown3FD0);
		dump_target<target::fx_world>(target::ASSET_TYPE_FXWORLD, &result);
	}

	void dump(FxWorldTransientZone* asset)
	{
		utils::memory::allocator allocator;
		target::FxWorldTransientZone result{};
		copy_field(result.name, asset->name);
		result.unknown8 = asset->unknown8;
		copy_field(result.unknown10, asset->unknown10);
		result.glassSys = convert_system(asset->glassSys, asset->name.value, allocator);
		dump_target<target::fx_world_transient_zone>(target::ASSET_TYPE_FXWORLD_TRANSIENT_ZONE, &result);
	}
}
