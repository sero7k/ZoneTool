#include <std_include.hpp>

#include "../include.hpp"
#include "dynentitylist.hpp"
#include "xmodel.hpp"

namespace zonetool::jup::converter::t10::dynentitylist
{
	namespace
	{
		namespace target = zonetool::t10;

		template <typename T>
		T* copy_array(const T* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, count * sizeof(T));
			return result;
		}

		target::DynEntityType convert_type(const DynEntityType type)
		{
			switch (type)
			{
			case DYNENT_TYPE_CLUTTER: return target::DYNENT_TYPE_CLUTTER;
			case DYNENT_TYPE_CLUTTER_NOSHADOW: return target::DYNENT_TYPE_CLUTTER_NOSHADOW;
			case DYNENT_TYPE_SCRIPTABLEINST: return target::DYNENT_TYPE_SCRIPTABLEINST;
			case DYNENT_TYPE_SCRIPTABLEPHYSICS: return target::DYNENT_TYPE_SCRIPTABLEPHYSICS;
			default: return target::DYNENT_TYPE_INVALID;
			}
		}

		void convert_def(const DynEntityDef& source, target::DynEntityDef& result, const std::string& list_name, utils::memory::allocator& allocator)
		{
			if (source.baseModel)
			{
				result.baseModel = xmodel::reference(source.baseModel, allocator);
			}

			if (source.linkTo)
			{
				result.linkTo = allocator.allocate<target::ClientEntityLinkToDef>();
				std::memcpy(result.linkTo, source.linkTo, sizeof(target::ClientEntityLinkToDef));
			}

			std::memcpy(&result.initialPose, &source.initialPose, sizeof(result.initialPose));
			result.spatialNode.spatialNodeNext = source.spatialNode.spatialNodeNext;
			result.spatialPartitionIndex = source.spatialPartitionIndex;
			std::memcpy(result.clientId, source.clientId, sizeof(result.clientId));
			result.scriptableMapIndex = source.scriptableMapIndex == 500000 ? 0xFFFFFFFF : source.scriptableMapIndex; // none: jae 0x80096D6
			std::memcpy(result.dynEntityListId, source.dynEntityListId, sizeof(result.dynEntityListId));
			result.scriptableSubIndex = source.scriptableSubIndex;
			result.transientIndexStored = source.transientIndexStored;
			result.scriptableMaxPartCount = source.scriptableMaxPartCount;
			result.spawnActive = source.spawnActive;
			result.collisionFlags = source.collisionFlags;
			result.isTransient = source.isTransient;
			result.transientZoneLoaded = source.transientZoneLoaded;
			result.unknown4B = source.unknown51;
			result.clientActiveMask = source.clientActiveMask;
			result.type = convert_type(source.type);
			result.priority = source.priority;

			if (source.basis || source.brushModel || source.noPhysics || source.distantShadows || source.noSpotShadows || source.unknown50)
			{
				ZONETOOL_WARNING("dynentitylist \"%s\": a dynent has a field that T10 has no proven slot for, the field is dropped", list_name.data());
			}
		}

		target::SpatialPartition_TransientPopulation* convert_population(const SpatialPartition_TransientPopulation* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::SpatialPartition_TransientPopulation>();
			result->buckets = reinterpret_cast<target::SpatialPartition_Population_Node*>(copy_array(source->buckets, source->partitionCount, allocator));
			result->bucketTails = reinterpret_cast<target::SpatialPartition_Population_Node*>(copy_array(source->bucketTails, source->partitionCount, allocator));
			result->partitionIds = copy_array(source->partitionIds, source->partitionCount, allocator);
			result->partitionCount = source->partitionCount;
			result->currentPopulation = source->currentPopulation;
			return result;
		}

		target::DynEntityList* convert(const DynEntityList* asset, utils::memory::allocator& allocator)
		{
			const auto list_name = xhash_name(asset->name);
			if (asset->dynEntCount[1])
			{
				ZONETOOL_WARNING("dynentitylist \"%s\": %u dynents of the second list are not converted, T10 has one list", list_name.data(), asset->dynEntCount[1]);
			}

			const auto result = allocator.allocate<target::DynEntityList>();
			result->name.value = asset->name.value;
			result->dynEntCount = asset->dynEntCount[0];
			if (asset->dynEntDefList[0] && result->dynEntCount)
			{
				result->dynEntDefList = allocator.allocate_array<target::DynEntityDef>(result->dynEntCount);
				for (auto i = 0u; i < result->dynEntCount; i++)
				{
					convert_def(asset->dynEntDefList[0][i], result->dynEntDefList[i], list_name, allocator);
				}
			}

			for (auto i = 0; i < 2; i++)
			{
				result->dynEntSpatialPopulation[i] = convert_population(asset->dynEntSpatialPopulation[i], allocator);
			}

			result->dynEntNoSpatialList = {asset->dynEntNoSpatialList.spatialNodeNext};
			result->dynEntNoSpatialListTail = {asset->dynEntNoSpatialListTail.spatialNodeNext};
			return result;
		}
	}

	void dump(DynEntityList* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::dyn_entity_list::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_DYN_ENTITY_LIST), target::get_asset_name(target::ASSET_TYPE_DYN_ENTITY_LIST, converted));
	}
}
