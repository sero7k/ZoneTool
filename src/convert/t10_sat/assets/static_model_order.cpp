#include <std_include.hpp>
#include "static_model_order.hpp"

namespace zonetool::t10::converter::sat::static_model_order
{
	namespace
	{
		target::StaticModelKind get_kind(const GfxWorldStaticModels& smodels, const GfxWorldStaticModelCollection& collection)
		{
			if (collection.flags & STATIC_MODEL_COLLECTION_FLAG_CLUTTER)
			{
				return target::STATIC_MODEL_KIND_CLUTTER;
			}

			if (collection.flags & STATIC_MODEL_COLLECTION_FLAG_SPLINED)
			{
				return target::STATIC_MODEL_KIND_SPLINED;
			}

			const auto* indirections = smodels.modelStaticIndirection;
			return collection.instanceCount && indirections && get_moving_instance(indirections[collection.firstInstance])
				? target::STATIC_MODEL_KIND_MOVING
				: target::STATIC_MODEL_KIND_NORMAL;
		}

		order make_order(const GfxWorldStaticModels& smodels)
		{
			order result{};
			if (!smodels.collections)
			{
				return result;
			}

			for (auto i = 0u; i < smodels.collectionCount; i++)
			{
				result.kinds.push_back(get_kind(smodels, smodels.collections[i]));
			}

			result.target_collections.resize(smodels.collectionCount);
			result.target_instances.assign(smodels.instanceCount, smodels.instanceCount);
			for (auto kind = 0; kind < target::STATIC_MODEL_KIND_COUNT; kind++)
			{
				for (auto i = 0u; i < smodels.collectionCount; i++)
				{
					if (result.kinds[i] != kind)
					{
						continue;
					}

					result.target_collections[i] = static_cast<unsigned int>(result.source_collections.size());
					result.source_collections.push_back(i);

					const auto& collection = smodels.collections[i];
					for (auto j = 0u; j < collection.instanceCount; j++)
					{
						result.target_instances[collection.firstInstance + j] = static_cast<unsigned int>(result.source_instances.size());
						result.source_instances.push_back(collection.firstInstance + j);
					}

					result.splined_instances += kind == target::STATIC_MODEL_KIND_SPLINED ? collection.instanceCount : 0;
					result.moving_instances += kind == target::STATIC_MODEL_KIND_MOVING ? collection.instanceCount : 0;
				}
			}

			for (auto i = 0u; i < smodels.instanceCount; i++)
			{
				if (result.target_instances[i] == smodels.instanceCount)
				{
					result.target_instances[i] = static_cast<unsigned int>(result.source_instances.size());
					result.source_instances.push_back(i);
				}
			}

			return result;
		}
	}

	unsigned short get_moving_instance(const GfxWorldStaticModelIndirection& indirection)
	{
		return static_cast<unsigned short>(indirection.unknown8);
	}

	const GfxWorldData* find_world()
	{
		const GfxWorldData* world{};
		db_enum_assets(ASSET_TYPE_GFXWORLD, [&](void* header)
		{
			world = static_cast<const GfxWorld*>(header)->data;
		});
		return world;
	}

	const order& get(const GfxWorldData* world)
	{
		static std::unordered_map<const GfxWorldData*, order> orders;
		const auto entry = orders.find(world);
		return entry != orders.end() ? entry->second : orders.emplace(world, make_order(world->smodels)).first->second;
	}

	unsigned int target_collection(const order& order, const unsigned int collection)
	{
		return collection < order.target_collections.size() ? order.target_collections[collection] : collection;
	}

	unsigned int target_instance(const order& order, const unsigned int instance)
	{
		return instance < order.target_instances.size() ? order.target_instances[instance] : instance;
	}
}
