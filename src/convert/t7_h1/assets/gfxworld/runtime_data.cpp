#include <std_include.hpp>
#include "runtime_data.hpp"

#include "light_reach.hpp"
#include "../clipmap/dynents.hpp"
#include "../comworld.hpp"

namespace zonetool::t7::converter::h1::gfxworld
{
	namespace
	{
		bool is_in_world(const target::Bounds& bounds)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				if (!(std::abs(bounds.midPoint[axis]) + bounds.halfSize[axis] <= 131072.0f))
				{
					return false;
				}
			}

			return true;
		}

		target::Bounds get_shadow_bounds(const target::GfxWorld* world) // depth range of the sun shadow maps (sub_14060F1E0)
		{
			std::vector<target::Bounds> casters;
			for (auto i = 0u; i < world->dpvs.staticSurfaceCount; i++)
			{
				if (world->dpvs.surfaces[i].laf.fields.flags & target::GFX_SURFACE_CASTS_SUN_SHADOW)
				{
					casters.emplace_back(world->dpvs.surfacesBounds[i].bounds);
				}
			}

			for (auto i = 0u; i < world->dpvs.smodelCount; i++)
			{
				if (world->dpvs.smodelDrawInsts[i].sunShadowFlags)
				{
					casters.emplace_back(world->dpvs.smodelInsts[i].bounds);
				}
			}

			std::erase_if(casters, [](const target::Bounds& bounds) { return !is_in_world(bounds); });
			if (casters.empty())
			{
				return world->bounds;
			}

			target::Bounds result{};
			for (auto axis = 0; axis < 3; axis++)
			{
				auto min = std::numeric_limits<float>::max();
				auto max = std::numeric_limits<float>::lowest();
				for (const auto& bounds : casters)
				{
					min = std::min(min, bounds.midPoint[axis] - bounds.halfSize[axis]);
					max = std::max(max, bounds.midPoint[axis] + bounds.halfSize[axis]);
				}

				result.midPoint[axis] = (min + max) * 0.5f;
				result.halfSize[axis] = (max - min) * 0.5f;
			}

			return result;
		}

		template <typename T>
		void write_list(const std::vector<T>& values, unsigned short& count, T*& list, utils::memory::allocator& allocator)
		{
			count = static_cast<unsigned short>(values.size());
			list = count ? allocator.allocate_array<T>(count) : nullptr;
			std::ranges::copy(values, list);
		}

		void write_shadow_geometry(world_build& build)
		{
			auto* world = build.world;
			const auto& dpvs = world->dpvs;
			const auto* com_world = comworld::get(build.source);
			world->shadowGeom = build.allocator.allocate_array<target::GfxShadowGeometry>(world->primaryLightCount);
			world->shadowGeomOptimized = build.allocator.allocate_array<target::GfxShadowGeometry>(world->primaryLightCount);
			for (auto i = 1u; i < world->primaryLightCount; i++)
			{
				const auto& light = com_world->primaryLights[i];
				const auto sun = i <= world->lastSunPrimaryLightIndex;
				if (!sun && !light.canUseShadowMap)
				{
					continue;
				}

				std::vector<unsigned int> surfaces;
				for (auto surface = 0u; !sun && surface < dpvs.staticSurfaceCount; surface++)
				{
					if ((dpvs.surfaces[surface].laf.fields.flags & target::GFX_SURFACE_CASTS_SUN_SHADOW) && reaches(light, dpvs.surfacesBounds[surface].bounds))
					{
						surfaces.emplace_back(surface);
					}
				}

				std::vector<unsigned short> models;
				for (auto model = 0u; model < dpvs.smodelCount; model++)
				{
					const auto& inst = dpvs.smodelDrawInsts[model];
					if (sun ? inst.sunShadowFlags : !(inst.flags & target::STATIC_MODEL_FLAG_NO_CAST_SHADOW) && reaches(light, dpvs.smodelInsts[model].bounds))
					{
						models.emplace_back(static_cast<unsigned short>(model));
					}
				}

				auto& geometry = world->shadowGeom[i]; // the game adds the surfaces (0x1405D2D50)
				write_list(models, geometry.smodelCount, geometry.smodelIndex, build.allocator);
				if (!sun)
				{
					auto& optimized = world->shadowGeomOptimized[i];
					optimized = geometry;
					write_list(surfaces, optimized.surfaceCount, optimized.sortedSurfIndex, build.allocator);
				}
			}
		}

		void allocate_vis_data(target::GfxWorldDpvsStatic& dpvs, const unsigned int surface_count, utils::memory::allocator& allocator)
		{
			dpvs.smodelVisDataCount = (dpvs.smodelCount + 31) >> 5;
			dpvs.surfaceVisDataCount = (dpvs.staticSurfaceCount + 31) >> 5;
			dpvs.sunShadowOptCount = 1;
			dpvs.sunSurfVisDataCount = (dpvs.surfaceVisDataCount + 31) & ~31u;
			const auto allocate = [&](const std::size_t count) { return allocator.allocate_array<unsigned int>(count); };

			for (auto& data : dpvs.smodelVisData) data = allocate(dpvs.smodelVisDataCount);
			for (auto& data : dpvs.smodelUnknownVisData) data = allocate(dpvs.smodelVisDataCount);
			for (auto& data : dpvs.surfaceVisData) data = allocate(dpvs.surfaceVisDataCount);
			for (auto& data : dpvs.surfaceUnknownVisData) data = allocate(dpvs.surfaceVisDataCount);
			for (auto& data : dpvs.smodelUmbraVisData) data = allocate(dpvs.smodelVisDataCount + 1);
			for (auto& data : dpvs.surfaceUmbraVisData) data = allocate(dpvs.surfaceVisDataCount);
			dpvs.unknownSModelVisData1 = allocate(dpvs.smodelVisDataCount);
			dpvs.unknownSModelVisData2 = allocate(2 * dpvs.smodelVisDataCount);
			dpvs.tessellationCutoffVisData = allocate(dpvs.surfaceVisDataCount);
			dpvs.surfaceCastsSunShadow = allocate(dpvs.surfaceVisDataCount);
			dpvs.surfaceCastsSunShadowOpt = allocate(dpvs.sunShadowOptCount * dpvs.sunSurfVisDataCount);
			dpvs.surfaceDeptAndSurf = allocator.allocate_array<target::GfxDepthAndSurf>(dpvs.staticSurfaceCount);
			dpvs.surfaceMaterials = allocator.allocate_array<target::GfxDrawSurf>(surface_count);

			dpvs.lodData = allocate(dpvs.smodelCount + 1);
			std::iota(dpvs.lodData + 1, dpvs.lodData + dpvs.smodelCount + 1, 0u); // umbra smodel id -> index (0x14009BF08)

			const auto constant_buffer = allocator.allocate<char>();
			dpvs.constantBuffersLit = allocator.allocate_array<target::GfxWorldDpvsVoid>(dpvs.smodelCount);
			dpvs.constantBuffersAmbient = allocator.allocate_array<target::GfxWorldDpvsVoid>(dpvs.smodelCount);
			std::fill_n(dpvs.constantBuffersLit, dpvs.smodelCount, constant_buffer);
			std::fill_n(dpvs.constantBuffersAmbient, dpvs.smodelCount, constant_buffer);
		}

		void allocate_light_data(target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			const auto local_light_count = world->primaryLightCount - world->lastSunPrimaryLightIndex - 1;
			world->dpvsPlanes.sceneEntCellBits = allocator.allocate_array<unsigned int>(static_cast<std::size_t>(world->dpvsPlanes.cellCount) << 9);
			world->cellCasterBits = allocator.allocate<unsigned int>();
			world->cellHasSunLitSurfsBits = allocator.allocate<unsigned int>();
			world->primaryLightEntityShadowVis = local_light_count ? allocator.allocate_array<unsigned int>(static_cast<std::size_t>(local_light_count) << 13) : nullptr;
			world->lightRegion = allocator.allocate_array<target::GfxLightRegion>(world->primaryLightCount);
		}

		void allocate_dynent_data(world_build& build)
		{
			constexpr auto entities_per_word = 32u;
			auto* world = build.world;
			auto& dpvs = world->dpvsDyn;
			const auto count = static_cast<unsigned int>(clipmap::native_dynents(build.source).size());
			if (!count)
			{
				return;
			}

			const auto word_count = (count + entities_per_word - 1) / entities_per_word;
			const auto local_light_count = world->primaryLightCount - world->lastSunPrimaryLightIndex - 1;
			dpvs.dynEntClientCount[0] = count;
			dpvs.dynEntClientWordCount[0] = word_count;
			dpvs.dynEntCellBits[0] = build.allocator.allocate_array<unsigned int>(static_cast<std::size_t>(word_count) * world->dpvsPlanes.cellCount);
			for (auto& data : dpvs.dynEntVisData[0])
			{
				data = build.allocator.allocate_array<unsigned char>(static_cast<std::size_t>(word_count) * entities_per_word);
			}

			world->sceneDynModel = build.allocator.allocate_array<target::GfxSceneDynModel>(count);
			world->nonSunPrimaryLightForModelDynEnt = build.allocator.allocate_array<unsigned short>(count);
			if (local_light_count)
			{
				world->primaryLightDynEntShadowVis[0] = build.allocator.allocate_array<unsigned int>(static_cast<std::size_t>(count) * local_light_count);
			}
		}
	}

	void write_runtime_data(world_build& build)
	{
		auto* world = build.world;
		world->shadowBounds = get_shadow_bounds(world);
		write_shadow_geometry(build);
		allocate_vis_data(world->dpvs, world->surfaceCount, build.allocator);
		allocate_light_data(world, build.allocator);
		allocate_dynent_data(build);
	}
}
