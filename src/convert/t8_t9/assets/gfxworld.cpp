#include <std_include.hpp>
#include "gfxworld.hpp"

namespace zonetool::t8::converter::t9::gfxworld
{
	namespace
	{
		namespace target = zonetool::t9;

		constexpr auto no_index = 0xFFFFFFFFu;

		void convert_surfaces(const GfxWorld* source, target::GfxWorld* converted, converted_assets& assets)
		{
			auto& data = converted->vertexData;
			data.vertexCount = source->draw.vertexCount;
			data.positions = source->draw.positions;
			data.vertices = reinterpret_cast<target::GfxWorldVertex*>(source->draw.vertices);
			data.indexCount = source->draw.indexCount;
			data.indices = source->draw.indices;

			converted->surfaceCount = static_cast<std::int32_t>(source->surfaceCount);
			converted->draw.surfaces = assets.allocator.allocate_array<target::GfxWorldSurface>(source->surfaceCount);
			for (auto i = 0u; i < source->surfaceCount; i++)
			{
				const auto& surface = source->dpvs.surfaces[i];
				auto& target_surface = converted->draw.surfaces[i];
				target_surface.baseVertex = surface.baseVertex;
				target_surface.triCount = surface.triCount;
				target_surface.baseIndex = surface.baseIndex;
				target_surface.material = material::convert(surface.material, assets);
				target_surface.materialOverride = no_index;
			}
		}

		void convert_decals(const GfxWorld* source, target::GfxWorld* converted, converted_assets& assets)
		{
			converted->volumeDecals.count = source->volumeDecals.count;
			converted->volumeDecals.values = assets.allocator.allocate_array<target::GfxWorldVolumeDecal>(source->volumeDecals.count);
			for (auto i = 0u; i < source->volumeDecals.count; i++)
			{
				const auto& decal = source->volumeDecals.values[i];
				auto& target_decal = converted->volumeDecals.values[i];
				std::memcpy(target_decal.localToWorld, decal.localToWorld, sizeof(decal.localToWorld));
				std::memcpy(target_decal.worldToLocal, decal.worldToLocal, sizeof(decal.worldToLocal));
				std::ranges::copy(decal.halfExtents, target_decal.halfExtents);
				std::ranges::copy(decal.edgeFeather, target_decal.edgeFeather);
				std::ranges::copy(decal.revealTextureUv, target_decal.revealTextureUV);
				for (auto corner = 0; corner < 4; corner++)
				{
					target_decal.cornerU[corner] = decal.uvBaseAndScale[0] + (corner & 1 ? decal.uvBaseAndScale[2] : 0.0f);
					target_decal.cornerV[corner] = decal.uvBaseAndScale[1] + (corner & 2 ? decal.uvBaseAndScale[3] : 0.0f);
				}

				target_decal.boundSphereRadius = std::hypot(decal.halfExtents[0], decal.halfExtents[1], decal.halfExtents[2]);
				target_decal.material1 = decal.hidden ? nullptr : material::convert(decal.material, assets);
				target_decal.decalSort = decal.decalSort;
			}

			converted->volumeDecalRevealTexture = image::convert(source->volumeDecalRevealTexture, assets);
		}

		struct placed_model
		{
			target::XHash model;
			target::StaticModelPlacement placement;
		};

		std::vector<placed_model> find_static_models(const GfxWorld* source, const ClipMap* clip_map, converted_assets& assets)
		{
			std::vector<placed_model> models;
			const auto add = [&](const XModel* model, const target::StaticModelPlacement& placement)
			{
				if (const auto* converted = xmodel::convert(model, assets); converted && converted->numLods)
				{
					models.push_back({converted->name, placement});
				}
			};

			for (auto i = 0u; i < source->dpvs.smodelCount; i++)
			{
				target::StaticModelPlacement placement{};
				static_assert(sizeof(placement) == sizeof(source->dpvs.smodelInsts[i]));
				std::memcpy(&placement, &source->dpvs.smodelInsts[i], sizeof(placement));
				add(source->dpvs.smodelDrawInsts[i].model, placement);
			}

			auto props = 0u;
			for (auto i = 0u; clip_map && clip_map->dynEntDefList[0] && i < clip_map->dynEntCount[0]; i++) // TODO: physics props, they stand still here
			{
				const auto& prop = clip_map->dynEntDefList[0][i];
				if (!prop.xModel)
				{
					continue;
				}

				target::StaticModelPlacement placement{};
				std::ranges::copy(prop.pose.quat, placement.quat);
				std::ranges::copy(prop.pose.origin, placement.origin);
				placement.scale = 1.0f;
				placement.radius = prop.xModel->radius;
				for (auto axis = 0; axis < 3; axis++)
				{
					placement.mins[axis] = placement.origin[axis] - placement.radius;
					placement.maxs[axis] = placement.origin[axis] + placement.radius;
				}

				add(prop.xModel, placement);
				props++;
			}

			ZONETOOL_INFO("gfxworld: %u static models and %u physics props of the T8 map", source->dpvs.smodelCount, props);
			return models;
		}

		target::StreamKey* make_model_stream(const std::vector<placed_model>& models, utils::memory::allocator& allocator)
		{
			const auto size = sizeof(target::StaticModelStreamHeader) + models.size() * (sizeof(target::StaticModelInstance) + sizeof(target::StaticModelPlacement));
			auto* key = allocator.allocate<target::StreamKey>();
			key->flags = target::STREAM_KEY_FLAG_RESIDENT;
			key->size = static_cast<std::uint32_t>(size);
			key->data = allocator.allocate_array<std::uint8_t>(size);
			auto* header = reinterpret_cast<target::StaticModelStreamHeader*>(key->data);
			header->dataSize = key->size;
			header->instanceCount = static_cast<std::uint32_t>(models.size());
			auto* instances = reinterpret_cast<target::StaticModelInstance*>(header + 1);
			auto* placements = reinterpret_cast<target::StaticModelPlacement*>(instances + models.size());
			for (auto i = 0u; i < models.size(); i++)
			{
				instances[i].model = models[i].model;
				instances[i].materialOverride = no_index;
				instances[i].deformationIndex = no_index;
				placements[i] = models[i].placement;
			}

			return key;
		}
	}

	target::Districts* convert(const GfxWorld* source, const ClipMap* clip_map, target::Lighting* lighting, converted_assets& assets)
	{
		auto& allocator = assets.allocator;
		auto* world = allocator.allocate<target::GfxWorld>();
		world->name = convert_name(source->name);
		world->baseName = source->baseName;
		world->lighting = lighting;
		for (auto& category : world->cellData.categories)
		{
			std::ranges::fill(category.defaultRecords, std::uint16_t{0xFFFF});
		}

		constexpr auto effect_tint_category = 6;
		static_assert(sizeof(GfxWorldEffectTints) == sizeof(target::GfxWorldEffectTints));
		world->effectTints.count = source->effectTints.count;
		world->effectTints.values = reinterpret_cast<target::GfxWorldEffectTints*>(source->effectTints.values);
		std::ranges::copy(source->defaultEffectTints, world->cellData.categories[effect_tint_category].defaultRecords);

		convert_surfaces(source, world, assets);
		convert_decals(source, world, assets);

		auto* districts = allocator.allocate<target::Districts>();
		districts->name = world->name;
		districts->world = world;
		districts->districtCount = 1;
		districts->districts = allocator.allocate<target::District>();
		districts->districts[0].streamKeys[target::DISTRICT_STREAM_KEY_STATIC_MODELS] = make_model_stream(find_static_models(source, clip_map, assets), allocator);
		return districts;
	}
}
