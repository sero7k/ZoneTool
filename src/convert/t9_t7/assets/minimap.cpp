#include <std_include.hpp>

#include "../include.hpp"
#include "gfxworld.hpp"
#include "image.hpp"
#include "map_rules.hpp"
#include "mapents.hpp"
#include "material.hpp"
#include "minimap.hpp"
#include "spline.hpp"
#include "terrain.hpp"
#include "xmodel.hpp"

#include <t9/assets/gfxworld.hpp>
#include <formats/images/image_compress.hpp>

namespace zonetool::t9::converter::t7::minimap
{
	namespace
	{
		namespace target = zonetool::t7;

		const auto image_size = 1024u;

		enum compass_picture
		{
			COMPASS_PICTURE_FULL = 1,
			COMPASS_PICTURE_HUD = 2, // white on black, the BO3 HUD material draws additive (2d_add)
		};

		struct raster
		{
			std::vector<float> height;
			std::vector<std::array<float, 3>> color;
		};

		const GfxWorld* find_world(const Districts* asset)
		{
			if (!asset || !asset->world)
			{
				return nullptr;
			}

			const auto* loaded = static_cast<const GfxWorld*>(db_find_asset(ASSET_TYPE_GFX_MAP, xhash_name(asset->world->name)));
			return loaded ? loaded : asset->world;
		}

		void draw_triangle(raster& target_raster, const std::array<float, 3> (&points)[3], const std::array<float, 3>& color)
		{
			const auto min_x = std::max(0, static_cast<int>(std::floor(std::min({points[0][0], points[1][0], points[2][0]}))));
			const auto max_x = std::min(static_cast<int>(image_size) - 1, static_cast<int>(std::ceil(std::max({points[0][0], points[1][0], points[2][0]}))));
			const auto min_y = std::max(0, static_cast<int>(std::floor(std::min({points[0][1], points[1][1], points[2][1]}))));
			const auto max_y = std::min(static_cast<int>(image_size) - 1, static_cast<int>(std::ceil(std::max({points[0][1], points[1][1], points[2][1]}))));
			const auto area = (points[1][0] - points[0][0]) * (points[2][1] - points[0][1]) - (points[2][0] - points[0][0]) * (points[1][1] - points[0][1]);
			if (std::abs(area) < 1e-6f)
			{
				return;
			}

			for (auto y = min_y; y <= max_y; y++)
			{
				for (auto x = min_x; x <= max_x; x++)
				{
					const auto px = static_cast<float>(x) + 0.5f;
					const auto py = static_cast<float>(y) + 0.5f;
					const auto w0 = ((points[1][0] - px) * (points[2][1] - py) - (points[2][0] - px) * (points[1][1] - py)) / area;
					const auto w1 = ((points[2][0] - px) * (points[0][1] - py) - (points[0][0] - px) * (points[2][1] - py)) / area;
					const auto w2 = 1.0f - w0 - w1;
					if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f)
					{
						continue;
					}

					const auto z = w0 * points[0][2] + w1 * points[1][2] + w2 * points[2][2];
					const auto index = static_cast<std::size_t>(y) * image_size + x;
					if (z > target_raster.height[index])
					{
						target_raster.height[index] = z;
						target_raster.color[index] = color;
					}
				}
			}
		}

		float get_shade(const float* p0, const float* p1, const float* p2)
		{
			const float light[3] = {-0.35f, 0.3f, 0.89f};
			float a[3]{}, b[3]{};
			for (auto k = 0; k < 3; k++)
			{
				a[k] = p1[k] - p0[k];
				b[k] = p2[k] - p0[k];
			}

			const float normal[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
			const auto length = std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
			if (length <= 0.0f)
			{
				return 0.0f;
			}

			const auto up = std::abs(normal[2]) / length;
			const auto lit = std::abs(normal[0] * light[0] + normal[1] * light[1] + normal[2] * light[2]) / length;
			return 0.35f + 0.45f * lit + 0.2f * up;
		}

		void write_preview(const std::string& map_name, const raster& source)
		{
			DirectX::ScratchImage texels;
			if (FAILED(texels.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, image_size, image_size, 1, 1)))
			{
				return;
			}

			auto* pixels = texels.GetPixels();
			for (auto i = 0u; i < image_size * image_size; i++)
			{
				const auto empty = source.height[i] == -FLT_MAX;
				const float background[3]{0.02f, 0.03f, 0.04f};
				for (auto c = 0; c < 3; c++)
				{
					const auto linear = empty ? background[c] : std::clamp(source.color[i][c], 0.0f, 1.0f);
					const auto encoded = linear <= 0.0031308f ? linear * 12.92f : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
					pixels[i * 4 + c] = static_cast<std::uint8_t>(encoded * 255.0f + 0.5f);
				}

				pixels[i * 4 + 3] = 255;
			}

			const auto path = std::filesystem::path(filesystem::get_dump_path()) / "zone_source" / (map_name + ".previewimage.png");
			if (!image::write_picture(*texels.GetImage(0, 0, 0), path))
			{
				ZONETOOL_WARNING("minimap \"%s\": the preview picture cannot be written", map_name.data());
			}
		}

		DirectX::ScratchImage make_texels()
		{
			DirectX::ScratchImage texels;
			texels.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, image_size, image_size, 1, 1);
			return texels;
		}

		DirectX::ScratchImage draw_raster(const raster& source, const bool hud)
		{
			auto texels = make_texels();
			auto* pixels = texels.GetPixels();
			for (auto i = 0u; i < image_size * image_size; i++)
			{
				const auto empty = source.height[i] == -FLT_MAX;
				const float background[3]{0.01f, 0.025f, 0.055f};
				for (auto c = 0; c < 3; c++)
				{
					const auto linear = empty ? 0.0f : std::clamp(source.color[i][c], 0.0f, 1.0f);
					const auto encoded = linear <= 0.0031308f ? linear * 12.92f : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
					const auto value = hud ? (empty ? background[c] : 0.06f + 0.42f * encoded) : encoded; // the HUD material draws additive (2d_add), stock HUD pictures are dark (mp_dome)
					pixels[i * 4 + c] = static_cast<std::uint8_t>(value * 255.0f + 0.5f);
				}

				pixels[i * 4 + 3] = hud || !empty ? 255 : 0;
			}

			return texels;
		}

		struct extent
		{
			float east[2];
			float north[2];
		};

		std::optional<DirectX::ScratchImage> load_compass_picture(const std::string& map_name, const compass_picture kind)
		{
			const auto* entry = static_cast<const MapTableEntry*>(db_find_asset(ASSET_TYPE_MAPTABLEENTRY, map_name));
			const auto* reference = entry && entry->compassSetCount ? entry->compassSets[0].images[kind] : nullptr;
			const auto* picture = reference ? static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(reference->name))) : nullptr;
			const auto loaded = picture ? zonetool::t9::load_image(picture) : std::nullopt;
			DirectX::ScratchImage texels;
			if (!loaded || FAILED(DirectX::Decompress(*loaded->GetImage(0, 0, 0), DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, texels)))
			{
				return {};
			}

			return texels;
		}

		DirectX::ScratchImage fit_picture(const DirectX::ScratchImage& picture, const extent& covered, const extent& wanted) // the picture covers the minimap corners, BO3 wants a square
		{
			auto texels = make_texels();
			const auto& source = *picture.GetImage(0, 0, 0);
			const auto read = [&source](const int x, const int y, const int channel)
			{
				const auto column = std::clamp(x, 0, static_cast<int>(source.width) - 1);
				const auto row = std::clamp(y, 0, static_cast<int>(source.height) - 1);
				return static_cast<float>(source.pixels[row * source.rowPitch + column * 4 + channel]);
			};

			for (auto y = 0u; y < image_size; y++)
			{
				const auto north = std::lerp(wanted.north[1], wanted.north[0], (static_cast<float>(y) + 0.5f) / image_size);
				const auto v = (covered.north[1] - north) / (covered.north[1] - covered.north[0]) * static_cast<float>(source.height) - 0.5f;
				for (auto x = 0u; x < image_size; x++)
				{
					const auto east = std::lerp(wanted.east[0], wanted.east[1], (static_cast<float>(x) + 0.5f) / image_size);
					const auto u = (east - covered.east[0]) / (covered.east[1] - covered.east[0]) * static_cast<float>(source.width) - 0.5f;
					auto* pixel = texels.GetPixels() + (y * image_size + x) * 4;
					const auto left = static_cast<int>(std::floor(u));
					const auto top = static_cast<int>(std::floor(v));
					for (auto channel = 0; channel < 4; channel++)
					{
						const auto upper = std::lerp(read(left, top, channel), read(left + 1, top, channel), u - static_cast<float>(left));
						const auto lower = std::lerp(read(left, top + 1, channel), read(left + 1, top + 1, channel), u - static_cast<float>(left));
						pixel[channel] = static_cast<std::uint8_t>(std::lerp(upper, lower, v - static_cast<float>(top)) + 0.5f);
					}
				}
			}

			return texels;
		}

		bool is_solid(const Material* material)
		{
			const auto list = material::get_world_list(material);
			return list == material::world_list::opaque || list == material::world_list::forward;
		}

		std::string write_image(const std::string& name, const DirectX::ScratchImage& texels, const target::GfxImageSemantic semantic)
		{
			const auto compressed = image_compress::compress(texels, DXGI_FORMAT_BC7_UNORM, DirectX::TEX_COMPRESS_DEFAULT); // stock compass images (mp_nuketown_x, mp_dome)
			if (!compressed)
			{
				ZONETOOL_WARNING("minimap \"%s\": BC7 compression failed", name.data());
				return name;
			}

			utils::memory::allocator allocator;
			auto* image = allocator.allocate<target::GfxImage>();
			image->name = allocator.duplicate_string(name);
			image->hash = image::hash_name(name);
			image->semantic = semantic;
			image->mapType = target::MAPTYPE_2D;
			image->category = target::IMG_CATEGORY_LOAD_FROM_FILE;
			image->width = image->width1 = static_cast<std::uint16_t>(image_size);
			image->height = image->height1 = static_cast<std::uint16_t>(image_size);
			image->depth = 1;
			image->levelCount = image->levelCount1 = 1;
			image->alignment = 16;
			image->format = DXGI_FORMAT_BC7_UNORM;
			image->totalSize = static_cast<std::uint32_t>(compressed->GetPixelsSize());
			image->pixels = allocator.allocate_array<target::byte>(image->totalSize);
			std::memcpy(image->pixels, compressed->GetPixels(), image->totalSize);

			write_asset(target::ASSET_TYPE_IMAGE, image, name);
			return name;
		}
	}

	void for_each_scene_triangle(const Districts* districts, const TerrainRegionList* terrain, const std::string& map_name, const scene_callback& callback)
	{
		const auto* world = find_world(districts);
		if (world && world->draw.surfaces && world->vertexData.positions && world->vertexData.indices)
		{
			const auto& data = world->vertexData;
			for (auto i = 0u; i < gfxworld::get_surface_count(world); i++)
			{
				const auto& surface = world->draw.surfaces[i];
				if (!surface.material)
				{
					continue;
				}

				if (!is_solid(surface.material))
				{
					continue;
				}

				for (auto t = 0u; t < surface.triCount && surface.baseIndex + t * 3 + 2 < data.indexCount; t++)
				{
					const float* positions[3]{};
					xmodel::triangle_uvs uvs{};
					auto valid = true;
					for (auto k = 0; k < 3 && valid; k++)
					{
						const auto vertex = surface.baseVertex + data.indices[surface.baseIndex + t * 3 + k];
						valid = vertex < data.vertexCount;
						positions[k] = valid ? data.positions[vertex] : nullptr;
						if (valid && data.vertices)
						{
							uvs[k] = {data.vertices[vertex].texCoord[0], data.vertices[vertex].texCoord[1]};
						}
					}

					if (valid)
					{
						callback(positions[0], positions[1], positions[2], uvs, surface.material, scene_part::world);
					}
				}
			}
		}

		for (const auto& tile : terrain::build_tiles(terrain, nullptr, 2, map_name))
		{
			for (auto i = 0u; i + 2 < tile.indices.size(); i += 3)
			{
				callback(tile.positions[tile.indices[i]].data(), tile.positions[tile.indices[i + 2]].data(), tile.positions[tile.indices[i + 1]].data(), {}, nullptr, scene_part::terrain);
			}
		}

		std::unordered_map<std::uint64_t, std::vector<std::tuple<std::array<float, 9>, xmodel::triangle_uvs, const Material*>>> model_triangles;
		for (const auto& instance : map_rules::read_static_models(districts))
		{
			auto [found, added] = model_triangles.try_emplace(instance.model.value);
			if (added)
			{
				if (const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(instance.model))))
				{
					xmodel::for_each_triangle(model, [&](const float* a, const float* b, const float* c, const xmodel::triangle_uvs& uvs, const Material* material)
					{
						if (material::get_world_list(material) == material::world_list::hidden || is_solid(material))
						{
							found->second.push_back({std::array<float, 9>{a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2]}, uvs, material});
						}
					});
				}
			}

			if (found->second.empty())
			{
				continue;
			}

			if (instance.deformation_index != 0xFFFFFFFF)
			{
				const spline::deformer deformer(world, spline::find_model(world, instance.deformation_index));
				auto first = true;
				for (const auto& [triangle, uvs, material] : found->second)
				{
					if (!deformer)
					{
						break;
					}

					std::array<spline::vertex, 3> corners;
					for (auto k = 0; k < 3; k++)
					{
						corners[k] = deformer.apply({{triangle[k * 3], triangle[k * 3 + 1], triangle[k * 3 + 2]}});
					}

					callback(corners[0].position.data(), corners[1].position.data(), corners[2].position.data(), uvs, material, first ? scene_part::model_first : scene_part::model);
					first = false;
				}

				continue;
			}

			const auto& placement = instance.placement;
			auto qx = placement.quat[0], qy = placement.quat[1], qz = placement.quat[2], qw = placement.quat[3];
			const auto length = std::sqrt(qx * qx + qy * qy + qz * qz + qw * qw);
			if (length > 0.0f)
			{
				qx /= length;
				qy /= length;
				qz /= length;
				qw /= length;
			}
			else
			{
				qw = 1.0f;
			}

			const float rotation[3][3] =
			{
				{1.0f - 2.0f * (qy * qy + qz * qz), 2.0f * (qx * qy - qz * qw), 2.0f * (qx * qz + qy * qw)},
				{2.0f * (qx * qy + qz * qw), 1.0f - 2.0f * (qx * qx + qz * qz), 2.0f * (qy * qz - qx * qw)},
				{2.0f * (qx * qz - qy * qw), 2.0f * (qy * qz + qx * qw), 1.0f - 2.0f * (qx * qx + qy * qy)},
			};
			const auto scale = placement.scale > 0.0f ? placement.scale : 1.0f;

			auto first = true;
			for (const auto& [triangle, uvs, material] : found->second)
			{
				float placed[3][3]{};
				for (auto k = 0; k < 3; k++)
				{
					for (auto i = 0; i < 3; i++)
					{
						placed[k][i] = placement.origin[i];
						for (auto axis = 0; axis < 3; axis++)
						{
							placed[k][i] += scale * rotation[i][axis] * triangle[k * 3 + axis];
						}
					}
				}

				callback(placed[0], placed[1], placed[2], uvs, material, first ? scene_part::model_first : scene_part::model);
				first = false;
			}
		}
	}

	std::string dump(const Districts* districts, const EntityList* entities, const TerrainRegionList* terrain, const Material* terrain_material, const std::string& map_name)
	{
		const auto* world = find_world(districts);
		const auto frame = mapents::find_minimap_frame(entities);
		if (!world || !frame || !world->draw.surfaces || !world->vertexData.positions || !world->vertexData.indices)
		{
			ZONETOOL_WARNING("map \"%s\": no world or minimap corners, the map has no minimap", map_name.data());
			return {};
		}

		const auto yaw = frame->north_yaw * std::numbers::pi_v<float> / 180.0f;
		const float north[2] = {std::cos(yaw), std::sin(yaw)};
		const float east[2] = {north[1], -north[0]};
		auto east_min = FLT_MAX, east_max = -FLT_MAX, north_min = FLT_MAX, north_max = -FLT_MAX;
		for (auto corner = 0; corner < 4; corner++)
		{
			const float point[2] = {corner & 1 ? frame->maxs[0] : frame->mins[0], corner & 2 ? frame->maxs[1] : frame->mins[1]};
			const auto e = point[0] * east[0] + point[1] * east[1];
			const auto n = point[0] * north[0] + point[1] * north[1];
			east_min = std::min(east_min, e);
			east_max = std::max(east_max, e);
			north_min = std::min(north_min, n);
			north_max = std::max(north_max, n);
		}

		const extent covered{{east_min, east_max}, {north_min, north_max}};
		const auto east_span = east_max - east_min;
		const auto north_span = north_max - north_min;
		if (east_span > north_span)
		{
			north_min -= (east_span - north_span) * 0.5f;
			north_max += (east_span - north_span) * 0.5f;
		}
		else
		{
			east_min -= (north_span - east_span) * 0.5f;
			east_max += (north_span - east_span) * 0.5f;
		}

		const auto project = [&](const float* position) -> std::array<float, 3>
		{
			const auto e = position[0] * east[0] + position[1] * east[1];
			const auto n = position[0] * north[0] + position[1] * north[1];
			return {(e - east_min) / (east_max - east_min) * image_size, (north_max - n) / (north_max - north_min) * image_size, position[2]};
		};

		const auto name = std::format("compass_map_{}", map_name);
		const auto hud_picture = load_compass_picture(map_name, COMPASS_PICTURE_HUD);
		const auto full_picture = load_compass_picture(map_name, COMPASS_PICTURE_FULL);
		if (hud_picture && full_picture)
		{
			const extent square{{east_min, east_max}, {north_min, north_max}};
			const auto hud_image = write_image(std::format("i_{}_t7", name), fit_picture(*hud_picture, covered, square), target::IMG_SEMANTIC_2D);
			const auto full_image = write_image(std::format("i_{}_full", name), fit_picture(*full_picture, covered, square), target::IMG_SEMANTIC_2D);
			material::dump_compass(name, hud_image, full_image);
			ZONETOOL_INFO("map \"%s\": minimap \"%s\" from the T9 compass pictures", map_name.data(), name.data());
			return name;
		}

		raster result;
		result.height.assign(image_size * image_size, -FLT_MAX);
		result.color.assign(image_size * image_size, {});

		auto drawn = 0u;
		auto smodels = 0u;
		const auto terrain_color = (terrain_material ? material::get_average_color(terrain_material) : std::nullopt).value_or(std::array<float, 3>{0.4f, 0.4f, 0.35f});
		for_each_scene_triangle(districts, terrain, map_name, [&](const float* a, const float* b, const float* c, const xmodel::triangle_uvs&, const Material* material, const scene_part part)
		{
			const auto base_color = part == scene_part::terrain ? terrain_color : material::get_average_color(material).value_or(std::array<float, 3>{0.5f, 0.5f, 0.5f});
			const auto shade = get_shade(a, b, c);
			std::array<float, 3> points[3]{project(a), project(b), project(c)};
			draw_triangle(result, points, {base_color[0] * shade, base_color[1] * shade, base_color[2] * shade});
			drawn += part == scene_part::world;
			smodels += part == scene_part::model_first;
		});

		const auto hud_image = write_image(std::format("i_{}_t7", name), draw_raster(result, true), target::IMG_SEMANTIC_2D);
		const auto full_image = write_image(std::format("i_{}_full", name), draw_raster(result, false), target::IMG_SEMANTIC_2D);
		material::dump_compass(name, hud_image, full_image);
		write_preview(map_name, result);
		ZONETOOL_INFO("map \"%s\": minimap \"%s\" from %u world triangles and %u static models, north yaw %g, corners %g %g .. %g %g", map_name.data(), name.data(), drawn, smodels,
			frame->north_yaw, frame->mins[0], frame->mins[1], frame->maxs[0], frame->maxs[1]);
		return name;
	}
}
