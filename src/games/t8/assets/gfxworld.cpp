#include <std_include.hpp>
#include "gfxworld.hpp"
#include "clipmap.hpp"
#include "fx.hpp"
#include "material.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		template <typename T>
		T* read_list(zone_reader& reader, GfxList<T>& list, const std::size_t alignment)
		{
			return reader.read_array(list.values, alignment, list.count);
		}

		template <typename T>
		T* read_list(zone_reader& reader, GfxArray<T>& list, const std::size_t alignment)
		{
			return reader.read_array(list.values, alignment, list.count);
		}

		template <typename T>
		void read_lists(zone_reader& reader, T& lists, const std::size_t alignment)
		{
			for (auto& list : lists)
			{
				read_list(reader, list, alignment);
			}
		}

		template <typename T>
		void read_runtime_list(zone_reader& reader, T& list, const std::size_t alignment)
		{
			reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
			read_list(reader, list, alignment);
			reader.pop_stream();
		}

		template <typename T>
		void read_runtime_array(zone_reader& reader, T*& field, const std::size_t alignment, const std::size_t count)
		{
			reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
			reader.read_array(field, alignment, count);
			reader.pop_stream();
		}

		void read_buffer(zone_reader& reader, GfxBuffer*& field)
		{
			if (const auto buffer = reader.read_array(field, 15))
			{
				read_gfx_buffer(reader, *buffer);
			}
		}

		void read_draw(zone_reader& reader, GfxWorldDraw& draw)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, draw.bulbIesProfileImage);
			reader.read_asset(ASSET_TYPE_IMAGE, draw.cookieArray);
			reader.read_array(draw.positions, 15, draw.vertexCount);
			reader.read_array(draw.vertices, 15, draw.vertexCount);
			reader.read_array(draw.indices, 1, draw.indexCount);
		}

		void read_static_models(zone_reader& reader, GfxWorldDpvsStatic& dpvs)
		{
			const auto instances = reader.read_array(dpvs.smodelDrawInsts, 7, dpvs.smodelCount);
			for (auto i = 0u; instances && i < dpvs.smodelCount; i++)
			{
				reader.read_asset(ASSET_TYPE_XMODEL, instances[i].model);
				if (const auto model = reader.read_array(instances[i].clipModel, 7))
				{
					read_clip_map_model(reader, *model);
				}
			}

			reader.read_array(dpvs.smodelInsts, 3, dpvs.smodelCount);
			reader.read_array(dpvs.smodelKeys, 7, dpvs.smodelCount);
		}

		void read_clutter_model(zone_reader& reader, GfxWorldClutterModel& model)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, model.model);

			const auto lists = read_list(reader, model.materialLists, 7);
			for (auto i = 0ull; lists && i < model.materialLists.count; i++)
			{
				reader.read_asset_array(ASSET_TYPE_MATERIAL, lists[i].materials1.values, lists[i].materials1.count);
				reader.read_asset_array(ASSET_TYPE_MATERIAL, lists[i].materials2.values, lists[i].materials2.count);
			}

			read_list(reader, model.ranges, 3);
			read_runtime_list(reader, model.runtimeData1, 63);
			read_runtime_list(reader, model.runtimeData2, 63);
		}

		void read_clutter(zone_reader& reader, GfxWorldClutter& clutter)
		{
			const auto models = read_list(reader, clutter.models, 7);
			for (auto i = 0ull; models && i < clutter.models.count; i++)
			{
				read_clutter_model(reader, models[i]);
			}

			const auto images = read_list(reader, clutter.images, 7);
			for (auto i = 0ull; images && i < clutter.images.count; i++)
			{
				for (auto& image : images[i].images)
				{
					reader.read_asset(ASSET_TYPE_IMAGE, image);
				}
			}

			const auto effects = read_list(reader, clutter.effects, 7);
			for (auto i = 0ull; effects && i < clutter.effects.count; i++)
			{
				read_list(reader, effects[i].values1, 3);
				reader.read_asset(ASSET_TYPE_FX, effects[i].effect);
				read_list(reader, effects[i].values2, 3);
			}

			for (auto& buffer : clutter.buffers)
			{
				read_buffer(reader, buffer);
			}

			read_list(reader, clutter.indices, 1);
		}

		void read_dpvs(zone_reader& reader, GfxWorldDpvsStatic& dpvs, const std::uint32_t surface_count)
		{
			for (auto& views : dpvs.visData)
			{
				for (auto& view : views)
				{
					read_runtime_list(reader, view, 15);
				}
			}

			for (auto& table : dpvs.valueTables)
			{
				read_list(reader, table.values, 3);
			}

			for (auto& table : dpvs.dataTables)
			{
				read_list(reader, table.data, 0);
				read_list(reader, table.values1, 3);
				read_list(reader, table.values2, 3);
			}

			reader.read_array(dpvs.cellValues, 1, dpvs.cellCount);
			reader.read_array(dpvs.values1, 3, dpvs.values1Count);
			reader.read_array(dpvs.values2, 3, dpvs.values2Count);

			const auto surfaces = reader.read_array(dpvs.surfaces, 15, surface_count);
			for (auto i = 0u; surfaces && i < surface_count; i++)
			{
				check_layout(reader, surfaces[i], {&surfaces[i].material});
				reader.read_asset(ASSET_TYPE_MATERIAL, surfaces[i].material);
			}

			read_static_models(reader, dpvs);
			read_runtime_array(reader, dpvs.runtimeCells, 7, dpvs.cellCount);
			reader.read_array(dpvs.values3, 3, dpvs.values3Count);
			reader.read_array(dpvs.values4, 3, dpvs.values3Count);

			const auto physical_data = reader.read_array(dpvs.physicalData, 15, dpvs.physicalDataCount);
			for (auto i = 0u; physical_data && i < dpvs.physicalDataCount; i++)
			{
				read_physical_data(reader, physical_data[i]);
			}

			read_list(reader, dpvs.data1, 0);
			read_list(reader, dpvs.data2, 0);
			for (auto& buffer : dpvs.buffers)
			{
				read_buffer(reader, buffer);
			}

			if (const auto clutter = reader.read_array(dpvs.clutter, 7))
			{
				read_clutter(reader, *clutter);
			}

			const auto groups = read_list(reader, dpvs.lodGroups, 7);
			for (auto i = 0ull; groups && i < dpvs.lodGroups.count; i++)
			{
				reader.read_asset(ASSET_TYPE_GROUPLODMODEL, groups[i].model);
				read_list(reader, groups[i].data, 0);
			}

			reader.read_asset_array(ASSET_TYPE_GROUPLODMODEL, dpvs.lodModels.values, dpvs.lodModels.count);
		}

		void read_volume_decals(zone_reader& reader, GfxWorld* asset)
		{
			const auto decals = read_list(reader, asset->volumeDecals, 7);
			for (auto i = 0u; decals && i < asset->volumeDecals.count; i++)
			{
				reader.read_asset(ASSET_TYPE_MATERIAL, decals[i].material);
				reader.read_asset(ASSET_TYPE_MATERIAL, decals[i].forwardMaterial);
			}

			read_runtime_array(reader, asset->runtimeVolumeDecals, 7, asset->volumeDecals.count);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->volumeDecalRevealTexture);
		}

		void read_volume(zone_reader& reader, GfxWorldVolume& volume)
		{
			reader.read_array(volume.values1, 3, volume.values1Count);

			const auto probes = reader.read_array(volume.probeLists, 7, volume.probeListCount);
			for (auto i = 0u; probes && i < volume.probeListCount; i++)
			{
				reader.read_array(probes[i].values, 3, probes[i].count);
			}

			const auto indices = reader.read_array(volume.probeIndexLists, 7, volume.probeIndexListCount);
			for (auto i = 0u; indices && i < volume.probeIndexListCount; i++)
			{
				reader.read_array(indices[i].values, 3, indices[i].count);
			}

			reader.read_asset(ASSET_TYPE_MATERIAL, volume.material);
		}

		void read_volumes(zone_reader& reader, GfxWorldVolumeList& volumes)
		{
			const auto entries = reader.read_array(volumes.entries, 7, volumes.entryCount);
			for (auto i = 0u; entries && i < volumes.entryCount; i++)
			{
				read_volume(reader, entries[i].volume);
				reader.read_array(entries[i].values, 7, entries[i].valueCount);
			}

			read_runtime_list(reader, volumes.runtimeData, 15);
		}

		void read_stream_set(zone_reader& reader, GfxWorldStreamSet& set)
		{
			reader.read_asset(ASSET_TYPE_STREAMKEY, set.streamKey);

			const auto materials = read_list(reader, set.materials, 7);
			for (auto i = 0ull; materials && i < set.materials.count; i++)
			{
				reader.read_asset(ASSET_TYPE_MATERIAL, materials[i].material);
			}

			const auto images = read_list(reader, set.images, 7);
			for (auto i = 0ull; images && i < set.images.count; i++)
			{
				reader.read_asset(ASSET_TYPE_IMAGE, images[i].image);
			}
		}

		void read_stream_list(zone_reader& reader, GfxWorldStreamList& list)
		{
			const auto entries = read_list(reader, list.entries, 7);
			for (auto i = 0ull; entries && i < list.entries.count; i++)
			{
				read_stream_set(reader, entries[i].set);
			}

			read_stream_set(reader, list.set);
		}

		void write_world_mesh(const GfxWorld* asset)
		{
			const auto& data = asset->draw;
			if (!data.positions || !data.vertices || !data.indices || !asset->dpvs.surfaces)
			{
				return;
			}

			std::string text;
			for (auto i = 0u; i < data.vertexCount; i++)
			{
				text += std::format("v {} {} {}\n", data.positions[i][0], data.positions[i][1], data.positions[i][2]);
			}

			for (auto i = 0u; i < data.vertexCount; i++)
			{
				const auto& vertex = data.vertices[i];
				text += std::format("vt {} {}\n", vertex.texCoord[0], 1.0f - vertex.texCoord[1]);
			}

			for (auto i = 0u; i < data.vertexCount; i++)
			{
				float normal[3]{};
				for (auto j = 0; j < 3; j++)
				{
					normal[j] = static_cast<float>((data.vertices[i].normal >> (10 * j)) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
				}

				text += std::format("vn {} {} {}\n", normal[0], normal[1], normal[2]);
			}

			for (auto i = 0u; i < asset->surfaceCount; i++)
			{
				const auto& surface = asset->dpvs.surfaces[i];
				const auto index_count = surface.triCount * 3u;
				if (surface.baseIndex + index_count > data.indexCount)
				{
					ZONETOOL_WARNING("gfxworld surface %u is outside the index data", i);
					continue;
				}

				text += std::format("g surface_{}\nusemtl {}\n", i, surface.material ? xhash_name(surface.material->name) : "");
				const auto* indices = data.indices + surface.baseIndex;
				for (auto j = 0u; j < index_count; j += 3)
				{
					text += 'f';
					for (auto k = 0u; k < 3; k++)
					{
						const auto vertex = surface.baseVertex + indices[j + k] + 1;
						text += std::format(" {}/{}/{}", vertex, vertex, vertex);
					}

					text += '\n';
				}
			}

			filesystem::file file("maps/" + xhash_name(asset->name) + ".gfxworld.obj");
			file.open("wb");
			file.write(text);
			file.close();
		}

		void write_static_models(const GfxWorld* asset)
		{
			const auto& dpvs = asset->dpvs;
			std::string text = "model,origin_x,origin_y,origin_z,quat_x,quat_y,quat_z,quat_w,scale,mins_x,mins_y,mins_z,maxs_x,maxs_y,maxs_z\n";
			for (auto i = 0u; dpvs.smodelDrawInsts && dpvs.smodelInsts && i < dpvs.smodelCount; i++)
			{
				const auto model = dpvs.smodelDrawInsts[i].model;
				const auto& inst = dpvs.smodelInsts[i];
				text += std::format("{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n", model ? xhash_name(model->name) : "", inst.origin[0], inst.origin[1],
					inst.origin[2], inst.quat[0], inst.quat[1], inst.quat[2], inst.quat[3], inst.scale, inst.mins[0], inst.mins[1], inst.mins[2],
					inst.maxs[0], inst.maxs[1], inst.maxs[2]);
			}

			filesystem::file file("maps/" + xhash_name(asset->name) + ".smodels.csv");
			file.open("wb");
			file.write(text);
			file.close();
		}
	}

	void gfx_world::read(zone_reader& reader, GfxWorld* asset)
	{
		reader.read_string(asset->baseName);
		read_list(reader, asset->values1, 3);
		read_list(reader, asset->values2, 3);
		read_draw(reader, asset->draw);
		read_list(reader, asset->brushModels, 15);
		read_runtime_array(reader, asset->runtimeValues, 3, asset->runtimeBuffers.count);
		read_dpvs(reader, asset->dpvs, asset->surfaceCount);
		for (auto& buffer : asset->runtimeBuffers.buffers)
		{
			read_runtime_list(reader, buffer, 15);
		}

		reader.read_asset(ASSET_TYPE_MATERIAL, asset->lutMaterial);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->lutMaterialAlt);
		for (auto& image : asset->images1)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, image);
		}

		const auto animations = read_list(reader, asset->animations, 7);
		for (auto i = 0ull; animations && i < asset->animations.count; i++)
		{
			reader.read_asset(ASSET_TYPE_SANIM, animations[i].anim);
		}

		read_list(reader, asset->values3, 3);
		read_volume_decals(reader, asset);
		read_volumes(reader, asset->volumes);

		read_lists(reader, asset->unknown5E8, 3);
		read_lists(reader, asset->unknown1768, 3);
		read_list(reader, asset->unknown1788, 3);
		read_list(reader, asset->unknown1618, 3);
		read_lists(reader, asset->unknown1628, 3);
		read_list(reader, asset->unknown1658, 3);
		read_lists(reader, asset->unknown1668, 3);
		read_lists(reader, asset->unknown1688, 3);
		read_lists(reader, asset->unknown16A8, 3);
		read_list(reader, asset->unknown1758, 3);
		read_lists(reader, asset->unknown1798, 3);
		read_list(reader, asset->unknown17D8, 3);
		read_list(reader, asset->unknown17E8, 3);

		reader.read_asset(ASSET_TYPE_LIGHTING, asset->lighting);
		reader.read_asset(ASSET_TYPE_STREAMERWORLD, asset->streamerWorld);
		read_stream_set(reader, asset->streamSet);
		read_stream_list(reader, asset->streamList);

		read_list(reader, asset->unknown1928, 3);
		read_lists(reader, asset->unknown1938, 3);
		read_list(reader, asset->unknown1958, 3);
		read_list(reader, asset->unknown19F8, 3);
		read_lists(reader, asset->unknown1A08, 3);
		read_list(reader, asset->unknown1A28, 3);

		reader.read_array(asset->blocks[0], 0, asset->unknown1788.count);
		reader.read_array(asset->blocks[1], 0, asset->unknown17D8.count);
		reader.read_array(asset->blocks[2], 0, asset->unknown1758.count);
		reader.read_array(asset->blocks[3], 0, asset->unknown1958.count);
		reader.read_array(asset->blocks[4], 0, asset->unknown1A28.count);

		for (auto& image : asset->images2)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, image);
		}
	}

	void gfx_world::dump(GfxWorld* asset)
	{
		write_world_mesh(asset);
		write_static_models(asset);
	}
}
