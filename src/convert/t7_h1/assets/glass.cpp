#include <std_include.hpp>
#include "glass.hpp"
#include "effects.hpp"
#include "sound.hpp"

#include <h1/assets/fxworld.hpp>
#include <h1/assets/glassworld.hpp>

namespace zonetool::t7::converter::h1::glass
{
	namespace
	{
		using vec3 = std::array<float, 3>;

		constexpr auto runtime_pieces = 512u;
		constexpr auto geo_data_per_piece = 8u;
		constexpr std::size_t max_defs = 256;
		constexpr auto vertex_scale = 32.0f;
		constexpr auto high_mip_radius_per_texel = 52.189148f; // every IW7 pane of the maps ported before

		std::span<const Glass> get_panes(const map_source& source)
		{
			return source.glasses && source.glasses->glasses ? std::span<const Glass>(source.glasses->glasses, source.glasses->glassCount)
				: std::span<const Glass>{};
		}

		bool is_convertible(const Glass& pane)
		{
			return pane.def && pane.def->material && pane.verts && pane.vertCount >= 3 && pane.vertCount <= 32;
		}

		std::vector<const Glass*> convertible_panes(const map_source& source)
		{
			std::vector<const Glass*> result;
			std::set<std::pair<const GlassDef*, float>> defs;
			for (const auto& pane : get_panes(source))
			{
				if (!is_convertible(pane))
				{
					continue;
				}

				const std::pair<const GlassDef*, float> key(pane.def, pane.texCoordScale);
				if (defs.contains(key) || defs.size() < max_defs)
				{
					defs.insert(key);
					result.push_back(&pane);
				}
			}

			return result;
		}

		template <typename T>
		T* make_stub(const std::string& name, utils::memory::allocator& allocator)
		{
			if (name.empty())
			{
				return nullptr;
			}

			auto* stub = allocator.allocate<T>();
			stub->name = allocator.duplicate_string(name);
			return stub;
		}

		target::snd_alias_list_t* convert_sound(const char* alias, utils::memory::allocator& allocator)
		{
			return make_stub<target::snd_alias_list_t>(alias && *alias ? sound::use(alias) : "", allocator);
		}

		target::FxEffectDef* convert_effect(const std::initializer_list<const FxEffectDef*> choices, const std::string& stock_name,
			utils::memory::allocator& allocator)
		{
			for (const auto* effect : choices)
			{
				if (const auto name = effect ? effects::use(effect) : ""; !name.empty())
				{
					return make_stub<target::FxEffectDef>(name, allocator);
				}
			}

			ZONETOOL_WARNING("glass: a pane has no BO3 effect, it breaks with the stock effect \"%s\"", stock_name.data());
			add_csv_row("fx", stock_name, true); // TODO: a null effect crashes (0x1402F9EE0)
			return make_stub<target::FxEffectDef>(stock_name, allocator);
		}

		target::FxGlassDef convert_def(const Glass& pane, utils::memory::allocator& allocator)
		{
			const auto& source = *pane.def;
			const auto scale = pane.texCoordScale / vertex_scale;
			const auto* cracked = source.materialCracked ? source.materialCracked : source.material;

			target::FxGlassDef def{};
			def.halfThickness = source.halfThickness;
			def.texVecs[0][0] = scale;
			def.texVecs[1][1] = -scale;
			def.color.packed = 0xFFFFFFFF;
			def.material = make_stub<target::Material>(get_material_name(source.material), allocator);
			def.materialShattered = make_stub<target::Material>(get_material_name(cracked), allocator);
			add_csv_row("physpreset", "glass_chunk", true);
			def.physPreset = make_stub<target::PhysPreset>("glass_chunk", allocator); // TODO: stock H1 preset
			def.shatterEffect = convert_effect({source.fx60, source.fx58}, "vfx/code/func_glass_shatter_64x64", allocator);
			def.shatterSmallEffect = convert_effect({source.fx60, source.fx58}, "vfx/code/func_glass_shatter_32x32", allocator);
			def.pieceBreakEffect = convert_effect({source.fx58, source.fx60}, "vfx/code/func_glass_shatter_singlepiece", allocator);
			def.damagedSound = convert_sound(source.crackSound, allocator);
			def.destroyedSound = convert_sound(source.shatterSound, allocator);
			def.destroyedQuietSound = def.destroyedSound;
			def.invHighMipRadius = high_mip_radius_per_texel * scale;
			def.shatteredInvHighMipRadius = 1.0f;
			def.numCrackRings = -1;
			return def;
		}

		void axis_to_quat(const float (&axis)[3][3], float* quat)
		{
			const std::array squares
			{
				1.0f + axis[0][0] - axis[1][1] - axis[2][2], 1.0f - axis[0][0] + axis[1][1] - axis[2][2],
				1.0f - axis[0][0] - axis[1][1] + axis[2][2], 1.0f + axis[0][0] + axis[1][1] + axis[2][2],
			};
			const auto largest = std::ranges::max_element(squares) - squares.begin();
			const auto scale = 0.5f / std::sqrt(squares[largest]);
			quat[largest] = squares[largest] * scale;
			if (largest == 3)
			{
				quat[0] = (axis[1][2] - axis[2][1]) * scale;
				quat[1] = (axis[2][0] - axis[0][2]) * scale;
				quat[2] = (axis[0][1] - axis[1][0]) * scale;
				return;
			}

			const auto next = (largest + 1) % 3;
			const auto last = (largest + 2) % 3;
			quat[next] = (axis[largest][next] + axis[next][largest]) * scale;
			quat[last] = (axis[largest][last] + axis[last][largest]) * scale;
			quat[3] = (axis[next][last] - axis[last][next]) * scale;
		}

		short quantize(const float value)
		{
			return static_cast<short>(std::lround(std::clamp(value * vertex_scale, -32767.0f, 32767.0f)));
		}

		void add_piece(glass_build& glass, const Glass& pane, const unsigned char def_index)
		{
			target::FxGlassInitPieceState piece{};
			axis_to_quat(pane.axis, piece.frame.quat);
			std::ranges::copy(pane.center, piece.frame.origin);

			auto area_x2 = 0.0f;
			for (auto i = 0u; i < pane.vertCount; i++)
			{
				const auto& vert = pane.verts[i];
				const auto& next = pane.verts[(i + 1) % pane.vertCount];
				area_x2 += vert[0] * next[1] - next[0] * vert[1];
				piece.radius = std::max(piece.radius, std::hypot(vert[0], vert[1]));

				auto& data = glass.geometry.emplace_back();
				data.vert.x = quantize(vert[0]);
				data.vert.y = quantize(vert[1]);
			}

			piece.areaX2 = std::abs(area_x2);
			piece.supportMask = ~0u << (32u - pane.vertCount);
			piece.lightingIndex = static_cast<unsigned short>(glass.pieces.size());
			piece.defIndex = def_index;
			piece.vertCount = pane.vertCount;
			glass.pieces.push_back(piece);
		}

		void dump_fx_world(const std::string& name, glass_build& build, utils::memory::allocator& allocator)
		{
			target::FxWorld world{};
			world.name = name.data();
			if (!build.pieces.empty())
			{
				auto& glass = world.glassSys;
				const auto piece_count = static_cast<unsigned int>(build.pieces.size());
				glass.defCount = static_cast<unsigned int>(build.defs.size());
				glass.defs = build.defs.data();
				glass.pieceLimit = piece_count + runtime_pieces;
				glass.pieceWordCount = (glass.pieceLimit + 31) / 32;
				glass.cellCount = 2;
				glass.firstFreePiece = 0xFFFF;
				glass.geoDataLimit = glass.pieceLimit * geo_data_per_piece;
				glass.initGeoDataCount = static_cast<unsigned int>(build.geometry.size());
				glass.initGeoData = build.geometry.data();
				glass.initPieceCount = piece_count;
				glass.initPieceStates = build.pieces.data();
				glass.lightingHandles = allocator.allocate_array<unsigned short>(piece_count);

				glass.piecePlaces = allocator.allocate_array<target::FxGlassPiecePlace>(glass.pieceLimit); // zero filled at run time
				glass.pieceStates = allocator.allocate_array<target::FxGlassPieceState>(glass.pieceLimit);
				glass.pieceDynamics = allocator.allocate_array<target::FxGlassPieceDynamics>(glass.pieceLimit);
				glass.geoData = allocator.allocate_array<target::FxGlassGeometryData>(glass.geoDataLimit);
				glass.isInUse = allocator.allocate_array<unsigned int>(glass.pieceWordCount);
				glass.cellBits = allocator.allocate_array<unsigned int>(glass.pieceWordCount * glass.cellCount);
				glass.visData = allocator.allocate_array<unsigned char>((glass.pieceLimit + 15) & 0xFFFFFFF0);
				glass.linkOrg = reinterpret_cast<float(*)[3]>(allocator.allocate_array<target::vec3_t>(glass.pieceLimit));
				glass.halfThickness = allocator.allocate_array<float>((glass.pieceLimit + 3) & 0xFFFFFFFC);
			}

			target::fx_world::dump(&world);
			add_csv_row("fx_map", name);
		}

		void dump_glass_world(const std::string& name, const std::size_t piece_count, utils::memory::allocator& allocator)
		{
			target::G_GlassData data{};
			data.pieceCount = static_cast<unsigned int>(piece_count);
			data.glassPieces = allocator.allocate_array<target::G_GlassPiece>(piece_count);

			target::GlassWorld world{};
			world.name = name.data();
			world.g_glassData = &data;
			target::glass_world::dump(&world);
			add_csv_row("glass_map", name);
		}
	}

	std::string get_material_name(const Material* material) // pieces have model vertices (R_GlassMeshVertIter_Begin)
	{
		return std::string(material->name) + "_glass";
	}

	std::vector<piece_bounds> pieces(const map_source& source)
	{
		std::vector<piece_bounds> result;
		for (const auto* pane : convertible_panes(source))
		{
			auto& piece = result.emplace_back();
			piece.piece_index = static_cast<unsigned short>(result.size() - 1);
			const auto half_thickness = std::max(pane->def->halfThickness, 0.5f);
			for (const auto& vert : std::span(pane->verts, pane->vertCount))
			{
				for (const auto depth : {-half_thickness, half_thickness})
				{
					auto& point = piece.points.emplace_back();
					for (auto axis = 0; axis < 3; axis++)
					{
						point[axis] = pane->center[axis] + pane->axis[0][axis] * vert[0] + pane->axis[1][axis] * vert[1] + pane->axis[2][axis] * depth;
					}
				}
			}
		}

		return result;
	}

	void dump(const map_source& source)
	{
		utils::memory::allocator allocator;
		glass_build build;
		for (const auto* pane : convertible_panes(source))
		{
			const std::pair<const GlassDef*, float> key(pane->def, pane->texCoordScale);
			const auto [entry, added] = build.def_indices.try_emplace(key, static_cast<unsigned char>(build.defs.size()));
			if (added)
			{
				build.defs.push_back(convert_def(*pane, allocator));
			}

			add_piece(build, *pane, entry->second);
		}

		const auto converted = convertible_panes(source);
		for (const auto& pane : get_panes(source))
		{
			if (pane.vertCount && !std::ranges::contains(converted, &pane))
			{
				ZONETOOL_WARNING("glass: the pane at %g %g %g is left out, material \"%s\", %u verts, %zu glass defs", pane.center[0], pane.center[1],
					pane.center[2], pane.def && pane.def->material ? pane.def->material->name : "", pane.vertCount, build.defs.size());
			}
		}

		const auto name = bsp_name(source);
		dump_fx_world(name, build, allocator);
		dump_glass_world(name, build.pieces.size(), allocator);
		ZONETOOL_INFO("glass: %zu of %zu BO3 panes converted, %zu glass defs", build.pieces.size(), get_panes(source).size(), build.defs.size());
	}
}
