#include <std_include.hpp>
#include "converter.hpp"

#include "source_export.hpp"
#include "terrain.hpp"

#include <utils/flags.hpp>

namespace zonetool::t9::converter::t7::source_export
{
	namespace
	{
		class scene_writer
		{
		public:
			ordered_json scene;

			void add_surface(ordered_json& target, const source_surface& surface)
			{
				ordered_json entry;
				entry["material"] = this->add_material(surface.material);
				entry["vertex_offset"] = this->append(surface.vertices.data(), surface.vertices.size());
				entry["vertex_count"] = surface.vertices.size();
				entry["index_offset"] = this->append(surface.indices.data(), surface.indices.size());
				entry["index_count"] = surface.indices.size();
				target.emplace_back(std::move(entry));
			}

			void write(const std::string& map_name)
			{
				this->write_images();
				this->write_file(std::format("source_export/{}.json", map_name), this->scene.dump(1, '\t'));
				this->write_file(std::format("source_export/{}.bin", map_name), this->geometry_);
			}

		private:
			std::string geometry_;
			std::map<std::string, const GfxImage*> images_;

			static void write_file(const std::string& name, const std::string& data)
			{
				filesystem::file file(name);
				file.open("wb");
				file.write(data);
				file.close();
			}

			template <typename T>
			std::size_t append(const T* values, const std::size_t count)
			{
				const auto offset = this->geometry_.size();
				this->geometry_.append(reinterpret_cast<const char*>(values), count * sizeof(T));
				return offset;
			}

			std::string add_material(const Material* source)
			{
				const auto name = xhash_name(source->name);
				if (this->scene["materials"].contains(name))
				{
					return name;
				}

				const auto description = material::describe(source);
				auto& entry = this->scene["materials"][name];
				entry["list"] = static_cast<int>(material::get_world_list(source));
				entry["techset_flags"] = description.techset_flags;
				entry["surface_type_bits"] = description.surface_type_bits;
				entry["impostor"] = material::is_impostor(source);
				entry["textures"] = ordered_json::array();
				for (const auto& texture : description.textures)
				{
					const auto image_name = xhash_name(texture.image->name);
					this->images_.try_emplace(image_name, texture.image);
					entry["textures"].push_back({{"slot", std::format("{:08X}", texture.slot)}, {"image", image_name}, {"uv_scale", texture.uv_scale}});
				}

				entry["constants"] = ordered_json::object();
				for (const auto& constant : description.constants)
				{
					entry["constants"][constant.name] = {{"type", constant.type}, {"values", constant.values}};
				}

				return name;
			}

			void write_images()
			{
				const auto max_size = std::strtoul(utils::flags::get_flag("max_image_size").value_or("1024").data(), nullptr, 10);
				this->scene["images"] = ordered_json::object();
				if (!max_size)
				{
					return;
				}

				for (const auto& [name, asset] : this->images_)
				{
					const auto image = load_image(asset);
					if (!image)
					{
						continue;
					}

					const auto& metadata = image->GetMetadata();
					auto level = 0u;
					while (level + 1 < metadata.mipLevels && std::max(image->GetImage(level, 0, 0)->width, image->GetImage(level, 0, 0)->height) > max_size)
					{
						level++;
					}

					const std::filesystem::path path = filesystem::get_dump_path() + "source_export\\images\\" + name + ".dds";
					std::filesystem::create_directories(path.parent_path());
					const auto& surface = *image->GetImage(level, 0, 0);
					if (FAILED(DirectX::SaveToDDSFile(surface, DirectX::DDS_FLAGS_FORCE_DX10_EXT, path.wstring().data())))
					{
						ZONETOOL_WARNING("Cannot write \"%s\"", path.string().data());
						continue;
					}

					this->scene["images"][name] = {{"format", static_cast<int>(surface.format)}, {"width", surface.width}, {"height", surface.height},
						{"source_width", metadata.width}, {"source_height", metadata.height}};
				}
			}
		};

		source_box get_box()
		{
			source_box box{{-FLT_MAX, -FLT_MAX}, {FLT_MAX, FLT_MAX}};
			const auto text = utils::flags::get_flag("source_box").value_or("");
			std::sscanf(text.data(), "%f,%f,%f,%f", &box.mins[0], &box.mins[1], &box.maxs[0], &box.maxs[1]);
			return box;
		}

		void unpack_unit(const std::uint32_t packed, float* output)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				output[axis] = (packed >> (10 * axis) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
			}
		}

		std::vector<source_surface> read_world_surfaces(const GfxWorld* world, const source_box& box)
		{
			std::vector<source_surface> surfaces;
			const auto& data = world->vertexData;
			for (auto i = 0u; i < static_cast<unsigned int>(world->surfaceCount); i++)
			{
				const auto& surface = world->draw.surfaces[i];
				if (!surface.material || material::get_world_list(surface.material) == material::world_list::hidden
					|| surface.baseIndex + surface.triCount * 3u > data.indexCount)
				{
					continue;
				}

				source_surface result{surface.material};
				std::unordered_map<std::uint32_t, std::uint32_t> remap;
				for (auto t = 0u; t < surface.triCount; t++)
				{
					float mins[3]{FLT_MAX, FLT_MAX, FLT_MAX};
					float maxs[3]{-FLT_MAX, -FLT_MAX, -FLT_MAX};
					std::uint32_t corners[3]{};
					for (auto k = 0; k < 3; k++)
					{
						corners[k] = surface.baseVertex + data.indices[surface.baseIndex + t * 3 + k];
						for (auto axis = 0; axis < 3; axis++)
						{
							mins[axis] = std::min(mins[axis], data.positions[corners[k]][axis]);
							maxs[axis] = std::max(maxs[axis], data.positions[corners[k]][axis]);
						}
					}

					if (!box.overlaps(mins, maxs))
					{
						continue;
					}

					for (const auto corner : corners)
					{
						const auto [entry, added] = remap.try_emplace(corner, static_cast<std::uint32_t>(result.vertices.size()));
						if (added)
						{
							const auto& source = data.vertices[corner];
							auto& vertex = result.vertices.emplace_back();
							std::copy_n(&data.positions[corner][0], 3, vertex.position);
							unpack_unit(source.normal, vertex.normal);
							std::copy_n(source.texCoord, 2, vertex.uv);
							vertex.color = source.color;
						}

						result.indices.emplace_back(entry->second);
					}
				}

				if (!result.indices.empty())
				{
					surfaces.emplace_back(std::move(result));
				}
			}

			return surfaces;
		}

		void write_terrain(ordered_json& target, scene_writer& writer, const TerrainRegionList* regions, const TerrainGfx* terrain, const source_box& box,
			const std::string& map_name)
		{
			target = ordered_json::array();
			const auto* fallback = material::find_terrain_material(terrain);
			if (!fallback)
			{
				return;
			}

			for (const auto& tile : terrain::build_tiles(regions, 1, map_name))
			{
				if (!box.overlaps(tile.mins, tile.maxs))
				{
					continue;
				}

				source_surface surface{fallback};
				for (const auto& position : tile.positions)
				{
					auto& vertex = surface.vertices.emplace_back();
					std::ranges::copy(position, vertex.position);
					vertex.normal[2] = 1.0f;
					vertex.uv[0] = position[0] / 256.0f; // TODO: T9 terrain layer tiling
					vertex.uv[1] = -position[1] / 256.0f;
					vertex.color = 0xFFFFFFFF;
				}

				surface.indices.assign(tile.indices.begin(), tile.indices.end());
				writer.add_surface(target, surface);
			}
		}

		void write_models(scene_writer& writer, const Districts* districts, const source_box& box)
		{
			auto& models = writer.scene["models"] = ordered_json::object();
			auto& placements = writer.scene["placements"] = ordered_json::array();
			auto missing = 0u;
			for (const auto& [model, placement, deformation_index] : read_static_models(districts))
			{
				if (!box.overlaps(placement.mins, placement.maxs))
				{
					continue;
				}

				const auto name = xhash_name(model);
				if (!models.contains(name))
				{
					auto& surfaces = models[name] = ordered_json::array();
					const auto* asset = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, name));
					for (const auto& surface : asset ? xmodel::read_source_surfaces(asset) : std::vector<source_surface>{})
					{
						writer.add_surface(surfaces, surface);
					}

					missing += surfaces.empty();
				}

				placements.push_back({{"model", name}, {"origin", placement.origin}, {"quat", placement.quat}, {"scale", placement.scale}, {"mins", placement.mins},
					{"maxs", placement.maxs}, {"deformed", deformation_index != 0xFFFFFFFF}});
			}

			ZONETOOL_INFO("source export: %zu models, %zu placements, %u models with no mesh", models.size(), placements.size(), missing);
		}

		void write_brushes(ordered_json& target, const ClipMap* clip_map, const source_box& box)
		{
			target = ordered_json::array();
			if (!clip_map || !clip_map->meshes || !clip_map->meshCount)
			{
				return;
			}

			auto skipped = 0u;
			auto empty = 0u;
			for (const auto& brush : clipmap::read_mesh_brushes(clip_map->meshes[0], skipped, empty))
			{
				if (!box.overlaps(brush.bounds.min.data(), brush.bounds.max.data()))
				{
					continue;
				}

				auto planes = ordered_json::array();
				for (const auto& plane : brush.planes)
				{
					planes.push_back({plane.normal[0], plane.normal[1], plane.normal[2], plane.distance});
				}

				target.push_back({{"contents", brush.contents}, {"points", brush.points}, {"planes", planes}});
			}

			ZONETOOL_INFO("source export: %zu brushes, %u skipped, %u empty", target.size(), skipped, empty);
		}

		void write_collision(ordered_json& target, const ClipMap* clip_map, const source_box& box)
		{
			target = ordered_json::array();
			if (!clip_map || !clip_map->meshes || !clip_map->meshCount)
			{
				return;
			}

			const auto collision = clipmap::read_source_collision(clip_map);
			for (const auto& triangle : collision.triangles)
			{
				clipmap::box bounds;
				std::ranges::for_each(triangle.verts, [&](const clipmap::vec3& point) { bounds.include(point); });
				if (box.overlaps(bounds.min.data(), bounds.max.data()))
				{
					target.push_back({{"contents", collision.materials[triangle.material].contents}, {"points", triangle.verts}});
				}
			}
		}
	}

	bool enabled()
	{
		return utils::flags::has_flag("source_export");
	}

	void dump(const Districts* districts, const ClipMap* clip_map, const TerrainGfx* terrain, const std::string& map_name)
	{
		const auto* world = districts && districts->world ? static_cast<const GfxWorld*>(db_find_asset(ASSET_TYPE_GFX_MAP, xhash_name(districts->world->name))) : nullptr;
		if (!world || !world->draw.surfaces)
		{
			ZONETOOL_WARNING("source export \"%s\": the zone has no world", map_name.data());
			return;
		}

		const auto box = get_box();
		scene_writer writer;
		writer.scene["map"] = map_name;
		writer.scene["materials"] = ordered_json::object();
		auto& surfaces = writer.scene["world"] = ordered_json::array();
		for (const auto& surface : read_world_surfaces(world, box))
		{
			writer.add_surface(surfaces, surface);
		}

		write_terrain(writer.scene["terrain"], writer, clip_map ? clip_map->regionList : nullptr, terrain, box, map_name);
		write_models(writer, districts, box);
		write_brushes(writer.scene["brushes"], clip_map, box);
		write_collision(writer.scene["collision_triangles"], clip_map, box);
		writer.write(map_name);
		ZONETOOL_INFO("source export \"%s\": %zu world surfaces, %zu materials, %zu images", map_name.data(), writer.scene["world"].size(),
			writer.scene["materials"].size(), writer.scene["images"].size());
	}
}
