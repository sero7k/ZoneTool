#include <std_include.hpp>

#include "../include.hpp"
#include "comworld.hpp"

namespace zonetool::iw8::converter::iw9::comworld
{
	namespace
	{
		namespace target = zonetool::iw9;

		unsigned int last_sun_light(const ComWorld* asset, const GfxWorld* world)
		{
			if (world)
			{
				return world->lastSunPrimaryLightIndex;
			}

			auto last_sun = 0u;
			while (last_sun + 1 < asset->primaryLightCount && asset->primaryLights[last_sun + 1].type == GFX_LIGHT_TYPE_DIR)
			{
				last_sun++;
			}

			ZONETOOL_WARNING("comworld \"%s\": no gfxworld is loaded, the last sun light %u comes from the light types", asset->name, last_sun);
			return last_sun;
		}

		void convert_light(const ComPrimaryLight& source, target::ComPrimaryLight& light, target::GfxLightDef* def)
		{
			light.type = source.type;
			light.canUseShadowMap = source.canUseShadowMap;
			light.needsDynamicShadows = source.needsDynamicShadows;
			light.shadowPriority = 0;
			light.isVolumetric = source.isVolumetric; // TODO: re-verify
			light.unknown7 = 1;
			light.intensity = source.intensity;
			if (source.type == GFX_LIGHT_TYPE_SPOT || source.type == GFX_LIGHT_TYPE_OMNI)
			{
				const auto bulb_len = std::sqrt(source.bulbLength[0] * source.bulbLength[0]
					+ source.bulbLength[1] * source.bulbLength[1]
					+ source.bulbLength[2] * source.bulbLength[2]);
				if (bulb_len > 0.0f)
				{
					light.intensity /= 1.0f + bulb_len / std::max(source.bulbRadius, 1.0f);
				}
			}
			std::memcpy(light.colorLinearSrgb, source.colorLinearSrgb, sizeof(vec3_t));
			std::memcpy(light.dir, source.dir, sizeof(vec3_t));
			std::memcpy(light.up, source.up, sizeof(vec3_t));
			std::memcpy(light.origin, source.origin, sizeof(vec3_t));
			light.radius = source.radius;
			light.unknown4C[0] = 0.0f;
			light.unknown4C[1] = 1.0f;
			light.bulbRadius = source.bulbRadius;
			std::memcpy(light.bulbLength, source.bulbLength, sizeof(vec3_t));
			light.cosHalfFovOuter = source.cosHalfFovOuter;
			light.cosHalfFovInner = source.cosHalfFovInner;
			light.shadowNearPlaneBias = source.shadowNearPlaneBias;
			light.cosHalfFovCollimation = source.cosHalfFovCollimation;
			if (source.type == GFX_LIGHT_TYPE_SPOT || source.type == GFX_LIGHT_TYPE_OMNI)
			{
				light.unknown88 = 0.05f;
				light.unknown8C = 0.2f;
				light.unknown90 = 0.2f;
				light.distanceFalloff = source.distanceFalloff;
				light.fadeStartDistance = 50000.0f;
				light.fadeLength = 50.0f;
			}
			else
			{
				light.distanceFalloff = 0.1f;
			}
			light.rotationLimit = source.rotationLimit;
			light.translationLimit = source.translationLimit;
			light.def = def;
			light.filterStateIndex = 0xFF; // no state filter (0x1FEA6F0)
		}

		void convert_light_frustums(const GfxWorld* world, target::ComWorld& converted, utils::memory::allocator& allocator)
		{
			converted.lightViewFrustums = allocator.allocate_array<target::ComLightViewFrustum>(converted.primaryLightCount);
			if (!world || !world->lightViewFrustums)
			{
				return;
			}

			for (auto i = 0u; i < converted.primaryLightCount && i < world->primaryLightCount; i++)
			{
				const auto& frustum = world->lightViewFrustums[i];
				auto& result = converted.lightViewFrustums[i];
				result.planeCount = frustum.planeCount;
				result.indexCount = frustum.indexCount;
				result.vertexCount = frustum.vertexCount;
				result.planes = frustum.planes;
				result.indices = frustum.indices;
				result.vertices = frustum.vertices;
			}
		}

		unsigned short quantize(const float value, const float mid, const float half)
		{
			if (half <= 0.0f)
			{
				return 0x7FFF;
			}

			const auto unit = std::clamp((value - mid) / half * 0.5f + 0.5f, 0.0f, 1.0f);
			return static_cast<unsigned short>(std::lround(unit * 65535.0f));
		}

		void convert_light_meshes(const GfxWorld* world, target::ComWorld& converted, utils::memory::allocator& allocator)
		{
			const auto count = converted.primaryLightCount;
			auto& meshes = converted.lightMeshes;
			meshes.lightCount = count;
			meshes.frustumIndexOffsets = allocator.allocate_array<unsigned int>(count);
			meshes.frustumVertexOffsets = allocator.allocate_array<unsigned int>(count);
			meshes.frustumIndexCounts = allocator.allocate_array<unsigned short>(count);
			meshes.frustumVertexCounts = allocator.allocate_array<unsigned short>(count);
			meshes.frustumBounds = allocator.allocate_array<target::Bounds>(count);
			meshes.volumeIndexOffsets = allocator.allocate_array<unsigned int>(count);
			meshes.volumeVertexOffsets = allocator.allocate_array<unsigned int>(count);
			meshes.volumeIndexCounts = allocator.allocate_array<unsigned short>(count);
			meshes.volumeVertexCounts = allocator.allocate_array<unsigned short>(count);
			meshes.volumeBounds = allocator.allocate_array<target::Bounds>(count);

			const auto* source = world ? &world->frustumLights : nullptr;
			const auto source_count = source && source->indicesCounts && source->verticesCounts ? std::min(count, source->lightCount) : 0u;
			meshes.indexCount = source_count ? source->totalIndicesCount : 0;
			meshes.vertexCount = source_count ? source->totalVerticesCount : 0;
			meshes.indices = allocator.allocate_array<unsigned short>(meshes.indexCount);
			meshes.vertices = allocator.allocate_array<target::ComLightMeshVertex>(meshes.vertexCount);
			if (meshes.indexCount)
			{
				std::memcpy(meshes.indices, source->indices, sizeof(unsigned short) * meshes.indexCount);
			}

			for (auto i = 0u; i < count; i++)
			{
				auto& bounds = meshes.frustumBounds[i];
				bounds = light_mesh_bounds(world, i);
				if (i >= source_count || !source->verticesCounts[i])
				{
					continue;
				}

				meshes.frustumIndexOffsets[i] = source->indicesOffsets[i];
				meshes.frustumVertexOffsets[i] = source->verticesOffsets[i];
				meshes.frustumIndexCounts[i] = source->indicesCounts[i];
				meshes.frustumVertexCounts[i] = source->verticesCounts[i];

				const auto* vertices = reinterpret_cast<const vec4_t*>(source->vertices) + source->verticesOffsets[i];
				for (auto j = 0u; j < source->verticesCounts[i]; j++)
				{
					auto& vertex = meshes.vertices[source->verticesOffsets[i] + j];
					for (auto k = 0; k < 3; k++)
					{
						vertex.xyz[k] = quantize(vertices[j][k], bounds.midPoint[k], bounds.halfSize[k]);
					}
				}
			}

			std::copy_n(meshes.frustumIndexOffsets, count, meshes.volumeIndexOffsets);
			std::copy_n(meshes.frustumVertexOffsets, count, meshes.volumeVertexOffsets);
			std::copy_n(meshes.frustumIndexCounts, count, meshes.volumeIndexCounts);
			std::copy_n(meshes.frustumVertexCounts, count, meshes.volumeVertexCounts);
			std::copy_n(meshes.frustumBounds, count, meshes.volumeBounds);
		}

		target::GfxLightDef* convert_light_def(const GfxLightDef* asset, const int ies_index, utils::memory::allocator& allocator)
		{
			const auto converted = allocator.allocate<target::GfxLightDef>();
			converted->name = target::xhash_named(asset->name);
			converted->iesProfile = ies_index >= 0 ? allocator.duplicate_string(utils::string::to_lower(asset->iesProfile)) : nullptr;
			converted->iesIndex = ies_index;
			return converted;
		}

		std::unordered_map<std::string, target::GfxLightDef*> convert_light_defs(const ComWorld* asset, utils::memory::allocator& allocator)
		{
			std::unordered_map<std::string, target::GfxLightDef*> defs;
			const auto ies_defs = ies_light_defs(asset);
			for (auto i = 0u; i < asset->primaryLightCount; i++)
			{
				const auto* name = asset->primaryLights[i].defName;
				if (!name || !*name || defs.contains(name))
				{
					continue;
				}

				const auto* def = static_cast<GfxLightDef*>(db_find_asset(ASSET_TYPE_LIGHT_DEF, name));
				if (!def)
				{
					ZONETOOL_WARNING("comworld \"%s\": light def \"%s\" is not loaded", asset->name, name);
					continue;
				}

				const auto ies = std::ranges::find(ies_defs, def);
				const auto ies_index = ies == ies_defs.end() ? -1 : static_cast<int>(ies - ies_defs.begin());
				defs[name] = convert_light_def(def, ies_index, allocator);
			}

			return defs;
		}

		void convert_umbra_gates(const ComWorld* asset, target::ComWorld& converted, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(converted.umbraGateInitialStates) == sizeof(asset->umbraGateInitialStates));

			converted.numUmbraGates = asset->numUmbraGates;
			converted.umbraGateNames = asset->numUmbraGates ? allocator.allocate_array<const char*>(asset->numUmbraGates) : nullptr;
			for (auto i = 0u; i < asset->numUmbraGates; i++)
			{
				converted.umbraGateNames[i] = asset->umbraGateNames[i];
			}

			std::memcpy(converted.umbraGateInitialStates, asset->umbraGateInitialStates, sizeof(converted.umbraGateInitialStates));
		}
	}

	std::vector<const GfxLightDef*> ies_light_defs(const ComWorld* asset)
	{
		std::vector<const GfxLightDef*> defs;
		for (auto i = 0u; asset && i < asset->primaryLightCount; i++)
		{
			const auto* name = asset->primaryLights[i].defName;
			const auto* def = name && *name ? static_cast<GfxLightDef*>(db_find_asset(ASSET_TYPE_LIGHT_DEF, name)) : nullptr;
			if (def && def->iesProfile && *def->iesProfile && std::ranges::find(defs, def) == defs.end())
			{
				defs.emplace_back(def);
			}
		}

		return defs;
	}

	zonetool::iw9::Bounds light_mesh_bounds(const GfxWorld* world, const unsigned int light)
	{
		zonetool::iw9::Bounds bounds{};
		bounds.halfSize[0] = bounds.halfSize[1] = bounds.halfSize[2] = -FLT_MAX;

		const auto* source = world ? &world->frustumLights : nullptr;
		if (!source || !source->verticesCounts || light >= source->lightCount || !source->verticesCounts[light])
		{
			return bounds;
		}

		vec3_t mins{FLT_MAX, FLT_MAX, FLT_MAX};
		vec3_t maxs{-FLT_MAX, -FLT_MAX, -FLT_MAX};
		const auto* vertices = reinterpret_cast<const vec4_t*>(source->vertices) + source->verticesOffsets[light];
		for (auto i = 0u; i < source->verticesCounts[light]; i++)
		{
			for (auto j = 0; j < 3; j++)
			{
				mins[j] = std::min(mins[j], vertices[i][j]);
				maxs[j] = std::max(maxs[j], vertices[i][j]);
			}
		}

		for (auto j = 0; j < 3; j++)
		{
			bounds.midPoint[j] = (mins[j] + maxs[j]) * 0.5f;
			bounds.halfSize[j] = (maxs[j] - mins[j]) * 0.5f;
		}

		return bounds;
	}

	std::vector<unsigned int> light_tree_lights(const ComWorld* asset, const GfxWorld* world)
	{
		std::vector<unsigned int> lights;
		const auto last_sun = last_sun_light(asset, world);
		for (auto i = last_sun + 1; i < asset->primaryLightCount; i++)
		{
			if (light_mesh_bounds(world, i).halfSize[0] >= 0.0f)
			{
				lights.emplace_back(i);
			}
		}

		return lights;
	}

	zonetool::iw9::ComWorld* convert(ComWorld* asset, utils::memory::allocator& allocator)
	{
		static_assert(sizeof(target::ComWorld::unknown8) == offsetof(ComWorld, primaryLightCount) - offsetof(ComWorld, isInUse));

		const auto* world = static_cast<GfxWorld*>(db_find_asset(ASSET_TYPE_GFXWORLD, asset->name));
		const auto defs = convert_light_defs(asset, allocator);

		const auto converted = allocator.allocate<target::ComWorld>();
		converted->name = target::xhash_named(map_name(asset->name));
		std::memcpy(converted->unknown8, &asset->isInUse, sizeof(converted->unknown8));

		converted->totalPrimaryLightCount = asset->primaryLightCount;
		converted->primaryLightCount = asset->primaryLightCount;
		converted->primaryLights = allocator.allocate_array<target::ComPrimaryLight>(asset->primaryLightCount);
		converted->unknownF0 = allocator.allocate_array<target::ComPrimaryLight>(asset->primaryLightCount);
		converted->primaryLightIndices = allocator.allocate_array<unsigned short>(asset->primaryLightCount);
		for (auto i = 0u; i < asset->primaryLightCount; i++)
		{
			const auto* def_name = asset->primaryLights[i].defName;
			const auto def = def_name && defs.contains(def_name) ? defs.at(def_name) : nullptr;
			convert_light(asset->primaryLights[i], converted->primaryLights[i], def);
			converted->unknownF0[i] = converted->primaryLights[i];
			converted->primaryLightIndices[i] = static_cast<unsigned short>(i);
		}

		convert_light_frustums(world, *converted, allocator);
		convert_light_meshes(world, *converted, allocator);

		converted->scriptablePrimaryLightCount = asset->scriptablePrimaryLightCount;
		converted->firstScriptablePrimaryLight = asset->firstScriptablePrimaryLight;
		converted->firstScriptableResidentLight = asset->scriptablePrimaryLightCount ? asset->firstScriptablePrimaryLight : 0xFFFFFFFF;
		converted->lightTreeBits = allocator.allocate_array<unsigned int>((asset->primaryLightCount + 31) >> 5);
		const auto tree_lights = light_tree_lights(asset, world);
		for (const auto light : tree_lights)
		{
			converted->lightTreeBits[light >> 5] |= 1u << (light & 31);
		}

		converted->transientTableSize = asset->transientTableSize;
		converted->transientTable = asset->transientTable;
		converted->changeListInfo.changeListNumber = asset->changeListInfo.changeListNumber;
		converted->changeListInfo.time = asset->changeListInfo.time;
		converted->changeListInfo.userName = asset->changeListInfo.userName;
		convert_umbra_gates(asset, *converted, allocator);

		ZONETOOL_INFO("comworld \"%s\": %u resident primary lights, %zu in the light tree, %zu light defs", asset->name,
			asset->primaryLightCount, tree_lights.size(), defs.size());
		return converted;
	}

	void dump(ComWorld* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		zonetool::iw9::com_world::dump(converted);
		add_csv_row("com_map", map_name(asset->name));

		std::vector<target::GfxLightDef*> defs;
		for (auto i = 0u; i < converted->primaryLightCount; i++)
		{
			const auto def = converted->primaryLights[i].def;
			if (def && std::ranges::find(defs, def) == defs.end())
			{
				defs.emplace_back(def);
				zonetool::iw9::light_def::dump(def);
				add_csv_row("lightdef", target::xhash_name(def->name));
			}
		}
	}
}
