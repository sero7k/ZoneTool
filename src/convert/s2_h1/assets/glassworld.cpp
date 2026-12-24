#include <std_include.hpp>

#include "../include.hpp"
#include "glassworld.hpp"

#include <h1/assets/glassworld.hpp>

namespace zonetool::s2::converter::h1::glassworld
{
	namespace
	{
		static_assert(sizeof(G_GlassPiece) == sizeof(zonetool::h1::G_GlassPiece));
	}

	void dump(GlassWorld* asset)
	{
		utils::memory::allocator allocator;
		zonetool::h1::G_GlassData glass_data{};
		if (const auto* source = asset->g_glassData)
		{
			glass_data.pieceCount = source->pieceCount;
			glass_data.damageToWeaken = source->damageToWeaken;
			glass_data.damageToDestroy = source->damageToDestroy;
			if (source->pieceCount && source->glassPieces)
			{
				glass_data.glassPieces = reinterpret_cast<zonetool::h1::G_GlassPiece*>(source->glassPieces);
			}

			glass_data.glassNameCount = source->glassNameCount;
			if (source->glassNameCount && source->glassNames)
			{
				glass_data.glassNames = allocator.allocate_array<zonetool::h1::G_GlassName>(source->glassNameCount);
				for (auto i = 0u; i < source->glassNameCount; i++)
				{
					glass_data.glassNames[i].nameStr = const_cast<char*>(source->glassNames[i].nameStr);
					glass_data.glassNames[i].pieceCount = source->glassNames[i].pieceCount;
					glass_data.glassNames[i].pieceIndices = source->glassNames[i].pieceIndices;
				}
			}
		}

		zonetool::h1::GlassWorld new_asset{};
		new_asset.name = asset->name;
		new_asset.g_glassData = &glass_data;
		zonetool::h1::glass_world::dump(&new_asset);
		add_csv_row("glass_map", new_asset.name);
	}
}
