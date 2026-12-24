#include <std_include.hpp>
#include "../converter.hpp"

namespace zonetool::jup::converter::t10::navmesh
{
	namespace
	{
		namespace target = zonetool::t10;

		template <typename To, typename From>
		To* convert_same_array(const From* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(To) == sizeof(From));
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<To>(count);
			std::memcpy(result, source, count * sizeof(To));
			return result;
		}

		target::nav_boundary_plane_s* convert_boundaries(const nav_boundary_plane_s* source, const int count, utils::memory::allocator& allocator)
		{
			return convert_same_array<target::nav_boundary_plane_s>(source, count, allocator);
		}

		target::nav_resource_s* convert_resources(const NavMeshData* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate_array<target::nav_resource_s>(asset->numNavResources);
			for (auto i = 0; i < asset->numNavResources; i++)
			{
				const auto& resource = asset->navResources[i];
				auto& converted = result[i];
				converted.targetName = resource.targetName;
				converted.modelIdx = resource.modelIdx;
				converted.targetEntNum = resource.targetEntNum;
				converted.graphSize = resource.graphSize;
				std::memcpy(&converted.localOffsetPos, &resource.localOffsetPos, sizeof(converted.localOffsetPos));
				std::memcpy(&converted.localOffsetRot, &resource.localOffsetRot, sizeof(converted.localOffsetRot));
				converted.offsetLayer = resource.offsetLayer;
				converted.buildError = resource.buildError;
				converted.layerFlags = resource.layerFlags;
				converted.bDockable = resource.bDockable;
				converted.bIsVolume = resource.bIsVolume;
				converted.pGraphBuffer = resource.pGraphBuffer;
				converted.pWorkingGraph = resource.pWorkingGraph;
			}

			return result;
		}

		target::nav_obstacle_bounds_s* convert_obstacle_bounds(const NavMeshData* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate_array<target::nav_obstacle_bounds_s>(asset->numObstacleBounds);
			for (auto i = 0; i < asset->numObstacleBounds; i++)
			{
				const auto& bounds = asset->obstacleBounds[i];
				result[i].m_NumHulls = bounds.m_NumHulls;
				result[i].m_Hulls = convert_same_array<target::nav_obstacle_hull_s>(bounds.m_Hulls, bounds.m_NumHulls, allocator);
				for (auto j = 0; j < bounds.m_NumHulls; j++)
				{
					auto& hull = result[i].m_Hulls[j];
					hull.m_Boundaries = convert_boundaries(bounds.m_Hulls[j].m_Boundaries, hull.m_NumBoundaries, allocator);
				}
			}

			return result;
		}

		target::nav_link_creation_data_s* convert_links(const NavMeshData* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate_array<target::nav_link_creation_data_s>(asset->numLinkCreationData);
			for (auto i = 0; i < asset->numLinkCreationData; i++)
			{
				const auto& link = asset->linkCreationData[i];
				auto& converted = result[i];
				std::memcpy(&converted.m_Start, &link.m_Start, sizeof(converted.m_Start));
				std::memcpy(&converted.m_End, &link.m_End, sizeof(converted.m_End));
				converted.m_Animscript = link.m_Animscript;
				converted.m_Target = link.m_Target;
				converted.m_Parent = link.m_Parent;
				converted.m_UsageFlags = link.m_UsageFlags;
				converted.m_LayerFlags = 0xFFFFFFFF; // all layers
				converted.m_PenaltyMult = link.m_PenaltyMult;
				converted.m_bBidirectional = link.m_bBidirectional;
			}

			return result;
		}

		target::NavMeshData* convert(const NavMeshData* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::NavMeshData>();
			result->name.value = asset->name.value;
			result->version = asset->version;

			result->numNavResources = asset->numNavResources;
			result->navResources = convert_resources(asset, allocator);

			result->numObstacleBounds = asset->numObstacleBounds;
			result->obstacleBounds = convert_obstacle_bounds(asset, allocator);

			result->numGlassBounds = asset->numGlassBounds;
			result->glassBounds = convert_same_array<target::nav_glass_bounds_s>(asset->glassBounds, asset->numGlassBounds, allocator);
			for (auto i = 0; i < asset->numGlassBounds; i++)
			{
				auto& glass = result->glassBounds[i];
				glass.m_Boundaries = convert_boundaries(asset->glassBounds[i].m_Boundaries, glass.m_NumBoundaries, allocator);
			}

			result->numModifiers = asset->numModifiers;
			result->modifiers = convert_same_array<target::nav_modifier_s>(asset->modifiers, asset->numModifiers, allocator);
			for (auto i = 0; i < asset->numModifiers; i++)
			{
				auto& modifier = result->modifiers[i];
				modifier.m_Boundaries = convert_boundaries(asset->modifiers[i].m_Boundaries, modifier.m_NumBoundaries, allocator);
			}

			result->numLinkCreationData = asset->numLinkCreationData;
			result->linkCreationData = convert_links(asset, allocator);

			result->numVolumeSeeds = asset->numVolumeSeeds;
			result->volumeSeeds = convert_same_array<vec3_t>(asset->volumeSeeds, asset->numVolumeSeeds, allocator);
			result->numRawVolumes = asset->numRawVolumes;
			result->rawVolumes = convert_same_array<target::nav_raw_volume_s>(asset->rawVolumes, asset->numRawVolumes, allocator);
			result->numRawCustomVolumes = asset->numRawCustomVolumes;
			result->rawCustomVolumes = convert_same_array<target::nav_raw_custom_volume_s>(asset->rawCustomVolumes, asset->numRawCustomVolumes, allocator);
			for (auto i = 0; i < asset->numRawCustomVolumes; i++)
			{
				auto& volume = result->rawCustomVolumes[i];
				volume.m_Tris = convert_same_array<target::nav_raw_custom_volume_tri_s>(asset->rawCustomVolumes[i].m_Tris, volume.m_NumTris, allocator);
			}

			static_assert(sizeof(target::nav_misc_s) == sizeof(nav_misc_s));
			std::memcpy(&result->miscData, &asset->miscData, sizeof(result->miscData));

			if (asset->unknownA8Count)
			{
				ZONETOOL_WARNING("navmesh \"%s\": %d generated links are not converted", xhash_name(asset->name).data(), asset->unknownA8Count);
			}

			return result;
		}
	}

	void dump(NavMeshData* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::nav_mesh::dump(converted);
		add_server_asset(target::type_to_string(target::ASSET_TYPE_NAVMESH), target::get_asset_name(target::ASSET_TYPE_NAVMESH, converted));
	}
}
