#include <std_include.hpp>

#include "../include.hpp"
#include "fxeffectdef.hpp"
#include "fxworld.hpp"
#include "material.hpp"
#include "physpreset.hpp"
#include "sound.hpp"
#include "techset.hpp"

#include <h1/assets/fxworld.hpp>

namespace zonetool::s2::converter::h1::fxworld
{
	namespace
	{
		static_assert(sizeof(FxGlassGeometryData) == sizeof(zonetool::h1::FxGlassGeometryData));
		static_assert(sizeof(FxGlassInitPieceState) == sizeof(zonetool::h1::FxGlassInitPieceState));

		template <typename T>
		T* make_stub(const char* name, utils::memory::allocator& allocator)
		{
			const auto stub = allocator.allocate<T>();
			stub->name = name;
			return stub;
		}

		zonetool::h1::GfxColor convert_color(const vec4_t& color)
		{
			zonetool::h1::GfxColor result{};
			for (auto i = 0; i < 4; i++)
			{
				result.array[i] = static_cast<unsigned char>(std::clamp(static_cast<int>(std::floor(color[i] * 255.0f + 0.5f)), 0, 255));
			}

			return result;
		}

		zonetool::h1::Material* convert_material(Material* asset, utils::memory::allocator& allocator)
		{
			if (!asset || !asset->name)
			{
				return nullptr;
			}

			auto* resolved = asset->techniqueSet ? asset : db_find_x_asset_header_safe(ASSET_TYPE_MATERIAL, asset->name).material;
			if (!resolved || !resolved->techniqueSet)
			{
				ZONETOOL_WARNING("fx_map: glass material \"%s\" is not loaded", asset->name);
				return nullptr;
			}

			material::dump(resolved);
			return make_stub<zonetool::h1::Material>(resolved->name, allocator);
		}

		zonetool::h1::PhysPreset* convert_phys_preset(PhysPreset* asset, const float half_thickness, utils::memory::allocator& allocator)
		{
			if (!asset || !asset->name)
			{
				return nullptr;
			}

			const auto* resolved = db_find_x_asset_header_safe(ASSET_TYPE_PHYSPRESET, asset->name).physPreset;
			if (!resolved)
			{
				resolved = asset;
			}

			const auto* name = physpreset::reference(resolved, 48.0f * std::max(half_thickness, 0.25f));
			return name ? make_stub<zonetool::h1::PhysPreset>(name, allocator) : nullptr;
		}

		zonetool::h1::FxEffectDef* convert_fx(FxEffectDef* asset, utils::memory::allocator& allocator)
		{
			if (!asset || !asset->name)
			{
				return nullptr;
			}

			if (techset::is_global_asset(zonetool::h1::ASSET_TYPE_FX, asset->name))
			{
				add_csv_row("fx", asset->name, true);
				return make_stub<zonetool::h1::FxEffectDef>(asset->name, allocator);
			}

			auto* resolved = asset->elemDefs ? asset : db_find_x_asset_header_safe(ASSET_TYPE_FX, asset->name).fx;
			if (!resolved)
			{
				ZONETOOL_WARNING("fx_map: glass effect \"%s\" is not loaded", asset->name);
				return nullptr;
			}

			fxeffectdef::dump(resolved);
			return make_stub<zonetool::h1::FxEffectDef>(resolved->name, allocator);
		}

		zonetool::h1::snd_alias_list_t* convert_sound(const snd_alias_list_t* asset, utils::memory::allocator& allocator)
		{
			if (!asset || !asset->name || !sound::dump_used(asset->name))
			{
				return nullptr;
			}

			return make_stub<zonetool::h1::snd_alias_list_t>(asset->name, allocator);
		}
	}

	void dump(FxWorld* asset)
	{
		utils::memory::allocator allocator;
		zonetool::h1::FxWorld new_asset{};
		new_asset.name = asset->name;

		const auto& src = asset->glassSys;
		auto& dst = new_asset.glassSys;
		dst.time = src.time;
		dst.prevTime = src.prevTime;
		dst.defCount = src.defCount;
		dst.pieceLimit = src.pieceLimit;
		dst.pieceWordCount = src.pieceWordCount;
		dst.cellCount = src.cellCount;
		dst.activePieceCount = src.activePieceCount;
		dst.firstFreePiece = src.firstFreePiece;
		dst.geoDataLimit = src.geoDataLimit;
		dst.geoDataCount = src.geoDataCount;
		dst.initGeoDataCount = src.initGeoDataCount;
		dst.needToCompactData = src.needToCompactData;
		dst.initCount = src.initCount;
		dst.effectChanceAccum = src.effectChanceAccum;
		dst.lastPieceDeletionTime = src.lastPieceDeletionTime;
		dst.initPieceCount = src.initPieceCount;

		if (src.defCount && src.defs)
		{
			dst.defs = allocator.allocate_array<zonetool::h1::FxGlassDef>(src.defCount);
			for (auto i = 0u; i < src.defCount; i++)
			{
				const auto& src_def = src.defs[i];
				auto& dst_def = dst.defs[i];
				dst_def.halfThickness = src_def.halfThickness;
				std::memcpy(dst_def.texVecs, src_def.texVecs, sizeof(dst_def.texVecs));
				dst_def.color = convert_color(src_def.color);
				dst_def.material = convert_material(src_def.material, allocator);
				dst_def.materialShattered = convert_material(src_def.materialShattered, allocator);
				dst_def.physPreset = convert_phys_preset(src_def.physPreset, src_def.halfThickness, allocator);
				dst_def.pieceBreakEffect = convert_fx(src_def.pieceBreakEffect, allocator);
				dst_def.shatterEffect = convert_fx(src_def.shatterEffect, allocator);
				dst_def.shatterSmallEffect = convert_fx(src_def.shatterSmallEffect, allocator);
				dst_def.crackDecalEffect = convert_fx(src_def.crackDecalEffect, allocator);
				dst_def.damagedSound = convert_sound(src_def.damagedSound, allocator);
				dst_def.destroyedSound = convert_sound(src_def.destroyedSound, allocator);
				dst_def.destroyedQuietSound = convert_sound(src_def.destroyedQuietSound, allocator);
				dst_def.invHighMipRadius = src_def.invHighMipRadius;
				dst_def.shatteredInvHighMipRadius = src_def.shatteredInvHighMipRadius;
				dst_def.numCrackRings = src_def.numCrackRings;
				dst_def.isOpaque = src_def.isOpaque;
			}
		}

		if (dst.pieceLimit)
		{
			dst.piecePlaces = allocator.allocate_array<zonetool::h1::FxGlassPiecePlace>(dst.pieceLimit);
			dst.pieceStates = allocator.allocate_array<zonetool::h1::FxGlassPieceState>(dst.pieceLimit);
			dst.pieceDynamics = allocator.allocate_array<zonetool::h1::FxGlassPieceDynamics>(dst.pieceLimit);
			dst.visData = allocator.allocate_array<unsigned char>((dst.pieceLimit + 15u) & ~15u);
			dst.linkOrg = allocator.allocate_array<float[3]>(dst.pieceLimit);
			dst.halfThickness = allocator.allocate_array<float>((dst.pieceLimit + 3u) & ~3u);
		}

		if (dst.geoDataLimit)
		{
			dst.geoData = allocator.allocate_array<zonetool::h1::FxGlassGeometryData>(dst.geoDataLimit);
		}

		if (dst.pieceWordCount)
		{
			dst.isInUse = allocator.allocate_array<unsigned int>(dst.pieceWordCount);
			if (dst.cellCount)
			{
				dst.cellBits = allocator.allocate_array<unsigned int>(dst.pieceWordCount * dst.cellCount);
			}
		}

		if (dst.initPieceCount)
		{
			dst.lightingHandles = src.lightingHandles ? src.lightingHandles : allocator.allocate_array<unsigned short>(dst.initPieceCount);
			dst.initPieceStates = reinterpret_cast<zonetool::h1::FxGlassInitPieceState*>(src.initPieceStates);
		}

		if (dst.initGeoDataCount && src.initGeoData)
		{
			dst.initGeoData = reinterpret_cast<zonetool::h1::FxGlassGeometryData*>(src.initGeoData);
		}

		if (dst.defCount)
		{
			ZONETOOL_INFO("fx_map \"%s\": %u glass defs, %u init pieces", asset->name, dst.defCount, dst.initPieceCount);
		}

		zonetool::h1::fx_world::dump(&new_asset);
		add_csv_row("fx_map", new_asset.name);
	}
}
