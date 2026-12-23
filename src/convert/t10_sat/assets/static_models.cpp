#include <std_include.hpp>
#include "static_models.hpp"
#include "records.hpp"
#include "static_model_order.hpp"

namespace zonetool::t10::converter::sat::static_models
{
	namespace
	{
		template <typename T>
		T* reorder(const T* source, const std::vector<unsigned int>& order, utils::memory::allocator& allocator)
		{
			return convert_array<T>(source ? order.data() : nullptr, order.size(), allocator, [&](const unsigned int index, T& to)
			{
				to = source[index];
			});
		}

		unsigned char* convert_collections(const GfxWorldStaticModels& source, const static_model_order::order& order, utils::memory::allocator& allocator)
		{
			return raw(convert_array<target::GfxWorldStaticModelCollection>(order.source_collections.data(), order.source_collections.size(), allocator,
				[&](const unsigned int index, target::GfxWorldStaticModelCollection& to)
			{
				const auto& from = source.collections[index];
				to.kind = order.kinds[index];
				to.firstInstance = to.kind == target::STATIC_MODEL_KIND_CLUTTER ? 0 : static_model_order::target_instance(order, from.firstInstance);
				to.instanceCount = static_cast<unsigned short>(from.instanceCount);
				to.smodelIndex = from.smodelIndex;
				to.transientGfxWorldPlaced = from.transientGfxWorldPlaced;
				to.clutterIndex = from.clutterIndex;
				to.flags = from.flags & ~(STATIC_MODEL_COLLECTION_FLAG_CLUTTER | STATIC_MODEL_COLLECTION_FLAG_SPLINED);
				to.pad = from.pad;
				to.unknown14 = from.unknown10;
			}));
		}

		unsigned char* convert_clutter_collections(const GfxWorldStaticModels& source, const static_model_order::order& order, utils::memory::allocator& allocator)
		{
			return raw(convert_array<target::GfxClutterCollection>(records<GfxClutterCollection>(source.clutterCollections), source.clutterCollectionCount, allocator,
				[&](const GfxClutterCollection& from, target::GfxClutterCollection& to)
			{
				to.maxInstanceCount = from.maxInstanceCount;
				to.smodelCollectionIndex = static_model_order::target_collection(order, from.smodelCollectionIndex);
				to.transientZone = from.transientZone;
				to.zoneClutterIndex = static_cast<unsigned short>(from.zoneClutterIndex);
			}));
		}

		void convert_instances(const GfxWorldData* world, target::GfxWorldStaticModels& result, const static_model_order::order& order, utils::memory::allocator& allocator)
		{
			const auto& source = world->smodels;
			const auto* indirections = source.modelStaticIndirection;
			const auto* instances = records<GfxWorldStaticModelInstance>(source.smodelInstanceData);
			if (!indirections || !instances)
			{
				return;
			}

			auto placed_instances = 0u;
			for (auto i = 0u; i < source.collectionCount; i++)
			{
				placed_instances += order.kinds[i] != target::STATIC_MODEL_KIND_CLUTTER ? source.collections[i].instanceCount : 0;
			}

			std::unordered_map<unsigned int, unsigned int> zero_counts;
			for (auto i = 0u; i < placed_instances; i++)
			{
				const auto& indirection = indirections[order.source_instances[i]].indirection;
				zero_counts[indirection.transientZone] += !indirection.lightingInstance;
			}

			result.unknownF8 = order.splined_instances ? allocator.allocate_array<unsigned int>(order.splined_instances) : nullptr;
			result.unknown108 = order.moving_instances ? allocator.allocate_array<unsigned short>(order.moving_instances) : nullptr;
			result.unknown30Count = order.splined_instances;
			result.unknown34Count = order.moving_instances;

			auto* target_indirections = allocator.allocate_array<target::GfxWorldStaticModelIndirection>(source.instanceCount);
			auto* target_instances = allocator.allocate_array<target::GfxWorldStaticModelInstance>(source.instanceCount);
			for (auto i = 0u; i < source.instanceCount; i++)
			{
				const auto& indirection = indirections[order.source_instances[i]].indirection;
				copy_field(target_instances[i], instances[order.source_instances[i]]);
				target_indirections[i].lightingInstance = indirection.lightingInstance;
				target_indirections[i].transientZone = indirection.transientZone;
				if (i >= placed_instances)
				{
					continue;
				}

				if (!indirection.lightingInstance && zero_counts[indirection.transientZone] > 1) // not lit, as stock
				{
					target_indirections[i].lightingInstance = target::STATIC_MODEL_LIGHTING_INSTANCE_NONE;
				}

				if (target_indirections[i].lightingInstance == target::STATIC_MODEL_LIGHTING_INSTANCE_NONE)
				{
					target_instances[i].flags |= target::STATIC_MODEL_INSTANCE_FLAG_NO_LIGHTING;
				}
			}
			result.unknownE8 = raw<unsigned int>(target_indirections);
			result.smodelInstanceData = raw(target_instances);

			auto splined = 0u;
			auto moving = 0u;
			for (const auto index : order.source_collections)
			{
				const auto& collection = source.collections[index];
				for (auto i = 0u; i < collection.instanceCount; i++)
				{
					const auto& indirection = indirections[collection.firstInstance + i];
					if (order.kinds[index] == target::STATIC_MODEL_KIND_SPLINED)
					{
						result.unknownF8[splined++] = indirection.indirection.splineInstance;
					}
					else if (order.kinds[index] == target::STATIC_MODEL_KIND_MOVING)
					{
						result.unknown108[moving++] = static_model_order::get_moving_instance(indirection);
					}
				}
			}
		}

		void convert_surface_materials(const GfxWorldStaticModels& source, target::GfxWorldStaticModels& result, utils::memory::allocator& allocator)
		{
			result.smodelSurfMatIndirection = convert_array<target::GfxWorldStaticModelSurfMaterial>(source.smodelSurfMatIndirection, source.surfaceCount, allocator,
				[&](const GfxWorldStaticModelSurfMaterial& from, target::GfxWorldStaticModelSurfMaterial& to)
			{
				to.smodelMaterialIndex = from.smodelMaterialIndex;
				to.cullType = from.cullType;
				to.emitType = (from.emitType ^ 0x4) | (from.emitType & 0x9800 ? 0x10 : 0);
				if (from.cullType & 8)
				{
					const auto* material = from.smodelMaterialIndex < source.materialCount ? source.materials[from.smodelMaterialIndex] : nullptr;
					to.unknown3 = is_alpha_test(material) ? 1 : 3;
				}
			});
		}

		void convert_palettes(const GfxSplinePalettes& source, target::GfxSplinePalettes& result)
		{
			copy_field(result.scales, source.scales);
			copy_field(result.offsets, source.offsets);
			copy_field(result.unknown4000, source.unknown4000);
			std::copy(std::begin(source.unknown4E00), std::end(source.unknown4E00), result.unknown4E00);
			copy_field(result.lodDistances, source.lodDistances);
			result.twistRanges[0] = {0.f, -source.twistRange.minimum};
			result.twistRanges[1] = {0.f, -source.twistRange.minimum};
			copy_field(result.ranges, source.ranges);
			std::copy(std::begin(source.unknown5300), std::end(source.unknown5300), result.unknown5508);
		}

		void make_empty_palettes(target::GfxSplinePalettes& result)
		{
			constexpr auto maximum = std::numeric_limits<float>::max();
			constexpr auto lowest = std::numeric_limits<float>::lowest();
			constexpr auto infinity = std::numeric_limits<float>::infinity();

			for (auto& range : result.twistRanges)
			{
				range = {maximum, -infinity};
			}

			for (auto i = 0u; i < std::size(result.ranges); i++)
			{
				result.ranges[i] = i % 2 ? -infinity : maximum;
			}

			result.ranges[2] = lowest;
			result.ranges[3] = lowest;
		}

		int convert_twist(const unsigned int twist)
		{
			return std::lround((static_cast<int>(twist) - 0x4000) * 1023.0 / 16383.5);
		}

		unsigned char* convert_spline_surfaces(const unsigned char* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			return raw(convert_array<target::GfxSplineSurface>(records<GfxSplineCluster>(source), count, allocator,
				[](const GfxSplineCluster& from, target::GfxSplineSurface& to)
			{
				to.offsetIndex = from.offsetIndex;
				to.surfaceIndex = from.surfaceIndex & 0xFFFFF;
				to.unknown0_31 = from.unknown10_22;
				to.windIndex = from.windIndex;
				to.unknown4 = from.unknown4;
				to.unknown4_22 = from.unknown4_23;
				to.lodDistance = from.lodDistance ? from.lodDistance - 1 : 0;
				to.scaleIndex = from.scaleIndex;
				to.unknown8_11 = from.unknown0;
				to.indexOffset = from.indexOffset | from.unknownC_24 << 19;
				to.unknownC_24 = from.unknown10_23;
				to.transformIndex = from.transformIndex | (from.twist & 1) << 17;
				to.unknown10_18 = from.unknown4_26;
			}));
		}

		unsigned char* convert_spline_clusters(const unsigned char* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			return raw(convert_array<target::GfxSplineCluster>(records<GfxSplineCluster>(source), count, allocator,
				[](const GfxSplineCluster& from, target::GfxSplineCluster& to)
			{
				to.offsetIndex = from.offsetIndex;
				to.surfaceIndex = from.surfaceIndex & 0x1FFFFF;
				to.unknown4 = from.unknown4;
				to.segmentCount = from.segmentCount;
				to.unknown4_22 = from.unknown4_23;
				to.lodDistance = from.lodDistance ? from.lodDistance - 1 : 0;
				to.scaleIndex = from.scaleIndex;
				to.unknown8_11 = from.unknown0;
				to.indexOffset = from.indexOffset;
				to.unknownC_24 = from.unknownC_24;
				to.transformIndex = from.transformIndex;
				to.unknown10_18 = from.unknown4_26;

				const auto twist = convert_twist(from.twist);
				to.positiveTwist = std::max(twist, 0);
				to.negativeTwist = std::max(-twist, 0);
			}));
		}

		unsigned int rescale(const std::uint64_t value, const unsigned int from, const unsigned int to)
		{
			return static_cast<unsigned int>((value * to + from / 2) / from);
		}

		unsigned char* convert_spline_transforms(const unsigned char* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			return raw(convert_array<target::GfxSplineTransform>(records<GfxSplineTransform>(source), count, allocator,
				[](const GfxSplineTransform& from, target::GfxSplineTransform& to)
			{
				to.unknown0 = from.unknown0;
				to.unknown4_0 = from.unknown4 & 0xFFFFF;
				to.unknown20_16 = from.unknown20_16;
				to.unknown8_0 = from.unknown8 & 0x7FFFF;
				to.unknown20_27 = from.unknown20_27;
				to.unknownC = from.unknownC;
				to.unknown10 = from.unknown10;
				to.unknown14 = from.unknown14;
				to.unknown18 = from.unknown18;
				to.unknown1C_0 = rescale(from.unknown1C_0, 65535, 131071);
				to.tangentY = rescale(from.tangentY, 255, 511);
				to.unknown20_0 = from.unknown20_0;
				to.unknown1C_16 = from.unknown1C_16;
				to.unknown24 = from.unknown24;
				to.unknown28_0 = from.unknown28_0;
				to.tangentX = rescale(from.tangentX, 511, 2047);
				to.unknown2C_0 = from.unknown2C_0;
				copy_field(to.unknown30, from.unknown30);
				to.unknown3C_0 = from.unknown3C_0;
				to.tangentZ = rescale(from.tangentZ, 511, 1023);
				copy_field(to.unknown40, from.unknown40);
			}));
		}

		void convert_splines(const GfxWorldStaticModels& source, target::GfxWorldStaticModels& result, const static_model_order::order& order, utils::memory::allocator& allocator)
		{
			auto* palettes = allocator.allocate<target::GfxSplinePalettes>();
			result.palettes = raw(palettes);
			if (source.palettes)
			{
				convert_palettes(*records<GfxSplinePalettes>(source.palettes), *palettes);
			}
			else
			{
				make_empty_palettes(*palettes);
			}

			result.unknown1F8.palettes = *palettes;

			result.runtimeQueue0Count = source.runtimeQueue0Count;
			result.runtimeQueue1Count = source.runtimeQueue1Count;
			result.runtimeQueue2Count = source.runtimeQueue2Count;
			result.unknown5720 = convert_spline_surfaces(source.unknown5490, source.runtimeQueue0Count, allocator);
			result.unknown5730 = convert_spline_clusters(source.unknown54A0, source.runtimeQueue1Count, allocator);
			result.unknown5740 = convert_spline_transforms(source.unknown54B0, source.runtimeQueue2Count, allocator);
			result.unknown5750 = copy_records<Bounds>(source.unknown54C0, source.runtimeQueue0Count, allocator);

			result.unknown50Count = source.unknown3CCount;
			result.unknown5760 = raw(convert_array<target::GfxWorldStaticModelLodInstance>(records<GfxWorldStaticModelLodInstance>(source.unknown54D0), source.unknown3CCount, allocator,
				[&](const GfxWorldStaticModelLodInstance& from, target::GfxWorldStaticModelLodInstance& to)
			{
				to.instanceIndex = static_model_order::target_instance(order, from.instanceIndex);
				to.unknown4 = from.unknown4;
				to.unknown8 = from.unknown8;
			}));

			result.unknown5770Count = source.unknown54E0 ? source.unknown54D8Count : 1;
			result.unknown5778 = source.unknown54E0
				? copy_records<target::GfxWorldStaticModelWind>(source.unknown54E0, source.unknown54D8Count, allocator)
				: raw(allocator.allocate<target::GfxWorldStaticModelWind>());
		}
	}

	bool is_alpha_test(const Material* material)
	{
		return material && material->techniqueSet && material->techniqueSet->unknown8 & TECHSET_FLAG_ALPHA_TEST;
	}

	void convert(const GfxWorldData* world, target::GfxWorldStaticModels& result, utils::memory::allocator& allocator)
	{
		const auto& source = world->smodels;
		const auto& order = static_model_order::get(world);

		result.surfaceCount = source.surfaceCount;
		result.modelCount = source.modelCount;
		result.collectionCount = source.collectionCount;
		result.instanceCount = source.instanceCount;
		result.clutterCollectionCount = source.clutterCollectionCount;
		copy_field(result.unknown14, source.unknown14);
		result.unknown24Count = source.unknown18Count;
		result.materialCount = source.materialCount;
		result.unknown2CSize = (source.materialCount + 3) & ~3u;
		result.unknown44 = 1;
		result.unknown54 = source.unknown40;
		std::ranges::copy(std::array{source.unknown48, source.unknown4C, source.unknown50, source.unknown54, source.unknown58,
			source.unknown5C, source.unknown60, source.unknown64, source.unknown68}, result.unknown64);

		result.surfaces = source.surfaces;
		result.models = same_layout<target::GfxWorldStaticModel>(source.models);
		result.clutterCollections = convert_clutter_collections(source, order, allocator);
		result.collections = convert_collections(source, order, allocator);
		result.unknownA8 = allocator.allocate_array<unsigned int>((source.collectionCount + 31) >> 5);
		result.unknownB0[0] = source.unknown90[0];
		result.unknownB0[2] = source.unknown90[1];
		result.instanceFlags = reorder(source.instanceFlags, order.source_instances, allocator);
		result.collectionBounds = raw(reorder(records<Bounds>(source.collectionBounds), order.source_collections, allocator));
		result.materials = reference<target::Material>(source.materials);
		convert_instances(world, result, order, allocator);
		result.unknown138 = source.unknownE8;
		result.smodelSurfData = source.smodelSurfData;
		result.unknown158 = source.unknown108;
		result.smodelExpansionData = same_layout<target::GfxWorldStaticModelExpansion>(source.smodelExpansionData);
		convert_surface_materials(source, result, allocator);
		result.unknown1C8 = source.unknown148;
		result.smodelSurfUGBIndirection = source.smodelSurfUGBIndirection;
		convert_splines(source, result, order, allocator);

		if (source.unknown34Count || source.unknown38Count || source.blobListCount)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": static model data at 54F0, 5500 or 5510 is not converted", xhash_name(world->name).data());
		}
	}
}
