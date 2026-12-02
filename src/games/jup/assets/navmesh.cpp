#include <std_include.hpp>
#include "navmesh.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_nav_mesh(Walk walk, NavMeshData& asset)
		{
			if (const auto resources = walk.array(asset.navResources, asset.numNavResources, 7))
			{
				for (auto i = 0; i < asset.numNavResources; i++)
				{
					auto& resource = resources[i];
					walk.script_string(resource.targetName);
					walk.array(resource.pGraphBuffer, resource.graphSize, 3);
					walk.array(resource.pWorkingGraph, resource.bDockable ? resource.graphSize : 0, 3);
				}
			}

			if (const auto bounds = walk.array(asset.obstacleBounds, asset.numObstacleBounds, 7))
			{
				for (auto i = 0; i < asset.numObstacleBounds; i++)
				{
					if (const auto hulls = walk.array(bounds[i].m_Hulls, bounds[i].m_NumHulls, 7))
					{
						for (auto j = 0; j < bounds[i].m_NumHulls; j++)
						{
							walk.array(hulls[j].m_Boundaries, hulls[j].m_NumBoundaries, 3);
						}
					}
				}
			}

			if (const auto glass = walk.array(asset.glassBounds, asset.numGlassBounds, 7))
			{
				for (auto i = 0; i < asset.numGlassBounds; i++)
				{
					walk.array(glass[i].m_Boundaries, glass[i].m_NumBoundaries, 3);
				}
			}

			if (const auto modifiers = walk.array(asset.modifiers, asset.numModifiers, 7))
			{
				for (auto i = 0; i < asset.numModifiers; i++)
				{
					auto& modifier = modifiers[i];
					walk.array(modifier.m_Boundaries, modifier.m_NumBoundaries, 3);
					walk.script_string(modifier.m_TargetName);
					walk.script_string(modifier.m_Target);
					walk.script_string(modifier.m_ScriptNoteworthy);
					walk.script_string(modifier.m_ScriptLinkName);
				}
			}

			if (const auto links = walk.array(asset.linkCreationData, asset.numLinkCreationData, 3))
			{
				for (auto i = 0; i < asset.numLinkCreationData; i++)
				{
					walk.script_string(links[i].m_Animscript);
					walk.script_string(links[i].m_Target);
					walk.script_string(links[i].m_Parent);
				}
			}

			walk.array(asset.volumeSeeds, asset.numVolumeSeeds, 3);
			walk.array(asset.rawVolumes, asset.numRawVolumes, 3);

			if (const auto volumes = walk.array(asset.rawCustomVolumes, asset.numRawCustomVolumes, 7))
			{
				for (auto i = 0; i < asset.numRawCustomVolumes; i++)
				{
					walk.array(volumes[i].m_Tris, volumes[i].m_NumTris, 3);
				}
			}

			walk.array(asset.unknownB0, asset.unknownA8Count * 0x38, 3);
			if (const auto unknown = walk.array(asset.unknownB8, 1, 7))
			{
				walk.array(unknown->unknown8, unknown->unknown0Count * 0x28, 3);
				if (const auto entries = walk.array(unknown->unknown18, unknown->unknown10Count, 7))
				{
					for (auto i = 0; i < unknown->unknown10Count; i++)
					{
						walk.array(entries[i].unknown8, entries[i].unknown0Count * 3, 1);
						walk.array(entries[i].unknown18, entries[i].unknown10Count, 3);
					}
				}
				walk.array(unknown->unknown28, unknown->unknown20Count * 0x28, 3);
			}
		}
	}

	template <typename Walk>
	void nav_mesh::walk(Walk walk, NavMeshData& asset)
	{
		walk_nav_mesh(walk, asset);
	}

	template class walked_asset<nav_mesh, NavMeshData, ASSET_TYPE_NAVMESH>;
}
