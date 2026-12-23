#include <std_include.hpp>
#include "../include.hpp"
#include "glass.hpp"
#include "sound.hpp"
#include "world_material.hpp"

#include <iw7/assets/fxworld.hpp>
#include <iw7/assets/glassworld.hpp>

namespace zonetool::t7
{
	namespace converter::iw7::glass
	{
		namespace
		{
			namespace target = zonetool::iw7;

			constexpr auto runtime_pieces = 512u;
			constexpr auto geo_data_per_piece = 8u;
			constexpr auto max_defs = 256u;
			constexpr auto vertex_scale = 32.0f;
			constexpr auto high_mip_radius_per_texel = 52.189148f;

			const Glasses* find_glasses(const GfxWorld* world)
			{
				const auto* glasses = world ? find_asset<Glasses>(ASSET_TYPE_GLASSES, world->name) : nullptr;
				return glasses && glasses->glasses ? glasses : nullptr;
			}

			bool convertible(const Glass& pane)
			{
				return pane.def && pane.def->material && pane.verts && pane.vertCount >= 3 && pane.vertCount <= 32;
			}

			target::Material* material_reference(const Material* material, utils::memory::allocator& allocator)
			{
				auto* reference = allocator.allocate<target::Material>();
				reference->name = allocator.duplicate_string(world_material::get_model(material).name);
				return reference;
			}

			target::FxCombinedDef vfx_reference(const char* name, utils::memory::allocator& allocator)
			{
				target::FxCombinedDef effect{};
				effect.type = target::FX_COMBINED_VFX;
				effect.u.vfx = allocator.allocate<target::ParticleSystemDef>();
				effect.u.vfx->name = name;
				return effect;
			}

			const char* sound_name(const char* alias, const char* stock, utils::memory::allocator& allocator)
			{
				const auto played = alias ? sound::use(alias, false) : std::nullopt;
				return played ? allocator.duplicate_string(played->name) : stock;
			}

			void convert_def(const Glass& pane, target::FxGlassDef& def, utils::memory::allocator& allocator)
			{
				const auto& source = *pane.def;
				const auto scale = pane.texCoordScale / vertex_scale;
				def.halfThickness = source.halfThickness;
				def.texVecs[0][0] = scale;
				def.texVecs[1][1] = -scale;
				def.color.packed = 0xFFFFFFFF;
				def.material = material_reference(source.material, allocator);
				def.materialShattered = material_reference(source.materialCracked ? source.materialCracked : source.material, allocator);
				def.physicsAsset = allocator.allocate<target::PhysicsAsset>();
				def.physicsAsset->name = "glasschunkdummydefault"; // TODO: stock IW7 glass physics and vfx by name
				def.pieceBreakEffect = vfx_reference("vfx/code/glass/glass_shatter_piece", allocator);
				def.shatterEffect = vfx_reference("vfx/code/glass/glass_shatter_64x64", allocator);
				def.shatterSmallEffect = vfx_reference("vfx/code/glass/glass_shatter_32x32", allocator);
				def.damagedSound = sound_name(source.crackSound, "glass_pane_shatter", allocator);
				def.destroyedSound = sound_name(source.shatterSound, "glass_pane_blowout", allocator);
				def.destroyedQuietSound = def.destroyedSound;
				def.highMipRadiusInvSq = high_mip_radius_per_texel * scale;
				def.shatteredHighMipRadiusInvSq = 1.0f;
				def.numCrackRings = -1;
			}

			void axis_to_quat(const float (&axis)[3][3], float* quat)
			{
				const float squares[4] =
				{
					1.0f + axis[0][0] - axis[1][1] - axis[2][2], 1.0f - axis[0][0] + axis[1][1] - axis[2][2],
					1.0f - axis[0][0] - axis[1][1] + axis[2][2], 1.0f + axis[0][0] + axis[1][1] + axis[2][2],
				};
				const auto largest = std::max_element(std::begin(squares), std::end(squares)) - std::begin(squares);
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

			void convert_piece(const Glass& pane, const unsigned char def_index, const unsigned short index,
				target::FxGlassInitPieceState& piece, std::vector<target::FxGlassGeometryData>& geometry)
			{
				axis_to_quat(pane.axis, piece.frame.quat);
				std::memcpy(piece.frame.origin, pane.center, sizeof(pane.center));

				auto area_x2 = 0.0f;
				for (auto i = 0u; i < pane.vertCount; i++)
				{
					const auto& vert = pane.verts[i];
					const auto& next = pane.verts[(i + 1) % pane.vertCount];
					area_x2 += vert[0] * next[1] - next[0] * vert[1];
					piece.radius = std::max(piece.radius, std::hypot(vert[0], vert[1]));

					target::FxGlassGeometryData data{};
					data.vert.x = static_cast<short>(std::lround(std::clamp(vert[0] * vertex_scale, -32767.0f, 32767.0f)));
					data.vert.y = static_cast<short>(std::lround(std::clamp(vert[1] * vertex_scale, -32767.0f, 32767.0f)));
					geometry.push_back(data);
				}

				piece.areaX2 = std::fabs(area_x2);
				piece.supportMask = ~0u << (32u - pane.vertCount);
				piece.lightingIndex = index;
				piece.defIndex = def_index;
				piece.vertCount = pane.vertCount;
			}

			void dump_glass_world(const std::string& name, const unsigned int piece_count, utils::memory::allocator& allocator)
			{
				target::G_GlassData data{};
				data.pieceCount = piece_count;
				data.glassPieces = allocator.allocate_array<target::G_GlassPiece>(piece_count);

				target::GlassWorld world{};
				world.name = name.data();
				world.g_glassData = &data;
				target::glass_world::dump(&world);
			}
		}

		std::vector<const Material*> materials(const GfxWorld* world)
		{
			std::vector<const Material*> result;
			if (const auto* glasses = find_glasses(world))
			{
				for (auto i = 0u; i < glasses->glassCount; i++)
				{
					if (!convertible(glasses->glasses[i]))
					{
						continue;
					}

					for (const auto* material : { glasses->glasses[i].def->material, glasses->glasses[i].def->materialCracked })
					{
						if (material && std::ranges::find(result, material) == result.end())
						{
							result.push_back(material);
						}
					}
				}
			}

			return result;
		}

		void dump(const GfxWorld* world, const std::string& name)
		{
			utils::memory::allocator allocator;
			std::vector<target::FxGlassDef> defs;
			std::vector<target::FxGlassInitPieceState> pieces;
			std::vector<target::FxGlassGeometryData> geometry;
			std::map<std::pair<const GlassDef*, float>, unsigned char> def_indices;

			const auto* glasses = find_glasses(world);
			const auto count = glasses ? glasses->glassCount : 0u;
			for (auto i = 0u; i < count; i++)
			{
				const auto& pane = glasses->glasses[i];
				const auto key = std::make_pair(static_cast<const GlassDef*>(pane.def), pane.texCoordScale);
				if (!convertible(pane) || (!def_indices.contains(key) && defs.size() == max_defs))
				{
					ZONETOOL_WARNING("glass: pane %u is not converted", i);
					continue;
				}

				const auto [entry, added] = def_indices.try_emplace(key, static_cast<unsigned char>(defs.size()));
				if (added)
				{
					convert_def(pane, defs.emplace_back(), allocator);
				}

				const auto index = static_cast<unsigned short>(pieces.size());
				convert_piece(pane, entry->second, index, pieces.emplace_back(), geometry);
			}

			const auto piece_count = static_cast<unsigned int>(pieces.size());
			target::FxWorld fx_world{};
			fx_world.name = name.data();
			if (piece_count)
			{
				auto& glass = fx_world.glassSys;
				glass.defCount = static_cast<unsigned int>(defs.size());
				glass.pieceLimit = piece_count + runtime_pieces;
				glass.pieceWordCount = (glass.pieceLimit + 31) / 32;
				glass.initPieceCount = piece_count;
				glass.cellCount = 2;
				glass.firstFreePiece = 0xFFFF;
				glass.geoDataLimit = glass.pieceLimit * geo_data_per_piece;
				glass.initGeoDataCount = static_cast<unsigned int>(geometry.size());
				glass.defs = defs.data();
				glass.initPieceStates = pieces.data();
				glass.initGeoData = geometry.data();
				glass.lightingHandles = allocator.allocate_array<unsigned short>(piece_count);
			}

			target::fx_world::dump(&fx_world);
			dump_glass_world(name, piece_count, allocator);
			ZONETOOL_INFO("glass: %u of %u BO3 panes converted, %zu glass defs", piece_count, count, defs.size());
		}
	}
}
