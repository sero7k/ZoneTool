#include <std_include.hpp>
#include "../include.hpp"

#include "material_texture.hpp"
#include "volume_decals.hpp"

#include "world_material.hpp"
#include "world_material_bake.hpp"
#include "xmodel.hpp"
#include "xmodel_mesh.hpp"

#include <io/game_files.hpp>
#include <utils/io.hpp>

#include <array>

namespace zonetool::t7
{
	namespace converter::iw7::volume_decals
	{
		namespace
		{
			std::map<std::string, const Material*> mesh_materials;
			std::vector<std::unique_ptr<Material>> mesh_copies;
			std::map<std::string, techset_lender> lenders; // by zone

			std::string mesh_techset_name(const Material* material)
			{
				return "wc/" + world_material::bake::bo3_template(material) + "#882572b8";
			}

			template <typename T>
			void read_mesh_techsets(const std::filesystem::path& path, const T& callback)
			{
				techset_lender lender{ db_create() };
				db_scope _(*lender.assets);
				lender.zone = load_zone(path);
				for (const auto& asset : lender.zone->assets)
				{
					const auto* techset = asset.type == ASSET_TYPE_TECHNIQUE_SET ? static_cast<const MaterialTechniqueSet*>(asset.header) : nullptr;
					if (techset && techset->name && std::string_view(techset->name).starts_with("wc/"))
					{
						callback(asset.header, techset->name);
					}
				}
				lenders[path.stem().string()] = std::move(lender);
			}

			std::unordered_map<std::string, std::string> find_techset_zones()
			{
				std::vector<std::filesystem::path> zones;
				auto signature = "t7 mesh techsets 1\n"s;
				for (const auto& path : game_files::list_zones())
				{
					const auto name = path.stem().string();
					if (name.starts_with("mp_") || name.starts_with("zm_") || name.starts_with("cp_"))
					{
						std::error_code error;
						zones.push_back(path);
						signature += std::format("zone {} {}\n", name, std::filesystem::file_size(path, error));
					}
				}

				std::unordered_map<std::string, std::string> result;
				const auto cache_path = filesystem::get_cache_path("t7_mesh_techsets.txt");
				std::string data;
				if (utils::io::read_file(cache_path, &data) && data.starts_with(signature))
				{
					for (const auto& line : utils::string::split(data.substr(signature.size()), '\n'))
					{
						const auto fields = utils::string::split(line, '\t');
						if (fields.size() == 2)
						{
							result.try_emplace(fields[1], fields[0]);
						}
					}
					return result;
				}

				ZONETOOL_INFO("Reading the mesh techsets of %zu BO3 zones...", zones.size());
				for (const auto& path : zones)
				{
					try
					{
						read_mesh_techsets(path, [&](void*, const std::string& name) { result.try_emplace(name, path.stem().string()); });
					}
					catch (const std::exception& e)
					{
						ZONETOOL_WARNING("zone \"%s\": %s", path.stem().string().data(), e.what());
					}
					lenders.erase(path.stem().string());
				}

				data = signature;
				for (const auto& [techset, zone] : result)
				{
					data += std::format("{}\t{}\n", zone, techset);
				}
				utils::io::write_file(cache_path, data);
				return result;
			}

			double dot(const float* a, const double* b)
			{
				return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
			}

			std::array<float, 3> unpack_normal(const std::uint32_t packed)
			{
				const auto component = [&](const unsigned int shift) { return (static_cast<float>((packed >> shift) & 0x3FF) - 512.0f) / 511.0f; };
				return { component(0), component(10), component(20) };
			}

			bool overlaps(const float* mins_a, const float* maxs_a, const float* mins_b, const float* maxs_b)
			{
				for (auto k = 0; k < 3; k++)
				{
					if (mins_a[k] > maxs_b[k] || maxs_a[k] < mins_b[k])
					{
						return false;
					}
				}
				return true;
			}

			const Material* mesh_version(const Material* material, const unsigned int sort)
			{
				const std::string name = material->name;
				const auto* mesh = find_asset<Material>(ASSET_TYPE_MATERIAL, ("wc/" + name.substr(name.find('/') + 1)).data());
				if (mesh && mesh->info.layerSortDecal == sort)
				{
					return mesh;
				}
				auto* techset = find_asset<MaterialTechniqueSet>(ASSET_TYPE_TECHNIQUE_SET,
					mesh_techset_name(material).data());
				if (!techset)
				{
					return nullptr;
				}
				auto& copy = mesh_copies.emplace_back(std::make_unique<Material>(*material));
				copy->techniqueSet = techset;
				copy->info.layerSortDecal = static_cast<unsigned char>(sort);
				return copy.get();
			}

			void add_reveal_cuts(box& b, const int axis, const double base, const double scale, const std::uint32_t texels)
			{
				const auto begin = base * texels;
				const auto end = (base + scale) * texels;
				for (auto half = std::ceil(begin * 2.0); half < end * 2.0; half += 1.0)
				{
					const auto t = (half * 0.5 - begin) / (end - begin) * 2.0 - 1.0;
					b.cuts[axis].push_back(axis == 2 ? -t : t);
				}
			}

			bool uniform(const material_texture::decoded& image, const vec4_t& cell)
			{
				auto lowest = 1.0f;
				auto highest = 0.0f;
				for (auto y = static_cast<std::uint32_t>(cell[1] * image.height); y < (cell[1] + cell[3]) * image.height; y++)
				{
					for (auto x = static_cast<std::uint32_t>(cell[0] * image.width); x < (cell[0] + cell[2]) * image.width; x++)
					{
						float texel[4];
						image.fetch(0, x % image.width, y % image.height, texel);
						lowest = std::min(lowest, texel[0]);
						highest = std::max(highest, texel[0]);
					}
				}
				return highest - lowest < 1.0f / 255.0f;
			}

			box make_box(const GfxVolumeDecal& decal, const Material* material, const std::shared_ptr<const material_texture::decoded>& reveal)
			{
				box b{};
				b.source = &decal;
				b.out.material = material;
				b.out.sort = static_cast<std::uint8_t>(decal.decalSort);
				for (auto k = 0; k < 3; k++)
				{
					b.out.origin[k] = decal.localToWld[3][k];
					b.out.normal[k] = decal.localToWld[0][k];
					b.out.tangent[k] = decal.localToWld[1][k];
					auto reach = 0.0f;
					for (auto axis = 0; axis < 3; axis++)
					{
						reach += std::fabs(decal.localToWld[axis][k]) * decal.halfExtents[axis];
					}
					b.mins[k] = b.out.origin[k] - reach;
					b.maxs[k] = b.out.origin[k] + reach;
				}
				const auto* n = decal.localToWld[0];
				const auto* t = decal.localToWld[1];
				const double cross[3] = { static_cast<double>(n[1]) * t[2] - static_cast<double>(n[2]) * t[1],
					static_cast<double>(n[2]) * t[0] - static_cast<double>(n[0]) * t[2], static_cast<double>(n[0]) * t[1] - static_cast<double>(n[1]) * t[0] };
				b.out.binormal_sign = dot(decal.localToWld[2], cross) < 0.0 ? 1.0f : -1.0f;

				for (auto axis = 0; axis < 3; axis++)
				{
					const auto edge = decal.edgeFeather[axis];
					for (auto step = 0; edge < 1.0f && step < 4; step++)
					{
						const auto at = edge + (1.0 - edge) * step / 4.0;
						b.cuts[axis].push_back(at);
						b.cuts[axis].push_back(-at);
					}
				}
				if (reveal && world_material::reveal_decal(material))
				{
					b.reveal = reveal;
					const auto& cell = decal.revealTextureUV;
					if (!uniform(*reveal, cell))
					{
						add_reveal_cuts(b, 1, cell[0], cell[2], reveal->width);
						add_reveal_cuts(b, 2, cell[1], cell[3], reveal->height);
					}
				}
				for (auto& cuts : b.cuts)
				{
					std::ranges::sort(cuts);
					cuts.erase(std::unique(cuts.begin(), cuts.end(), [](const double a, const double c) { return c - a < 1e-4; }), cuts.end());
				}
				return b;
			}

			polygon clip(const polygon& in, const int axis, const double limit, const double side)
			{
				polygon out;
				for (std::size_t i = 0; i < in.size(); i++)
				{
					const auto& a = in[i];
					const auto& b = in[(i + 1) % in.size()];
					const auto from = side * (a.local[axis] - limit);
					const auto to = side * (b.local[axis] - limit);
					if (from <= 0.0)
					{
						out.push_back(a);
					}
					if ((from < 0.0 && to > 0.0) || (from > 0.0 && to < 0.0))
					{
						const auto f = from / (from - to);
						auto& p = out.emplace_back();
						for (auto k = 0; k < 3; k++)
						{
							p.world[k] = a.world[k] + (b.world[k] - a.world[k]) * f;
						}
						for (auto k = 0; k < 4; k++)
						{
							p.local[k] = a.local[k] + (b.local[k] - a.local[k]) * f;
						}
					}
				}
				if (out.size() < 3)
				{
					out.clear();
				}
				return out;
			}

			std::vector<polygon> split(const polygon& whole, const std::array<std::vector<double>, 3>& cuts)
			{
				std::vector<polygon> parts{ whole };
				for (auto axis = 0; axis < 3; axis++)
				{
					std::vector<polygon> next;
					for (auto& part : parts)
					{
						for (const auto cut : cuts[axis])
						{
							if (part.empty())
							{
								break;
							}
							const auto [lowest, highest] = std::ranges::minmax(part, {}, [&](const point& p) { return p.local[axis]; });
							if (highest.local[axis] <= cut + 1e-6)
							{
								break;
							}
							if (lowest.local[axis] >= cut - 1e-6)
							{
								continue;
							}
							next.push_back(clip(part, axis, cut, 1.0));
							part = clip(part, axis, cut, -1.0);
						}
						next.push_back(part);
					}
					std::erase_if(next, [](const polygon& p) { return p.empty(); });
					parts = std::move(next);
				}
				return parts;
			}

			double coverage(const box& b, const std::array<double, 4>& p)
			{
				auto feather = 1.0;
				for (auto axis = 0; axis < 3; axis++)
				{
					const auto edge = b.source->edgeFeather[axis];
					if (edge < 1.0f)
					{
						const auto t = std::clamp((std::fabs(p[axis]) - edge) / (1.0 - edge), 0.0, 1.0);
						feather = std::min(feather, 1.0 - t * t * (3.0 - 2.0 * t));
					}
				}
				if (!b.reveal)
				{
					return feather;
				}
				const auto& cell = b.source->revealTextureUV;
				const auto at = [&](const double place, const float base, const float scale, const std::uint32_t texels)
				{
					const auto inset = 0.5 / texels;
					return static_cast<float>(std::clamp(base + place * scale, base + inset, base + scale - inset));
				};
				float texel[4];
				material_texture::texture(b.reveal, material_texture::address_mode::clamp, material_texture::address_mode::clamp).sample(
					at(p[1] * 0.5 + 0.5, cell[0], cell[2], b.reveal->width), at(0.5 - p[2] * 0.5, cell[1], cell[3], b.reveal->height), 0.0f, 0, 0, texel);
				return feather * texel[0];
			}

			void project(box& b, const std::vector<xmodel_mesh::placed_corner>& corners_of_triangles)
			{
				const auto& decal = *b.source;
				std::map<std::array<int, 3>, unsigned short> known;
				for (std::size_t t = 0; t + 3 <= corners_of_triangles.size(); t += 3)
				{
					polygon whole(3);
					for (auto v = 0; v < 3; v++)
					{
						const auto& corner = corners_of_triangles[t + v];
						const double normal[3] = { corner.normal[0], corner.normal[1], corner.normal[2] };
						double d[3];
						for (auto k = 0; k < 3; k++)
						{
							whole[v].world[k] = corner.position[k];
							d[k] = whole[v].world[k] - decal.localToWld[3][k];
						}
						for (auto axis = 0; axis < 3; axis++)
						{
							whole[v].local[axis] = dot(decal.localToWld[axis], d) / decal.halfExtents[axis];
						}
						whole[v].local[3] = dot(decal.localToWld[0], normal);
					}

					double e[2][3];
					for (auto k = 0; k < 3; k++)
					{
						e[0][k] = whole[1].world[k] - whole[0].world[k];
						e[1][k] = whole[2].world[k] - whole[0].world[k];
					}
					const double front[3] = { e[0][2] * e[1][1] - e[0][1] * e[1][2], e[0][0] * e[1][2] - e[0][2] * e[1][0],
						e[0][1] * e[1][0] - e[0][0] * e[1][1] };
					const auto area = std::sqrt(front[0] * front[0] + front[1] * front[1] + front[2] * front[2]);
					if (area <= 0.0)
					{
						continue;
					}

					whole = clip(whole, 3, 0.5, -1.0); // BO3 tests the normal of the pixel
					for (auto axis = 0; axis < 3 && !whole.empty(); axis++)
					{
						whole = clip(whole, axis, 1.0, 1.0);
						whole = clip(whole, axis, -1.0, -1.0);
					}
					if (whole.empty())
					{
						continue;
					}

					for (const auto& part : split(whole, b.cuts))
					{
						std::vector<std::uint8_t> alphas;
						for (const auto& p : part)
						{
							alphas.push_back(static_cast<std::uint8_t>(std::lround(coverage(b, p.local) * 255.0)));
						}
						if (std::ranges::all_of(alphas, [](const std::uint8_t alpha) { return alpha == 0; }))
						{
							continue;
						}

						std::vector<unsigned short> corners;
						for (std::size_t i = 0; i < part.size(); i++)
						{
							const auto& p = part[i];
							std::array<int, 3> key;
							for (auto k = 0; k < 3; k++)
							{
								key[k] = static_cast<int>(std::lround(p.world[k] * 256.0));
							}
							const auto [place, added] = known.emplace(key, static_cast<unsigned short>(b.out.verts.size()));
							if (added)
							{
								auto& v = b.out.verts.emplace_back();
								for (auto k = 0; k < 3; k++)
								{
									v.xyz[k] = static_cast<float>(p.world[k]);
								}
								const auto& uv = decal.uvBaseAndScale;
								v.uv[0] = static_cast<float>((p.local[1] * 0.5 + 0.5) * uv[2] + uv[0] - std::floor(uv[0]));
								v.uv[1] = static_cast<float>((0.5 - p.local[2] * 0.5) * uv[3] + uv[1] - std::floor(uv[1]));
								v.alpha = alphas[i];
							}
							if (corners.empty() || (corners.back() != place->second && corners.front() != place->second))
							{
								corners.push_back(place->second);
							}
						}
						for (std::size_t c = 2; c < corners.size(); c++)
						{
							b.out.indices.insert(b.out.indices.end(), { corners[0], corners[c - 1], corners[c] });
						}
					}
				}
			}

			void sort_top_first(projected& decal) // the first triangle on a lightmap texel lights it
			{
				std::vector<std::array<unsigned short, 3>> triangles(decal.indices.size() / 3);
				std::memcpy(triangles.data(), decal.indices.data(), decal.indices.size() * sizeof(unsigned short));
				const auto height = [&](const std::array<unsigned short, 3>& triangle)
				{
					auto sum = 0.0f;
					for (const auto index : triangle)
					{
						for (auto k = 0; k < 3; k++)
						{
							sum += (decal.verts[index].xyz[k] - decal.origin[k]) * decal.normal[k];
						}
					}
					return sum;
				};
				std::ranges::stable_sort(triangles, std::greater{}, height);
				std::memcpy(decal.indices.data(), triangles.data(), decal.indices.size() * sizeof(unsigned short));
			}
		}

		void load_mesh_techsets(const GfxWorld* asset) // a BO3 zone holds only the techsets that its own meshes use
		{
			std::set<std::string> missing;
			for (auto i = 0u; i < asset->volumeDecalCount; i++)
			{
				const auto& decal = asset->volumeDecals[i];
				const auto name = decal.material && !decal.hidden ? mesh_techset_name(decal.material) : "";
				if (!name.empty() && !find_asset<MaterialTechniqueSet>(ASSET_TYPE_TECHNIQUE_SET, name.data()))
				{
					missing.insert(name);
				}
			}
			if (missing.empty())
			{
				return;
			}

			static const auto zones = find_techset_zones();
			for (const auto& name : missing)
			{
				const auto zone = zones.find(name);
				const auto path = zone != zones.end() ? game_files::find_zone(zone->second) : std::nullopt;
				if (!path)
				{
					continue;
				}

				std::vector<std::pair<std::string, void*>> found;
				read_mesh_techsets(*path, [&](void* header, const std::string& techset)
				{
					if (missing.contains(techset))
					{
						found.emplace_back(techset, header);
					}
				});
				for (const auto& [techset, header] : found)
				{
					if (!find_asset<MaterialTechniqueSet>(ASSET_TYPE_TECHNIQUE_SET, techset.data()))
					{
						db_add_asset(ASSET_TYPE_TECHNIQUE_SET, techset, header);
						ZONETOOL_INFO("volume decals: techset \"%s\" comes from zone \"%s\"", techset.data(), zone->second.data());
					}
				}
			}
		}

		std::vector<const Material*> prepare(const GfxWorld* asset)
		{
			mesh_materials.clear();
			mesh_copies.clear();
			load_mesh_techsets(asset);

			std::map<std::string, std::map<unsigned int, unsigned int>> sorts;
			std::map<std::string, const Material*> sources;
			for (auto i = 0u; i < asset->volumeDecalCount; i++)
			{
				const auto& decal = asset->volumeDecals[i];
				if (decal.material && !decal.hidden)
				{
					sorts[decal.material->name][decal.decalSort]++;
					sources.emplace(decal.material->name, decal.material);
				}
			}

			std::vector<const Material*> out;
			for (const auto& [name, count] : sorts)
			{
				const auto sort = std::ranges::max_element(count, {}, [](const auto& entry) { return entry.second; })->first;
				const auto* mesh = mesh_version(sources.at(name), sort);
				if (!mesh)
				{
					ZONETOOL_WARNING("volume decals: no mesh decal techset is loaded for %s", name.data());
					continue;
				}
				mesh_materials[name] = mesh;
				out.push_back(mesh);
			}
			return out;
		}

		std::vector<projected> build(const GfxWorld* asset)
		{
			const auto reveal = material_texture::decode(asset->volumeDecalRevealTexture);
			std::vector<box> boxes;
			for (auto i = 0u; i < asset->volumeDecalCount; i++)
			{
				const auto& decal = asset->volumeDecals[i];
				const auto mesh = !decal.material || decal.hidden ? mesh_materials.end() : mesh_materials.find(decal.material->name);
				if (mesh != mesh_materials.end())
				{
					boxes.push_back(make_box(decal, mesh->second, reveal));
				}
			}

			const auto touched = [&](const float* mins, const float* maxs)
			{
				return std::ranges::any_of(boxes, [&](const box& b) { return overlaps(b.mins, b.maxs, mins, maxs); });
			};
			const auto receive = [&](const std::vector<xmodel_mesh::placed_corner>& triangles, const float* mins, const float* maxs)
			{
				for (auto& b : boxes)
				{
					if (overlaps(b.mins, b.maxs, mins, maxs))
					{
						project(b, triangles);
					}
				}
			};

			for (auto s = 0u; s < asset->dpvs.staticSurfaceCount; s++)
			{
				const auto& surface = asset->dpvs.surfaces[s];
				if (!touched(surface.tris.mins, surface.tris.maxs) || !world_material::receives_decals(surface.material))
				{
					continue;
				}
				const auto* positions = reinterpret_cast<const float*>(asset->draw.vd0.data + surface.tris.vertexDataOffset0);
				const auto* indices = asset->draw.indices + surface.tris.baseIndex;
				const auto* normals = reinterpret_cast<const std::uint32_t*>(asset->draw.vd1.data + surface.tris.vertexDataOffset1);
				std::vector<xmodel_mesh::placed_corner> triangles(surface.tris.triCount * 3u);
				for (auto i = 0u; i < triangles.size(); i++)
				{
					std::copy_n(positions + indices[i] * 3, 3, triangles[i].position.begin());
					triangles[i].normal = unpack_normal(normals[indices[i] * 5 + 3]);
				}
				receive(triangles, surface.tris.mins, surface.tris.maxs);
			}

			for (auto i = 0u; i < asset->dpvs.smodelCount; i++)
			{
				const auto& inst = asset->dpvs.smodelDrawInsts[i];
				if (!inst.model || inst.hidden || !touched(inst.mins, inst.maxs))
				{
					continue;
				}
				const auto lods = xmodel::lod_meshes(inst.model);
				if (lods.empty())
				{
					continue;
				}
				const auto& [mesh, materials] = lods[0];
				for (auto s = 0u; s < materials.size(); s++)
				{
					if (materials[s] && world_material::receives_decals(materials[s]))
					{
						receive(xmodel_mesh::placed_corners(mesh, s, inst.placement.origin, inst.placement.axis, inst.placement.scale),
							inst.mins, inst.maxs);
					}
				}
			}

			std::vector<projected> out;
			std::size_t vertices = 0;
			std::map<std::string, unsigned int> missed;
			for (auto& b : boxes)
			{
				if (b.out.indices.empty())
				{
					missed[b.out.material->name]++;
					continue;
				}
				sort_top_first(b.out);
				vertices += b.out.verts.size();
				out.push_back(std::move(b.out));
			}
			for (const auto& [name, count] : missed)
			{
				ZONETOOL_INFO("volume decals: %u of %s touch no surface", count, name.data());
			}
			ZONETOOL_INFO("volume decals: %zu of %u projected on the world (%zu vertices)", out.size(), asset->volumeDecalCount, vertices);
			return out;
		}
	}
}
