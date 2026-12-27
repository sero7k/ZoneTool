#include <std_include.hpp>

#include "../include.hpp"
#include "fxworld.hpp"
#include "material.hpp"
#include "particle_system.hpp"
#include "sound.hpp"

#include <h1/assets/fxworld.hpp>
#include <h1/assets/glassworld.hpp>

namespace zonetool::iw7::converter::h1::fxworld
{
	namespace
	{
		namespace target = zonetool::h1;

		std::vector<glass_piece_bounds> dumped_glass_pieces;

		void record_glass_pieces(const FxGlassSystem& source)
		{
			dumped_glass_pieces.clear();
			if (!source.initPieceStates || !source.initGeoData || !source.defs)
			{
				return;
			}

			auto geo_cursor = 0u;
			for (auto i = 0u; i < source.initPieceCount; i++)
			{
				const auto& state = source.initPieceStates[i];
				const auto vert_count = static_cast<unsigned int>(state.vertCount);
				if (geo_cursor + vert_count > source.initGeoDataCount || state.defIndex >= source.defCount)
				{
					break;
				}

				const auto qx = state.frame.quat[0];
				const auto qy = state.frame.quat[1];
				const auto qz = state.frame.quat[2];
				const auto qw = state.frame.quat[3];
				const float axis[3][3]
				{
					{1.0f - 2.0f * (qy * qy + qz * qz), 2.0f * (qx * qy + qz * qw), 2.0f * (qx * qz - qy * qw)},
					{2.0f * (qx * qy - qz * qw), 1.0f - 2.0f * (qx * qx + qz * qz), 2.0f * (qy * qz + qx * qw)},
					{2.0f * (qx * qz + qy * qw), 2.0f * (qy * qz - qx * qw), 1.0f - 2.0f * (qx * qx + qy * qy)},
				};

				const auto half_thickness = std::max(source.defs[state.defIndex].halfThickness, 0.5f);
				float mins[3]{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
				float maxs[3]{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};
				std::vector<std::array<float, 3>> points;
				for (auto v = 0u; v < vert_count; v++)
				{
					const auto lx = static_cast<float>(source.initGeoData[geo_cursor + v].vert.x) * (1.0f / 32.0f);
					const auto ly = static_cast<float>(source.initGeoData[geo_cursor + v].vert.y) * (1.0f / 32.0f);
					for (const auto lz : {-half_thickness, half_thickness})
					{
						auto& point = points.emplace_back();
						for (auto c = 0; c < 3; c++)
						{
							point[c] = state.frame.origin[c] + axis[0][c] * lx + axis[1][c] * ly + axis[2][c] * lz;
							mins[c] = std::min(mins[c], point[c]);
							maxs[c] = std::max(maxs[c], point[c]);
						}
					}
				}

				geo_cursor += vert_count + state.fanDataCount;

				if (mins[0] <= maxs[0])
				{
					glass_piece_bounds entry{};
					entry.piece_index = static_cast<unsigned short>(i);
					for (auto c = 0; c < 3; c++)
					{
						entry.mid_point[c] = (mins[c] + maxs[c]) * 0.5f;
						entry.half_size[c] = std::max((maxs[c] - mins[c]) * 0.5f, 0.5f);
					}

					entry.points = std::move(points);
					dumped_glass_pieces.push_back(std::move(entry));
				}
			}
		}

		template <typename T>
		T* make_stub(const char* name, utils::memory::allocator& allocator)
		{
			auto* stub = allocator.allocate<T>();
			stub->name = name;
			return stub;
		}

		template <typename T, typename S>
		T* copy_array(const S* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(T) == sizeof(S));
			auto* result = allocator.allocate_array<T>(count);
			if (source && count)
			{
				std::memcpy(result, source, sizeof(T) * count);
			}

			return result;
		}

		target::Material* convert_material(const Material* material, utils::memory::allocator& allocator)
		{
			if (!material)
			{
				return nullptr;
			}

			material::dump_used(material->name);
			return make_stub<target::Material>(material->name, allocator);
		}

		target::FxEffectDef* convert_effect(const FxCombinedDef& effect, utils::memory::allocator& allocator)
		{
			if (effect.type != FX_COMBINED_VFX || !effect.u.vfx || !effect.u.vfx->name)
			{
				return nullptr;
			}

			if (!particle_system::dump_used(effect.u.vfx->name))
			{
				ZONETOOL_WARNING("glass effect \"%s\" is not converted", effect.u.vfx->name);
				return nullptr;
			}

			return make_stub<target::FxEffectDef>(effect.u.vfx->name, allocator);
		}

		target::snd_alias_list_t* convert_sound(const SndAliasLookup sound, utils::memory::allocator& allocator)
		{
			if (!sound || !*sound || !sound::dump_used(sound))
			{
				return nullptr;
			}

			return make_stub<target::snd_alias_list_t>(sound, allocator);
		}

		void convert_def(const FxGlassDef& def, target::FxGlassDef& result, utils::memory::allocator& allocator)
		{
			result.halfThickness = def.halfThickness;
			std::memcpy(result.texVecs, def.texVecs, sizeof(result.texVecs));
			result.color.packed = def.color.packed;
			result.material = convert_material(def.material, allocator);
			result.materialShattered = convert_material(def.materialShattered, allocator);
			result.physPreset = make_stub<target::PhysPreset>("glass_chunk", allocator); // TODO: stock H1 preset
			add_csv_row("physpreset", "glass_chunk", true);
			result.pieceBreakEffect = convert_effect(def.pieceBreakEffect, allocator);
			result.shatterEffect = convert_effect(def.shatterEffect, allocator);
			result.shatterSmallEffect = convert_effect(def.shatterSmallEffect, allocator);
			result.crackDecalEffect = convert_effect(def.crackDecalEffect, allocator);
			result.damagedSound = convert_sound(def.damagedSound, allocator);
			result.destroyedSound = convert_sound(def.destroyedSound, allocator);
			result.destroyedQuietSound = convert_sound(def.destroyedQuietSound, allocator);
			result.invHighMipRadius = def.highMipRadiusInvSq;
			result.shatteredInvHighMipRadius = def.shatteredHighMipRadiusInvSq;
			result.numCrackRings = def.numCrackRings;
			result.isOpaque = def.isOpaque;
		}
	}

	void dump(FxWorld* asset)
	{
		utils::memory::allocator allocator;
		const auto& source = asset->glassSys;
		record_glass_pieces(source);

		target::FxWorld world{};
		world.name = allocator.duplicate_string(convert_map_name(asset->name));

		auto& glass = world.glassSys;
		glass.time = source.time;
		glass.prevTime = source.prevTime;
		glass.defCount = source.defCount;
		glass.pieceLimit = source.pieceLimit;
		glass.pieceWordCount = source.pieceWordCount;
		glass.cellCount = source.cellCount;
		glass.activePieceCount = source.activePieceCount;
		glass.firstFreePiece = source.firstFreePiece;
		glass.geoDataLimit = source.geoDataLimit;
		glass.geoDataCount = source.geoDataCount;
		glass.initGeoDataCount = source.initGeoDataCount;
		glass.needToCompactData = source.needToCompactData;
		glass.initCount = source.initCount;
		glass.effectChanceAccum = source.effectChanceAccum;
		glass.lastPieceDeletionTime = source.lastPieceDeletionTime;
		glass.initPieceCount = source.initPieceCount;

		glass.defs = allocator.allocate_array<target::FxGlassDef>(glass.defCount);
		for (auto i = 0u; i < glass.defCount; i++)
		{
			convert_def(source.defs[i], glass.defs[i], allocator);
		}

		glass.piecePlaces = copy_array<target::FxGlassPiecePlace>(source.piecePlaces, glass.pieceLimit, allocator);
		glass.pieceStates = copy_array<target::FxGlassPieceState>(source.pieceStates, glass.pieceLimit, allocator);
		glass.pieceDynamics = allocator.allocate_array<target::FxGlassPieceDynamics>(glass.pieceLimit);
		glass.geoData = copy_array<target::FxGlassGeometryData>(source.geoData, glass.geoDataLimit, allocator);
		glass.isInUse = copy_array<unsigned int>(source.isInUse, glass.pieceWordCount, allocator);
		glass.cellBits = copy_array<unsigned int>(source.cellBits, glass.pieceWordCount * glass.cellCount, allocator);
		glass.visData = copy_array<unsigned char>(source.visData, (glass.pieceLimit + 15) & 0xFFFFFFF0, allocator);
		glass.linkOrg = reinterpret_cast<float(*)[3]>(copy_array<vec3_t>(source.linkOrg, glass.pieceLimit, allocator));
		glass.halfThickness = copy_array<float>(source.halfThickness, (glass.pieceLimit + 3) & 0xFFFFFFFC, allocator);
		glass.lightingHandles = copy_array<unsigned short>(source.lightingHandles, glass.initPieceCount, allocator);
		glass.initGeoData = copy_array<target::FxGlassGeometryData>(source.initGeoData, glass.initGeoDataCount, allocator);
		glass.initPieceStates = copy_array<target::FxGlassInitPieceState>(source.initPieceStates, glass.initPieceCount, allocator);

		target::fx_world::dump(&world);
		add_csv_row("fx_map", world.name);
	}

	void dump_glass(GlassWorld* asset)
	{
		utils::memory::allocator allocator;

		target::GlassWorld world{};
		world.name = allocator.duplicate_string(convert_map_name(asset->name));

		if (const auto* source = asset->g_glassData)
		{
			auto* data = allocator.allocate<target::G_GlassData>();
			data->pieceCount = source->pieceCount;
			data->damageToWeaken = source->damageToWeaken;
			data->damageToDestroy = source->damageToDestroy;
			data->glassNameCount = source->glassNameCount;
			data->glassPieces = copy_array<target::G_GlassPiece>(source->glassPieces, data->pieceCount, allocator);
			data->glassNames = allocator.allocate_array<target::G_GlassName>(data->glassNameCount);
			for (auto i = 0u; i < data->glassNameCount; i++)
			{
				const auto& name = source->glassNames[i];
				data->glassNames[i].nameStr = name.nameStr;
				data->glassNames[i].pieceCount = name.pieceCount;
				data->glassNames[i].pieceIndices = copy_array<unsigned short>(name.pieceIndices, name.pieceCount, allocator);
			}

			world.g_glassData = data;
		}

		target::glass_world::dump(&world);
		add_csv_row("glass_map", world.name);
	}

	const std::vector<glass_piece_bounds>& glass_pieces()
	{
		return dumped_glass_pieces;
	}
}
