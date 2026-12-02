#include <std_include.hpp>

#include "../include.hpp"
#include "fxworld.hpp"
#include "material.hpp"

namespace zonetool::iw8::converter::iw9::fxworld
{
	namespace
	{
		namespace target = zonetool::iw9;

		template <typename T>
		T* make_array(const std::size_t count, utils::memory::allocator& allocator)
		{
			return count ? allocator.allocate_array<T>(count) : nullptr;
		}

		target::PhysicsAsset* physics_reference(const PhysicsAsset* asset, utils::memory::allocator& allocator)
		{
			if (!asset)
			{
				return nullptr;
			}

			const auto reference = allocator.allocate<target::PhysicsAsset>();
			reference->name = target::xhash_named(asset->name);
			return reference;
		}

		void convert_effect(const FxCombinedDef& source, target::FxCombinedDef& effect, utils::memory::allocator& allocator)
		{
			if (!source.particleSystemDef)
			{
				return;
			}

			const auto reference = allocator.allocate<target::ParticleSystemDef>();
			reference->name = target::xhash_named(source.particleSystemDef->name);
			effect.particleSystemDef = reference;
		}

		void convert_glass_def(const FxGlassDef& source, target::FxGlassDef& def, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(def.unknown0) == offsetof(FxGlassDef, material));
			static_assert(sizeof(def.unknown50) == sizeof(FxGlassDef) - offsetof(FxGlassDef, damagedSound));

			std::memcpy(def.unknown0, &source, sizeof(def.unknown0));
			def.material = material::reference(source.material, allocator);
			def.materialShattered = material::reference(source.materialShattered, allocator);
			def.physicsAsset = physics_reference(source.physicsAsset, allocator);
			convert_effect(source.pieceBreakEffect, def.pieceBreakEffect, allocator);
			convert_effect(source.shatterEffect, def.shatterEffect, allocator);
			convert_effect(source.shatterSmallEffect, def.shatterSmallEffect, allocator);
			convert_effect(source.crackDecalEffect, def.crackDecalEffect, allocator);

			const auto sound_size = offsetof(FxGlassDef, highMipRadiusInvSq) - offsetof(FxGlassDef, damagedSound);
			std::memcpy(def.unknown50 + sound_size, &source.highMipRadiusInvSq, sizeof(def.unknown50) - sound_size);
		}

		void convert_glass_globals(const FxWorld* asset, target::FxGlassGlobals& globals, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::FxGlassTransientLookup) == sizeof(FxGlassTransientLookup));

			const auto& source = asset->glassGlob;
			globals.defCount = source.defCount;
			globals.defs = make_array<target::FxGlassDef>(source.defCount, allocator);
			for (auto i = 0u; i < source.defCount; i++)
			{
				convert_glass_def(source.defs[i], globals.defs[i], allocator);
			}

			globals.distances = make_array<float>(source.defCount, allocator);
			globals.glassTransientLookupCount = source.glassTransientLookupCount;
			globals.glassTransientLookup = reinterpret_cast<target::FxGlassTransientLookup*>(source.glassTransientLookup);

			if (source.defCount)
			{
				ZONETOOL_WARNING("fx_map \"%s\": the sounds of %u glass defs are dropped, the IW9 sound alias hash is not known", asset->name, source.defCount);
			}
		}

		char* convert_init_pieces(const FxGlassSystem& source, utils::memory::allocator& allocator)
		{
			if (!source.initPieceCount)
			{
				return nullptr;
			}

			const auto stride = 0x38u;
			const auto pieces = allocator.allocate_array<char>(source.initPieceCount * stride);
			for (auto i = 0u; i < source.initPieceCount; i++)
			{
				std::memcpy(pieces + i * stride, &source.initPieceStates[i], sizeof(FxGlassInitPieceState));
			}

			return pieces;
		}

		void convert_glass_system(const FxGlassSystem& source, target::FxGlassSystem& system, const bool world, utils::memory::allocator& allocator)
		{
			system.time = source.time;
			system.prevTime = source.prevTime;
			system.pieceLimit = source.pieceLimit;
			system.pieceWordCount = source.pieceWordCount;
			system.activePieceCount = source.activePieceCount;
			system.firstFreePiece = source.firstFreePiece;
			system.geoDataLimit = source.geoDataLimit;
			system.geoDataCount = source.geoDataCount;
			system.initGeoDataCount = source.initGeoDataCount;

			system.unknown28 = make_array<char>(system.pieceLimit * 0x20, allocator);
			system.unknown30 = make_array<char>(system.pieceLimit * 0x20, allocator);
			system.unknown38 = make_array<char>(system.pieceLimit * 0x28, allocator);
			system.unknown40 = make_array<unsigned int>(system.geoDataLimit, allocator);
			system.unknown50 = make_array<unsigned int>(system.pieceWordCount, allocator);
			system.unknown58 = make_array<char>((system.pieceLimit + 15) & ~15u, allocator);
			system.unknown60 = make_array<float>((system.pieceLimit + 3) & ~3u, allocator);

			if (world && system.pieceLimit)
			{
				system.unknown48 = allocator.allocate_array<unsigned short>(system.pieceLimit);
				std::fill_n(system.unknown48, system.pieceLimit, static_cast<unsigned short>(0xFF));
			}

			system.unknown68 = reinterpret_cast<unsigned int*>(source.initGeoData);
			system.needToCompactData = source.needToCompactData;
			system.initCount = source.initCount;
			system.effectChanceAccum = source.effectChanceAccum;
			system.lastPieceDeletionTime = source.lastPieceDeletionTime;
			system.initPieceCount = source.initPieceCount;
			system.unknown80 = convert_init_pieces(source, allocator);
			if (system.initPieceCount)
			{
				system.unknown88 = allocator.allocate_array<unsigned short>(system.initPieceCount);
				std::fill_n(system.unknown88, system.initPieceCount, static_cast<unsigned short>(0xFFFF));
			}
		}
	}

	zonetool::iw9::FxWorld* convert(FxWorld* asset, utils::memory::allocator& allocator)
	{
		const auto converted = allocator.allocate<target::FxWorld>();
		converted->name = target::xhash_named(map_name(asset->name));
		converted->unknown8 = 0x9072F15F;
		convert_glass_globals(asset, converted->glassGlob, allocator);
		convert_glass_system(asset->glassSys, converted->glassSys, true, allocator);

		converted->transientZoneCount = asset->transientZoneCount;
		for (auto i = 0u; i < std::size(asset->transientZones); i++)
		{
			if (asset->transientZones[i])
			{
				converted->transientZones[i] = allocator.allocate<target::FxWorldTransientZone>();
				converted->transientZones[i]->name = target::xhash_named(asset->transientZones[i]->name);
			}
		}

		return converted;
	}

	void dump(FxWorld* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		zonetool::iw9::fx_world::dump(converted);
		add_csv_row("fx_map", map_name(asset->name));
	}

	void dump(FxWorldTransientZone* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = allocator.allocate<target::FxWorldTransientZone>();
		converted->name = target::xhash_named(asset->name);
		converted->unknown8 = 0x9072F15F;
		converted->transientZoneIndex = asset->transientZoneIndex;
		convert_glass_system(asset->glassSys, converted->glassSys, false, allocator);
		zonetool::iw9::fx_world_transient_zone::dump(converted);
		add_csv_row("fx_map_trzone", asset->name);
	}
}
