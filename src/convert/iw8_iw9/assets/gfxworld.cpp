#include <std_include.hpp>

#include "../include.hpp"
#include "comworld.hpp"
#include "gfximage.hpp"
#include "gfxworld.hpp"
#include "material.hpp"
#include "xmodel.hpp"

#include <formats/image_compress.hpp>
#include <formats/umbra_tome.hpp>

namespace zonetool::iw8::converter::iw9
{
	namespace
	{
		namespace target = zonetool::iw9;

		template <typename T>
		unsigned char* zeroed_bytes(const std::size_t count, utils::memory::allocator& allocator)
		{
			if (!count)
			{
				return nullptr;
			}

			return reinterpret_cast<unsigned char*>(allocator.allocate_array<T>(count));
		}

		template <typename T>
		unsigned char* copied_bytes(const T* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, sizeof(T) * count);
			return reinterpret_cast<unsigned char*>(result);
		}

		template <typename Target, typename Source>
		Target* copied_array(const Source* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(Target) == sizeof(Source));
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<Target>(count);
			std::memcpy(result, source, sizeof(Target) * count);
			return result;
		}

		unsigned short cluster_count(const GfxSurface& surface)
		{
			return static_cast<unsigned short>((surface.tris.triCount + 63) / 64);
		}

		template <typename T>
		T read_at(const char* data, const std::size_t offset)
		{
			T value;
			std::memcpy(&value, data + offset, sizeof(T));
			return value;
		}

		template <typename T>
		void append(std::vector<char>& data, const T& value)
		{
			const auto bytes = reinterpret_cast<const char*>(&value);
			data.insert(data.end(), bytes, bytes + sizeof(T));
		}

		unsigned int append_indexed_stream(std::vector<char>& data, const GfxWorldDrawVerts& verts, const unsigned int offset,
			const std::size_t source_stride, const std::size_t copy_size, const std::vector<unsigned short>& unique_verts)
		{
			if (!offset || !verts.auxData || unique_verts.empty())
			{
				return 0;
			}

			const auto max_vert = *std::ranges::max_element(unique_verts);
			if (offset + source_stride * (max_vert + 1ull) > verts.auxDataSize)
			{
				return 0;
			}

			const auto result = static_cast<unsigned int>(data.size());
			data.reserve(data.size() + copy_size * unique_verts.size());
			for (const auto index : unique_verts)
			{
				const auto* src = verts.auxData + offset + source_stride * index;
				data.insert(data.end(), src, src + copy_size);
			}

			return result;
		}

		unsigned int append_colors(std::vector<char>& data, const GfxWorldDrawVerts& verts, const GfxWorldSurfData& source,
			const std::vector<unsigned short>& unique_verts)
		{
			if (!source.colorOffset || !verts.auxData || unique_verts.empty())
			{
				return 0;
			}

			const auto stride = std::max(1u, (source.layerCount + 3u) / 4u) * 4ull;
			return append_indexed_stream(data, verts, source.colorOffset, stride, 4, unique_verts);
		}

		float to_block_units(const std::array<float, 3>& position, const gfxworld::zone_vertex_block& block, const int axis)
		{
			return (position[axis] - block.origin[axis]) / block.scale;
		}

		std::uint64_t pack_block_units(const std::array<float, 3>& units)
		{
			std::uint64_t packed = 0;
			for (auto axis = 0; axis < 3; axis++)
			{
				packed |= static_cast<std::uint64_t>(std::clamp(units[axis], 0.0f, 2097151.0f)) << (21 * axis);
			}

			return packed;
		}

		std::uint64_t pack_position(const std::array<float, 3>& position, const gfxworld::zone_vertex_block& block)
		{
			std::array<float, 3> units{};
			for (auto axis = 0; axis < 3; axis++)
			{
				units[axis] = std::round(to_block_units(position, block, axis));
			}

			return pack_block_units(units);
		}

		void build_vertex_block(const GfxWorldDrawVerts& verts, const GfxWorldSurfData& source, const std::vector<unsigned short>& unique_verts,
			gfxworld::zone_vertex_block& block, std::vector<char>& data)
		{
			if (!verts.posData || unique_verts.empty())
			{
				return;
			}

			const auto max_vert = *std::ranges::max_element(unique_verts);
			if (source.xyzOffset + 12ull * (max_vert + 1ull) > verts.posDataSize)
			{
				return;
			}

			std::array<float, 3> mins{}, maxs{};
			for (std::size_t i = 0; i < unique_verts.size(); i++)
			{
				const auto position = read_at<std::array<float, 3>>(verts.posData, source.xyzOffset + 12ull * unique_verts[i]);
				for (auto axis = 0; axis < 3; axis++)
				{
					mins[axis] = i ? std::min(mins[axis], position[axis]) : position[axis];
					maxs[axis] = i ? std::max(maxs[axis], position[axis]) : position[axis];
				}
			}

			auto extent = 0.0f;
			for (auto axis = 0; axis < 3; axis++)
			{
				block.origin[axis] = std::floor(mins[axis]);
				extent = std::max(extent, maxs[axis] - block.origin[axis]);
			}

			block.scale = 1.0f / 128.0f;
			while (extent / block.scale > 2097151.0f)
			{
				block.scale *= 2.0f;
			}

			block.vertex_count = static_cast<unsigned int>(unique_verts.size());
			block.xyz_offset = static_cast<unsigned int>(data.size());
			data.reserve(data.size() + 8ull * unique_verts.size());
			for (const auto index : unique_verts)
			{
				const auto position = read_at<std::array<float, 3>>(verts.posData, source.xyzOffset + 12ull * index);
				append(data, pack_position(position, block));
			}

			const auto layer_count = std::min(source.layerCount, 4u);
			block.tangent_frame_offset = append_indexed_stream(data, verts, source.tangentFrameOffset, 4, 4, unique_verts);
			block.lmap_coord_offset = append_indexed_stream(data, verts, source.lmapCoordOffset, 8, 8, unique_verts);
			block.color_offset = append_colors(data, verts, source, unique_verts);
			block.tex_coord_offset = layer_count
				? append_indexed_stream(data, verts, source.texCoordOffset, 8ull * source.layerCount, 8ull * layer_count, unique_verts)
				: 0;
			for (auto layer = 0u; layer + 1 < layer_count && layer < std::size(block.normal_transform_offset); layer++)
			{
				block.normal_transform_offset[layer] = append_indexed_stream(data, verts, source.normalTransformOffset[layer], 4, 4, unique_verts);
			}

			block.valid = true;
		}

		target::GfxWorldTriCluster build_tri_cluster(const GfxWorldDrawVerts& verts, const GfxSurface& surface, const GfxWorldSurfData& source,
			const gfxworld::zone_vertex_block& block, const unsigned int first_tri, const unsigned int tri_count)
		{
			target::GfxWorldTriCluster cluster{};
			cluster.cone = 0xE0080200;
			cluster.unknown14 = -std::numeric_limits<float>::max();
			cluster.unknown18 = -std::numeric_limits<float>::max();

			cluster.triOffset = static_cast<unsigned short>(first_tri);
			cluster.triCount = static_cast<unsigned short>(tri_count);

			const auto first_index = surface.tris.baseIndex + 3ull * first_tri;
			if (!block.valid || !verts.posData || !verts.indices || first_index + 3ull * tri_count > verts.indexCount)
			{
				return cluster;
			}

			std::array<float, 3> mins{}, maxs{};
			auto have_pos = false;
			for (auto i = 0u; i < 3 * tri_count; i++)
			{
				const auto index = verts.indices[first_index + i];
				if (source.xyzOffset + 12ull * (index + 1ull) > verts.posDataSize)
				{
					continue;
				}

				const auto position = read_at<std::array<float, 3>>(verts.posData, source.xyzOffset + 12ull * index);
				for (auto axis = 0; axis < 3; axis++)
				{
					mins[axis] = have_pos ? std::min(mins[axis], position[axis]) : position[axis];
					maxs[axis] = have_pos ? std::max(maxs[axis], position[axis]) : position[axis];
				}

				have_pos = true;
			}

			if (have_pos)
			{
				std::array<float, 3> lower{}, upper{};
				for (auto axis = 0; axis < 3; axis++)
				{
					lower[axis] = std::floor(to_block_units(mins, block, axis));
					upper[axis] = std::ceil(to_block_units(maxs, block, axis));
				}

				cluster.mins = pack_block_units(lower);
				cluster.maxs = pack_block_units(upper);
			}

			return cluster;
		}

		gfxworld::zone_geometry build_zone_geometry(const GfxWorld* world, const unsigned int zone_index, const GfxWorldDrawVerts& verts)
		{
			const auto& surfaces = world->surfaces;

			gfxworld::zone_geometry geometry;
			geometry.data.resize(4);
			geometry.blocks.resize(surfaces.count);
			if (verts.indices && verts.indexCount)
			{
				geometry.indices.assign(verts.indices, verts.indices + verts.indexCount);
			}

			std::vector<int> remap(65536, -1);
			std::vector<unsigned short> unique_verts;
			for (auto i = 0u; i < surfaces.count; i++)
			{
				const auto& surface = surfaces.surfaces[i];
				if (surface.transientZone != zone_index)
				{
					continue;
				}

				const auto valid = surface.surfDataIndex < surfaces.surfDataCount
					&& surfaces.surfData[surface.surfDataIndex].transientZone == zone_index;
				if (valid && surface.tris.triCount && verts.indices
					&& surface.tris.baseIndex + 3ull * surface.tris.triCount <= verts.indexCount)
				{
					unique_verts.clear();
					const auto index_count = 3u * surface.tris.triCount;
					for (auto k = 0u; k < index_count; k++)
					{
						const auto orig = verts.indices[surface.tris.baseIndex + k];
						auto mapped = remap[orig];
						if (mapped < 0)
						{
							mapped = static_cast<int>(unique_verts.size());
							remap[orig] = mapped;
							unique_verts.push_back(orig);
						}

						geometry.indices[surface.tris.baseIndex + k] = static_cast<unsigned short>(mapped);
					}

					build_vertex_block(verts, surfaces.surfData[surface.surfDataIndex], unique_verts, geometry.blocks[i], geometry.data);
					for (const auto orig : unique_verts)
					{
						remap[orig] = -1;
					}
				}

				const auto& block = geometry.blocks[i];
				const auto& source = surfaces.surfData[valid ? surface.surfDataIndex : 0];
				for (auto tri = 0u; tri < surface.tris.triCount; tri += 64)
				{
					geometry.clusters.emplace_back(build_tri_cluster(verts, surface, source, block, tri, std::min<unsigned int>(64, surface.tris.triCount - tri)));
				}
			}

			return geometry;
		}

		target::XHash image_name(const char* name)
		{
			return std::string_view(name).find('*') != std::string_view::npos ? target::xhash(name) : target::xhash_named(name);
		}

		target::GfxImage* image_reference(GfxImage* image, utils::memory::allocator& allocator)
		{
			if (!image)
			{
				return nullptr;
			}

			gfximage::dump(image);
			const auto result = allocator.allocate<target::GfxImage>();
			result->name = image_name(image->name);
			return result;
		}

		void add_bounds(const Bounds& bounds, vec3_t& mins, vec3_t& maxs)
		{
			for (auto i = 0; i < 3; i++)
			{
				mins[i] = std::min(mins[i], bounds.midPoint[i] - bounds.halfSize[i]);
				maxs[i] = std::max(maxs[i], bounds.midPoint[i] + bounds.halfSize[i]);
			}
		}

		void convert_bounds(const GfxWorld* asset, target::GfxWorld* result)
		{
			std::memcpy(&result->bounds, &asset->bounds, sizeof(result->bounds));

			vec3_t mins{};
			vec3_t maxs{};
			for (auto i = 0; i < 3; i++)
			{
				mins[i] = std::numeric_limits<float>::max();
				maxs[i] = std::numeric_limits<float>::lowest();
			}

			for (auto i = 0u; i < asset->surfaces.count; i++)
			{
				const auto material = asset->surfaces.surfaces[i].material;
				if (!material || (material->surfaceFlags & SURFACE_FLAG_SKY) == 0)
				{
					add_bounds(asset->surfaces.surfaceBounds[i].bounds, mins, maxs);
				}
			}

			vec3_t brush_mins{};
			vec3_t brush_maxs{};
			std::memcpy(brush_mins, mins, sizeof(brush_mins));
			std::memcpy(brush_maxs, maxs, sizeof(brush_maxs));

			auto clipped = 0u;
			for (auto i = 0u; i < asset->smodels.collectionCount; i++)
			{
				if ((asset->smodels.collections[i].flags & target::STATIC_MODEL_COLLECTION_FLAG_UNKNOWN_80) != 0)
				{
					continue;
				}

				const auto& bounds = asset->smodels.collectionBounds[i];
				auto outside = false;
				for (auto j = 0; j < 3; j++)
				{
					const auto low = std::max(bounds.midPoint[j] - bounds.halfSize[j], brush_mins[j]);
					const auto high = std::min(bounds.midPoint[j] + bounds.halfSize[j], brush_maxs[j]);
					outside |= low != bounds.midPoint[j] - bounds.halfSize[j] || high != bounds.midPoint[j] + bounds.halfSize[j];
					mins[j] = std::min(mins[j], low);
					maxs[j] = std::max(maxs[j], high);
				}
				clipped += outside;
			}

			if (clipped)
			{
				ZONETOOL_INFO("%u static model collections are clipped to the brush bounds for the sun shadow range", clipped);
			}

			for (auto i = 0; i < 3; i++)
			{
				result->unknown3C.midPoint[i] = (mins[i] + maxs[i]) * 0.5f;
				result->unknown3C.halfSize[i] = (maxs[i] - mins[i]) * 0.5f;
			}
		}

		void convert_surfaces(const GfxWorld* asset, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			const auto& source = asset->surfaces;
			auto& surfaces = result->surfaces;
			const auto count = source.count;

			std::vector<Material*> materials;
			std::unordered_map<const Material*, unsigned int> material_indices;
			for (auto i = 0u; i < count; i++)
			{
				const auto material = source.surfaces[i].material;
				if (material_indices.emplace(material, static_cast<unsigned int>(materials.size())).second)
				{
					materials.emplace_back(material);
				}
			}

			surfaces.unknown0 = count;
			surfaces.unknown4 = asset->modelCount ? asset->models[0].startSurfIndex + asset->models[0].surfaceCount : count;
			surfaces.unknown8 = count;
			surfaces.unknownC = static_cast<unsigned int>(materials.size());
			surfaces.unknown18 = surfaces.unknownC;
			surfaces.unknown1C = surfaces.unknownC;
			surfaces.litOpaqueSurfsBegin = 0;
			surfaces.litOpaqueSurfsEnd = surfaces.unknown4; // 0x2205911
			surfaces.unknown2C = surfaces.unknown4;
			std::fill(std::begin(surfaces.unknown30), std::end(surfaces.unknown30), surfaces.unknown4);
			surfaces.unknown50 = count;

			const auto records = allocator.allocate_array<target::GfxWorldSurface>(count);
			const auto indices = allocator.allocate_array<unsigned int>(count);
			const auto bounds = allocator.allocate_array<Bounds>(count);
			const auto zones = allocator.allocate_array<unsigned short>(count);
			const auto quantization = allocator.allocate_array<vec4_t>(count);
			const auto draw_data = allocator.allocate_array<target::GfxWorldUgbSurfData>(count);

			std::unordered_map<unsigned int, gfxworld::zone_geometry> geometry;
			std::unordered_map<unsigned int, unsigned int> next_cluster;
			auto lost = 0u;
			for (auto i = 0u; i < count; i++)
			{
				const auto& surface = source.surfaces[i];
				auto& record = records[i];
				record.baseIndex = surface.tris.baseIndex;
				record.firstCluster = next_cluster[surface.transientZone];
				record.ugbIndex = i;
				record.materialIndex = material_indices[surface.material];
				record.triCount = surface.tris.triCount;
				record.clusterCount = cluster_count(surface);
				record.vertexCount = surface.tris.vertexCount;
				record.transientZone = surface.transientZone;
				record.unknown1C = 63;
				const auto is_sky = surface.material && (surface.material->surfaceFlags & SURFACE_FLAG_SKY) != 0;
				record.flags = is_sky ? static_cast<unsigned char>(surface.flags & ~1u) : surface.flags;
				record.unknown1E = 0xFFFF;
				next_cluster[surface.transientZone] += record.clusterCount;

				indices[i] = i;
				zones[i] = surface.transientZone;
				bounds[i] = source.surfaceBounds[i].bounds;

				auto& data = draw_data[i];
				data.transientZone = surface.transientZone;
				data.unknown14 = 0xFFFF;
				data.unknown18 = is_sky ? 0x1FE : surface.lightmapIndex; // TODO: stock values 0 to 6 and 0x1FE

				const auto zone = surface.transientZone < std::size(asset->draw.transientZones) ? asset->draw.transientZones[surface.transientZone] : nullptr;
				if (!zone || surface.surfDataIndex >= source.surfDataCount)
				{
					lost++;
					continue;
				}

				auto entry = geometry.find(surface.transientZone);
				if (entry == geometry.end())
				{
					entry = geometry.emplace(surface.transientZone, build_zone_geometry(asset, surface.transientZone, zone->drawVerts)).first;
				}

				const auto& block = entry->second.blocks[i];
				if (!block.valid)
				{
					lost++;
					continue;
				}

				record.vertexCount = static_cast<unsigned short>(block.vertex_count);
				record.xyzOffset = block.xyz_offset;
				std::memcpy(data.xyzOrigin, block.origin, sizeof(data.xyzOrigin));
				data.xyzScale = block.scale;
				data.layerCount = std::min(source.surfData[surface.surfDataIndex].layerCount, 4u);
				data.vertexCount = block.vertex_count;
				data.xyzOffset = block.xyz_offset;
				data.tangentFrameOffset = block.tangent_frame_offset;
				data.lmapCoordOffset = block.lmap_coord_offset;
				data.colorOffset = block.color_offset;
				data.texCoordOffset = block.tex_coord_offset;
				std::memcpy(data.normalTransformOffset, block.normal_transform_offset, sizeof(data.normalTransformOffset));
				std::memcpy(quantization[i], &data, sizeof(vec4_t));
			}

			if (lost)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": %u of %u surfaces have no vertex data", asset->name, lost, count);
			}

			surfaces.unknown60 = reinterpret_cast<unsigned char*>(indices);
			surfaces.unknown68 = reinterpret_cast<unsigned char*>(records);
			surfaces.unknown78 = reinterpret_cast<unsigned char*>(bounds);
			surfaces.unknown88 = reinterpret_cast<unsigned char*>(zones);
			surfaces.unknownA0 = reinterpret_cast<unsigned char*>(draw_data);
			surfaces.unknownA8 = reinterpret_cast<unsigned char*>(quantization);
			surfaces.unknownB8 = zeroed_bytes<char>(0x80 * count, allocator);
			surfaces.unknownC0 = zeroed_bytes<char>(0xC * count, allocator);

			surfaces.unknown90 = allocator.allocate_array<target::Material*>(materials.size());
			const auto material_flags = allocator.allocate_array<unsigned int>(materials.size());
			for (auto i = 0u; i < materials.size(); i++)
			{
				surfaces.unknown90[i] = material::reference(materials[i], allocator);
				material_flags[i] = 0xFFFFFFFF;
			}

			surfaces.unknown98 = zeroed_bytes<unsigned int>(materials.size(), allocator);
			surfaces.unknown138 = reinterpret_cast<unsigned char*>(material_flags);

			surfaces.unknown10 = asset->modelCount;
			surfaces.unknown58 = allocator.allocate_array<target::GfxWorldSurfaceGroup>(asset->modelCount);
			for (auto i = 0; i < asset->modelCount; i++)
			{
				const auto& model = asset->models[i];
				auto& group = surfaces.unknown58[i];
				std::memcpy(group.bounds.midPoint, model.bounds.midPoint, sizeof(group.bounds.midPoint));
				std::memcpy(group.bounds.halfSize, model.bounds.halfSize, sizeof(group.bounds.halfSize));
				group.startSurfIndex = model.startSurfIndex;
				group.endSurfIndex = model.startSurfIndex + model.surfaceCount;
			}

			auto& buffers = surfaces.unknownD0; // brush model texel density (0x36d33e4, 0x36cfa20)
			buffers.unknown8 = surfaces.unknown0 - surfaces.unknown4;
			buffers.unknownC = 1;
			buffers.unknown20 = zeroed_bytes<unsigned int>(buffers.unknown8, allocator);
			buffers.unknown28 = zeroed_bytes<float>(buffers.unknownC, allocator);

			ZONETOOL_WARNING("gfxworld \"%s\": surface sort ranges and the surface buffers are not converted", asset->name);
		}

		void convert_static_model_expansion(const GfxStaticModelExpansion& source, target::GfxWorldStaticModelExpansion& result)
		{
			result.firstStaticModelSurfaceIndex = source.firstStaticModelSurfaceIndex;
			result.numLods = static_cast<unsigned char>(source.numLods << 4);
			result.numSurfs = source.numSurfs;
			std::memcpy(&result.modelBounds, &source.modelBounds, sizeof(result.modelBounds));
			std::memcpy(result.lodInfo, source.lodInfo, sizeof(result.lodInfo));

			result.lodDist[0] = 0.0f;
			for (auto i = 0u; i < source.numLods && i < std::size(source.lodDist); i++)
			{
				result.lodDist[i + 1] = source.lodDist[i];
			}
		}

		void convert_static_models(const GfxWorld* asset, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			const auto& source = asset->smodels;
			auto& smodels = result->smodels;

			smodels.unknown0 = source.surfaceCount;
			smodels.unknown4 = source.modelCount;
			smodels.unknown8 = source.collectionCount;
			smodels.unknownC = source.instanceCount;
			smodels.unknown10 = source.clutterCollectionCount;
			smodels.unknown18 = source.lmapTransformsCount;
			smodels.unknown1C = source.materialCount;

			smodels.unknown50 = copied_bytes(source.surfaces, source.surfaceCount, allocator);

			smodels.unknown58 = allocator.allocate_array<target::GfxWorldStaticModelInst>(source.modelCount);
			for (auto i = 0u; i < source.modelCount; i++)
			{
				smodels.unknown58[i].unknown0 = xmodel::reference(source.models[i].model, allocator);
				smodels.unknown58[i].unknown8[0] = static_cast<char>(source.models[i].flags & ~target::STATIC_MODEL_FLAG_UNKNOWN_10); // TODO: needs smodels.unknown20..28 (0x2ede850)
			}

			smodels.unknown60 = copied_bytes(source.clutterCollections, source.clutterCollectionCount, allocator);

			auto queued_collections = 0u;
			const auto collections = allocator.allocate_array<target::GfxStaticModelCollection>(source.collectionCount);
			for (auto i = 0u; i < source.collectionCount; i++)
			{
				std::memcpy(&collections[i], &source.collections[i], sizeof(collections[i]));
				if (collections[i].instanceCount)
				{
					collections[i].pad = static_cast<char>(source.instanceFlags[collections[i].firstInstance]); // lod scale index (0x4b95d90)
				}
				queued_collections += (collections[i].flags & target::STATIC_MODEL_COLLECTION_FLAG_UNKNOWN_40) != 0;
				collections[i].flags &= ~target::STATIC_MODEL_COLLECTION_FLAG_UNKNOWN_40;
			}
			smodels.unknown68 = reinterpret_cast<unsigned char*>(collections);

			if (queued_collections)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": %u static model collections lose the flag 0x40", asset->name, queued_collections);
			}
			smodels.unknown80 = copied_bytes(source.instanceFlags, source.instanceCount, allocator);
			smodels.unknown88 = copied_bytes(source.collectionBounds, source.collectionCount, allocator);

			smodels.unknown90 = allocator.allocate_array<target::Material*>(source.materialCount);
			for (auto i = 0u; i < source.materialCount; i++)
			{
				smodels.unknown90[i] = material::reference(source.materials[i], allocator);
			}

			smodels.unknown98 = copied_bytes(source.modelStaticIndirection, source.instanceCount, allocator);

			const auto instances = allocator.allocate_array<target::GfxWorldSModelInstanceData>(source.instanceCount);
			for (auto i = 0u; i < source.instanceCount; i++)
			{
				const auto& instance = source.smodelInstanceData[i];
				std::memcpy(instances[i].translation, instance.translation, sizeof(instances[i].translation));
				std::memcpy(instances[i].orientation, instance.orientation, sizeof(instances[i].orientation));
				instances[i].scale = half_float::float_to_half(instance.scale);
			}
			smodels.unknownA8 = reinterpret_cast<unsigned char*>(instances);

			smodels.unknownB8 = copied_bytes(source.lmapTransforms, source.lmapTransformsCount, allocator);
			smodels.unknownC8 = copied_bytes(source.smodelSurfData, source.surfaceCount, allocator);
			smodels.unknownD8 = copied_bytes(source.clutterCollectionGPUData, source.clutterCollectionCount, allocator);

			const auto expansions = allocator.allocate_array<target::GfxWorldStaticModelExpansion>(source.modelCount);
			for (auto i = 0u; i < source.modelCount; i++)
			{
				convert_static_model_expansion(source.smodelExpansionData[i], expansions[i]);
			}
			smodels.unknownF8 = reinterpret_cast<unsigned char*>(expansions);

			smodels.unknown108 = copied_bytes(source.smodelSurfMatIndirection, source.surfaceCount, allocator);
			smodels.unknown120 = copied_bytes(source.smodelSurfUGBIndirection, source.surfaceCount, allocator);

			if (source.splinedModelInstanceCount || source.clutterTintCount)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": %u splined models and %u clutter tints are not converted", asset->name,
					source.splinedModelInstanceCount, source.clutterTintCount);
			}
		}

		void convert_aabb_tree(const GfxWorld* asset, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			auto& planes = result->dpvsPlanes;
			const auto surface_count = result->surfaces.unknown4;
			const auto smodel_count = std::min(result->smodels.unknown8, 0xFFFFu);

			const auto root = allocator.allocate<target::GfxWorldAabbNode>();
			std::memcpy(&root->bounds, &asset->bounds, sizeof(root->bounds));
			root->startSurfIndex = 0;
			root->endSurfIndex = surface_count;
			root->startSmodelIndex = 0;
			root->endSmodelIndex = static_cast<unsigned short>(smodel_count);

			const auto surface_indices = allocator.allocate_array<unsigned int>(surface_count);
			for (auto i = 0u; i < surface_count; i++)
			{
				surface_indices[i] = i;
			}

			const auto smodel_indices = allocator.allocate_array<unsigned short>(smodel_count);
			for (auto i = 0u; i < smodel_count; i++)
			{
				smodel_indices[i] = static_cast<unsigned short>(i);
			}

			planes.unknown10Count = 1; // 0x4c0b9dc
			planes.unknown18Count = surface_count;
			planes.unknown20Count = smodel_count;
			planes.unknown10 = root;
			planes.unknown18 = surface_indices;
			planes.unknown20 = smodel_indices;
		}

		void convert_lights(const GfxWorld* asset, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			auto& cells = result->unknown1540;
			cells.lastSunPrimaryLightIndex = asset->lastSunPrimaryLightIndex;
			cells.primaryLightCount = asset->primaryLightCount;
			cells.firstMutablePrimaryLight = asset->firstMutablePrimaryLight;
			cells.mutablePrimaryLightCount = asset->mutablePrimaryLightCount;
			cells.firstStaticScriptablesPrimaryLight = asset->firstStaticScriptablesPrimaryLight;
			cells.staticScriptablesPrimaryLightCount = asset->staticScriptablesPrimaryLightCount;
			cells.firstStaticScriptablePrimaryLight = asset->firstStaticScriptablePrimaryLight;
			cells.staticScriptablePrimaryLightCount = asset->staticScriptablePrimaryLightCount;
			cells.firstMovingScriptablePrimaryLight = asset->firstMovingScriptablePrimaryLight;
			cells.movingScriptablePrimaryLightCount = asset->movingScriptablePrimaryLightCount;
			cells.staticSpotOmniPrimaryLightCountAligned = asset->staticSpotOmniPrimaryLightCountAligned;
			cells.shadowBitsArrayPitch = asset->shadowBitsArrayPitch;
			result->unknown20 = asset->lastSunPrimaryLightIndex;

			result->unknown2328 = allocator.allocate_array<target::GfxWorldUnknown2328>(asset->primaryLightCount);
			for (auto i = 0u; asset->shadowGeomOptimized && i < asset->primaryLightCount; i++)
			{
				const auto& geometry = asset->shadowGeomOptimized[i];
				auto& entry = result->unknown2328[i];
				entry.unknown0 = geometry.smodelCount;
				entry.unknown2 = geometry.surfaceCount;
				entry.unknown8 = copied_bytes(geometry.smodelIndex, geometry.smodelCount, allocator);
				entry.unknown10 = copied_bytes(geometry.sortedSurfIndex, geometry.surfaceCount, allocator);
			}
		}

		float probe_radiance_scale(const GfxWorldReflectionProbeData& source, const unsigned int probe_index)
		{
			const auto count = source.reflectionProbeCount;
			if (!source.reflectionProbeSH || probe_index >= count)
			{
				return 1.0f;
			}

			const auto red = source.reflectionProbeSH[count + probe_index].coeffs[0];
			const auto green = source.reflectionProbeSH[2 * count + probe_index].coeffs[0];
			const auto blue = source.reflectionProbeSH[3 * count + probe_index].coeffs[0];
			return 0.282095f * (0.2126f * red + 0.7152f * green + 0.0722f * blue);
		}

		void convert_reflection_probes(const GfxWorld* asset, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			const auto& source = asset->draw.reflectionProbeData;
			auto& probes = result->reflectionProbes;
			const auto probe_count = source.reflectionProbeCount;
			const auto instance_count = source.reflectionProbeInstanceCount;

			const auto array_image = source.reflectionProbeArrayImage_octahedron
				? source.reflectionProbeArrayImage_octahedron
				: source.reflectionProbeArrayImage;
			if (const auto image = image_reference(array_image, allocator))
			{
				probes.unknown20 = 1;
				probes.unknown28 = allocator.allocate_array<target::GfxImage*>(1);
				probes.unknown28[0] = image;
			}

			if (!probe_count)
			{
				return;
			}

			const auto out_probes = allocator.allocate_array<target::GfxWorldReflectionProbe>(probe_count);
			std::vector<unsigned short> ordered_instances;
			ordered_instances.reserve(instance_count);
			std::vector<bool> emitted(instance_count, false);

			for (auto i = 0u; i < probe_count; i++)
			{
				auto& out = out_probes[i];
				out.probeRelightingIndex = 0xFFFF; // 0x4dd4725
				out.probeImageIndirection = 0xFFF00000u | i;

				if (!source.reflectionProbes)
				{
					continue;
				}

				const auto& in = source.reflectionProbes[i];
				std::memcpy(out.origin, in.origin, sizeof(out.origin));
				std::memcpy(out.angles, in.angles, sizeof(out.angles));
				out.startInstance = static_cast<unsigned short>(ordered_instances.size());

				for (auto j = 0u; in.probeInstances && j < in.probeInstanceCount; j++)
				{
					const auto index = in.probeInstances[j];
					if (index < instance_count)
					{
						ordered_instances.push_back(index);
						emitted[index] = true;
					}
				}

				out.endInstance = static_cast<unsigned short>(ordered_instances.size());
			}

			for (auto i = 0u; i < instance_count; i++)
			{
				if (!emitted[i])
				{
					ordered_instances.push_back(static_cast<unsigned short>(i));
				}
			}

			const auto out_instance_count = source.reflectionProbeInstances ? static_cast<unsigned int>(ordered_instances.size()) : 0u;
			const auto out_instances = out_instance_count
				? allocator.allocate_array<target::GfxWorldReflectionProbeInstance>(out_instance_count)
				: nullptr;

			for (auto i = 0u; i < out_instance_count; i++)
			{
				const auto& in = source.reflectionProbeInstances[ordered_instances[i]];
				auto& out = out_instances[i];
				std::memcpy(out.probePosition, in.probePosition, sizeof(out.probePosition));
				out.probeImageIndex = in.probeImageIndex;
				out.lodLevel = in.lodLevel;
				out.flags = in.flags;
				std::memcpy(out.probeRotation, in.probeRotation, sizeof(out.probeRotation));
				std::memcpy(&out.volumeObb, &in.volumeObb, sizeof(out.volumeObb));
				out.priority = in.priority;
				std::memcpy(out.feather, in.feather, sizeof(out.feather));
				std::memcpy(out.expandProjectionNeg, in.expandProjectionNeg, sizeof(out.expandProjectionNeg));
				std::memcpy(out.expandProjectionPos, in.expandProjectionPos, sizeof(out.expandProjectionPos));
				out.radianceScale = probe_radiance_scale(source, in.probeImageIndex);
				if (probe_count <= 4 || std::max(out.volumeObb.halfSize[0], out.volumeObb.halfSize[1]) >= 2000.0f)
				{
					out.flags |= target::REFLECTION_PROBE_INSTANCE_NO_PARALLAX;
				}
				if (out.radianceScale <= 0.0f)
				{
					out.flags |= target::REFLECTION_PROBE_INSTANCE_NO_PARALLAX;
					out.radianceScale = std::numeric_limits<float>::max(); // diffuse clamp only
				}
			}

			probes.unknown4 = probe_count;
			probes.unknown18 = out_probes;
			probes.unknown68 = out_instance_count;
			probes.unknown70 = out_instances;
			probes.unknown88 = source.reflectionProbeSH
				? copied_bytes(source.reflectionProbeSH, 4 * probe_count, allocator)
				: zeroed_bytes<unsigned char>(0x90 * probe_count, allocator);
		}

		void convert_heightfields(const GfxWorld* asset, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			if (asset->heightfieldCount > 0 && asset->heightfields)
			{
				const auto count = static_cast<unsigned int>(asset->heightfieldCount);
				const auto entries = allocator.allocate_array<target::GfxWorldUnknown1A70>(count);
				for (auto i = 0u; i < count; i++)
				{
					const auto& in = asset->heightfields[i];
					auto& out = entries[i];
					std::memcpy(&out.bounds, &in.bounds, sizeof(out.bounds));
					std::memcpy(out.lookupMatrix, in.lookupMatrix, sizeof(out.lookupMatrix));
					out.unknown58 = image_reference(in.image, allocator);
				}

				result->unknown1A68 = count; // 0x4e55f4d
				result->unknown1A70 = entries;
				return;
			}

			const auto entry = allocator.allocate<target::GfxWorldUnknown1A70>();
			std::memcpy(&entry->bounds, &asset->bounds, sizeof(entry->bounds));
			std::memcpy(entry->lookupMatrix, asset->outdoorLookupMatrix, sizeof(entry->lookupMatrix));
			entry->unknown58 = image_reference(asset->outdoorImage, allocator);

			result->unknown1A68 = 1;
			result->unknown1A70 = entry;
		}

		void convert_voxel_trees(const GfxWorld* asset, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			if (asset->voxelTreeCount <= 0 || !asset->voxelTree)
			{
				return;
			}

			const auto count = static_cast<unsigned int>(asset->voxelTreeCount);
			const auto entries = allocator.allocate_array<target::GfxWorldUnknown1A60>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto& in = asset->voxelTree[i];
				auto& out = entries[i];
				std::memcpy(out.unknown0, &in.zoneBound, sizeof(out.unknown0));
				out.topDownViewNodeCount = in.voxelTopDownViewNodeCount;
				out.internalNodeCount = in.voxelInternalNodeCount;
				out.treeHeader = copied_array<target::GfxVoxelTreeHeader>(in.voxelTreeHeader, 1, allocator);
				out.topDownViewNodes = copied_array<target::GfxVoxelTopDownViewNode>(in.voxelTopDownViewNodeArray, in.voxelTopDownViewNodeCount, allocator);
				out.internalNodes = copied_array<target::GfxVoxelInternalNode>(in.voxelInternalNodeArray, in.voxelInternalNodeCount, allocator);
			}

			result->unknown1A58 = count; // light grid voxel tree fallback (0x4b1c217)
			result->unknown1A60 = entries;
		}

		void convert_dpvs(const GfxWorld* asset, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			auto& dpvs = result->dpvs;
			dpvs.unknown0 = (asset->smodels.instanceCount + 31) / 32;
			dpvs.unknown4 = (asset->surfaces.count + 31) / 32;

			for (std::size_t i = 0; i < std::size(dpvs.unknown48); i++)
			{
				if (i < 4 || i >= 36)
				{
					dpvs.unknown48[i] = zeroed_bytes<unsigned int>(dpvs.unknown0, allocator);
					dpvs.unknown248[i] = zeroed_bytes<unsigned int>(dpvs.unknown4, allocator);
				}
			}

			dpvs.unknown478 = zeroed_bytes<unsigned int>(dpvs.unknown4, allocator);

			dpvs.unknown18 = (result->unknown1540.primaryLightCount + 31) / 32;
			dpvs.unknown450 = zeroed_bytes<unsigned int>(dpvs.unknown18, allocator);
			dpvs.unknown1C = (result->reflectionProbes.unknown68 + 31) / 32;
			dpvs.unknown458 = zeroed_bytes<unsigned int>(dpvs.unknown1C, allocator);

			dpvs.unknown20 = 2 * result->unknown1540.staticSpotOmniPrimaryLightCountAligned;
			dpvs.unknown488 = zeroed_bytes<unsigned int>(dpvs.unknown20, allocator);
			dpvs.unknown24 = 64 * 0x56; // 0x4dc6460
			dpvs.unknown490 = zeroed_bytes<unsigned int>(dpvs.unknown24, allocator);
			dpvs.unknown28 = dpvs.unknown24 * dpvs.unknown18;
			dpvs.unknown498 = zeroed_bytes<unsigned int>(dpvs.unknown28, allocator);

			const auto* map_ents = static_cast<MapEnts*>(db_find_asset(ASSET_TYPE_MAP_ENTS, asset->name));
			if (!map_ents)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": mapents not loaded, dynents get no visibility data", asset->name);
				return;
			}

			const auto dynent_count = map_ents->dynEntCount[0];
			dpvs.unknown4A8 = dynent_count; // 0x4E6090F
			dpvs.unknown4A0 = 2 * ((dynent_count + 31) / 32);
			dpvs.unknown4B0 = 32 * dpvs.unknown4A0; // TODO: re-verify
			dpvs.unknown4B8 = 2 * dynent_count * dpvs.unknown18; // TODO: re-verify
			dpvs.unknown4C0 = zeroed_bytes<unsigned int>(dpvs.unknown4A0, allocator);
			dpvs.unknown4D0 = zeroed_bytes<unsigned int>(dpvs.unknown4B0, allocator);
			dpvs.unknown4E0 = zeroed_bytes<unsigned int>(dpvs.unknown4B8, allocator);

			for (std::size_t i = 0; i < std::size(dpvs.unknown618); i++)
			{
				if (i != 3)
				{
					dpvs.unknown618[i] = zeroed_bytes<unsigned short>(dynent_count, allocator);
				}
			}

			dpvs.unknown870 = zeroed_bytes<unsigned short>(dynent_count, allocator);
			dpvs.unknown878 = zeroed_bytes<char>(0x10 * dynent_count, allocator);
		}

		target::GfxUmbraTome* build_umbra_tome(const GfxWorld* asset, const target::GfxWorld* world, utils::memory::allocator& allocator)
		{
			umbra_tome::object scene{};
			for (auto i = 0; i < 3; i++)
			{
				scene.minimum[i] = asset->bounds.midPoint[i] - asset->bounds.halfSize[i];
				scene.maximum[i] = asset->bounds.midPoint[i] + asset->bounds.halfSize[i];
			}

			for (auto i = 0u; i < asset->smodels.collectionCount; i++)
			{
				const auto& bounds = asset->smodels.collectionBounds[i];
				for (auto axis = 0; axis < 3; axis++)
				{
					scene.minimum[axis] = std::min(scene.minimum[axis], bounds.midPoint[axis] - bounds.halfSize[axis]);
					scene.maximum[axis] = std::max(scene.maximum[axis], bounds.midPoint[axis] + bounds.halfSize[axis]);
				}
			}

			const auto surface_count = world->surfaces.unknown4;
			const auto collection_count = world->smodels.unknown8;
			const auto probe_instance_count = world->reflectionProbes.unknown68;
			const auto primary_light_count = world->unknown1540.primaryLightCount;
			const auto first_primary_light = std::min(world->unknown1540.lastSunPrimaryLightIndex + 1, primary_light_count);
			const auto light_count = primary_light_count - first_primary_light;

			std::vector<umbra_tome::object> objects(surface_count + collection_count + probe_instance_count + light_count, scene);
			auto* object = objects.data();
			for (auto i = 0u; i < surface_count; i++)
			{
				(object++)->user_id = target::UMBRA_USER_ID_SURFACE | i;
			}

			for (auto i = 0u; i < collection_count; i++)
			{
				(object++)->user_id = target::UMBRA_USER_ID_SMODEL_COLLECTION | i;
			}

			for (auto i = 0u; i < probe_instance_count; i++)
			{
				(object++)->user_id = target::UMBRA_USER_ID_REFLECTION_PROBE | i;
			}

			for (auto i = first_primary_light; i < primary_light_count; i++)
			{
				(object++)->user_id = target::UMBRA_USER_ID_PRIMARY_LIGHT | i;
			}

			const auto tome = umbra_tome::build_single_cell(scene.minimum, scene.maximum, objects);
			if (tome.empty())
			{
				ZONETOOL_WARNING("gfxworld \"%s\": %zu umbra objects cannot be represented", asset->name, objects.size());
				return nullptr;
			}

			target::GfxUmbraTomeData header{};
			header.tomeSize = tome.size();
			header.tome = -4;

			const auto result = allocator.allocate<target::GfxUmbraTome>();
			result->name = target::xhash_named(map_name(asset->name));
			result->data.size = static_cast<unsigned int>(sizeof(header) + tome.size());
			result->data.flags = 0x80000000; // resident
			result->data.data = allocator.allocate_array<std::uint8_t>(result->data.size);
			std::memcpy(result->data.data, &header, sizeof(header));
			std::memcpy(result->data.data + sizeof(header), tome.data(), tome.size());
			return result;
		}

		void convert_umbra(const GfxWorld* asset, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			const auto tome = build_umbra_tome(asset, result, allocator);
			if (!tome)
			{
				return;
			}

			zonetool::iw9::gfx_umbra_tome::dump(tome);
			add_csv_row("gfxumbratome", map_name(asset->name));

			result->umbra.tomeCount = 1;
			result->umbra.tomes = allocator.allocate_array<target::GfxUmbraTome*>(1);
			result->umbra.tomes[0] = tome;

			ZONETOOL_WARNING("gfxworld \"%s\": the umbra tome is one cell, every surface, static model, reflection probe and primary light is visible", asset->name);
		}

		void convert_transient_zones(const GfxWorld* asset, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			auto count = 0u;
			auto has_light_grid = false;
			for (auto i = 0u; i < std::size(asset->draw.transientZones) && i < std::size(result->transientZones); i++)
			{
				const auto zone = asset->draw.transientZones[i];
				if (!zone || !zone->name)
				{
					continue;
				}

				result->transientZones[i] = allocator.allocate<target::GfxWorldTransientZone>();
				result->transientZones[i]->name = target::xhash_named(zone->name);
				count = i + 1;

				if (const auto* lg = zone->gpuLightGrid.gpuLightGrid; lg && lg->probeCount)
				{
					has_light_grid = true;
				}
			}

			result->transientZoneCount = count;
			if (has_light_grid)
			{
				result->unknown25B8[0] = 1;
				result->unknown25B8[1] = 1;
			}

			if (!count)
			{
				ZONETOOL_WARNING("gfxworld \"%s\" has no transient zones", asset->name);
			}
		}

		target::GfxLightmapType convert_lightmap_type(const GfxLightmapType type)
		{
			return type == GFX_LIGHTMAP_TYPE_AB_LIGHTING ? target::GFX_LIGHTMAP_TYPE_REGULAR_UNCOMPRESSED : static_cast<target::GfxLightmapType>(type);
		}

		void convert_lightmap_binding(const GfxWorld* asset, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			const auto& draw = asset->draw;
			auto& binding = result->unknown15C8;
			binding.lightmapType = convert_lightmap_type(draw.lightmapType); // 0x4e56c4d
			binding.lightmapCount = draw.lightmapCount;
			binding.unknown8 = draw.bakedLightScale > 0.0f ? draw.bakedLightScale : 1.0f;
			binding.lightmapTransientIndex = allocator.allocate_array<unsigned int>(draw.lightmapCount);
			std::memcpy(binding.lightmapTransientIndex, draw.lightmapTransientIndex, sizeof(unsigned int) * draw.lightmapCount);
		}

		struct light_tree_builder
		{
			std::vector<target::Bounds> bounds;
			std::vector<target::GfxWorldLightTreeNode> nodes;
			std::vector<target::GfxWorldLightTreeLeaf> leaves;
			std::vector<unsigned short> light_indices;

			unsigned short add_leaf(const std::vector<unsigned int>& lights)
			{
				auto& leaf = this->leaves.emplace_back();
				leaf.firstLight = static_cast<unsigned int>(this->light_indices.size());
				leaf.lightCount = static_cast<unsigned int>(lights.size());
				for (const auto light : lights)
				{
					this->light_indices.emplace_back(static_cast<unsigned short>(light));
				}

				return static_cast<unsigned short>(0x8000 | (this->leaves.size() - 1));
			}

			unsigned short add_node(const std::vector<unsigned int>& lights, const bool root)
			{
				if (!root && lights.size() <= 4)
				{
					return this->add_leaf(lights);
				}

				vec3_t mins{FLT_MAX, FLT_MAX, FLT_MAX};
				vec3_t maxs{-FLT_MAX, -FLT_MAX, -FLT_MAX};
				for (const auto light : lights)
				{
					for (auto i = 0; i < 3; i++)
					{
						mins[i] = std::min(mins[i], this->bounds[light].midPoint[i] - this->bounds[light].halfSize[i]);
						maxs[i] = std::max(maxs[i], this->bounds[light].midPoint[i] + this->bounds[light].halfSize[i]);
					}
				}

				auto axis = 0;
				for (auto i = 1; i < 3; i++)
				{
					if (maxs[i] - mins[i] > maxs[axis] - mins[axis])
					{
						axis = i;
					}
				}

				std::vector<float> centers;
				for (const auto light : lights)
				{
					centers.emplace_back(this->bounds[light].midPoint[axis]);
				}

				std::ranges::nth_element(centers, centers.begin() + centers.size() / 2);
				const auto split = centers.empty() ? 0.0f : std::round(centers[centers.size() / 2]);

				std::vector<unsigned int> low;
				std::vector<unsigned int> high;
				for (const auto light : lights)
				{
					const auto& light_bounds = this->bounds[light];
					if (light_bounds.midPoint[axis] - light_bounds.halfSize[axis] <= split)
					{
						low.emplace_back(light);
					}

					if (light_bounds.midPoint[axis] + light_bounds.halfSize[axis] > split)
					{
						high.emplace_back(light);
					}
				}

				if (!root && (low.size() == lights.size() || high.size() == lights.size()))
				{
					return this->add_leaf(lights);
				}

				const auto index = this->nodes.size();
				auto& node = this->nodes.emplace_back();
				node.split = static_cast<unsigned int>(static_cast<int>(split) + 0x80000);
				node.axis = axis;

				const auto low_child = root && low.size() == lights.size() ? this->add_leaf(low) : this->add_node(low, false);
				const auto high_child = root && high.size() == lights.size() ? this->add_leaf(high) : this->add_node(high, false);
				this->nodes[index].children[0] = low_child;
				this->nodes[index].children[1] = high_child;
				return static_cast<unsigned short>(index);
			}
		};

		void convert_light_tree(const GfxWorld* asset, const ComWorld* com_world, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			const auto lights = com_world ? comworld::light_tree_lights(com_world, asset) : std::vector<unsigned int>{};

			light_tree_builder builder;
			builder.bounds.resize(com_world ? com_world->primaryLightCount : 0);
			vec3_t mins{FLT_MAX, FLT_MAX, FLT_MAX};
			vec3_t maxs{-FLT_MAX, -FLT_MAX, -FLT_MAX};
			for (const auto light : lights)
			{
				builder.bounds[light] = comworld::light_mesh_bounds(asset, light);
				for (auto i = 0; i < 3; i++)
				{
					mins[i] = std::min(mins[i], builder.bounds[light].midPoint[i] - builder.bounds[light].halfSize[i]);
					maxs[i] = std::max(maxs[i], builder.bounds[light].midPoint[i] + builder.bounds[light].halfSize[i]);
				}
			}

			builder.add_node(lights, true);

			auto& tree = result->lightTree;
			tree.nodeCount = static_cast<unsigned short>(builder.nodes.size());
			tree.leafCount = static_cast<unsigned short>(builder.leaves.size());
			tree.lightIndexCount = static_cast<unsigned int>(builder.light_indices.size());
			if (lights.empty())
			{
				std::memcpy(&tree.bounds, &asset->bounds, sizeof(tree.bounds));
			}
			else
			{
				for (auto i = 0; i < 3; i++)
				{
					tree.bounds.midPoint[i] = (mins[i] + maxs[i]) * 0.5f;
					tree.bounds.halfSize[i] = (maxs[i] - mins[i]) * 0.5f;
				}
			}

			tree.nodes = allocator.allocate_array<target::GfxWorldLightTreeNode>(builder.nodes.size());
			tree.leaves = allocator.allocate_array<target::GfxWorldLightTreeLeaf>(builder.leaves.size());
			tree.lightIndices = allocator.allocate_array<unsigned short>(builder.light_indices.size());
			std::ranges::copy(builder.nodes, tree.nodes);
			std::ranges::copy(builder.leaves, tree.leaves);
			std::ranges::copy(builder.light_indices, tree.lightIndices);

			ZONETOOL_INFO("gfxworld \"%s\": light tree has %zu lights, %u nodes, %u leaves, %u indices", asset->name, lights.size(),
				tree.nodeCount, tree.leafCount, tree.lightIndexCount);
		}

		void convert_ies_profiles(const GfxWorld* asset, const ComWorld* com_world, target::GfxWorld* result, utils::memory::allocator& allocator)
		{
			auto& ies = result->iesProfiles;
			ies.lookupImage = image_reference(asset->draw.iesLookupTexture, allocator); // 0x4bad541

			const auto defs = comworld::ies_light_defs(com_world);
			ies.profileCount = static_cast<unsigned int>(defs.size());
			ies.profiles = allocator.allocate_array<target::GfxIesProfile>(defs.size());
			for (auto i = 0u; i < defs.size(); i++)
			{
				ies.profiles[i].firstPixel = defs[i]->firstPixel;
				ies.profiles[i].unknown4 = 256;
				ies.profiles[i].coordOffset = defs[i]->coordOffset;
				ies.profiles[i].coordScale = defs[i]->coordScale;
			}
		}

		void warn_dropped_data(const GfxWorld* asset)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": cells, brush models, decal volumes and volumetrics are not converted", asset->name);
		}
	}

	namespace gfxworld
	{
		target::GfxWorld* convert(const GfxWorld* asset, utils::memory::allocator& allocator)
		{
			const auto* com_world = static_cast<ComWorld*>(db_find_asset(ASSET_TYPE_COMWORLD, asset->name));
			const auto result = allocator.allocate<target::GfxWorld>();
			result->name = target::xhash_named(map_name(asset->name));
			result->baseName = asset->baseName;

			convert_bounds(asset, result);
			convert_surfaces(asset, result, allocator);
			convert_static_models(asset, result, allocator);
			convert_aabb_tree(asset, result, allocator);
			convert_lights(asset, result, allocator);

			result->unknown1990 = 1;
			result->unknown1998 = copied_bytes(&asset->outdoorLookupMatrix[0][0], 16, allocator);

			convert_reflection_probes(asset, result, allocator);
			convert_ies_profiles(asset, com_world, result, allocator);
			convert_heightfields(asset, result, allocator);
			convert_voxel_trees(asset, result, allocator);
			convert_dpvs(asset, result, allocator);
			convert_light_tree(asset, com_world, result, allocator);
			convert_umbra(asset, result, allocator);
			convert_transient_zones(asset, result, allocator);
			convert_lightmap_binding(asset, result, allocator);
			warn_dropped_data(asset);
			return result;
		}

		void dump(GfxWorld* asset)
		{
			utils::memory::allocator allocator;
			const auto converted = convert(asset, allocator);
			zonetool::iw9::gfx_world::dump(converted);
			add_csv_row("gfx_map", map_name(asset->name));
		}
	}

	namespace gfxworldtransientzone
	{
		namespace
		{
			const GfxWorld* find_world(const GfxWorldTransientZone* asset)
			{
				const GfxWorld* result = nullptr;
				db_enum_assets(ASSET_TYPE_GFXWORLD, [&](void* header)
				{
					const auto world = static_cast<const GfxWorld*>(header);
					const auto index = asset->transientZoneIndex;
					if (!result && index < std::size(world->draw.transientZones) && world->draw.transientZones[index]
						&& world->draw.transientZones[index]->name && !std::strcmp(world->draw.transientZones[index]->name, asset->name))
					{
						result = world;
					}
				});

				return result;
			}

			void convert_draw_verts(const GfxWorldTransientZone* asset, target::GfxWorldTransientZone* result, utils::memory::allocator& allocator)
			{
				const auto& source = asset->drawVerts;
				auto& verts = result->drawVerts;

				verts.indexCount = source.indexCount;
				verts.indices = allocator.allocate_array<unsigned short>((source.indexCount + 1) & ~1u);
				std::memcpy(verts.indices, source.indices, sizeof(unsigned short) * source.indexCount);

				const auto world = find_world(asset);
				if (!world)
				{
					ZONETOOL_WARNING("transient zone \"%s\": no gfxworld is loaded, the vertex data and the tri clusters are not written", asset->name);
					return;
				}

				const auto geometry = build_zone_geometry(world, asset->transientZoneIndex, source);
				if (!geometry.indices.empty())
				{
					std::memcpy(verts.indices, geometry.indices.data(), sizeof(unsigned short) * geometry.indices.size());
				}

				verts.posDataSize = static_cast<unsigned int>(geometry.data.size());
				verts.posData = allocator.allocate_array<char>((geometry.data.size() + 3) & ~3ull);
				std::memcpy(verts.posData, geometry.data.data(), geometry.data.size());

				verts.unknown20Count = static_cast<unsigned int>(geometry.clusters.size());
				verts.unknown20 = allocator.allocate_array<char>(sizeof(target::GfxWorldTriCluster) * geometry.clusters.size());
				std::memcpy(verts.unknown20, geometry.clusters.data(), sizeof(target::GfxWorldTriCluster) * geometry.clusters.size());
			}

			void convert_raw_image(const GfxImageRaw& source, target::GfxImageRaw& result)
			{
				const auto format = gfximage::convert_format(source.desc.format);
				const auto flags = gfximage::convert_flags(source.desc.flags);
				if (!format || !flags)
				{
					return;
				}

				result.desc.format = static_cast<target::GfxPixelFormat>(*format);
				result.desc.flags = *flags;
				result.desc.totalSize = source.desc.totalSize;
				result.desc.width = source.desc.width;
				result.desc.height = source.desc.height;
				result.desc.depth = source.desc.depth;
				result.desc.numElements = source.desc.numElements;
				result.desc.levelCount = source.desc.levelCount;
				result.pixels = source.pixels;
			}

			bool compress_lightmap_direction(const GfxImageRaw& source, target::GfxImageRaw& result, utils::memory::allocator& allocator)
			{
				if (source.desc.format != GFX_PF_R8G8B8A8 || source.desc.levelCount != 1 || source.desc.depth != 1 || source.desc.numElements != 1)
				{
					return false;
				}

				DirectX::ScratchImage direction;
				if (FAILED(direction.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, source.desc.width, source.desc.height, 1, 1))
					|| direction.GetPixelsSize() != source.desc.totalSize)
				{
					return false;
				}

				std::memcpy(direction.GetPixels(), source.pixels, source.desc.totalSize);
				const auto compressed = image_compress::compress(direction, DXGI_FORMAT_BC5_UNORM, DirectX::TEX_COMPRESS_DEFAULT);
				if (!compressed)
				{
					return false;
				}

				convert_raw_image(source, result);
				result.desc.format = target::GFX_PF_BC5;
				result.desc.totalSize = static_cast<unsigned int>(compressed->GetPixelsSize());
				result.pixels = allocator.allocate_array<char>(result.desc.totalSize);
				std::memcpy(result.pixels, compressed->GetPixels(), result.desc.totalSize);
				return true;
			}

			target::GfxLightmapAtlasDataTemp* convert_lightmaps(const GfxLightmapAtlasDataTemp* source, utils::memory::allocator& allocator)
			{
				if (!source)
				{
					return nullptr;
				}

				const auto result = allocator.allocate<target::GfxLightmapAtlasDataTemp>();
				result->transientZone = source->transientZone;
				result->numLightmaps = source->numLightmaps;
				result->firstLightmapIndex = source->firstLightmapIndex;
				result->lightmapType = convert_lightmap_type(source->lightmapType);

				for (auto i = 0u; i < std::size(source->lightmaps); i++)
				{
					for (auto t = 0u; t < std::size(source->lightmaps[i].textures); t++)
					{
						convert_raw_image(source->lightmaps[i].textures[t], result->lightmaps[i].textures[t]);
					}
				}

				if (source->lightmapType == GFX_LIGHTMAP_TYPE_AB_LIGHTING)
				{
					for (auto i = 0u; i < source->numLightmaps && i < std::size(source->lightmaps); i++)
					{
						if (!compress_lightmap_direction(source->lightmaps[i].textures[2], result->lightmaps[i].textures[2], allocator))
						{
							ZONETOOL_WARNING("lightmap %u: AB_LIGHTING direction texture not converted to BC5", i);
						}
					}

					ZONETOOL_WARNING("AB_LIGHTING lightmaps converted to type 1, baked sun visibility dropped");
				}

				return result;
			}

			target::GfxLightGridVolume* convert_light_grid_volume(const GfxGpuLightGrid* source, utils::memory::allocator& allocator)
			{
				if (!source || !source->probeCount)
				{
					return nullptr;
				}

				static_assert(sizeof(GfxSHCompressedProbeData) == 0x20);
				static_assert(sizeof(GfxGpuLightGridTetrahedron) == 0x10);
				static_assert(sizeof(GfxGpuLightGridTetrahedronNeighbors) == 0x10);
				static_assert(sizeof(GfxGpuLightGridTetrahedronVisibility) == 0x40);
				static_assert(sizeof(GfxGpuLightGridVoxelStartTetrahedron) == 0x4);
				static_assert(sizeof(GfxVoxelTreeHeader) == 0x40);
				static_assert(sizeof(GfxVoxelTopDownViewNode) == 0xC);
				static_assert(sizeof(GfxVoxelInternalNode) == 0x10);

				const auto volume = allocator.allocate<target::GfxLightGridVolume>();
				volume->unknown70Count = source->probeCount;
				volume->fallbackProbeUseCustomSample = source->fallbackProbeUseCustomSample ? 1 : 0;
				std::memcpy(volume->fallbackProbeCustomSamplePos, source->fallbackProbeCustomSamplePos, sizeof(vec3_t));
				volume->volumeCount = source->zoneCount;

				if (source->zoneCount && source->zones)
				{
					volume->unknown18 = allocator.allocate_array<char>(0x1C * source->zoneCount);
					for (auto i = 0u; i < source->zoneCount; i++)
					{
						std::memcpy(volume->unknown18 + 0x1C * i, &source->zones[i], 0x1C);
					}
				}

				if (source->zoneCount && source->zoneVoxelTrees)
				{
					volume->voxelTrees = allocator.allocate_array<target::GfxLightGridVoxelTree>(source->zoneCount);
					for (auto i = 0u; i < source->zoneCount; i++)
					{
						const auto& in = source->zoneVoxelTrees[i];
						auto& out = volume->voxelTrees[i];
						out.unknown28Count = in.topDownViewNodeCount;
						out.unknown30Count = in.internalNodeCount;
						out.unknown20 = reinterpret_cast<char*>(in.treeHeader);
						out.unknown28 = reinterpret_cast<char*>(in.topDownViewNodes);
						out.unknown30 = reinterpret_cast<char*>(in.internalNodes);
					}
				}

				volume->tetrahedronCount = source->tetrahedronCount;
				volume->tetrahedronCountVisible = source->tetrahedronCountVisible;
				volume->voxelStartTetrahedronCount = source->voxelStartTetrahedronCount;
				volume->unknown70 = reinterpret_cast<char*>(source->probes);

				const auto geom = allocator.allocate<target::GfxLightGridVolumeUnknown80>();
				geom->unknown10Count = source->probeCount;
				geom->unknown18Count = source->tetrahedronCount;
				geom->unknown28Count = source->tetrahedronCountVisible;
				geom->unknown30Count = source->voxelStartTetrahedronCount;
				geom->unknown10 = reinterpret_cast<char*>(source->probePositions);
				geom->unknown18 = reinterpret_cast<char*>(source->tetrahedrons);
				geom->unknown20 = reinterpret_cast<char*>(source->tetrahedronNeighbors);
				geom->unknown28 = reinterpret_cast<char*>(source->tetrahedronVisibility);
				geom->unknown30 = reinterpret_cast<char*>(source->voxelStartTetrahedron);
				volume->unknown80 = geom;

				std::memcpy(volume->boundingVolume, source->boundingVolume, sizeof(volume->boundingVolume));
				return volume;
			}

			target::GfxLightGridAtlas* convert_light_grid_atlas(const GfxLightGridVolumeAtlasDataTemp* source, utils::memory::allocator& allocator)
			{
				if (!source)
				{
					return nullptr;
				}

				static_assert(sizeof(LightGridVolumePackingParams) == 0x20);
				static_assert(sizeof(LightGridVolumeTransformParams) == 0x40);

				const auto atlas = allocator.allocate<target::GfxLightGridAtlas>();
				atlas->widthAndHeight = source->m_widthAndHeight;
				atlas->depth = source->m_depth;
				atlas->entryCount = source->m_numVolumes;
				atlas->worldTransient = source->m_worldTransient;
				for (auto i = 0u; i < std::size(source->m_textures); i++)
				{
					convert_raw_image(source->m_textures[i], atlas->images[i]);
				}

				atlas->unknown60 = reinterpret_cast<char*>(source->m_packingParams);
				atlas->unknown70 = reinterpret_cast<char*>(source->m_transformParams);
				return atlas;
			}

			void convert_light_grid(const GfxGpuLightGridTransientData& source, target::GfxTransientLightGrid& result, utils::memory::allocator& allocator)
			{
				static_assert(sizeof(GfxStaticModelLightGridVolume) == 0x40);

				result.volume = convert_light_grid_volume(source.gpuLightGrid, allocator);
				result.unknown18Count = source.staticModelVolumeCount;
				result.unknown18 = source.staticModelVolumes && source.staticModelVolumeCount
					? reinterpret_cast<char*>(source.staticModelVolumes)
					: nullptr;
				result.atlas = convert_light_grid_atlas(source.tempLightGridVolumeData, allocator);
			}

			target::GfxTransientReflectionProbes* convert_reflection_probes(const GfxReflectionProbeTransientData* source, utils::memory::allocator& allocator)
			{
				if (!source)
				{
					return nullptr;
				}

				const auto result = allocator.allocate<target::GfxTransientReflectionProbes>();
				result->probeCount = source->reflectionProbeInstanceCount;
				result->bucketCount = source->exclusiveProbeBucketCount;
				result->instances = allocator.allocate_array<unsigned short>(result->probeCount);
				std::memcpy(result->instances, source->reflectionProbeInstances, sizeof(unsigned short) * result->probeCount);
				result->probes = allocator.allocate_array<char>(0x9C * result->probeCount);

				result->buckets = allocator.allocate_array<target::GfxImageReflectionProbe>(result->bucketCount);
				for (auto i = 0u; i < result->bucketCount; i++)
				{
					result->buckets[i].totalSize = source->exclusiveProbeBuckets[i].totalSize;
					result->buckets[i].elementCount = source->exclusiveProbeBuckets[i].elementCount;
					result->buckets[i].pixels = source->exclusiveProbeBuckets[i].pixels;
				}

				return result;
			}
		}

		target::GfxWorldTransientZone* convert(const GfxWorldTransientZone* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::GfxWorldTransientZone>();
			result->name = target::xhash_named(asset->name);
			result->unknown8 = allocator.allocate_array<char>(0x10);

			convert_draw_verts(asset, result, allocator);

			if (asset->collectionCount)
			{
				result->collections = allocator.allocate<target::GfxTransientCollections>();
				result->collections->collectionCount = asset->collectionCount;
				result->collections->collections = allocator.allocate_array<unsigned short>(asset->collectionCount);
				std::memcpy(result->collections->collections, asset->collections, sizeof(unsigned short) * asset->collectionCount);
			}

			result->tempLightmapData = convert_lightmaps(asset->tempLightmapData, allocator);
			convert_light_grid(asset->gpuLightGrid, result->lightGrid, allocator);
			result->reflectionProbes = convert_reflection_probes(asset->reflectionProbes, allocator);

			ZONETOOL_WARNING("transient zone \"%s\": decal volumes and the sun shadow are not converted", asset->name);
			return result;
		}

		void dump(GfxWorldTransientZone* asset)
		{
			utils::memory::allocator allocator;
			const auto converted = convert(asset, allocator);
			zonetool::iw9::gfx_world_transient_zone::dump(converted);
			add_csv_row("gfx_map_trzone", asset->name);
		}
	}
}
