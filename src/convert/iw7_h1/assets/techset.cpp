#include <std_include.hpp>
#include "../include.hpp"
#include "techset.hpp"

#include <h1/zone/loader.hpp>

#include <io/game_files.hpp>
#include <utils/compression.hpp>
#include <utils/io.hpp>
#include <utils/string.hpp>

namespace zonetool::iw7::converter::h1
{
	namespace techset
	{
		namespace
		{
			namespace target = zonetool::h1;

			std::filesystem::path h1_folder;
			std::optional<stock_catalog> h1_catalog;
			std::map<std::string, used_material> used_materials;

			bool is_resident_zone(const std::string& zone)
			{
				static const std::unordered_set<std::string> zones
				{
					"code_post_gfx_mp",
					"techsets_common_core_mp",
					"techsets_common_mp",
					"techsets_ui_mp",
				};

				return zones.contains(zone);
			}

			bool is_shader_type(const std::int32_t type)
			{
				return type == target::ASSET_TYPE_VERTEXSHADER || type == target::ASSET_TYPE_HULLSHADER
					|| type == target::ASSET_TYPE_DOMAINSHADER || type == target::ASSET_TYPE_PIXELSHADER;
			}

			std::string shader_key(const std::int32_t type, const std::string& name)
			{
				return std::format("{}\t{}", type, name);
			}

			std::unique_ptr<game_files::source> open_h1_files()
			{
				if (h1_folder.empty())
				{
					throw std::runtime_error("H1 game folder is not set, set -target_path");
				}

				return game_files::open_folder(h1_folder / "zone");
			}

			template <typename Callback>
			void with_h1_zone(const std::string& zone_name, Callback&& callback)
			{
				const auto path = game_files::find_zone(zone_name);
				if (!path)
				{
					ZONETOOL_WARNING("H1 zone \"%s\" is missing", zone_name.data());
					return;
				}

				const auto database = db_create();
				db_scope scope(*database);
				const auto zone = target::load_zone(*path);
				callback(*zone);
			}

			std::uint16_t normalize_blend(const std::uint32_t blend)
			{
				return (blend & target::GFXS3_BLENDOP_RGB_MASK) ? static_cast<std::uint16_t>(blend & target::GFXS3_BLEND_RGB_MASK) : 0;
			}

			std::vector<std::uint16_t> normalize_blends(const std::vector<std::uint16_t>& blends)
			{
				std::set<std::uint16_t> result;
				for (const auto blend : blends)
				{
					result.insert(normalize_blend(blend));
				}

				return {result.begin(), result.end()};
			}

			std::vector<std::uint16_t> material_blends(const target::Material* material)
			{
				std::set<std::uint16_t> blends;
				for (auto i = 0; material->stateBitsTable && i < material->stateBitsCount; i++)
				{
					blends.insert(normalize_blend(material->stateBitsTable[i].loadBits[3]));
				}

				return {blends.begin(), blends.end()};
			}

			std::vector<std::uint16_t> techset_techniques(const target::MaterialTechniqueSet* techset)
			{
				std::vector<std::uint16_t> techniques;
				for (auto i = 0; i < target::TECHNIQUE_COUNT; i++)
				{
					if (techset->techniques[i])
					{
						techniques.emplace_back(static_cast<std::uint16_t>(i));
					}
				}

				return techniques;
			}

			std::vector<std::uint16_t> material_techniques(const target::Material* material)
			{
				std::vector<std::uint16_t> techniques;
				for (auto i = 0; i < target::TECHNIQUE_COUNT; i++)
				{
					if (material->stateBitsEntry[i] != 0xFF)
					{
						techniques.emplace_back(static_cast<std::uint16_t>(i));
					}
				}

				return techniques;
			}

			void add_techset(stock_catalog& result, const target::MaterialTechniqueSet* techset, const std::string& zone)
			{
				const auto [entry, inserted] = result.techsets.try_emplace(techset->name);
				if (inserted || (is_resident_zone(zone) && !is_resident_zone(entry->second.zone)))
				{
					entry->second = stock_techset{zone, techset_techniques(techset)};
				}
			}

			void add_entry(std::unordered_map<std::string, std::string>& entries, const std::string& key, const std::string& zone)
			{
				const auto [entry, inserted] = entries.try_emplace(key, zone);
				if (!inserted && is_resident_zone(zone) && !is_resident_zone(entry->second))
				{
					entry->second = zone;
				}
			}

			void add_material(stock_catalog& result, const target::Material* material, const std::string& zone)
			{
				if (!material->techniqueSet || !material->techniqueSet->name)
				{
					return;
				}

				auto& candidates = result.materials[material->techniqueSet->name];
				auto blends = material_blends(material);
				auto techniques = material_techniques(material);
				if (std::ranges::any_of(candidates, [&](const stock_material& candidate)
				{
					return candidate.blends == blends && candidate.techniques == techniques;
				}))
				{
					return;
				}

				candidates.emplace_back(zone, material->name, std::move(blends), std::move(techniques));
			}

			std::vector<std::string> list_techset_zones()
			{
				std::set<std::string> zones;
				for (const auto& path : game_files::list_zones())
				{
					const auto name = path.stem().string();
					if (name.starts_with("techsets_") || name == "code_post_gfx_mp")
					{
						zones.insert(name);
					}
				}

				return {zones.begin(), zones.end()};
			}

			std::string catalog_signature(const std::vector<std::string>& zones)
			{
				auto result = std::format("h1 techsets 4\nfolder {}\n", h1_folder.string());
				for (const auto& zone : zones)
				{
					result += std::format("zone {}\n", zone);
				}

				return result;
			}

			std::string join_indices(const std::vector<std::uint16_t>& blends)
			{
				std::string result;
				for (const auto blend : blends)
				{
					result += (result.empty() ? "" : ",") + std::to_string(blend);
				}

				return result;
			}

			std::vector<std::uint16_t> split_indices(const std::string& text)
			{
				std::vector<std::uint16_t> result;
				for (const auto& value : utils::string::split(text, ','))
				{
					if (!value.empty())
					{
						result.emplace_back(static_cast<std::uint16_t>(std::stoul(value)));
					}
				}

				return result;
			}

			std::optional<stock_catalog> read_catalog_cache(const std::string& signature)
			{
				std::string data;
				if (!utils::io::read_file(filesystem::get_cache_path("h1_techsets.txt"), &data) || !data.starts_with(signature))
				{
					return {};
				}

				stock_catalog result;
				std::istringstream stream(data.substr(signature.size()));
				std::string line;
				while (std::getline(stream, line))
				{
					auto fields = utils::string::split(line, '\t');
					fields.resize(std::max<std::size_t>(fields.size(), 6));
					if (fields[0] == "t")
					{
						result.techsets.try_emplace(fields[2], stock_techset{fields[1], split_indices(fields[3])});
					}
					else if (fields[0] == "s")
					{
						result.shaders.try_emplace(shader_key(std::stoi(fields[2]), fields[3]), fields[1]);
					}
					else if (fields[0] == "m")
					{
						result.materials[fields[2]].emplace_back(fields[1], fields[3], split_indices(fields[4]), split_indices(fields[5]));
					}
				}

				return result;
			}

			void write_catalog_cache(const std::string& signature, const stock_catalog& result)
			{
				auto data = signature;
				for (const auto& [name, techset] : result.techsets)
				{
					data += std::format("t\t{}\t{}\t{}\n", techset.zone, name, join_indices(techset.techniques));
				}

				for (const auto& [key, zone] : result.shaders)
				{
					data += std::format("s\t{}\t{}\n", zone, key);
				}

				for (const auto& [techset, materials] : result.materials)
				{
					for (const auto& material : materials)
					{
						data += std::format("m\t{}\t{}\t{}\t{}\t{}\n", material.zone, techset, material.name, join_indices(material.blends),
							join_indices(material.techniques));
					}
				}

				utils::io::write_file(filesystem::get_cache_path("h1_techsets.txt"), data);
			}

			stock_catalog scan_catalog(const std::vector<std::string>& zones)
			{
				ZONETOOL_INFO("Reading H1 techsets from \"%s\"...", h1_folder.string().data());

				stock_catalog result;
				for (const auto& zone_name : zones)
				{
					try
					{
						with_h1_zone(zone_name, [&](const target::loaded_zone& zone)
						{
							for (const auto& asset : zone.assets)
							{
								if (asset.referenced)
								{
									continue;
								}

								if (asset.type == target::ASSET_TYPE_TECHNIQUE_SET)
								{
									add_techset(result, static_cast<const target::MaterialTechniqueSet*>(asset.header), zone_name);
								}
								else if (is_shader_type(asset.type))
								{
									add_entry(result.shaders, shader_key(asset.type, target::get_asset_name(asset.type, asset.header)), zone_name);
								}
								else if (asset.type == target::ASSET_TYPE_MATERIAL)
								{
									add_material(result, static_cast<const target::Material*>(asset.header), zone_name);
								}
							}
						});
					}
					catch (const std::exception& e)
					{
						ZONETOOL_WARNING("Skipped H1 zone \"%s\": %s", zone_name.data(), e.what());
					}
				}

				if (result.techsets.empty())
				{
					throw std::runtime_error(std::format("{} has no H1 techsets, set -target_path", h1_folder.string()));
				}

				return result;
			}

			const stock_catalog& get_catalog()
			{
				if (h1_catalog)
				{
					return *h1_catalog;
				}

				const auto zones = list_techset_zones();
				if (zones.empty())
				{
					throw std::runtime_error(std::format("{} has no H1 techsets zones, set -target_path", h1_folder.string()));
				}

				const auto signature = catalog_signature(zones);
				h1_catalog = read_catalog_cache(signature);
				if (!h1_catalog)
				{
					h1_catalog = scan_catalog(zones);
					write_catalog_cache(signature, *h1_catalog);
				}

				return *h1_catalog;
			}

			const stock_catalog& get_catalog_with_files()
			{
				if (!h1_catalog)
				{
					auto previous_files = game_files::exchange(open_h1_files());
					const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });
					return get_catalog();
				}

				return *h1_catalog;
			}

			bool contains_all(const std::vector<std::uint16_t>& values, const std::vector<std::uint16_t>& required)
			{
				return std::ranges::all_of(required, [&](const std::uint16_t value) { return std::ranges::find(values, value) != values.end(); });
			}

			const stock_material* choose_stock_material(const std::vector<stock_material>& candidates, const std::string& techset_name,
				const stock_techset& techset, const std::vector<std::uint16_t>& blends, const std::string& material)
			{
				std::vector<const stock_material*> covering;
				for (const auto& candidate : candidates)
				{
					if (contains_all(candidate.techniques, techset.techniques))
					{
						covering.emplace_back(&candidate);
					}
				}

				if (covering.empty())
				{
					ZONETOOL_WARNING("No stock H1 material has state for every technique of techset \"%s\" (material \"%s\")",
						techset_name.data(), material.data());
					return nullptr;
				}

				for (const auto* candidate : covering)
				{
					if (candidate->blends == blends)
					{
						return candidate;
					}
				}

				for (const auto* candidate : covering)
				{
					if (contains_all(candidate->blends, blends))
					{
						return candidate;
					}
				}

				ZONETOOL_WARNING("No stock H1 material matches the blend of material \"%s\", using the state of \"%s\"", material.data(),
					covering.front()->name.data());
				return covering.front();
			}

			void add_shader(const stock_catalog& techsets, std::map<std::string, std::set<std::string>>& shader_zones, const std::int32_t type, const char* name)
			{
				const auto key = shader_key(type, name);
				const auto owner = techsets.shaders.find(key);
				if (owner == techsets.shaders.end())
				{
					ZONETOOL_WARNING("H1 shader \"%s\" is in no techsets zone", name);
				}
				else if (!is_resident_zone(owner->second))
				{
					shader_zones[owner->second].insert(key);
				}
			}

			void add_technique_shaders(const stock_catalog& techsets, std::map<std::string, std::set<std::string>>& shader_zones, const target::MaterialTechniqueSet* asset)
			{
				for (const auto* technique : asset->techniques)
				{
					for (auto i = 0; technique && i < technique->hdr.passCount; i++)
					{
						const auto& pass = technique->passArray[i];
						if (pass.vertexShader)
						{
							add_shader(techsets, shader_zones, target::ASSET_TYPE_VERTEXSHADER, pass.vertexShader->name);
						}
						if (pass.hullShader)
						{
							add_shader(techsets, shader_zones, target::ASSET_TYPE_HULLSHADER, pass.hullShader->name);
						}
						if (pass.domainShader)
						{
							add_shader(techsets, shader_zones, target::ASSET_TYPE_DOMAINSHADER, pass.domainShader->name);
						}
						if (pass.pixelShader)
						{
							add_shader(techsets, shader_zones, target::ASSET_TYPE_PIXELSHADER, pass.pixelShader->name);
						}
					}
				}
			}

			void dump_shader(const std::int32_t type, void* header)
			{
				switch (type)
				{
				case target::ASSET_TYPE_VERTEXSHADER:
					target::vertex_shader::dump(static_cast<target::MaterialVertexShader*>(header));
					break;
				case target::ASSET_TYPE_HULLSHADER:
					target::hull_shader::dump(static_cast<target::MaterialHullShader*>(header));
					break;
				case target::ASSET_TYPE_DOMAINSHADER:
					target::domain_shader::dump(static_cast<target::MaterialDomainShader*>(header));
					break;
				case target::ASSET_TYPE_PIXELSHADER:
					target::pixel_shader::dump(static_cast<target::MaterialPixelShader*>(header));
					break;
				default:
					break;
				}
			}

			const std::unordered_map<std::string_view, std::string_view> iw7_model_prefixes
			{
				{"m", "m"},
				{"mo", "m"},
				{"mop", "m"},
				{"mopw", "m"},
				{"m2o", "m"},
				{"m2op", "m"},
				{"m2opw", "m"},
				{"mso", "m"},
				{"mc", "mc"},
				{"mco", "mc"},
				{"mcop", "mc"},
				{"mcopw", "mc"},
			};

			const std::unordered_map<std::string, std::string> iw7_effect_tokens
			{
				{"zfeather", "zf"},
				{"eyeoffset", "eo"},
			};

			const std::unordered_set<std::string_view> h1_prefixes
			{
				"m", "mc", "wc", "mv", "mvc", "ml", "mlc", "me", "mce", "ms", "w",
			};

			const std::unordered_map<std::string_view, float> token_weights
			{
				{"lmpb", 10.0f},
				{"ndw", 8.0f},
				{"add", 10.0f},
				{"blend", 10.0f},
				{"replace", 10.0f},
				{"atest", 10.0f},
				{"multiply", 10.0f},
				{"cltrans", 6.0f},
				{"nfwpf", 2.0f},
				{"reactivemotion", 30.0f},
				{"flag", 30.0f},
				{"flagext", 30.0f},
				{"fuv", 5.0f},
				{"fdir", 5.0f},
				{"posoffset", 10.0f},
				{"flow", 30.0f},
				{"eflow", 30.0f},
				{"ua", 30.0f},
				{"frt", 10.0f},
				{"aat", 10.0f},
				{"objective", 30.0f},
				{"atlas", 10.0f},
				{"mask", 5.0f},
				{"cso", 5.0f},
				{"hss", 5.0f},
				{"lcm", 5.0f},
				{"ct", 25.0f},
				{"heat", 40.0f},
				{"iw6", 0.5f},
			};

			bool is_layer_token(const std::string& token)
			{
				static const std::regex layer(R"(^([a-z]+[0-9]+(-[0-9]+)?)+$)");
				return std::regex_match(token, layer);
			}

			std::vector<std::pair<std::string, int>> split_layer_token(const std::string& token)
			{
				static const std::regex feature(R"(([a-z]+)([0-9]+)(-[0-9]+)?)");
				std::vector<std::pair<std::string, int>> result;
				for (auto it = std::sregex_iterator(token.begin(), token.end(), feature); it != std::sregex_iterator(); ++it)
				{
					result.emplace_back((*it)[1].str(), std::stoi((*it)[2].str()));
				}

				return result;
			}

			std::string convert_iw7_feature(const std::string& feature, const int layer, const bool layered)
			{
				if (feature == "c" || feature == "cx")
				{
					return "c";
				}

				if (feature.starts_with('n'))
				{
					return layered ? "nl" : "n";
				}

				if (feature == "s" || feature == "sl")
				{
					return !layered ? "sd" : layer == 0 ? "sld" : "sl";
				}

				if (feature == "o" || feature == "ol")
				{
					return layered ? "oml" : "om";
				}

				if (feature == "v" || feature == "vl")
				{
					return layered ? "vl" : "";
				}

				if (feature == "wv")
				{
					return "wv";
				}

				return {};
			}

			techset_name parse_iw7_name(const std::string& name)
			{
				techset_name result;
				auto tokens = utils::string::split(name, '_');
				if (tokens.size() < 2)
				{
					return result;
				}

				std::string prefix;
				const auto is_bare_effect = tokens.front() == "effect" || tokens.front() == "effectunlit";
				if (tokens.front() != "particle" && tokens.front() != "unlit" && !is_bare_effect)
				{
					prefix = tokens.front();
					tokens.erase(tokens.begin());
				}

				result.kind = tokens.front();
				tokens.erase(tokens.begin());
				if (result.kind == "sky")
				{
					result.features.insert("cso"); // linear HDR cube (sky_cso_hss)
				}

				const auto is_world = prefix == "w" || prefix == "wc";
				const auto layered = is_world && std::ranges::any_of(tokens, [](const std::string& token)
				{
					return is_layer_token(token) && std::ranges::any_of(split_layer_token(token), [](const auto& feature) { return feature.second > 0; });
				});

				if (prefix == "w" || prefix == "wc")
				{
					result.prefix = layered ? "" : "wc";
					if (result.kind == "l")
					{
						result.features.insert("lmpb");
					}
				}
				else if (const auto model = iw7_model_prefixes.find(prefix); model != iw7_model_prefixes.end())
				{
					result.prefix = model->second;
					if (result.kind == "l" && std::ranges::find(tokens, "vm") != tokens.end())
					{
						result.features.insert("lmpb"); // stock h1 view weapons
					}
				}
				else if (prefix == "eq" || prefix == "el" || is_bare_effect)
				{
					result.prefix = "";
					if (result.kind == "effectunlit")
					{
						result.kind = "effect";
					}
				}
				else
				{
					result.prefix = prefix;
				}

				for (auto& token : tokens)
				{
					if (const auto renamed = iw7_effect_tokens.find(token); renamed != iw7_effect_tokens.end())
					{
						token = renamed->second;
					}
				}

				auto mode = "r"s;
				const auto is_effect = prefix == "eq" || prefix == "el" || is_bare_effect;
				const auto is_model_unlit_ct = result.kind == "unlit" && (result.prefix == "m" || result.prefix == "mc")
					&& std::ranges::find(tokens, "ct") != tokens.end()
					&& std::ranges::find(tokens, "nofog") == tokens.end()
					&& std::ranges::find(tokens, "evc") == tokens.end();
				if (is_effect && result.kind == "distortion")
				{
					result.features.insert("legacydst");
				}
				for (const auto& token : tokens)
				{
					if (token == "atest")
					{
						mode = "t";
					}
					else if (!layered && !is_model_unlit_ct && (token.starts_with("blend") || token == "add"))
					{
						mode = "b";
					}
				}

				for (const auto& token : tokens)
				{
					if (is_effect && token == "tab")
					{
						continue;
					}

					if (is_model_unlit_ct && (token == "add" || token == "blend" || token == "ndw"))
					{
						continue;
					}

					if (!is_layer_token(token))
					{
						if (token.starts_with("blendadd"))
						{
							result.features.insert(result.kind == "l" ? "ndw" : "add");
						}
						else if (result.kind != "l" || (token != "atest" && token != "replace" && token != "blend"))
						{
							result.features.insert(token);
						}

						continue;
					}

					for (const auto& [feature, layer] : split_layer_token(token))
					{
						if (layer > 0 && !layered && feature != "wv")
						{
							continue;
						}

						if (feature == "i" || feature == "r")
						{
							result.features.insert(std::format("L:{}{}", mode, layer));
							continue;
						}

						if (layer > 0 && (feature == "b" || feature == "m" || feature == "t"))
						{
							result.features.insert(std::format("L:b{}", layer));
							continue;
						}

						if (const auto converted = convert_iw7_feature(feature, layer, layered); !converted.empty())
						{
							result.features.insert(std::format("L:{}{}", converted, layer));
						}
					}
				}

				if (is_model_unlit_ct)
				{
					result.features.insert("replace");
				}

				result.features.insert(mode == "b" ? "cltrans" : "nfwpf");
				return result;
			}

			techset_name parse_h1_name(const std::string& name)
			{
				techset_name result;
				auto tokens = utils::string::split(name, '_');
				if (tokens.size() > 1 && h1_prefixes.contains(tokens.front()))
				{
					result.prefix = tokens.front();
					tokens.erase(tokens.begin());
				}

				if (!tokens.empty())
				{
					result.kind = tokens.front();
					tokens.erase(tokens.begin());
				}

				for (const auto& token : tokens)
				{
					if (!is_layer_token(token))
					{
						result.features.insert(token);
						continue;
					}

					for (const auto& [feature, layer] : split_layer_token(token))
					{
						result.features.insert(std::format("L:{}{}", feature, layer));
					}
				}

				return result;
			}

			float token_weight(const std::string& token)
			{
				if (const auto weight = token_weights.find(token); weight != token_weights.end())
				{
					return weight->second;
				}

				if (token.starts_with("L:"))
				{
					const auto mode = token[2];
					return (mode == 'r' || mode == 'b' || mode == 't') && std::isdigit(token[3]) ? 8.0f : 3.0f;
				}

				return 1.0f;
			}

			float score(const techset_name& source, const techset_name& candidate)
			{
				auto result = 0.0f;
				for (const auto& token : candidate.features)
				{
					result += source.features.contains(token) ? token_weight(token) : -1.5f * token_weight(token);
				}

				for (const auto& token : source.features)
				{
					if (!candidate.features.contains(token))
					{
						result -= 0.5f * token_weight(token);
					}
				}

				return result;
			}

			bool has_dynamic_lit_techniques(const stock_techset& techset)
			{
				const auto& t = techset.techniques;
				return std::ranges::binary_search(t, static_cast<std::uint16_t>(target::TECHNIQUE_LIT_DIR_SHADOW_DFOG))
					&& std::ranges::binary_search(t, static_cast<std::uint16_t>(target::TECHNIQUE_LIT_SPOT_DFOG))
					&& std::ranges::binary_search(t, static_cast<std::uint16_t>(target::TECHNIQUE_LIT_SUN_DYNAMIC_BRANCHING_DFOG));
			}

			std::optional<std::string> select_with_prefix(const techset_name& source, const std::string& prefix)
			{
				const auto& catalog = get_catalog();
				const auto is_model = prefix == "m" || prefix == "mc";
				const auto require_dynamic_lit = source.kind == "l" && !is_model;

				const std::string* best{};
				auto best_score = std::numeric_limits<float>::lowest();
				for (const auto& [name, techset] : catalog.techsets)
				{
					if (!catalog.materials.contains(name))
					{
						continue;
					}

					const auto candidate = parse_h1_name(name);
					if (candidate.prefix != prefix || candidate.kind != source.kind)
					{
						continue;
					}

					if (is_model && candidate.features.contains("lmpb") && !source.features.contains("lmpb"))
					{
						continue;
					}

					auto candidate_score = score(source, candidate);
					if (require_dynamic_lit && !has_dynamic_lit_techniques(techset))
					{
						candidate_score -= 50.0f;
					}
					if (is_model && source.kind == "l" && !candidate.features.contains("sm"))
					{
						candidate_score -= 50.0f;
					}
					if (candidate_score > best_score || (candidate_score == best_score && best && name < *best))
					{
						best_score = candidate_score;
						best = &name;
					}
				}

				if (!best)
				{
					return {};
				}

				return *best;
			}
			std::string prefer_dfog_techset(const stock_catalog& catalog, std::string name)
			{
				static const std::unordered_map<std::string_view, std::string_view> replacements
				{
					{"wc_l_sm_lmpb_ndw_ua_b0c0n0sd0_cltrans_nocast", "wc_l_sm_lmpb_ndw_ua_b0c0n0sd0_cltrans_nocast_frt_aat"},
					{"wc_l_sm_lmpb_ndw_b0c0n0sd0_cltrans_nocast", "wc_l_sm_lmpb_ndw_b0c0n0sd0_cltrans"},
					{"wc_unlit_add_lin_ct_ndw_cltrans", "wc_unlit_cso_hss_add_lin_ct_ndw_cltrans"},
					{"wc_unlit_blend_lin_ct_ndw_cltrans", "wc_unlit_cso_hss_blend_lin_ct_ndw_cltrans"},
					{"wc_unlit_blend_lin_ct_ndw_ua_cltrans", "wc_unlit_cso_hss_blend_lin_ct_nofog_ndw_ua_cltrans"},
				};

				if (const auto it = replacements.find(name); it != replacements.end())
				{
					std::string target_name(it->second);
					if (catalog.techsets.contains(target_name) && catalog.materials.contains(target_name))
					{
						return target_name;
					}
				}

				return name;
			}
		}

		world_layers get_world_layers(const std::string& iw7_techset)
		{
			world_layers result{};
			std::set<int> layers, normals;
			for (const auto& token : utils::string::split(iw7_techset, '_'))
			{
				if (!is_layer_token(token))
				{
					continue;
				}

				for (const auto& [feature, layer] : split_layer_token(token))
				{
					layers.insert(layer);
					if (feature.starts_with('n'))
					{
						normals.insert(layer);
					}
				}
			}

			result.layer_count = static_cast<std::uint8_t>(layers.empty() ? 1 : *layers.rbegin() + 1);
			result.normal_count = static_cast<std::uint8_t>(normals.size());
			return result;
		}

		void set_h1_folder(const std::filesystem::path& folder)
		{
			h1_folder = folder;
		}

		void read_h1_zone(const std::string& zone_name, const std::function<void(const target::loaded_zone&)>& callback)
		{
			auto previous_files = game_files::exchange(open_h1_files());
			const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });
			with_h1_zone(zone_name, callback);
		}

		std::optional<std::string> read_h1_rawfile(const std::string& zone_name, const std::string& name)
		{
			auto previous_files = game_files::exchange(open_h1_files());
			const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

			std::optional<std::string> result;
			with_h1_zone(zone_name, [&](const target::loaded_zone& zone)
			{
				for (const auto& asset : zone.assets)
				{
					const auto* rawfile = static_cast<const target::RawFile*>(asset.header);
					if (asset.referenced || asset.type != target::ASSET_TYPE_RAWFILE || rawfile->name != name || !rawfile->buffer)
					{
						continue;
					}

					result = rawfile->compressedLen > 0
						? utils::compression::zlib::decompress(std::string(rawfile->buffer, rawfile->compressedLen))
						: std::string(rawfile->buffer, rawfile->len);
				}
			});

			return result;
		}

		std::string read_h1_pixel_shader(const std::string& name)
		{
			auto previous_files = game_files::exchange(open_h1_files());
			const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

			const auto& catalog = get_catalog();
			const auto owner = catalog.shaders.find(shader_key(target::ASSET_TYPE_PIXELSHADER, name));
			if (owner == catalog.shaders.end())
			{
				throw std::runtime_error(std::format("H1 pixel shader \"{}\" is in no techsets zone", name));
			}

			std::string result;
			with_h1_zone(owner->second, [&](const target::loaded_zone& zone)
			{
				for (const auto& asset : zone.assets)
				{
					if (asset.referenced || asset.type != target::ASSET_TYPE_PIXELSHADER || target::get_asset_name(asset.type, asset.header) != name)
					{
						continue;
					}

					const auto& program = static_cast<const target::MaterialPixelShader*>(asset.header)->prog.loadDef;
					result.assign(reinterpret_cast<const char*>(program.program), program.programSize);
				}
			});

			if (result.empty())
			{
				throw std::runtime_error(std::format("H1 pixel shader \"{}\" has no program", name));
			}

			return result;
		}

		std::optional<std::string> select(const std::string& iw7_techset)
		{
			auto previous_files = game_files::exchange(open_h1_files());
			const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

			const auto& catalog = get_catalog();
			if (const auto exact = catalog.techsets.find(iw7_techset); exact != catalog.techsets.end() && catalog.materials.contains(iw7_techset))
			{
				const auto parsed = parse_h1_name(iw7_techset);
				if (parsed.kind != "l" || parsed.prefix == "m" || parsed.prefix == "mc" || has_dynamic_lit_techniques(exact->second))
				{
					return prefer_dfog_techset(catalog, iw7_techset);
				}
			}

			const auto source = parse_iw7_name(iw7_techset);
			for (const auto& prefix : {source.prefix, source.prefix.empty() ? "wc"s : source.prefix == "mc" ? "m"s : source.prefix})
			{
				if (const auto result = select_with_prefix(source, prefix))
				{
					return prefer_dfog_techset(catalog, *result);
				}
			}

			return {};
		}

		void use(const std::string& techset, const std::string& material, const std::vector<std::uint16_t>& source_blends)
		{
			used_materials.insert_or_assign(material, used_material{techset, normalize_blends(source_blends)});
		}

		struct stock_zones::open_zone
		{
			std::shared_ptr<database> assets;
			std::unique_ptr<target::loaded_zone> zone;
			std::unordered_map<std::string, void*> headers;
		};

		stock_zones::stock_zones() = default;
		stock_zones::~stock_zones() = default;

		void* stock_zones::find(const std::string& zone_name, const std::int32_t type, const std::string& name)
		{
			auto& entry = this->zones_[zone_name];
			if (!entry)
			{
				entry = std::make_unique<open_zone>();
				auto previous_files = game_files::exchange(open_h1_files());
				const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });
				if (const auto path = game_files::find_zone(zone_name))
				{
					entry->assets = db_create();
					db_scope scope(*entry->assets);
					entry->zone = target::load_zone(*path);
					for (const auto& asset : entry->zone->assets)
					{
						if (!asset.referenced)
						{
							entry->headers.try_emplace(shader_key(asset.type, target::get_asset_name(asset.type, asset.header)), asset.header);
						}
					}
				}
			}

			const auto header = entry->headers.find(shader_key(type, name));
			return header == entry->headers.end() ? nullptr : header->second;
		}

		const target::MaterialTechniqueSet* stock_zones::find_techset(const std::string& name)
		{
			const auto& techsets = get_catalog_with_files().techsets;
			const auto owner = techsets.find(name);
			return owner == techsets.end() ? nullptr
				: static_cast<const target::MaterialTechniqueSet*>(this->find(owner->second.zone, target::ASSET_TYPE_TECHNIQUE_SET, name));
		}

		const stock_material* stock_zones::find_stock(const std::string& techset) const
		{
			const auto& catalog = get_catalog_with_files();
			const auto owner = catalog.techsets.find(techset);
			const auto candidates = catalog.materials.find(techset);
			if (owner == catalog.techsets.end() || candidates == catalog.materials.end())
			{
				return nullptr;
			}

			return choose_stock_material(candidates->second, techset, owner->second, {}, techset);
		}

		const target::Material* stock_zones::find_material(const std::string& techset)
		{
			const auto* stock = this->find_stock(techset);
			return stock ? static_cast<const target::Material*>(this->find(stock->zone, target::ASSET_TYPE_MATERIAL, stock->name)) : nullptr;
		}

		void stock_zones::dump_material(target::Material* material, const std::string& stock_techset)
		{
			const auto* stock = this->find_stock(stock_techset);
			db_scope scope(*this->zones_.at(stock->zone)->assets); // state bits index the tables of their zone
			target::material::dump(material);
		}

		std::string stock_zones::find_shader(const std::int32_t type, const std::string& name)
		{
			const auto& shaders = get_catalog_with_files().shaders;
			const auto owner = shaders.find(shader_key(type, name));
			auto* header = owner == shaders.end() ? nullptr : this->find(owner->second, type, name);
			if (!header)
			{
				return {};
			}

			const auto read = [](const auto* shader) { return std::string(reinterpret_cast<const char*>(shader->prog.loadDef.program), shader->prog.loadDef.programSize); };
			return type == target::ASSET_TYPE_VERTEXSHADER ? read(static_cast<const target::MaterialVertexShader*>(header))
				: read(static_cast<const target::MaterialPixelShader*>(header));
		}

		std::string stock_zones::find_pixel_shader(const std::string& name)
		{
			return this->find_shader(target::ASSET_TYPE_PIXELSHADER, name);
		}

		void stock_zones::dump_shaders(const target::MaterialTechniqueSet* techset)
		{
			std::map<std::string, std::set<std::string>> shader_zones;
			add_technique_shaders(get_catalog_with_files(), shader_zones, techset);
			for (const auto& [zone_name, keys] : shader_zones)
			{
				for (const auto& key : keys)
				{
					if (!this->dumped_shaders_.insert(key).second)
					{
						continue;
					}

					const auto separator = key.find('\t');
					const auto type = std::stoi(key.substr(0, separator));
					if (auto* shader = this->find(zone_name, type, key.substr(separator + 1)))
					{
						dump_shader(type, shader);
					}
				}
			}
		}

		void dump_used(const std::function<void(const std::string&, const target::Material*)>& convert)
		{
			const auto used = std::exchange(used_materials, {});
			if (used.empty())
			{
				return;
			}

			auto previous_files = game_files::exchange(open_h1_files());
			const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

			const auto& techsets = get_catalog();
			std::map<std::string, std::set<std::string>> techset_zones;
			std::map<std::string, std::vector<material_state>> state_zones;
			for (const auto& [material, entry] : used)
			{
				const auto owner = techsets.techsets.find(entry.techset);
				if (owner == techsets.techsets.end())
				{
					ZONETOOL_WARNING("H1 techset \"%s\" of material \"%s\" is in no techsets zone", entry.techset.data(), material.data());
					continue;
				}

				add_csv_row("techset", entry.techset, is_resident_zone(owner->second.zone));
				if (!is_resident_zone(owner->second.zone))
				{
					techset_zones[owner->second.zone].insert(entry.techset);
				}

				const auto candidates = techsets.materials.find(entry.techset);
				if (candidates == techsets.materials.end() || candidates->second.empty())
				{
					ZONETOOL_WARNING("H1 techset \"%s\" of material \"%s\" has no stock material", entry.techset.data(), material.data());
					continue;
				}

				const auto* stock = choose_stock_material(candidates->second, entry.techset, owner->second, entry.blends, material);
				if (stock)
				{
					state_zones[stock->zone].emplace_back(entry.techset, material, stock->name);
				}
			}

			std::set<std::string> zones;
			for (const auto& zone : techset_zones | std::views::keys)
			{
				zones.insert(zone);
			}
			for (const auto& zone : state_zones | std::views::keys)
			{
				zones.insert(zone);
			}

			std::map<std::string, std::set<std::string>> shader_zones;
			for (const auto& zone_name : zones)
			{
				with_h1_zone(zone_name, [&](const target::loaded_zone& zone)
				{
					const auto& dump_techsets = techset_zones[zone_name];
					std::unordered_map<std::string, target::Material*> materials;
					for (const auto& asset : zone.assets)
					{
						if (asset.referenced)
						{
							continue;
						}

						if (asset.type == target::ASSET_TYPE_MATERIAL)
						{
							const auto material = static_cast<target::Material*>(asset.header);
							materials.try_emplace(material->name, material);
						}
						else if (asset.type == target::ASSET_TYPE_TECHNIQUE_SET)
						{
							const auto techset = static_cast<target::MaterialTechniqueSet*>(asset.header);
							if (dump_techsets.contains(techset->name))
							{
								target::techset::dump(techset);
								add_technique_shaders(techsets, shader_zones, techset);
							}
						}
					}

					for (const auto& state : state_zones[zone_name])
					{
						const auto stock = materials.find(state.stock_material);
						if (stock == materials.end())
						{
							ZONETOOL_WARNING("H1 material \"%s\" is missing in zone \"%s\"", state.stock_material.data(), zone_name.data());
							continue;
						}

						convert(state.material, stock->second);
					}
				});
			}

			for (const auto& [zone_name, keys] : shader_zones)
			{
				with_h1_zone(zone_name, [&](const target::loaded_zone& zone)
				{
					for (const auto& asset : zone.assets)
					{
						if (!asset.referenced && is_shader_type(asset.type)
							&& keys.contains(shader_key(asset.type, target::get_asset_name(asset.type, asset.header))))
						{
							dump_shader(asset.type, asset.header);
						}
					}
				});
			}
		}
	}
}
