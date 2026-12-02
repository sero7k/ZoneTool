#include <std_include.hpp>

#include "../include.hpp"
#include "glassworld.hpp"

namespace zonetool::iw8::converter::iw9::glassworld
{
	namespace
	{
		zonetool::iw9::SpatialPartition_Tree* convert_spatial_tree(const SpatialPartition_Tree* tree, const unsigned int piece_count, const char* name,
			utils::memory::allocator& allocator)
		{
			if (!tree)
			{
				return nullptr;
			}

			const auto converted = allocator.allocate<zonetool::iw9::SpatialPartition_Tree>();
			if (!tree->treeSize)
			{
				converted->alwaysList = tree->alwaysList;
				converted->alwaysListLength = tree->alwaysListLength;
				return converted;
			}

			ZONETOOL_WARNING("glass_map \"%s\": the spatial tree nodes are replaced by an always list of all %u pieces", name, piece_count);
			converted->alwaysList = allocator.allocate_array<unsigned int>(piece_count);
			converted->alwaysListLength = piece_count;
			for (auto i = 0u; i < piece_count; i++)
			{
				converted->alwaysList[i] = i;
			}

			return converted;
		}

		zonetool::iw9::G_GlassData* convert_glass_data(const G_GlassData* data, const char* name, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(zonetool::iw9::G_GlassPiece) == sizeof(G_GlassPiece));

			if (!data)
			{
				return nullptr;
			}

			const auto converted = allocator.allocate<zonetool::iw9::G_GlassData>();
			converted->glassPieces = reinterpret_cast<zonetool::iw9::G_GlassPiece*>(data->glassPieces);
			converted->pieceCount = data->pieceCount;
			converted->damageToWeaken = data->damageToWeaken;
			converted->damageToDestroy = data->damageToDestroy;
			converted->glassNameCount = data->glassNameCount;
			converted->glassNames = allocator.allocate_array<zonetool::iw9::G_GlassName>(data->glassNameCount);
			for (auto i = 0u; data->glassNames && i < data->glassNameCount; i++)
			{
				const auto& glass_name = data->glassNames[i];
				auto& result = converted->glassNames[i];
				result.nameStr = glass_name.nameStr;
				result.name = glass_name.name;
				result.pieceCount = glass_name.pieceCount;
				result.pieceIndices = glass_name.pieceIndices;
			}

			converted->spatialTree = convert_spatial_tree(data->spatialTree, data->pieceCount, name, allocator);
			return converted;
		}
	}

	zonetool::iw9::GlassWorld* convert(GlassWorld* asset, utils::memory::allocator& allocator)
	{
		const auto converted = allocator.allocate<zonetool::iw9::GlassWorld>();
		converted->name = zonetool::iw9::xhash_named(map_name(asset->name));
		converted->g_glassData = convert_glass_data(asset->g_glassData, asset->name, allocator);
		return converted;
	}

	void dump(GlassWorld* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		zonetool::iw9::glass_world::dump(converted);
		add_csv_row("glass_map", zonetool::iw9::xhash_name(converted->name));
	}
}
