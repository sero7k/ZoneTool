#include <std_include.hpp>
#include "../include.hpp"
#include "../probe.hpp"
#include "world_material.hpp"
#include "world_material_bake.hpp"
#include "material.hpp"
#include "xmodel.hpp"
#include "exposure_zones.hpp"
#include "water_layers.hpp"
#include "../parallel.hpp"
#include "../map_common.hpp"

#include <t7/surface_shader.hpp>
#include <utils/flags.hpp>
#include <utils/string.hpp>

#include <thread>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace world_material
		{
			bool keeps_source_vertices(const Material* material)
			{
				static const auto enabled = utils::flags::has_flag("h1_shaders");
				return enabled && surface_shader::find(material).has_value();
			}

			namespace
			{
				constexpr unsigned char t7_bucket_lit_opaque = 4;
				constexpr unsigned char t7_bucket_lit_trans = 5;
				constexpr unsigned char t7_bucket_lit_post_resolve = 7;
				constexpr unsigned char t7_bucket_emissive_fx = 8;
				constexpr unsigned char t7_bucket_not_drawn = 17;

				constexpr unsigned int t7_techset_deferred = 2;
				constexpr unsigned int t7_techset_decal = 8;
				constexpr unsigned int t7_techset_occluder = 0x20000;
				constexpr unsigned int t7_techset_reveal = 0x1000000;

				constexpr unsigned int t7_game_flag_casts_shadow = 0x40;

				constexpr unsigned char iw7_region_lit_opaque = 0;
				constexpr unsigned char iw7_region_lit_sss = 1;
				constexpr unsigned char iw7_region_lit_decal = 2;
				constexpr unsigned char iw7_region_lit_trans = 3;
				constexpr unsigned char iw7_region_emissive = 4;
				constexpr unsigned char iw7_region_shadow_only = 11;

				constexpr unsigned char iw7_sort_opaque = 2;
				constexpr unsigned char iw7_sort_forward_opaque = 3;
				constexpr unsigned char iw7_sort_trans_behind_glass = 25;
				constexpr unsigned char iw7_sort_trans = 26;
				constexpr unsigned char iw7_sort_emissive_fx = 30;
				constexpr unsigned char iw7_sort_foam = 38;

				constexpr unsigned char iw7_decal_keys[] = { 7, 8, 9, 10, 11, 12, 13, 15, 16, 17 };

				std::unordered_map<const Material*, info> infos;
				std::unordered_map<const Material*, info> model_infos;
				std::unordered_map<const Material*, uv_bounds> world_usage;
				std::unordered_map<const Material*, uv_bounds> world_uvs;
				std::vector<const Material*> world_atlas_order;
				std::map<unsigned char, unsigned char> decal_key_for_layer;

				bool global_invisible(const Material* material) // global_invisible copies keep a lit techset that would draw the placeholder texture
				{
					if (!material || !material->name)
					{
						return false;
					}
					const std::string name = material->name;
					const auto slash = name.find_last_of("/\\");
					return name.compare(slash == std::string::npos ? 0 : slash + 1, 16, "global_invisible") == 0;
				}

				unsigned int techset_flags(const Material* material)
				{
					return material->techniqueSet ? material->techniqueSet->renderFlags : 0;
				}

				unsigned char model_decal_key(const unsigned char layer)
				{
					if (decal_key_for_layer.empty())
					{
						return iw7_decal_keys[0];
					}
					const auto exact = decal_key_for_layer.find(layer);
					if (exact != decal_key_for_layer.end())
					{
						return exact->second;
					}
					auto best = decal_key_for_layer.begin();
					for (auto it = decal_key_for_layer.begin(); it != decal_key_for_layer.end(); ++it)
					{
						if (std::abs(it->first - layer) < std::abs(best->first - layer))
						{
							best = it;
						}
					}
					return best->second;
				}

				void assign_decal_keys(const std::map<unsigned char, unsigned int>& surfaces_per_layer)
				{
					decal_key_for_layer.clear();

					std::vector<std::pair<std::vector<unsigned char>, unsigned int>> groups;
					for (auto it = surfaces_per_layer.rbegin(); it != surfaces_per_layer.rend(); ++it)
					{
						groups.push_back({ { it->first }, it->second });
					}

					constexpr auto key_count = std::size(iw7_decal_keys);
					while (groups.size() > key_count)
					{
						auto best = 0u;
						for (auto i = 1u; i + 1 < groups.size(); i++)
						{
							if (groups[i].second + groups[i + 1].second < groups[best].second + groups[best + 1].second)
							{
								best = i;
							}
						}

						auto& into = groups[best];
						auto& from = groups[best + 1];
						into.first.insert(into.first.end(), from.first.begin(), from.first.end());
						into.second += from.second;
						groups.erase(groups.begin() + best + 1);
					}

					for (auto g = 0u; g < groups.size(); g++)
					{
						for (const auto layer : groups[g].first)
						{
							decal_key_for_layer[layer] = iw7_decal_keys[g];
						}
					}

					std::string summary;
					for (const auto& [layer, key] : decal_key_for_layer)
					{
						summary += utils::string::va(" %u->%u", layer, key);
					}
					ZONETOOL_INFO("world materials: BO3 decal layer -> IW7 sort key%s", summary.data());
				}

				void keep_source_vertices(const Material* material, info& result)
				{
					if (!keeps_source_vertices(material))
					{
						return;
					}

					result.uv_period[0] = result.uv_period[1] = 1;
					result.uv_origin[0] = result.uv_origin[1] = 0.0f;
					result.uv_span[0] = result.uv_span[1] = 1.0f;
					result.uv_clamp.reset();
					result.vertex_alpha = false;
					result.vertex_alpha_map.reset();
				}

				info classify(const Material* material)
				{
					info result{};
					result.name = material->name;
					if (const auto found = world_usage.find(material); found != world_usage.end())
					{
						result.used_uv = found->second;
					}
					if (const auto found = world_uvs.find(material); found != world_uvs.end())
					{
						result.world_uv = found->second;
					}
					result.casts_shadow = (material->info.gameFlags & t7_game_flag_casts_shadow) != 0 && !bake::shadow_discarded(material);

					const auto bucket = static_cast<unsigned char>(material->cameraRegion);
					const auto flags = techset_flags(material);

					if (bucket == t7_bucket_not_drawn || global_invisible(material))
					{
						result.cls = surface_class::shadow_only;
						result.sort_key = iw7_sort_opaque;
						result.camera_region = iw7_region_shadow_only;
						result.lightmapped = false;
					}
					else if ((flags & t7_techset_deferred) && (flags & t7_techset_decal))
					{
						result.cls = surface_class::decal;
						result.camera_region = iw7_region_lit_decal;
						const auto key = decal_key_for_layer.find(material->info.layerSortDecal);
						if (key == decal_key_for_layer.end())
						{
							ZONETOOL_FATAL("world material \"%s\": decal layer %u was not seen by world_material::prepare",
								material->name, material->info.layerSortDecal);
						}
						result.sort_key = key->second;
					}
					else if ((flags & t7_techset_deferred) || bucket == t7_bucket_lit_opaque)
					{
						result.cls = surface_class::opaque;
						result.sort_key = (flags & t7_techset_deferred) ? iw7_sort_opaque : iw7_sort_forward_opaque;
						result.camera_region = iw7_region_lit_opaque;
					}
					else if (bucket == t7_bucket_lit_trans || bucket == t7_bucket_lit_post_resolve)
					{
						result.cls = surface_class::trans;
						result.sort_key = iw7_sort_trans;
						result.camera_region = iw7_region_lit_trans;
					}
					else if (bucket == t7_bucket_emissive_fx)
					{
						result.cls = surface_class::trans;
						result.sort_key = iw7_sort_emissive_fx;
						result.camera_region = iw7_region_lit_trans;
					}
					else
					{
						ZONETOOL_FATAL("world material \"%s\": unhandled BO3 draw bucket %u (techset flags 0x%X)",
							material->name, bucket, flags);
					}

					const auto bo3 = bake::bo3_template(material);
					if (bo3.starts_with("lit_water_sim_flow") || bo3.starts_with("water_shore_flow") || bo3.starts_with("lit_transparent_water_flow"))
					{
						result.cls = surface_class::trans;
						result.sort_key = iw7_sort_trans;
						result.camera_region = iw7_region_lit_trans;
					}
					const auto layer = water_layers::layer_of(material);
					if (layer == water_layers::layer::hidden)
					{
						result.cls = surface_class::shadow_only;
						result.sort_key = iw7_sort_opaque;
						result.camera_region = iw7_region_shadow_only;
						result.lightmapped = false;
						result.casts_shadow = false;
					}
					else if (layer == water_layers::layer::water)
					{
						result.sort_key = iw7_decal_keys[std::size(iw7_decal_keys) - 1];
						result.camera_region = iw7_region_lit_decal;
					}
					else if (layer == water_layers::layer::foam)
					{
						result.sort_key = iw7_sort_foam;
						result.camera_region = iw7_region_emissive;
					}

					const auto& plan = bake::get_plan(material, result);
					result.uv_period[0] = plan.uv_period[0];
					result.uv_period[1] = plan.uv_period[1];
					result.uv_origin[0] = plan.uv_origin[0];
					result.uv_origin[1] = plan.uv_origin[1];
					result.uv_span[0] = plan.uv_span[0];
					result.uv_span[1] = plan.uv_span[1];
					if (plan.supported && !plan.eye)
					{
						result.uv_clamp = { plan.uv_clamp[0], plan.uv_clamp[1] };
					}
					result.alpha_test = plan.alpha_test;
					result.vertex_alpha = plan.supported && plan.multiply;
					if (plan.supported)
					{
						result.vertex_alpha_map = plan.vertex_alpha_map;
					}
					if (plan.supported && plan.reveal_decal)
					{
						result.camera_region = iw7_region_lit_decal;
						result.sort_key = iw7_decal_keys[std::size(iw7_decal_keys) - 1];
					}
					else if (plan.supported && plan.forward_emissive && plan.alpha_test)
					{
						result.camera_region = iw7_region_lit_trans;
						result.sort_key = iw7_sort_trans;
					}

					keep_source_vertices(material, result);
					return result;
				}

				info classify_model(const Material* material, const surface_usage* used = nullptr)
				{
					info result{};
					result.model = true;
					result.name = converter::iw7::material::get_converted_name(const_cast<Material*>(material));
					result.casts_shadow = (material->info.gameFlags & t7_game_flag_casts_shadow) != 0 && !bake::shadow_discarded(material);
					result.lightmapped = false;
					if (used)
					{
						result.used_uv = used->uv;
						if (!used->colour.empty())
						{
							result.used_colour = used->colour;
						}
					}

					if (!readable(material->techniqueSet, sizeof(MaterialTechniqueSet)))
					{
						result.techset_loaded = false;
						return result;
					}
					if (material->techniqueSet->name)
					{
						if (!find_asset<MaterialTechniqueSet>(ASSET_TYPE_TECHNIQUE_SET, material->techniqueSet->name))
						{
							auto* sibling = bake::sibling_of_missing_techset(material);
							if (!sibling)
							{
								result.techset_loaded = false;
								return result;
							}
							ZONETOOL_INFO("model material %s: technique set %s is in no loaded zone, converted with %s", material->name,
								material->techniqueSet->name, sibling->name);
							const_cast<Material*>(material)->techniqueSet = sibling;
						}
					}

					const auto bucket = static_cast<unsigned char>(material->cameraRegion);
					const auto flags = techset_flags(material);

					if (bucket == t7_bucket_not_drawn || global_invisible(material))
					{
						result.cls = surface_class::shadow_only;
						result.sort_key = iw7_sort_opaque;
						result.camera_region = iw7_region_shadow_only;
					}
					else if ((flags & t7_techset_deferred) && (flags & t7_techset_decal))
					{
						result.cls = surface_class::decal;
						result.camera_region = iw7_region_lit_decal;
						result.sort_key = 0;
					}
					else if ((flags & t7_techset_deferred) || bucket == t7_bucket_lit_opaque)
					{
						result.cls = surface_class::opaque;
						result.sort_key = (flags & t7_techset_deferred) ? iw7_sort_opaque : iw7_sort_forward_opaque;
						const auto bo3 = bake::bo3_template(material);
						result.camera_region = bo3 == "skin" || bo3 == "eye" ? iw7_region_lit_sss : iw7_region_lit_opaque;
					}
					else if (bucket == t7_bucket_lit_trans || bucket == t7_bucket_lit_post_resolve)
					{
						result.cls = surface_class::trans;
						result.sort_key = bake::bo3_template(material).starts_with("lit_transparent_nocull") ? iw7_sort_trans_behind_glass : iw7_sort_trans;
						result.camera_region = bake::additive_decal(material) ? iw7_region_lit_decal : iw7_region_lit_trans;
					}
					else if (bucket == t7_bucket_emissive_fx)
					{
						result.cls = surface_class::trans;
						result.sort_key = iw7_sort_emissive_fx;
						result.camera_region = iw7_region_lit_trans;
					}
					else
					{
						ZONETOOL_FATAL("model material \"%s\": unhandled BO3 draw bucket %u (techset flags 0x%X)",
							material->name, bucket, flags);
					}

					const auto bo3 = bake::bo3_template(material);
					if (bo3.starts_with("lit_water_sim_flow") || bo3.starts_with("water_shore_flow") || bo3.starts_with("lit_transparent_water_flow"))
					{
						result.cls = surface_class::opaque;
						result.sort_key = iw7_sort_opaque;
						result.camera_region = iw7_region_lit_opaque;
					}

					const auto& plan = bake::get_plan(material, result);
					result.uv_period[0] = plan.uv_period[0];
					result.uv_period[1] = plan.uv_period[1];
					result.uv_origin[0] = plan.uv_origin[0];
					result.uv_origin[1] = plan.uv_origin[1];
					result.uv_span[0] = plan.uv_span[0];
					result.uv_span[1] = plan.uv_span[1];
					if (plan.supported && !plan.eye)
					{
						result.uv_clamp = { plan.uv_clamp[0], plan.uv_clamp[1] };
					}
					result.alpha_test = plan.alpha_test;
					result.vertex_alpha = plan.supported && (plan.vertex_alpha || plan.multiply || plan.water);
					if (plan.supported)
					{
						result.vertex_alpha_map = plan.vertex_alpha_map;
					}
					if (plan.supported && plan.unlit_emissive)
					{
						result.camera_region = iw7_region_lit_decal;
						result.sort_key = 0;
					}
					else if (plan.supported && plan.forward_emissive && plan.alpha_test)
					{
						result.camera_region = iw7_region_lit_trans;
						result.sort_key = iw7_sort_trans;
					}

					keep_source_vertices(material, result);
					return result;
				}

				constexpr std::size_t bake_workers = 2;

				struct bake_result
				{
					unsigned int converted = 0;
					std::vector<const Material*> failed;
				};

				bake_result bake_all(const std::vector<std::pair<const Material*, info>>& jobs, const char* kind)
				{
					std::vector<std::unique_ptr<bake::worker>> workers;
					for (auto i = 0u; i < std::min(bake_workers, jobs.size()); i++)
					{
						workers.push_back(std::make_unique<bake::worker>());
					}

					std::atomic<std::size_t> next{ 0 };
					std::atomic<unsigned int> converted{ 0 };
					std::mutex failed_mutex;
					std::vector<const Material*> failed;
					std::vector<std::thread> threads;
					for (auto& w : workers)
					{
						threads.emplace_back([&, worker = w.get()]
						{
							for (;;)
							{
								const auto i = next++;
								if (i >= jobs.size())
								{
									break;
								}
								const auto& [material, inf] = jobs[i];
								try
								{
									if (bake::write_material(material, inf, *worker))
									{
										converted++;
										continue;
									}
								}
								catch (const std::exception& e)
								{
									ZONETOOL_ERROR("%s material %s: %s", kind, material->name, e.what());
								}
								std::lock_guard _(failed_mutex);
								failed.emplace_back(material);
							}
						});
					}
					for (auto& thread : threads)
					{
						thread.join();
					}

					std::sort(failed.begin(), failed.end(), [](const Material* a, const Material* b) { return std::strcmp(a->name, b->name) < 0; });
					return { converted.load(), std::move(failed) };
				}
			}

			bool readable(const void* ptr, const std::size_t size)
			{
				return probe::readable(ptr, size);
			}

			void set_world_usage(const Material* material, const uv_bounds& uv)
			{
				world_usage[material] = uv;
			}

			void set_world_uv(const Material* material, const uv_bounds& uv)
			{
				world_uvs[material] = uv;
			}

			void clear()
			{
				infos.clear();
				world_usage.clear();
				world_uvs.clear();
				world_atlas_order.clear();
				bake::clear();
			}

			void prepare(const GfxWorld* world, const std::vector<const Material*>& world_props)
			{
				clear();

				std::map<unsigned char, unsigned int> surfaces_per_layer;
				const auto count_layer = [&](const Material* material)
				{
					const auto flags = techset_flags(material);
					if ((flags & t7_techset_deferred) && (flags & t7_techset_decal))
					{
						surfaces_per_layer[material->info.layerSortDecal]++;
					}
				};
				for (auto s = 0; s < world->surfaceCount; s++)
				{
					count_layer(world->dpvs.surfaces[s].material);
				}
				for (const auto* material : world_props)
				{
					count_layer(material);
				}

				assign_decal_keys(surfaces_per_layer);
			}

			const info& get(const Material* material)
			{
				const auto found = infos.find(material);
				if (found != infos.end())
				{
					return found->second;
				}

				return infos.emplace(material, classify(material)).first->second;
			}

			const info& get_model(const Material* material)
			{
				const auto found = model_infos.find(material);
				if (found != model_infos.end())
				{
					return found->second;
				}

				return model_infos.emplace(material, classify_model(material)).first->second;
			}

			std::tuple<unsigned char, unsigned char, std::string, std::string> model_draw_order(const Material* material)
			{
				if (!material)
				{
					return {};
				}
				const auto found = model_infos.find(material);
				const auto inf = found != model_infos.end() ? found->second : classify_model(material);
				const auto* techset = readable(material->techniqueSet, sizeof(MaterialTechniqueSet)) && material->techniqueSet->name
					? material->techniqueSet->name : "";
				return { inf.camera_region, inf.sort_key, techset, inf.name };
			}

			bool model_blocks_sun(const Material* material)
			{
				if (!material || !(material->info.gameFlags & t7_game_flag_casts_shadow)
					|| !readable(material->techniqueSet, sizeof(MaterialTechniqueSet)))
				{
					return false;
				}
				const auto bucket = static_cast<unsigned char>(material->cameraRegion);
				if (bucket == t7_bucket_not_drawn || global_invisible(material))
				{
					return true;
				}
				const auto flags = techset_flags(material);
				if ((flags & t7_techset_deferred) && (flags & t7_techset_decal))
				{
					return false;
				}
				if (!(flags & t7_techset_deferred) && bucket != t7_bucket_lit_opaque)
				{
					return false;
				}
				return !bake::shadow_discarded(material);
			}

			std::map<std::string, std::vector<std::string>> atlas_report(const std::vector<const Material*>& materials,
				const std::unordered_map<const Material*, surface_usage>& used)
			{
				std::vector<std::string> reasons(materials.size());
				parallel_for(static_cast<std::uint32_t>(materials.size()), [&](const std::uint32_t i, std::uint32_t)
				{
					const auto found = used.find(materials[i]);
					const auto inf = classify_model(materials[i], found != used.end() ? &found->second : nullptr);
					std::uint32_t w, h;
					auto alpha = false;
					std::string why;
					reasons[i] = bake::atlas_tile(materials[i], inf, w, h, alpha, &why) ? "atlased" : why;
				});
				std::map<std::string, std::vector<std::string>> out;
				for (auto i = 0u; i < materials.size(); i++)
				{
					out[reasons[i]].push_back(materials[i]->name);
				}
				return out;
			}

			bool world_drawable(const Material* material)
			{
				if (!material || !readable(material->techniqueSet, sizeof(MaterialTechniqueSet)))
				{
					return false;
				}
				if (material->techniqueSet->name)
				{
					if (!find_asset<MaterialTechniqueSet>(ASSET_TYPE_TECHNIQUE_SET, material->techniqueSet->name))
					{
						return false;
					}
				}
				if (!material->name || std::strchr(material->name, '$'))
				{
					return false;
				}
				const auto bucket = static_cast<unsigned char>(material->cameraRegion);
				if (bucket != t7_bucket_not_drawn && bucket != t7_bucket_lit_opaque && bucket != t7_bucket_lit_trans
					&& bucket != t7_bucket_lit_post_resolve && !(techset_flags(material) & t7_techset_deferred))
				{
					return false;
				}
				const auto bo3 = bake::bo3_template(material);
				return bo3 != "skin" && bo3 != "eye" && bo3.find("_fx") == std::string::npos && !bo3.starts_with("decal_emissive");
			}

			bool receives_light(const Material* material)
			{
				return world_drawable(material) && !global_invisible(material)
					&& static_cast<unsigned char>(material->cameraRegion) != t7_bucket_not_drawn && !(techset_flags(material) & t7_techset_decal)
					&& bake::bo3_template(material).find("sky") == std::string::npos;
			}

			bool receives_decals(const Material* material)
			{
				constexpr auto opaque = t7_techset_deferred | t7_techset_occluder;
				return receives_light(material) && (techset_flags(material) & opaque) == opaque;
			}

			bool reveal_decal(const Material* material)
			{
				return (techset_flags(material) & t7_techset_reveal) != 0;
			}

			using atlas_key = std::tuple<std::uint32_t, std::uint32_t, bool, std::string, bool>;

			std::optional<atlas_key> atlas_key_of(const Material* material, const info& inf)
			{
				std::uint32_t tw, th;
				auto alpha = false;
				if (keeps_source_vertices(material) || !bake::atlas_tile(material, inf, tw, th, alpha))
				{
					return {};
				}
				return atlas_key{ tw, th, alpha, std::string(), false };
			}

			std::uint32_t atlas_side(const std::uint32_t size)
			{
				auto n = 1u;
				while (n < 16 && size * n * 2 <= 4096)
				{
					n *= 2;
				}
				return n;
			}

			std::vector<const Material*> plan_atlases(const std::vector<const Material*>& materials,
				std::unordered_map<const Material*, info>& table, const char* prefix, const char* kind)
			{
				std::map<atlas_key, std::vector<const Material*>> by_tile;
				for (auto i = 0u; i < materials.size(); i++)
				{
					if (const auto key = atlas_key_of(materials[i], table.at(materials[i])))
					{
						by_tile[*key].push_back(materials[i]);
					}
				}
				std::vector<const Material*> atlas_order;
				auto atlas_count = 0u;
				for (const auto& [tile, members] : by_tile)
				{
					const auto side = atlas_side;
					const auto& [tile_width, tile_height, tile_alpha, tile_techset, tile_casts] = tile;
					const auto max_columns = side(tile_width);
					const auto max_rows = side(tile_height);
					for (std::size_t first = 0; first < members.size(); first += static_cast<std::size_t>(max_columns) * max_rows)
					{
						const auto count = static_cast<std::uint32_t>(std::min<std::size_t>(members.size() - first,
							static_cast<std::size_t>(max_columns) * max_rows));
						if (count < 2)
						{
							break;
						}
						auto columns = max_columns;
						auto rows = max_rows;
						while (rows > 1 && columns * rows / 2 >= count)
						{
							rows /= 2;
						}
						while (columns > 1 && columns * rows / 2 >= count)
						{
							columns /= 2;
						}
						bake::atlas_slot slot{};
						slot.cs = utils::string::va("%s_%u_packed_cs", prefix, atlas_count);
						slot.ng = utils::string::va("%s_%u_packed_ng", prefix, atlas_count);
						if (tile_alpha)
						{
							slot.a = utils::string::va("%s_%u_packed_a", prefix, atlas_count);
						}
						slot.columns = columns;
						slot.rows = rows;
						slot.tile_width = tile_width;
						slot.tile_height = tile_height;
						atlas_count++;
						for (auto k = 0u; k < count; k++)
						{
							const auto* material = members[first + k];
							slot.column = k % columns;
							slot.row = k / columns;
							auto& inf = table.at(material);
							const std::uint32_t place[2] = { slot.column, slot.row };
							const std::uint32_t n[2] = { columns, rows };
							for (auto axis = 0; axis < 2; axis++)
							{
								const auto span = inf.uv_span[axis];
								auto origin = inf.uv_origin[axis] - static_cast<float>(place[axis]) * span;
								const auto atlas_span = static_cast<float>(n[axis]) * span;
								if (2 * place[axis] >= n[axis] && n[axis] > 1)
								{
									origin += atlas_span;
								}
								inf.uv_origin[axis] = origin;
								inf.uv_span[axis] = atlas_span;
							}
							inf.uv_clamp = std::array<bool, 2>{};
							bake::set_atlas(material, inf, slot);
							atlas_order.push_back(material);
						}
					}
				}
				std::string tile_sizes;
				for (const auto& [tile, members] : by_tile)
				{
					tile_sizes += utils::string::va(" %ux%u%s:%zu", std::get<0>(tile), std::get<1>(tile), std::get<2>(tile) ? "a" : "", members.size());
				}
				ZONETOOL_INFO("%s: %zu share %u atlases (%zu images fewer); tiles%s", kind, atlas_order.size(), atlas_count,
					(atlas_order.size() - atlas_count) * 2, tile_sizes.data());
				return atlas_order;

			}

			std::unordered_map<const Material*, unsigned int> atlas_groups(const std::vector<const Material*>& materials,
				const std::unordered_map<const Material*, surface_usage>& used)
			{
				std::vector<std::optional<atlas_key>> keys(materials.size());
				parallel_for(static_cast<std::uint32_t>(materials.size()), [&](const std::uint32_t i, std::uint32_t)
				{
					const auto found = used.find(materials[i]);
					keys[i] = atlas_key_of(materials[i], classify_model(materials[i], found != used.end() ? &found->second : nullptr));
				});
				std::map<atlas_key, std::vector<const Material*>> by_tile;
				for (auto i = 0u; i < materials.size(); i++)
				{
					if (keys[i])
					{
						by_tile[*keys[i]].push_back(materials[i]);
					}
				}
				std::unordered_map<const Material*, unsigned int> out;
				auto group = 0u;
				for (const auto& [key, members] : by_tile)
				{
					const auto per = static_cast<std::size_t>(atlas_side(std::get<0>(key))) * atlas_side(std::get<1>(key));
					for (std::size_t first = 0; first < members.size(); first += per)
					{
						const auto end = std::min(members.size(), first + per);
						if (end - first < 2)
						{
							break;
						}
						for (auto k = first; k < end; k++)
						{
							out[members[k]] = group;
						}
						group++;
					}
				}
				return out;
			}

			void plan_world_atlases(const std::vector<const Material*>& materials)
			{
				for (const auto* material : materials)
				{
					get(material);
				}
				world_atlas_order = plan_atlases(materials, infos, "t7_watlas", "world materials of placed models");
			}

			void measure_rel_hdr_exposure(const GfxWorld* world) // relHDRExposure.x (sub_141CEBA30)
			{
				std::unordered_map<const Material*, std::pair<float, float>> sums;
				std::pair<float, float> all{};
				const auto add = [&](const Material* material, const float ev)
				{
					for (auto* sum : { &sums[material], &all })
					{
						sum->first += ev;
						sum->second += 1.0f;
					}
				};
				for (auto s = 0u; s < world->dpvs.staticSurfaceCount; s++)
				{
					const auto& surface = world->dpvs.surfaces[s];
					const float center[3] = { (surface.tris.mins[0] + surface.tris.maxs[0]) * 0.5f, (surface.tris.mins[1] + surface.tris.maxs[1]) * 0.5f,
						(surface.tris.mins[2] + surface.tris.maxs[2]) * 0.5f };
					add(surface.material, exposure_zones::ev_at(world, center));
				}
				for (auto i = 0u; i < world->dpvs.smodelCount; i++)
				{
					const auto& instance = world->dpvs.smodelDrawInsts[i];
					const auto ev = exposure_zones::ev_at(world, instance.center);
					for (const auto* material : xmodel::materials(instance.model))
					{
						add(material, ev);
					}
				}

				std::unordered_map<const Material*, float> values;
				auto low = std::numeric_limits<float>::max(), high = 0.0f;
				for (const auto& [material, sum] : sums)
				{
					const auto value = std::exp2(sum.first / sum.second - 3.0f);
					values.emplace(material, value);
					low = std::min(low, value);
					high = std::max(high, value);
				}
				const auto mean = all.second > 0.0f ? std::exp2(all.first / all.second - 3.0f) : 1.0f;
				ZONETOOL_INFO("materials: BO3 relative glow is 1 at %.1f units on average, %.1f to %.1f for %zu placed materials", mean, low, high,
					values.size());
				bake::set_rel_hdr_exposure(std::move(values), mean);
			}

			void dump_all(const GfxWorld* world)
			{
				std::vector<const Material*> materials;
				std::unordered_set<const Material*> seen;
				const auto add = [&](const Material* material)
				{
					if (material && seen.insert(material).second)
					{
						materials.push_back(material);
					}
				};
				for (auto s = 0; s < world->surfaceCount; s++)
				{
					add(world->dpvs.surfaces[s].material);
				}
				for (auto i = 0; i < world->materialMemoryCount; i++)
				{
					add(world->materialMemory[i].material);
				}
				{
					std::vector<const Material*> props;
					for (const auto& [material, inf] : infos)
					{
						if (!seen.contains(material))
						{
							props.push_back(material);
						}
					}
					std::ranges::sort(props, [](const Material* a, const Material* b)
					{
						return std::strcmp(a->name, b->name) < 0;
					});
					for (const auto* material : props)
					{
						add(material);
					}
				}

				bake::set_underlying_gloss(bake::estimate_underlying_gloss(materials));
				measure_rel_hdr_exposure(world);

				std::vector<std::pair<const Material*, info>> jobs;
				const std::unordered_set<const Material*> in_atlas(world_atlas_order.begin(), world_atlas_order.end());
				for (const auto* material : materials)
				{
					if (!in_atlas.contains(material))
					{
						jobs.emplace_back(material, get(material));
					}
				}
				for (const auto* material : world_atlas_order)
				{
					jobs.emplace_back(material, get(material));
				}

				const auto start = std::chrono::steady_clock::now();
				bake::reset_cache_stats();
				bake::try_reuse_atlases();
				const auto result = bake_all(jobs, "world");
				bake::flush_atlases();
				const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
				ZONETOOL_INFO("world materials: converted %u of %zu (%.1f MB of images, %.0f s; %s; %s)", result.converted, materials.size(),
					static_cast<double>(bake::image_bytes()) / (1024.0 * 1024.0), seconds, bake::cache_report().data(),
					bake::stage_report().data());
				if (!result.failed.empty())
				{
					ZONETOOL_WARNING("world materials: %zu not converted", result.failed.size());
				}
			}

			void dump_models(const std::vector<const Material*>& materials, const std::unordered_map<const Material*, surface_usage>& used)
			{
				std::vector<info> classified(materials.size());
				std::vector<char> fresh(materials.size());
				for (auto i = 0u; i < materials.size(); i++)
				{
					fresh[i] = !model_infos.contains(materials[i]);
				}
				parallel_for(static_cast<std::uint32_t>(materials.size()), [&](const std::uint32_t i, std::uint32_t)
				{
					if (fresh[i])
					{
						const auto found = used.find(materials[i]);
						classified[i] = classify_model(materials[i], found != used.end() ? &found->second : nullptr);
					}
				});
				for (auto i = 0u; i < materials.size(); i++)
				{
					model_infos.emplace(materials[i], std::move(classified[i]));
				}

				std::unordered_map<std::string, const Material*> chosen_by_name;
				std::vector<const Material*> unique_materials;
				unique_materials.reserve(materials.size());
				auto duplicates = 0u;
				for (const auto* material : materials)
				{
					const auto& inf = get_model(material);
					const auto [it, inserted] = chosen_by_name.emplace(inf.name, material);
					if (inserted)
					{
						unique_materials.push_back(material);
						continue;
					}
					duplicates++;
					const auto& prev = get_model(it->second);
					const auto better = (inf.techset_loaded && !prev.techset_loaded)
						|| (inf.techset_loaded == prev.techset_loaded && material->name && it->second->name
							&& material->name[0] != ',' && it->second->name[0] == ',');
					if (better)
					{
						auto slot = std::ranges::find(unique_materials, it->second);
						if (slot != unique_materials.end())
						{
							*slot = material;
						}
						it->second = material;
					}
				}
				if (duplicates)
				{
					ZONETOOL_INFO("model materials: %u duplicate IW7 names merged before baking", duplicates);
				}

				std::vector<const Material*> candidates;
				for (const auto* material : unique_materials)
				{
					candidates.push_back(material);
				}
				const auto atlas_order = plan_atlases(candidates, model_infos, "t7_atlas", "model materials");

				std::unordered_set<const Material*> in_atlas(atlas_order.begin(), atlas_order.end());
				std::vector<const Material*> order;
				for (const auto* material : unique_materials)
				{
					if (!in_atlas.contains(material))
					{
						order.push_back(material);
					}
				}
				order.insert(order.end(), atlas_order.begin(), atlas_order.end());

				std::vector<std::pair<const Material*, info>> jobs;
				auto windowed = 0u;
				for (const auto* material : order)
				{
					auto inf = get_model(material);
					if (inf.cls == surface_class::decal || inf.camera_region == iw7_region_lit_decal)
					{
						inf.sort_key = model_decal_key(material->info.layerSortDecal);
					}
					if (bake::get_plan(material, inf).windowed)
					{
						windowed++;
					}
					jobs.emplace_back(material, std::move(inf));
				}
				ZONETOOL_INFO("model materials: %u of %zu bake only the texture area their surfaces use (less than a period)", windowed,
					materials.size());

				const auto start = std::chrono::steady_clock::now();
				const auto bytes_before = bake::image_bytes();
				bake::reset_cache_stats();
				bake::load_flipbook_cache();
				bake::try_reuse_atlases();
				const auto result = bake_all(jobs, "model");
				bake::flush_atlases();
				bake::share_identical_images();
				bake::share_atlas_materials();
				bake::fit_streamed_images_to_memory();
				bake::save_flipbook_cache();
				const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
				ZONETOOL_INFO("model materials: converted %u of %zu (%.1f MB of images, %.0f s; %s; %s)", result.converted, materials.size(),
					static_cast<double>(bake::image_bytes() - bytes_before) / (1024.0 * 1024.0), seconds, bake::cache_report().data(),
					bake::stage_report().data());
				if (!result.failed.empty())
				{
					ZONETOOL_WARNING("model materials: %zu not baked, written with their source textures", result.failed.size());
					for (const auto* material : result.failed)
					{
						material::dump(const_cast<Material*>(material));
					}
				}
			}
		}
	}
}
