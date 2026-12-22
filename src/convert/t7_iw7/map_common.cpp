#include <std_include.hpp>
#include "include.hpp"
#include "map_common.hpp"

#include "assets/clipmap.hpp"
#include "assets/comworld.hpp"
#include "assets/gfximage.hpp"
#include "assets/gfxworld.hpp"
#include "assets/material_texture.hpp"
#include "assets/navmesh.hpp"
#include "assets/world_material.hpp"
#include "assets/world_sky.hpp"
#include "assets/world_material_bake.hpp"
#include "assets/world_techset_donors.hpp"
#include "map_effects.hpp"
#include "map_entities.hpp"
#include "assets/xmodel.hpp"
#include "assets/xmodel_mesh.hpp"
#include "assets/xanim.hpp"

#include <utils/io.hpp>
#include <utils/string.hpp>
#include "assets/static_model_clusters.hpp"
#include "parallel.hpp"

#include <iw7/assets/fxworld.hpp>
#include <iw7/assets/gfximage.hpp>
#include <iw7/assets/glassworld.hpp>
#include <iw7/assets/netconststrings.hpp>
#include <iw7/common/level_builder.hpp>
#include <iw7/zone/loader.hpp>

namespace zonetool::t7
{
	namespace converter::iw7::map
	{
		unsigned int lighting_state()
		{
			static const auto state = []
			{
				const auto* value = option("lighting_state");
				const auto n = value ? std::atoi(value) : 0;
				return static_cast<unsigned int>(std::clamp(n, 0, 3));
			}();
			return state;
		}

		const GfxConfig_FogBank* fog_bank(const GfxWorld* world)
		{
			if (!world || !world->worldFogVolumes || !world->worldFogVolumeCount)
			{
				return nullptr;
			}
			const auto state = lighting_state();
			const GfxWorldFogVolume* picked = &world->worldFogVolumes[0];
			for (auto i = 0u; i < world->worldFogVolumeCount; i++)
			{
				if (world->worldFogVolumes[i].lightingStateMask & (1u << state))
				{
					picked = &world->worldFogVolumes[i];
					break;
				}
			}
			return &picked->bank[state];
		}

		unsigned int main_sun_volume(const GfxWorld* world)
		{
			auto best = 0u;
			auto best_probes = -1ll;
			for (auto v = 0u; world && v < world->sunVolumeCount; v++)
			{
				const auto& volume = world->sunVolumes[v];
				if (!volume.planeCount)
				{
					continue;
				}
				auto probes = 0ll;
				for (const auto& grid : volume.exposureGrid)
				{
					probes += grid.nProbe;
				}
				if (probes > best_probes)
				{
					best = v;
					best_probes = probes;
				}
			}
			return best;
		}

		namespace
		{
			template <typename T>
			struct pending_asset
			{
				bool present = false;
				T asset{};

				void set(void* header)
				{
					std::memcpy(&asset, header, sizeof(T));
					present = true;
				}

				T* get()
				{
					return present ? &asset : nullptr;
				}

				void clear()
				{
					present = false;
				}
			};

			pending_asset<clipMap_t> pending_clipmap;
			pending_asset<ComWorld> pending_comworld;
			pending_asset<GameWorld> pending_gameworld;
			pending_asset<MapEnts> pending_mapents;
			pending_asset<GfxWorld> pending_gfxworld;
			pending_asset<NavMeshData> pending_navmesh;
			std::vector<std::string> pending_model_names;

			std::vector<XModel*> zone_models()
			{
				std::vector<XModel*> out;
				for (const auto& name : pending_model_names)
				{
					if (const auto model = find_asset<XModel>(ASSET_TYPE_XMODEL, name.data()))
					{
						out.push_back(model);
					}
				}
				return out;
			}

			std::vector<XModel*> static_parts(XModel* model, utils::memory::allocator& memory)
			{
				constexpr auto max_surfaces = 16u;
				const auto lods = xmodel::lod_meshes(model);
				auto count = 1u;
				for (const auto& [mesh, materials] : lods)
				{
					count = std::max(count, (mesh->numSurfs + max_surfaces - 1) / max_surfaces);
				}
				if (count == 1 || lods.size() != xmodel::lod_count(model))
				{
					return {};
				}
				for (const auto& [mesh, materials] : lods)
				{
					if (mesh->numSurfs < count || !xmodel_mesh::rigid_with_data(mesh))
					{
						return {};
					}
				}

				std::vector<XModel*> parts;
				for (auto part = 0u; part < count; part++)
				{
					auto* copy = memory.allocate<XModel>();
					*copy = *model;
					const auto suffix = std::format("_t7_part_{}_of_{}", part, count);
					copy->name = memory.duplicate_string(model->name + suffix);
					copy->meshMaterials = memory.allocate_array<XModelMeshMaterials>(model->numLods);
					for (auto i = 0u; i < model->numLods; i++)
					{
						auto& mat = copy->meshMaterials[i];
						mat = model->meshMaterials[i];
						auto* source = model->meshes[i];
						if (!source || !std::ranges::any_of(lods, [source](const auto& lod) { return lod.first == source; }))
						{
							continue;
						}
						const auto first = source->numSurfs * part / count;
						const auto end = source->numSurfs * (part + 1) / count;
						auto* mesh = memory.allocate<XModelMesh>();
						*mesh = *source;
						mesh->name = memory.duplicate_string(source->name + suffix);
						mesh->surfs += first;
						mesh->numSurfs = static_cast<byte>(end - first);
						mat.numMaterials = mesh->numSurfs;
						mat.materials += first;
						mat.himipInvSqRadii += first;
						copy->meshes[i] = mesh;
						if (source == model->collLod)
						{
							copy->collLod = mesh;
						}
					}
					if (part)
					{
						copy->numCollSurfs = 0;
						copy->collSurfs = nullptr;
						copy->numCollmaps = 0;
						copy->collmaps = nullptr;
					}
					parts.push_back(copy);
				}
				return parts;
			}

			GfxWorld* split_static_models(GfxWorld* world, utils::memory::allocator& memory,
				std::vector<std::pair<const XModel*, std::vector<XModel*>>>& split)
			{
				const auto& dpvs = world->dpvs;
				std::unordered_map<XModel*, std::vector<XModel*>> parts;
				std::vector<GfxStaticModelDrawInst> instances;
				for (auto i = 0u; i < dpvs.smodelCount; i++)
				{
					const auto& src = dpvs.smodelDrawInsts[i];
					auto* model = src.model;
					if (!model || !model->name || model->name[0] == '*' || model->numBones != 1 || model->numCosmeticBones
						|| src.numPosedBones || src.posedBones || src.targetname || src.hidden || src.sanim)
					{
						continue;
					}
					auto [it, added] = parts.try_emplace(model);
					if (added)
					{
						it->second = static_parts(model, memory);
						if (!it->second.empty())
						{
							split.emplace_back(model, it->second);
						}
					}
					if (it->second.empty())
					{
						continue;
					}
					if (instances.empty())
					{
						instances.assign(dpvs.smodelDrawInsts, dpvs.smodelDrawInsts + dpvs.smodelCount);
					}
					instances[i].model = it->second.front();
					for (auto k = 1u; k < it->second.size(); k++)
					{
						instances.push_back(src);
						instances.back().model = it->second[k];
					}
					ZONETOOL_INFO("static model %s: %zu rigid parts", model->name, it->second.size());
				}
				if (instances.empty())
				{
					return world;
				}
				auto* result = memory.allocate<GfxWorld>();
				*result = *world;
				result->dpvs.smodelDrawInsts = memory.allocate_array<GfxStaticModelDrawInst>(instances.size());
				std::ranges::copy(instances, result->dpvs.smodelDrawInsts);
				result->dpvs.smodelCount = static_cast<decltype(dpvs.smodelCount)>(instances.size());
				return result;
			}

			std::vector<const XModel*> placed_models(const GfxWorld* gfx_world, const MapEnts* map_ents)
			{
				std::vector<const XModel*> out;
				std::unordered_set<const XModel*> seen;
				const auto add = [&](const XModel* model)
				{
					if (model && model->name && model->name[0] == ',')
					{
						if (const auto* loaded = find_asset<XModel>(ASSET_TYPE_XMODEL, model->name + 1))
						{
							model = loaded;
						}
					}
					if (model && seen.insert(model).second)
					{
						out.push_back(model);
					}
				};

				if (gfx_world)
				{
					for (auto i = 0u; i < gfx_world->dpvs.smodelCount; i++)
					{
						add(gfx_world->dpvs.smodelDrawInsts[i].model);
					}
				}

				if (map_ents && map_ents->entityString)
				{
					const std::string ents(map_ents->entityString, strnlen(map_ents->entityString, map_ents->numEntityChars));
					static const std::regex entity_block(R"re(\{[^{}]*\})re");
					static const std::regex model_key(R"re("model" "([^"]*)")re");
					static const std::regex script_key(R"re("script" "destructibledef/([^"]*)")re");
					std::set<std::string> missing;
					for (std::sregex_iterator e(ents.begin(), ents.end(), entity_block), end; e != end; ++e)
					{
						const auto entity = e->str();
						std::smatch model;
						if (!std::regex_search(entity, model, model_key))
						{
							continue;
						}
						const auto name = model[1].str();
						if (name.empty() || name[0] == '*' || name[0] == '?')
						{
							continue;
						}
						const auto* entry_model = find_asset<XModel>(ASSET_TYPE_XMODEL, name.data());
						if (!entry_model)
						{
							std::smatch def_match;
							if (std::regex_search(entity, def_match, script_key))
							{
								if (const auto* def = find_asset<DestructibleDef>(ASSET_TYPE_DESTRUCTIBLEDEF, def_match[1].str().data());
									def && def->model8 && def->model8->name)
								{
									entry_model = def->model8;
								}
							}
						}
						if (!entry_model)
						{
							if (entity.find("\"classname\" \"script_struct\"") == std::string::npos
								&& entity.find("\"classname\" \"actor_") == std::string::npos)
							{
								missing.insert(name);
							}
							continue;
						}
						add(entry_model);
						if (entry_model->name)
						{
							for (const auto& companion : supercar_companions(entry_model->name))
							{
								add(find_asset<XModel>(ASSET_TYPE_XMODEL, companion.data()));
							}
						}
					}
					static const std::regex bundle_key(R"re("scriptbundlename" "([^"]*)")re");
					for (std::sregex_iterator e(ents.begin(), ents.end(), entity_block), end; e != end; ++e)
					{
						const auto entity = e->str();
						if (entity.find("\"classname\" \"scriptbundle_scene\"") == std::string::npos
							|| entity.find("\"auto-run\" \"play\"") == std::string::npos)
						{
							continue;
						}
						std::smatch bundle;
						if (std::regex_search(entity, bundle, bundle_key))
						{
							add(resolve_scriptbundle_scene(bundle[1].str()).model);
						}
					}
					for (const auto& name : missing)
					{
						ZONETOOL_WARNING("map entity model \"%s\" is not loaded", name.data());
					}
				}

				if (const auto* names = option("script_models"))
				{
					for (const auto& name : utils::string::split(names, ','))
					{
						if (const auto* model = find_asset<XModel>(ASSET_TYPE_XMODEL, name.data()))
						{
							add(model);
						}
						else
						{
							ZONETOOL_WARNING("script model \"%s\" is not loaded", name.data());
						}
					}
				}

				return out;
			}

			std::unordered_map<const Material*, world_material::surface_usage> used_vertex_data(const std::vector<const XModel*>& placed)
			{
				const auto start = std::chrono::steady_clock::now();
				std::vector<std::pair<XModelMesh*, std::vector<const Material*>>> lods;
				std::unordered_map<XModelMesh*, std::uint32_t> mesh_index;
				std::vector<XModelMesh*> meshes;
				for (const auto* model : placed)
				{
					for (auto& lod : xmodel::lod_meshes(model))
					{
						if (mesh_index.emplace(lod.first, static_cast<std::uint32_t>(meshes.size())).second)
						{
							meshes.push_back(lod.first);
						}
						lods.emplace_back(std::move(lod));
					}
				}

				std::vector<std::vector<world_material::surface_usage>> usage(meshes.size());
				parallel_for(static_cast<std::uint32_t>(meshes.size()), [&](const std::uint32_t i, std::uint32_t)
				{
					usage[i] = xmodel_mesh::surface_usage(meshes[i]);
				});

				std::unordered_map<const Material*, world_material::surface_usage> used;
				for (const auto& [mesh, materials] : lods)
				{
					const auto& surfaces = usage[mesh_index[mesh]];
					for (auto s = 0u; s < materials.size() && s < surfaces.size(); s++)
					{
						if (materials[s])
						{
							used[materials[s]].add(surfaces[s]);
						}
					}
				}
				ZONETOOL_INFO("model materials: texture coordinates and vertex colours of %zu meshes read (%.1f s)", meshes.size(),
					std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
				return used;
			}
		}

		namespace
		{
			std::string t7_map_name(const std::string& t7_bsp_name)
			{
				auto name = t7_bsp_name;

				const auto slash = name.find_last_of("/\\");
				if (slash != std::string::npos)
				{
					name = name.substr(slash + 1);
				}

				constexpr std::string_view extension = ".d3dbsp";
				if (name.ends_with(extension))
				{
					name.resize(name.size() - extension.size());
				}

				return name;
			}
		}

		namespace
		{
			void write_dump_bytes(const std::string& path, const void* data, const std::size_t size)
			{
				filesystem::file file(path);
				file.open("wb");
				if (!file.get_fp())
				{
					ZONETOOL_FATAL("could not write %s", path.data());
				}
				if (size)
				{
					std::fwrite(data, 1, size, file.get_fp());
				}
				file.close();
			}

			bool is_srgb_dxgi(const DXGI_FORMAT format)
			{
				switch (format)
				{
				case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
				case DXGI_FORMAT_BC1_UNORM_SRGB:
				case DXGI_FORMAT_BC2_UNORM_SRGB:
				case DXGI_FORMAT_BC3_UNORM_SRGB:
				case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
				case DXGI_FORMAT_B8G8R8X8_UNORM_SRGB:
				case DXGI_FORMAT_BC7_UNORM_SRGB:
					return true;
				default:
					return false;
				}
			}

			DXGI_FORMAT to_unorm_dxgi(const DXGI_FORMAT format)
			{
				switch (format)
				{
				case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM;
				case DXGI_FORMAT_BC1_UNORM_SRGB: return DXGI_FORMAT_BC1_UNORM;
				case DXGI_FORMAT_BC2_UNORM_SRGB: return DXGI_FORMAT_BC2_UNORM;
				case DXGI_FORMAT_BC3_UNORM_SRGB: return DXGI_FORMAT_BC3_UNORM;
				case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: return DXGI_FORMAT_B8G8R8A8_UNORM;
				case DXGI_FORMAT_B8G8R8X8_UNORM_SRGB: return DXGI_FORMAT_B8G8R8X8_UNORM;
				case DXGI_FORMAT_BC7_UNORM_SRGB: return DXGI_FORMAT_BC7_UNORM;
				default: return format;
				}
			}

			std::string dump_compass_material(const std::string& t7_name, const std::string& iw7_map)
			{
				const auto* donor = world_techset_donors::find("2d", 4);
				if (!donor)
				{
					return {};
				}

				const GfxImage* src_img = nullptr;
				const std::string img_candidates[] =
				{
					"i_compass_map_" + t7_name + "_t7",
					"i_compass_map_" + t7_name + "_full",
					"i_compass_map_" + t7_name,
				};
				for (const auto& candidate : img_candidates)
				{
					if (const auto* found = gfximage::find_image(candidate))
					{
						src_img = found;
						break;
					}
				}
				if (!src_img)
				{
					const std::string mat_candidates[] =
					{
						"compass_map_" + t7_name + "_t7",
						"compass_map_" + t7_name + "_full",
						"compass_map_" + t7_name,
					};
					for (const auto& candidate : mat_candidates)
					{
						if (const auto* mat = find_asset<Material>(ASSET_TYPE_MATERIAL, candidate.data());
							mat && mat->textureTable && mat->textureCount > 0 && mat->textureTable[0].image)
						{
							src_img = mat->textureTable[0].image;
							break;
						}
					}
				}
				if (!src_img)
				{
					ZONETOOL_INFO("compass: no BO3 compass image found for %s", t7_name.data());
					return {};
				}

				gfximage::image_pixels pixels;
				if (!gfximage::get_pixels(src_img, pixels) || pixels.data.empty())
				{
					ZONETOOL_WARNING("compass: could not read pixels of BO3 image \"%s\"", src_img->name);
					return {};
				}

				const auto mat_name = "compass_map_" + iw7_map;
				const auto srgb = is_srgb_dxgi(pixels.format);
				zonetool::iw7::GfxImage image{};
				image.imageFormat = to_unorm_dxgi(pixels.format);
				image.flags = (srgb ? 0x2000u : 0u) | 0x300u | (pixels.levels <= 1 ? 0x1u : 0u);
				image.mapType = zonetool::iw7::MAPTYPE_2D;
				image.semantic = zonetool::iw7::TS_COLOR_MAP;
				image.category = zonetool::iw7::IMG_CATEGORY_LOAD_FROM_FILE;
				image.dataLen1 = static_cast<unsigned int>(pixels.data.size());
				image.dataLen2 = image.dataLen1;
				image.width = static_cast<unsigned short>(pixels.width);
				image.height = static_cast<unsigned short>(pixels.height);
				image.depth = 1;
				image.numElements = 1;
				image.levelCount = static_cast<unsigned char>(pixels.levels);
				image.streamed = 0;
				image.pixelData = pixels.data.data();
				image.name = mat_name.data();
				zonetool::iw7::gfx_image::dump(&image);

				ordered_json j;
				j["techniqueSet->name"] = donor->techset;
				j["gameFlags"] = donor->game_flags;
				j["unkFlags"] = 0;
				j["sortKey"] = donor->sort_key;
				j["renderFlags"] = donor->render_flags;
				j["textureAtlasRowCount"] = donor->atlas_rows;
				j["textureAtlasColumnCount"] = donor->atlas_columns;
				j["textureAtlasFrameBlend"] = 0;
				j["textureAtlasAsArray"] = 0;
				j["surfaceTypeBits"] = 0;
				j["stateFlags"] = donor->state_flags;
				j["cameraRegion"] = donor->camera_region;
				j["materialType"] = donor->material_type;
				j["assetFlags"] = 0;

				ordered_json consts = ordered_json::array();
				for (auto i = 0u; i < donor->constant_count; i++)
				{
					const auto& c = donor->constants[i];
					ordered_json entry;
					entry["name"] = c.name;
					entry["nameHash"] = c.hash;
					entry["literal"] = { c.literal[0], c.literal[1], c.literal[2], c.literal[3] };
					consts.push_back(entry);
				}
				j["constantTable"] = consts;

				ordered_json texs = ordered_json::array();
				for (auto i = 0u; i < donor->texture_count; i++)
				{
					const auto& t = donor->textures[i];
					ordered_json entry;
					entry["image"] = i == 0 ? mat_name : std::string(t.stock_image);
					entry["semantic"] = t.semantic;
					entry["samplerState"] = t.sampler_state;
					entry["lastCharacter"] = t.last_character;
					entry["firstCharacter"] = t.first_character;
					entry["typeHash"] = t.type_hash;
					texs.push_back(entry);
				}
				j["textureTable"] = texs;

				const auto str = j.dump(4);
				write_dump_bytes("materials\\" + mat_name + ".json", str.data(), str.size());
				const auto state = "techsets\\state\\"s + donor->techset + "\\" + mat_name;
				write_dump_bytes(state + ".statebits", donor->statebits.data, donor->statebits.size);
				write_dump_bytes(state + ".statebitsmap", donor->statebitsmap.data, donor->statebitsmap.size);
				if (donor->cbi.data)
				{
					const auto cb = "techsets\\constantbuffer\\"s + donor->techset + "\\" + mat_name;
					write_dump_bytes(cb + ".cbi", donor->cbi.data, donor->cbi.size);
					write_dump_bytes(cb + ".cbt", donor->cbt.data, donor->cbt.size);
				}

				ZONETOOL_INFO("compass: wrote material %s from BO3 image %s (%ux%u, %u mips, fmt %d)",
					mat_name.data(), src_img->name, pixels.width, pixels.height, pixels.levels, static_cast<int>(pixels.format));
				return mat_name;
			}

			std::string dump_bo3_clut(const GfxWorld* gfx_world, const std::string& iw7_map)
			{
				if (!gfx_world)
				{
					return {};
				}

				const GfxImage* lut_img = nullptr;
				if (gfx_world->lutMaterial && gfx_world->lutMaterial->textureTable && gfx_world->lutMaterial->textureCount > 0)
				{
					lut_img = gfx_world->lutMaterial->textureTable[0].image;
				}
				if (!lut_img)
				{
					lut_img = gfximage::find_image("img_luts_curve_blend");
				}
				if (!lut_img)
				{
					return {};
				}

				std::uint32_t lut_index = 0;
				if (gfx_world->lutVolumes && gfx_world->lutVolumeCount > 0)
				{
					double best_vol = -1.0;
					std::string vol_list;
					for (auto i = 0u; i < gfx_world->lutVolumeCount; i++)
					{
						const auto& lv = gfx_world->lutVolumes[i];
						const double vol = static_cast<double>(std::max(0.0f, lv.maxs[0] - lv.mins[0]))
							* static_cast<double>(std::max(0.0f, lv.maxs[1] - lv.mins[1]))
							* static_cast<double>(std::max(0.0f, lv.maxs[2] - lv.mins[2]));
						if (!vol_list.empty())
						{
							vol_list += ", ";
						}
						vol_list += std::format("[{}]=idx:{}", i, lv.lutIndex);
						if (vol > best_vol)
						{
							best_vol = vol;
							lut_index = lv.lutIndex;
						}
					}
					ZONETOOL_INFO("lut: %u BO3 lutVolumes (%s), selected lutIndex %u", gfx_world->lutVolumeCount, vol_list.data(), lut_index);
				}

				gfximage::image_pixels pixels;
				if (!gfximage::get_pixels(lut_img, pixels) || pixels.data.empty())
				{
					ZONETOOL_WARNING("lut: could not read pixels of BO3 LUT image \"%s\"", lut_img->name);
					return {};
				}

				const auto width = pixels.width;
				const auto height = pixels.height;
				if (width < 1024 || height < 32)
				{
					ZONETOOL_WARNING("lut: unexpected BO3 LUT image dimensions %ux%u", width, height);
					return {};
				}

				const auto rows = height / 32;
				if (lut_index >= rows)
				{
					ZONETOOL_WARNING("lut: lutIndex %u out of range (%u rows)", lut_index, rows);
					return {};
				}

				auto fetch_rgb8 = [&](const std::uint32_t x, const std::uint32_t y) -> std::array<std::uint8_t, 3>
				{
					const auto idx = static_cast<std::size_t>(y) * width + x;
					if (pixels.format == DXGI_FORMAT_R10G10B10A2_UNORM)
					{
						std::uint32_t v = 0;
						std::memcpy(&v, pixels.data.data() + idx * 4, 4);
						const auto r10 = v & 0x3FFu;
						const auto g10 = (v >> 10) & 0x3FFu;
						const auto b10 = (v >> 20) & 0x3FFu;
						return {
							static_cast<std::uint8_t>((r10 * 255u + 511u) / 1023u),
							static_cast<std::uint8_t>((g10 * 255u + 511u) / 1023u),
							static_cast<std::uint8_t>((b10 * 255u + 511u) / 1023u),
						};
					}
					if (pixels.format == DXGI_FORMAT_R8G8B8A8_UNORM || pixels.format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)
					{
						const auto* p = pixels.data.data() + idx * 4;
						return { p[0], p[1], p[2] };
					}
					return { 0, 0, 0 };
				};

				std::shared_ptr<const material_texture::decoded> decoded_fallback;
				if (pixels.format != DXGI_FORMAT_R10G10B10A2_UNORM
					&& pixels.format != DXGI_FORMAT_R8G8B8A8_UNORM
					&& pixels.format != DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)
				{
					decoded_fallback = material_texture::decode(lut_img);
					if (!decoded_fallback)
					{
						ZONETOOL_WARNING("lut: unsupported BO3 LUT format %d", static_cast<int>(pixels.format));
						return {};
					}
				}

				auto read_atlas = [&](const std::uint32_t x, const std::uint32_t y) -> std::array<std::uint8_t, 3>
				{
					if (!decoded_fallback)
					{
						return fetch_rgb8(x, y);
					}
					if (!decoded_fallback->is_float && !decoded_fallback->levels8.empty())
					{
						const auto* p = &decoded_fallback->levels8[0][(static_cast<std::size_t>(y) * width + x) * 4];
						return { p[0], p[1], p[2] };
					}
					float f[4];
					decoded_fallback->fetch(0, x, y, f);
					return {
						static_cast<std::uint8_t>(std::clamp(std::lround(f[0] * 255.0f), 0l, 255l)),
						static_cast<std::uint8_t>(std::clamp(std::lround(f[1] * 255.0f), 0l, 255l)),
						static_cast<std::uint8_t>(std::clamp(std::lround(f[2] * 255.0f), 0l, 255l)),
					};
				};

				const auto y0 = lut_index * 32;
				const auto c000 = read_atlas(0, y0);
				const auto c_tx = read_atlas(31, y0);
				const auto c_ty = read_atlas(0, y0 + 31);
				const auto c_sl = read_atlas(31 * 32, y0);
				const auto dominant = [](const std::array<std::uint8_t, 3>& c) -> int
				{
					if (c[0] >= c[1] && c[0] >= c[2] && c[0] > 150) return 0;
					if (c[1] >= c[0] && c[1] >= c[2] && c[1] > 150) return 1;
					if (c[2] >= c[0] && c[2] >= c[1] && c[2] > 150) return 2;
					return -1;
				};
				const auto axis_tx = dominant(c_tx);
				const auto axis_ty = dominant(c_ty);
				const auto axis_sl = dominant(c_sl);
				if (axis_tx < 0 || axis_ty < 0 || axis_sl < 0 || axis_tx == axis_ty || axis_tx == axis_sl || axis_ty == axis_sl)
				{
					ZONETOOL_WARNING("lut: BO3 LUT row %u failed axis check ((0,0)=%u/%u/%u, tx=%u/%u/%u, ty=%u/%u/%u, sl=%u/%u/%u)",
						lut_index, c000[0], c000[1], c000[2], c_tx[0], c_tx[1], c_tx[2], c_ty[0], c_ty[1], c_ty[2], c_sl[0], c_sl[1], c_sl[2]);
					return {};
				}

				GfxVCOLORGPU vcolor{};
				auto apply_vcolor = false;
				if (gfx_world)
				{
					vcolor = gfx_world->vcolor[lighting_state()];
					apply_vcolor = vcolor.vLumaM[3] > 0.0f;
					if (!apply_vcolor && gfx_world->sunVolumes && gfx_world->sunVolumeCount > 0)
					{
						vcolor = gfx_world->sunVolumes[main_sun_volume(gfx_world)].vcolorSUN[lighting_state()];
						apply_vcolor = vcolor.vLumaM[3] > 0.0f;
					}
				}
				const auto rec709_decode = [](const float v)
				{
					return v <= 0.081f ? v * (1.0f / 4.5f) : std::pow((v + 0.099f) / 1.099f, 1.0f / 0.45f);
				};
				const auto rec709_encode = [](const float v)
				{
					const auto c = std::clamp(v, 0.0f, 1.0f);
					return c <= 0.018f ? c * 4.5f : (1.099f * std::pow(c, 0.45f) - 0.099f);
				};
				const auto smoothstep_norm = [](const float t)
				{
					const auto s = std::clamp(t, 0.0f, 1.0f);
					return s * s * (3.0f - 2.0f * s);
				};

				std::vector<std::uint8_t> clut(32u * 32u * 32u * 4u, 255u);
				for (auto sl = 0u; sl < 32u; sl++)
				{
					for (auto ty = 0u; ty < 32u; ty++)
					{
						for (auto tx = 0u; tx < 32u; tx++)
						{
							auto rgb = read_atlas(sl * 32u + tx, y0 + ty);
							if (apply_vcolor)
							{
								const float srgb[3] = { rgb[0] / 255.0f, rgb[1] / 255.0f, rgb[2] / 255.0f };
								const float luma = srgb[0] * vcolor.vLumaM[0] + srgb[1] * vcolor.vLumaM[1] + srgb[2] * vcolor.vLumaM[2];
								const float t0 = std::clamp(luma * vcolor.vRangeM[0] + vcolor.vRangeA[0], 0.0f, 1.0f);
								const float t1 = std::clamp(luma * vcolor.vRangeM[2] + vcolor.vRangeA[2], 0.0f, 1.0f)
									* std::clamp(luma * vcolor.vRangeM[3] + vcolor.vRangeA[3], 0.0f, 1.0f);
								const float t2 = std::clamp(luma * vcolor.vRangeM[1] + vcolor.vRangeA[1], 0.0f, 1.0f);
								float w[3] = { smoothstep_norm(t0), smoothstep_norm(t1), smoothstep_norm(t2) };
								const float w_sum = w[0] + w[1] + w[2];
								if (w_sum > 1e-6f)
								{
									w[0] /= w_sum;
									w[1] /= w_sum;
									w[2] /= w_sum;
								}
								const float lin[3] = { rec709_decode(srgb[0]), rec709_decode(srgb[1]), rec709_decode(srgb[2]) };
								const vec4_t* mtx_s[3] = { &vcolor.vMtxSR, &vcolor.vMtxSG, &vcolor.vMtxSB };
								const vec4_t* mtx_m[3] = { &vcolor.vMtxMR, &vcolor.vMtxMG, &vcolor.vMtxMB };
								const vec4_t* mtx_h[3] = { &vcolor.vMtxHR, &vcolor.vMtxHG, &vcolor.vMtxHB };
								const vec4_t* mix[3] = { &vcolor.vMixR, &vcolor.vMixG, &vcolor.vMixB };
								float g[3]{};
								for (auto c = 0; c < 3; c++)
								{
									const auto& ms = *mtx_s[c];
									const auto& mm = *mtx_m[c];
									const auto& mh = *mtx_h[c];
									const float s = lin[0] * ms[0] + lin[1] * ms[1] + lin[2] * ms[2] + ms[3];
									const float m = lin[0] * mm[0] + lin[1] * mm[1] + lin[2] * mm[2] + mm[3];
									const float h = lin[0] * mh[0] + lin[1] * mh[1] + lin[2] * mh[2] + mh[3];
									const float combined = std::clamp(s * w[0] + m * w[1] + h * w[2], 0.0f, 1.0f);
									g[c] = combined > 0.0f ? std::pow(combined, (*mix[c])[3]) : 0.0f;
								}
								for (auto c = 0; c < 3; c++)
								{
									const auto& mx = *mix[c];
									const float mixed = std::clamp(g[0] * mx[0] + g[1] * mx[1] + g[2] * mx[2], 0.0f, 1.0f);
									const float lin2 = lin[c] + vcolor.vLumaM[3] * (mixed - lin[c]);
									rgb[c] = static_cast<std::uint8_t>(std::clamp(std::lround(rec709_encode(lin2) * 255.0f), 0l, 255l));
								}
							}
							std::uint32_t coords[3]{};
							coords[axis_tx] = tx;
							coords[axis_ty] = ty;
							coords[axis_sl] = sl;
							const auto dst = ((coords[2] * 32u + coords[1]) * 32u + coords[0]) * 4u;
							clut[dst + 0] = rgb[0];
							clut[dst + 1] = rgb[1];
							clut[dst + 2] = rgb[2];
							clut[dst + 3] = 255u;
						}
					}
				}

				const auto mid = ((16u * 32u + 16u) * 32u + 16u) * 4u;
				const auto clut_name = iw7_map + "_clut";
				zonetool::iw7::GfxImage image{};
				image.imageFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
				image.flags = 0x10033u; // stock mp_afghan_clut (IMG_DISK_FLAG_MAPTYPE_3D | 0x33)
				image.mapType = zonetool::iw7::MAPTYPE_3D;
				image.semantic = zonetool::iw7::TS_COLOR_MAP;
				image.category = zonetool::iw7::IMG_CATEGORY_LOAD_FROM_FILE;
				image.dataLen1 = static_cast<unsigned int>(clut.size());
				image.dataLen2 = image.dataLen1;
				image.width = 32;
				image.height = 32;
				image.depth = 32;
				image.numElements = 1;
				image.levelCount = 1;
				image.streamed = 0;
				image.pixelData = clut.data();
				image.name = clut_name.data();
				zonetool::iw7::gfx_image::dump(&image);

				ZONETOOL_INFO("lut: wrote 32x32x32 CLUT %s from %s row %u (axes tx=%d ty=%d sl=%d; mid=%u/%u/%u%s)",
					clut_name.data(), lut_img->name, lut_index, axis_tx, axis_ty, axis_sl, clut[mid], clut[mid + 1], clut[mid + 2],
					apply_vcolor ? "; +vcolor" : "");
				return clut_name;
			}

			std::string build_bo3_vision_overrides(const GfxWorld* gfx_world)
			{
				std::string overrides;
				overrides += "tonemapMaxExposure \"-10\"\n";
				overrides += "tonemapCrossover \"2\"\n";
				overrides += "tonemapShoulder \"0.96\"\n";
				overrides += "tonemapToe \"0\"\n";
				overrides += "tonemapExposureAdjust \"0.35\"\n";
				overrides += "r_EVCompGrayReference \"0.26\"\n";
				overrides += "tonemapGrainStrength \"0\"\n";
				overrides += "veilStrength \"0.04\"\n";
				overrides += "r_ssaoStrength \"0.25\"\n";
				overrides += "sunshadowSoftness \"0.5\"\n";

				if (const auto* fog = fog_bank(gfx_world))
				{
					const auto state = lighting_state();
					const auto& bank = *fog;
					const auto lin_to_srgb = [](const float c)
					{
						return std::pow(std::clamp(c, 0.0f, 1.0f), 1.0f / 2.2f);
					};
					if (bank.fogopacity > 0.0f && bank.halfdist > 0.0f)
					{
						const auto fog_intensity = std::clamp(bank.fogintensity * bo3_light_scale, 0.0f, 100.0f);
						const auto fog_density = std::clamp(bank.halfdist, 1.0f, 70000.0f);
						const auto fog_opacity = std::clamp(bank.fogopacity, 0.0f, 1.0f);
						const auto fog_start = std::max(0.0f, bank.basedist);
						const auto sky_size = bank.worldfogskysize > 1000.0f ? bank.worldfogskysize : 65000.0f;
						const auto sky_fog = std::clamp(1.0f - std::exp2(-std::max(sky_size - fog_start, 0.0f) / fog_density), 0.0f, 1.0f);
						overrides += std::format("fogStartDist \"{:.3f}\"\n", fog_start);
						overrides += std::format("fogDensity \"{:.3f}\"\n", fog_density);
						overrides += std::format("fogColor \"{:.4f} {:.4f} {:.4f}\"\n", lin_to_srgb(bank._fogcolor[0]), lin_to_srgb(bank._fogcolor[1]),
							lin_to_srgb(bank._fogcolor[2]));
						overrides += std::format("fogColorIntensity \"{:.4f}\"\n", fog_intensity);
						overrides += std::format("fogMaxOpacity \"{:.4f}\"\n", fog_opacity);
						const auto baked = world_sky::horizon_fog_baked();
						overrides += std::format("fogSkyIntensity \"{:.4f}\"\n", baked ? 0.0f : sky_fog);
						overrides += "fogSkyMinAngle \"0\"\n";
						overrides += "fogSkyMaxAngle \"90\"\n";
						ZONETOOL_INFO("vision: BO3 fog bank[%u] sky size %.1f (raw %.1f), height base %.1f half %.1f, sky half height offset %.1f, "
							"fog on the sky %.3f%s", state, sky_size, bank.worldfogskysize, bank.baseheight, bank.halfheight, bank.skyhalfheightoffset,
							baked ? 0.0f : sky_fog, baked ? " (the sky cube holds the horizon fog)" : "");
						if (bank.sunfogopacity > 0.0f && bank.sunfogintensity > 0.0f)
						{
							const auto sun_fog_intensity = std::clamp(bank.sunfogintensity * bo3_light_scale, 0.0f, 100.0f);
							overrides += std::format("fogSunDensity \"{:.3f}\"\n", fog_density);
							overrides += std::format("fogSunColor \"{:.4f} {:.4f} {:.4f}\"\n", lin_to_srgb(bank._sunfogcolor[0]),
								lin_to_srgb(bank._sunfogcolor[1]), lin_to_srgb(bank._sunfogcolor[2]));
							overrides += std::format("fogSunColorIntensity \"{:.4f}\"\n", sun_fog_intensity);
							overrides += std::format("fogSunBeginFadeAngle \"{:.3f}\"\n", bank.sunfoginner);
							overrides += std::format("fogSunEndFadeAngle \"{:.3f}\"\n", bank.sunfogouter);
						}
						ZONETOOL_INFO("vision: BO3 fog bank[%u] start=%.1f half=%.1f opacity=%.3f intensity=%.4f (raw %.2f) color=(%.3f,%.3f,%.3f)",
							state, bank.basedist, fog_density, fog_opacity, fog_intensity, bank.fogintensity,
							bank._fogcolor[0], bank._fogcolor[1], bank._fogcolor[2]);
					}
					else if (bank.atmosphereextinctionstrength > 0.0f && bank.atmospherefogdensity > 0.0f)
					{
						float sun_luma = 1.0f;
						float sun_dir[3] = { 0.0f, 0.0f, 1.0f };
						if (const auto* cw = comworld::converted(); cw && cw->primaryLightCount > 1 && cw->primaryLights)
						{
							const auto& sun = cw->primaryLights[1];
							sun_luma = std::max(0.05f, 0.2126f * sun.color[0] + 0.7152f * sun.color[1] + 0.0722f * sun.color[2]);
							sun_dir[0] = sun.dir[0];
							sun_dir[1] = sun.dir[1];
							sun_dir[2] = sun.dir[2];
						}
						const auto sky_size = bank.worldfogskysize > 1000.0f ? bank.worldfogskysize : 65000.0f;
						const auto fog_start = std::max(bank.atmospherehazebasedist, 0.0f);
						const auto scale_dist = bank.atmospherehazefadedist > 100.0f ? bank.atmospherehazefadedist : (sky_size * 0.125f);
						const auto fog_density = std::clamp((scale_dist * 1.40f) / std::max(bank.atmospherefogdensity, 0.1f), 2500.0f, 35000.0f);
						const auto fog_opacity = std::clamp(bank.atmosphereextinctionstrength * 0.85f, 0.0f, 0.85f);
						const auto fog_intensity = std::clamp(sun_luma * 0.059683f * std::max(bank.atmosphereinscatterstrength, 1.0f) * 0.65f, 0.05f, 50.0f);
						const auto haze_mix = bank.atmospherehazedensity > 0.0f ? 0.20f : 0.0f;
						float col_srgb[3];
						float sun_srgb[3];
						for (auto c = 0; c < 3; c++)
						{
							const auto lin = bank._atmospherefogcolor[c] * (1.0f - haze_mix) + bank._atmospherehazecolor[c] * haze_mix;
							col_srgb[c] = lin_to_srgb(lin);
							sun_srgb[c] = lin_to_srgb(bank._atmospherehazecolor[c]);
						}
						overrides += std::format("fogStartDist \"{:.3f}\"\n", fog_start);
						overrides += std::format("fogDensity \"{:.3f}\"\n", fog_density);
						overrides += std::format("fogColor \"{:.4f} {:.4f} {:.4f}\"\n", col_srgb[0], col_srgb[1], col_srgb[2]);
						overrides += std::format("fogColorIntensity \"{:.4f}\"\n", fog_intensity);
						overrides += std::format("fogMaxOpacity \"{:.4f}\"\n", fog_opacity);
						if (bank.worldfogskysize > fog_start)
						{
							const auto sky_fog = 1.0f - std::exp2(-(bank.worldfogskysize - fog_start) / fog_density);
							overrides += std::format("fogSkyIntensity \"{:.4f}\"\n", sky_fog);
						}
						if (bank.atmospherehazedensity > 0.0f)
						{
							const auto sun_fog_intensity = std::clamp(fog_intensity * 1.5f, 0.05f, 50.0f);
							const auto sun_fog_density = std::clamp(fog_density * 1.25f, 2500.0f, 40000.0f);
							overrides += std::format("fogSunDensity \"{:.3f}\"\n", sun_fog_density);
							overrides += std::format("fogSunColor \"{:.4f} {:.4f} {:.4f}\"\n", sun_srgb[0], sun_srgb[1], sun_srgb[2]);
							overrides += std::format("fogSunColorIntensity \"{:.4f}\"\n", sun_fog_intensity);
							overrides += "fogSunBeginFadeAngle \"0\"\n";
							overrides += "fogSunEndFadeAngle \"45\"\n";
							overrides += std::format("fogSunDir \"{:.5f} {:.5f} {:.5f}\"\n", sun_dir[0], sun_dir[1], sun_dir[2]);
						}
						ZONETOOL_INFO("vision: BO3 atmospheric fog bank[%u] start=%.1f density=%.1f maxOpacity=%.3f intensity=%.4f color=(%.3f,%.3f,%.3f)",
							state, fog_start, fog_density, fog_opacity, fog_intensity, col_srgb[0], col_srgb[1], col_srgb[2]);
					}
				}
				return overrides;
			}

			std::vector<std::string> dump_mp_level(const std::string& map, const std::string& bsp, const std::string& compass_material,
				const std::vector<std::string>& fxanim_anims)
			{
				zonetool::iw7::level_builder::dump_net_const_strings(fxanim_anims);

				std::string ents_text;
				auto ents_path = bsp + ".ents";
				std::ranges::replace(ents_path, '/', '\\');
				std::set<std::string> models;
				if (utils::io::read_file(filesystem::get_dump_path() + ents_path, &ents_text))
				{
					for (const auto& e : map_entities::parse(ents_text))
					{
						const auto* model = e.get("model");
						if (e.is("classname", "script_model") && model && !model->empty() && (*model)[0] != '*' && (*model)[0] != '?')
						{
							models.insert(*model);
						}
					}
				}
				std::vector<const char*> model_names;
				for (const auto& model : models)
				{
					model_names.push_back(model.data());
				}
				zonetool::iw7::NetConstStrings ncs_mdl{};
				ncs_mdl.name = "ncs_mdl_level";
				ncs_mdl.stringType = zonetool::iw7::NETCONSTSTRINGTYPE_XMODEL;
				ncs_mdl.sourceType = zonetool::iw7::NETCONSTSTRINGSOURCE_MAP;
				ncs_mdl.entryCount = static_cast<unsigned int>(model_names.size());
				ncs_mdl.stringList = model_names.data();
				zonetool::iw7::net_const_strings::dump(&ncs_mdl);

				const auto art_script = std::format("scripts/mp/maps/{}/gen/{}_art", map, map);
				zonetool::iw7::level_builder::dump_script(art_script, "main()\n{\n}\n");

				const auto script = std::format("scripts/mp/maps/{}/{}", map, map);
				std::string map_gsc;
				map_gsc += "main()\n{\n";
				for (const auto& anim : fxanim_anims)
				{
					map_gsc += std::format("    precachempanim( \"{}\" );\n", anim);
				}
				map_gsc += std::format("    scripts\\mp\\maps\\{}\\gen\\{}_art::main();\n", map, map);
				map_gsc += "    scripts\\mp\\load::main();\n";
				map_gsc += "    level.outofboundstriggers = getentarray( \"OutOfBounds\", \"targetname\" );\n";
				if (!compass_material.empty())
				{
					map_gsc += std::format("    scripts\\mp\\compass::setupminimap( \"{}\" );\n", compass_material);
				}
				map_gsc += "    game[\"attackers\"] = \"allies\";\n";
				map_gsc += "    game[\"defenders\"] = \"axis\";\n";
				map_gsc += "    game[\"allies_outfit\"] = \"urban\";\n";
				map_gsc += "    game[\"axis_outfit\"] = \"woodland\";\n";
				if (!fxanim_anims.empty())
				{
					map_gsc += "    foreach ( ent in getentarray( \"t7_fxanim\", \"targetname\" ) )\n";
					map_gsc += "    {\n";
					map_gsc += "        if ( isdefined( ent.script_noteworthy ) )\n";
					map_gsc += "            ent scriptmodelplayanim( ent.script_noteworthy );\n";
					map_gsc += "    }\n";
				}
				map_gsc += "}\n";
				zonetool::iw7::level_builder::dump_script(script, map_gsc);

				std::vector<std::string> rows;
				for (const auto& entry : std::filesystem::directory_iterator(filesystem::get_dump_path() + "netconststrings"))
				{
					if (entry.path().extension() == ".json")
					{
						rows.emplace_back("netconststrings," + entry.path().stem().string());
					}
				}
				std::ranges::sort(rows);
				rows.emplace_back("scriptfile," + art_script);
				rows.emplace_back("scriptfile," + script);
				ZONETOOL_INFO("level: %s + %s with %zu script models in ncs_mdl_level%s", script.data(), art_script.data(), models.size(),
					compass_material.empty() ? "" : (" (compass: " + compass_material + ")").data());
				return rows;
			}
		}

		bool zombies_map(const std::string& t7_bsp_name)
		{
			return t7_map_name(t7_bsp_name).starts_with("zm_");
		}

		std::string map_name(const std::string& t7_bsp_name)
		{
			if (const auto* name = option("iw7_map_name"); name && *name) // IW7 loads the CP level scripts only when the map name starts with cp_ (0x140CDB930)
			{
				return name;
			}
			const auto name = t7_map_name(t7_bsp_name);
			return zombies_map(t7_bsp_name) ? "cp_" + name.substr(3) : name;
		}

		std::string bsp_name(const std::string& t7_bsp_name)
		{
			const auto name = map_name(t7_bsp_name);

			std::string folder;
			if (name.starts_with("cp_"))
			{
				folder = "cp/";
			}
			else if (name.starts_with("mp_"))
			{
				folder = "mp/";
			}

			return "maps/" + folder + name + ".d3dbsp";
		}

		bool remember(const XAssetType type, void* header)
		{
			if (!header)
			{
				return false;
			}

			switch (type)
			{
			case ASSET_TYPE_CLIPMAP:
				pending_clipmap.set(header);
				return true;
			case ASSET_TYPE_COMWORLD:
				pending_comworld.set(header);
				return true;
			case ASSET_TYPE_GAMEWORLD:
				pending_gameworld.set(header);
				return true;
			case ASSET_TYPE_MAP_ENTS:
				pending_mapents.set(header);
				return true;
			case ASSET_TYPE_GFXWORLD:
				pending_gfxworld.set(header);
				return true;
			case ASSET_TYPE_NAVMESH:
				pending_navmesh.set(header);
				return true;
			case ASSET_TYPE_XMODEL:
				if (const auto* model = static_cast<XModel*>(header); model->name)
				{
					pending_model_names.emplace_back(model->name);
					return true;
				}
				return false;
			default:
				return false;
			}
		}

		void convert_pending_fx()
		{
			utils::memory::allocator model_memory;
			std::vector<std::pair<const XModel*, std::vector<XModel*>>> split;
			auto* gfx_world = pending_gfxworld.get();
			std::vector<map_entities::entity> ents;
			if (const auto* map_ents = pending_mapents.get(); map_ents && map_ents->entityString)
			{
				ents = map_entities::parse(std::string(map_ents->entityString, strnlen(map_ents->entityString, map_ents->numEntityChars)));
			}

			if (gfx_world)
			{
				auto* render_world = split_static_models(gfx_world, model_memory, split);
				world_material::bake::load_flipbook_cache(true);
				const auto base = map_name(gfx_world->name);
				const auto rows = map_effects::convert(ents, base, render_world);
				ZONETOOL_INFO("convert_only fx: %zu effect rows converted", rows.size());
			}

			pending_model_names.clear();
			pending_clipmap.clear();
			pending_comworld.clear();
			pending_gameworld.clear();
			pending_mapents.clear();
			pending_gfxworld.clear();
			pending_navmesh.clear();
			xmodel::clear();
		}

		void convert_pending()
		{
			utils::memory::allocator model_memory;
			std::vector<std::pair<const XModel*, std::vector<XModel*>>> split;
			std::unordered_set<const XModel*> generated;
			std::unordered_set<const XModel*> split_collision;
			auto* gfx_world = pending_gfxworld.get();

			std::vector<std::string> model_rows;
			std::vector<std::string> map_rows;
			std::vector<std::string> effect_rows;

			std::vector<map_entities::entity> ents;
			if (const auto* map_ents = pending_mapents.get(); map_ents && map_ents->entityString)
			{
				ents = map_entities::parse(std::string(map_ents->entityString, strnlen(map_ents->entityString, map_ents->numEntityChars)));
			}

			if (auto* com_world = pending_comworld.get())
			{
				comworld::dump(com_world, gfx_world);
				map_rows.emplace_back("com_map," + bsp_name(com_world->name));
			}

			if (gfx_world)
			{
				if (!ents.empty())
				{
					if (const auto* hole = ents[0].get("umbraSmallestHole"))
					{
						gfxworld::set_umbra_smallest_hole(std::strtof(hole->data(), nullptr));
					}
				}
				auto* render_world = split_static_models(gfx_world, model_memory, split);
				gfxworld::dump(render_world);
				world_material::dump_all(render_world);

				auto placed = placed_models(render_world, pending_mapents.get());
				for (const auto* model : map_effects::models(ents))
				{
					if (std::ranges::find(placed, model) == placed.end())
					{
						placed.push_back(model);
					}
				}
				auto with_zone = placed;
				for (const auto* model : zone_models())
				{
					if (std::ranges::find(with_zone, model) == with_zone.end())
					{
						with_zone.push_back(model);
					}
				}
				std::vector<const Material*> model_materials;
				std::unordered_set<const Material*> seen;
				for (const auto* model : with_zone)
				{
					for (const auto* material : xmodel::materials(model))
					{
						if (seen.insert(material).second)
						{
							model_materials.push_back(material);
						}
					}
				}
				world_material::dump_models(model_materials, used_vertex_data(with_zone));

				static_model_clusters::dump_all();

				std::unordered_set<const XModel*> by_entity;
				for (const auto* model : placed_models(nullptr, pending_mapents.get()))
				{
					by_entity.insert(model);
				}
				for (const auto* model : map_effects::models(ents))
				{
					by_entity.insert(model);
				}
				for (const auto& [original, parts] : split)
				{
					generated.insert(parts.begin(), parts.end());
					split_collision.insert(original);
					placed.push_back(original);
				}
				const auto needed = [&](const XModel* model)
				{
					return by_entity.contains(model) || split_collision.contains(model) || !static_model_clusters::only_clustered(model);
				};

				const auto name = bsp_name(gfx_world->name);
				zonetool::iw7::FxWorld fx_world{};
				fx_world.name = name.data();
				zonetool::iw7::fx_world::dump(&fx_world);

				zonetool::iw7::G_GlassData glass_data{};
				zonetool::iw7::GlassWorld glass_world{};
				glass_world.name = name.data();
				glass_world.g_glassData = &glass_data;
				zonetool::iw7::glass_world::dump(&glass_world);

				auto added = 0u; // IW7 drops the whole map when a static model's XModel is missing (0x140574CF0)
				for (const auto* model : placed)
				{
					if (xmodel::dumped(model->name) || !needed(model))
					{
						continue;
					}
					if (!generated.contains(model) && !find_asset<XModel>(ASSET_TYPE_XMODEL, model->name))
					{
						ZONETOOL_WARNING("placed model \"%s\" belongs to a zone that was not loaded (placeholder)", model->name);
					}
					xmodel::dump(const_cast<XModel*>(model));
					added++;
				}
				ZONETOOL_INFO("xmodels: %u of the %zu placed models written with the map", added, placed.size());

				auto only_merged = 0u;
				for (const auto* model : placed)
				{
					if (!needed(model))
					{
						only_merged++;
						continue;
					}
					model_rows.emplace_back("xmodel," + xmodel::iw7_name(model->name));
				}
				for (const auto& merged : static_model_clusters::model_names())
				{
					model_rows.emplace_back("xmodel," + merged);
				}
				std::sort(model_rows.begin(), model_rows.end());
				ZONETOOL_INFO("xmodels: %u models placed only inside merged static models get no row", only_merged);

				const auto base = map_name(gfx_world->name);
				const auto clut_name = dump_bo3_clut(gfx_world, base);
				const auto vision_name = "vision/" + base + ".vision";
				zonetool::iw7::level_builder::dump_vision(vision_name, build_bo3_vision_overrides(gfx_world));
				if (!clut_name.empty())
				{
					std::string vision_text;
					const auto vision_path = filesystem::get_dump_path() + "vision\\" + base + ".vision";
					if (utils::io::read_file(vision_path, &vision_text))
					{
						vision_text += "clut0Image \"" + clut_name + "\"\r\n";
						utils::io::write_file(vision_path, vision_text);
					}
					map_rows.emplace_back("image," + clut_name);
				}
				map_rows.emplace_back("rawfile," + vision_name);
				map_rows.emplace_back("fx_map," + name);
				map_rows.emplace_back("gfx_map," + name);
				map_rows.emplace_back("glass_map," + name);
				map_rows.emplace_back("gfx_map_trzone," + base);
				map_rows.emplace_back("gfxlightmap,*lightmap0");

				effect_rows = map_effects::convert(ents, base, gfx_world);
			}

			if (auto* nav_mesh = pending_navmesh.get(); nav_mesh && gfx_world)
			{
				const auto name = bsp_name(gfx_world->name);
				try
				{
					const auto* map_ents = pending_mapents.get();
					const auto entities = map_ents && map_ents->entityString
						? std::string(map_ents->entityString, strnlen(map_ents->entityString, map_ents->numEntityChars)) : std::string{};
					auto nodes = navmesh::convert(nav_mesh, name, entities);
					map_rows.emplace_back("navmesh," + name);
					if (!nodes.empty())
					{
						map_rows.emplace_back("aipaths," + name);
					}
					map_entities::set_path_nodes(std::move(nodes));
				}
				catch (const std::exception& e)
				{
					ZONETOOL_ERROR("navmesh \"%s\": not converted: %s", nav_mesh->name, e.what());
				}
			}

			if (auto* clip_map = pending_clipmap.get())
			{
				clipmap::dump(clip_map, split_collision);
				map_rows.emplace_back("map_ents," + bsp_name(clip_map->name));
				map_rows.emplace_back("col_map," + bsp_name(clip_map->name));
			}

			if (gfx_world && !zombies_map(gfx_world->name))
			{
				std::vector<std::string> fxanim_anims;
				std::set<XAnimParts*> anims_seen;
				for (const auto& e : ents)
				{
					if (!e.is("classname", "scriptbundle_scene") || !e.is("auto-run", "play"))
					{
						continue;
					}
					const auto* bundle = e.get("scriptbundlename");
					if (!bundle)
					{
						continue;
					}
					if (const auto spawn = resolve_scriptbundle_scene(*bundle); spawn.model && spawn.anim && anims_seen.insert(spawn.anim).second)
					{
						xanim::dump(spawn.anim, true);
						fxanim_anims.emplace_back(spawn.anim->name);
						map_rows.emplace_back("xanim," + std::string(spawn.anim->name));
					}
				}
				std::ranges::sort(fxanim_anims);

				const auto iw7_map = map_name(gfx_world->name);
				const auto compass_mat = dump_compass_material(t7_map_name(gfx_world->name), iw7_map);
				if (!compass_mat.empty())
				{
					map_rows.emplace_back("material," + compass_mat);
				}
				const auto level_rows = dump_mp_level(iw7_map, bsp_name(gfx_world->name), compass_mat, fxanim_anims);
				map_rows.insert(map_rows.end(), level_rows.begin(), level_rows.end());
			}

			if (gfx_world && !map_rows.empty())
			{
				const auto base = map_name(gfx_world->name);
				filesystem::file file("zone_source\\" + base + ".csv");
				file.open("wb");
				if (!file.get_fp())
				{
					ZONETOOL_FATAL("could not write zone_source\\%s.csv", base.data());
				}
				std::fprintf(file.get_fp(), "// %s: the IW7 assets converted from BO3 %s (x64-zt T7 -> IW7)\n", base.data(), gfx_world->name);
				std::fprintf(file.get_fp(), "// every XModel the map places (static models and entity models)\n");
				for (const auto& row : model_rows)
				{
					std::fprintf(file.get_fp(), "%s\n", row.data());
				}
				std::fprintf(file.get_fp(), "// the map assets, loaded by the BSP name\n");
				for (const auto& row : map_rows)
				{
					std::fprintf(file.get_fp(), "%s\n", row.data());
				}
				std::fprintf(file.get_fp(), "// the placed effects (their children, materials and models load with them) and the createfx scripts\n");
				for (const auto& row : effect_rows)
				{
					std::fprintf(file.get_fp(), "%s\n", row.data());
				}
				file.close();
				ZONETOOL_INFO("zone rows: zone_source\\%s.csv (%zu models, %zu map assets, %zu effect rows)", base.data(), model_rows.size(),
					map_rows.size(), effect_rows.size());
			}

			for (auto* model : zone_models())
			{
				if (!xmodel::dumped(model->name))
				{
					xmodel::dump(model);
				}
			}
			pending_model_names.clear();

			pending_clipmap.clear();
			pending_comworld.clear();
			pending_gameworld.clear();
			pending_mapents.clear();
			pending_gfxworld.clear();
			pending_navmesh.clear();

			xmodel_mesh::dump_remaining();
			xmodel::clear();
			static_model_clusters::clear();
		}

		namespace
		{
			bool is_resident_techset_zone(const std::string& zone)
			{
				return zone == "techsets_common" || zone == "techsets_common_mp" || zone == "techsets_common_core_mp"
					|| zone == "techsets_global_core_mp";
			}

			std::unordered_map<std::string, std::string> load_techset_zones()
			{
				std::vector<std::filesystem::path> zones;
				for (const auto& entry : std::filesystem::directory_iterator(iw7_folder() / "zone"))
				{
					if (entry.path().extension() == ".ff" && entry.path().stem().string().starts_with("techsets_"))
					{
						zones.emplace_back(entry.path());
					}
				}
				std::ranges::sort(zones);

				auto signature = "iw7 techset zones 1\n"s;
				for (const auto& zone : zones)
				{
					signature += std::format("zone {} {}\n", zone.stem().string(), std::filesystem::file_size(zone));
				}

				std::unordered_map<std::string, std::string> catalog;
				const auto add = [&](const std::string& techset, const std::string& zone)
				{
					const auto [entry, inserted] = catalog.try_emplace(techset, zone);
					if (!inserted && is_resident_techset_zone(zone))
					{
						entry->second = zone;
					}
				};

				const auto cache_path = filesystem::get_cache_path("iw7_techset_zones.txt");
				std::string data;
				if (utils::io::read_file(cache_path, &data) && data.starts_with(signature))
				{
					for (const auto& line : utils::string::split(data.substr(signature.size()), '\n'))
					{
						const auto fields = utils::string::split(line, '\t');
						if (fields.size() == 2)
						{
							add(fields[1], fields[0]);
						}
					}
					return catalog;
				}

				ZONETOOL_INFO("Reading the IW7 techset zones (%zu)...", zones.size());
				for (const auto& path : zones)
				{
					const auto database = db_create();
					db_scope _(*database);
					const auto zone = zonetool::iw7::load_zone(path);
					for (const auto& asset : zone->assets)
					{
						if (!asset.referenced && asset.type == zonetool::iw7::ASSET_TYPE_TECHNIQUE_SET)
						{
							add(static_cast<const zonetool::iw7::MaterialTechniqueSet*>(asset.header)->name, path.stem().string());
						}
					}
				}

				data = signature;
				for (const auto& [techset, zone] : catalog)
				{
					data += std::format("{}\t{}\n", zone, techset);
				}
				utils::io::write_file(cache_path, data);
				return catalog;
			}

			std::set<std::string> used_techsets()
			{
				std::set<std::string> techsets;
				world_material::bake::collect_written_techsets(techsets);
				const auto folder = std::filesystem::path(filesystem::get_dump_path()) / "materials";
				if (!std::filesystem::is_directory(folder))
				{
					return techsets;
				}
				std::set<std::string> known_names;
				world_material::bake::collect_written_material_names(known_names);
				for (const auto& entry : std::filesystem::recursive_directory_iterator(folder))
				{
					if (entry.is_regular_file() && entry.path().extension() == ".json")
					{
						auto rel = entry.path().lexically_relative(folder);
						rel.replace_extension("");
						if (known_names.contains(rel.generic_string()))
						{
							continue;
						}
						std::string data;
						utils::io::read_file(entry.path().string(), &data);
						const auto material = json::parse(data, nullptr, false);
						if (material.is_object() && material.contains("techniqueSet->name"))
						{
							techsets.insert(material["techniqueSet->name"].get<std::string>());
						}
					}
				}
				return techsets;
			}
		}

		scene_spawn resolve_scriptbundle_scene(const std::string& name)
		{
			scene_spawn out{};
			const auto* bundle = find_asset<ScriptBundle>(ASSET_TYPE_SCRIPTBUNDLE, name.data());
			if (!bundle)
			{
				return out;
			}
			const auto scan_kvps = [&](const ScriptBundleKVP* kvps, const std::uint32_t count)
			{
				for (auto i = 0u; kvps && i < count; i++)
				{
					const auto* key = SL_ConvertToString(kvps[i].key);
					if (!key)
					{
						continue;
					}
					if (std::strcmp(key, "model") == 0 && !out.model)
					{
						if (kvps[i].type == SCRIPTBUNDLE_VALUE_XMODEL && kvps[i].asset.model)
						{
							out.model = kvps[i].asset.model;
						}
						else if (const auto* val = SL_ConvertToString(kvps[i].value))
						{
							out.model = find_asset<XModel>(ASSET_TYPE_XMODEL, val);
						}
					}
					else if (std::strcmp(key, "mainanim") == 0 && !out.anim)
					{
						if ((kvps[i].type == SCRIPTBUNDLE_VALUE_XANIM || kvps[i].type == SCRIPTBUNDLE_VALUE_XANIM_2) && kvps[i].asset.anim)
						{
							out.anim = kvps[i].asset.anim;
						}
						else if (const auto* val = SL_ConvertToString(kvps[i].value))
						{
							out.anim = find_asset<XAnimParts>(ASSET_TYPE_XANIMPARTS, val);
						}
					}
				}
			};
			scan_kvps(bundle->kvps, bundle->kvpCount);
			for (auto o = 0u; bundle->objects && o < bundle->objectCount; o++)
			{
				scan_kvps(bundle->objects[o].kvps, bundle->objects[o].kvpCount);
			}
			return out;
		}

		std::vector<std::string> supercar_companions(const std::string& model_name)
		{
			constexpr std::string_view prefix = "veh_t7_tu1_civ_supercar_";
			if (!model_name.starts_with(prefix) || model_name.find("_hover_parts") != std::string::npos
				|| model_name.find("_wheel_caps_") != std::string::npos)
			{
				return {};
			}
			std::vector<std::string> out = { "veh_t7_tu1_civ_supercar_hover_parts" };
			for (const char* color : { "red", "silver", "blue" })
			{
				if (model_name.ends_with(std::string("_") + color))
				{
					out.emplace_back(std::string("veh_t7_tu1_civ_supercar_wheel_caps_") + color);
					break;
				}
			}
			return out;
		}

		void add_stock_techset_rows(const std::string& zone_name)
		{
			const auto csv_path = filesystem::get_dump_path() + "zone_source\\" + zone_name + ".csv";
			std::string csv;
			if (!utils::io::read_file(csv_path, &csv) || !std::filesystem::is_directory(iw7_folder() / "zone"))
			{
				return;
			}

			const auto catalog = load_techset_zones();
			std::set<std::string> zones;
			std::vector<std::string> techsets;
			for (const auto& techset : used_techsets())
			{
				const auto zone = catalog.find(techset);
				if (zone == catalog.end())
				{
					ZONETOOL_WARNING("IW7 techset \"%s\" is in no IW7 techsets zone", techset.data());
					continue;
				}
				if (!is_resident_techset_zone(zone->second))
				{
					zones.insert(zone->second);
					techsets.emplace_back(techset);
				}
			}

			auto rows = "// the stock IW7 techsets that the game does not load for this map\n"s;
			for (const auto& zone : zones)
			{
				rows += "require," + zone + "\n";
			}
			for (const auto& techset : techsets)
			{
				rows += "techset," + techset + "\n";
			}
			utils::io::write_file(csv_path, rows + csv);
			ZONETOOL_INFO("zone rows: %zu stock IW7 techsets from %zu techsets zones", techsets.size(), zones.size());
		}
	}
}
