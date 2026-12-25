#include <std_include.hpp>
#include "navmesh.hpp"

namespace zonetool::sat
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
					walk.array(resource.pGraphBuffer, resource.graphSize, 7);
					walk.array(resource.pWorkingGraph, resource.bDockable ? resource.graphSize : 0, 7);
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
							walk.shared_array(hulls[j].m_Boundaries, hulls[j].m_NumBoundaries, 3);
						}
					}
				}
			}

			walk.array(asset.unknown28, asset.numObstacleBounds, 3);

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

			walk.array(asset.autogenLinks, asset.numAutogenLinks, 3);
			if (const auto debug = walk.array(asset.debugData, 1, 7))
			{
				walk.array(debug->unknown8, debug->unknown0Count, 3);
				if (const auto meshes = walk.array(debug->meshes, debug->meshCount, 7))
				{
					for (auto i = 0; i < debug->meshCount; i++)
					{
						walk.array(meshes[i].triangles, meshes[i].triangleCount, 1);
						walk.array(meshes[i].vertices, meshes[i].vertexCount, 3);
					}
				}
				walk.array(debug->unknown28, debug->unknown20Count, 3);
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
