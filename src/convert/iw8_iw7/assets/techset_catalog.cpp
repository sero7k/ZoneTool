#include <std_include.hpp>

#include "../include.hpp"
#include "techset_catalog.hpp"

#include <iw7/assets/techset.hpp>

#include <io/game_files.hpp>

#include <utils/io.hpp>
#include <utils/string.hpp>

namespace zonetool::iw8::converter::iw7::techset_catalog
{
	namespace
	{
		namespace target = zonetool::iw7;

		using catalog = std::unordered_map<std::string, catalog_entry>;
		using weighted_names = std::vector<std::pair<std::string, unsigned int>>; // name, penalty

		std::filesystem::path iw7_zone_folder;
		std::map<std::string, opened_zone> opened_zones;
		std::map<std::pair<std::string, bool>, std::optional<techset_template>> found_templates;

		bool is_common_zone(const std::string& zone)
		{
			return zone == "techsets_common" || zone == "techsets_common_mp" || zone == "techsets_common_core_mp" || zone == "techsets_global_core_mp";
		}

		unsigned int get_zone_rank(const std::string& zone)
		{
			return is_common_zone(zone) ? 0 : zone == "techsets_mp_afghan" ? 1 : 2;
		}

		std::vector<std::string> list_techset_zones()
		{
			std::vector<std::string> zones;
			for (const auto& entry : std::filesystem::directory_iterator(iw7_zone_folder))
			{
				const auto name = entry.path().stem().string();
				if (entry.path().extension() == ".ff" && name.starts_with("techsets_"))
				{
					zones.emplace_back(name);
				}
			}

			std::ranges::sort(zones, {}, [](const std::string& zone) { return std::make_pair(get_zone_rank(zone), zone); });
			return zones;
		}

		std::filesystem::path get_zone_path(const std::string& zone)
		{
			return iw7_zone_folder / (zone + ".ff");
		}

		bool is_template(const target::Material* material)
		{
			return material->name && material->techniqueSet && material->techniqueSet->name && material->name[0] != '$'
				&& !std::string_view(material->name).contains("default");
		}

		unsigned int get_template_score(const target::Material* material)
		{
			return (material->constantCount ? 2 : 0) + (material->stateFlags & target::STATE_FLAG_CULL_BACK ? 1 : 0);
		}

		void scan_zone(const std::string& zone_name, catalog& entries)
		{
			std::map<std::pair<std::string, bool>, const target::Material*> templates;
			const auto opened = open_zone(zone_name);
			for (const auto& asset : opened.zone->assets)
			{
				if (asset.referenced)
				{
					continue;
				}

				if (asset.type == target::ASSET_TYPE_TECHNIQUE_SET)
				{
					entries.try_emplace(static_cast<const target::MaterialTechniqueSet*>(asset.header)->name, catalog_entry{zone_name});
					continue;
				}

				const auto* material = static_cast<const target::Material*>(asset.header);
				if (asset.type != target::ASSET_TYPE_MATERIAL || !is_template(material))
				{
					continue;
				}

				auto& best = templates[{material->techniqueSet->name, (material->stateFlags & target::STATE_FLAG_DECAL) != 0}];
				if (!best || get_template_score(material) > get_template_score(best))
				{
					best = material;
				}
			}

			for (const auto& [key, material] : templates)
			{
				const auto entry = entries.find(key.first);
				if (entry != entries.end() && entry->second.templates[key.second].material.empty())
				{
					entry->second.templates[key.second] = {zone_name, material->name};
				}
			}
		}

		bool has_template(const catalog_entry& entry)
		{
			return std::ranges::any_of(entry.templates, [](const template_source& source) { return !source.material.empty(); });
		}

		catalog scan_zones(const std::vector<std::string>& zones)
		{
			ZONETOOL_INFO("Reading IW7 stock techsets from %zu zones...", zones.size());

			catalog entries;
			for (const auto& zone : zones)
			{
				try
				{
					scan_zone(zone, entries);
				}
				catch (const std::exception& e)
				{
					ZONETOOL_WARNING("Skipped IW7 zone \"%s\": %s", zone.data(), e.what());
				}
			}

			std::erase_if(entries, [](const auto& entry) { return !has_template(entry.second); });
			return entries;
		}

		catalog load_catalog()
		{
			if (!std::filesystem::is_directory(iw7_zone_folder))
			{
				ZONETOOL_WARNING("IW7 zone folder \"%s\" is missing, set -target_path to use all stock techsets", iw7_zone_folder.string().data());
				return {};
			}

			const auto zones = list_techset_zones();
			std::string data = "iw7 stock techsets 1\n";
			for (const auto& zone : zones)
			{
				data += std::format("zone {} {}\n", zone, std::filesystem::file_size(get_zone_path(zone)));
			}

			catalog entries;
			const auto cache_path = filesystem::get_cache_path("iw7_stock_techsets.txt");
			if (std::string cached; utils::io::read_file(cache_path, &cached) && cached.starts_with(data))
			{
				std::istringstream stream(cached.substr(data.size()));
				for (std::string line; std::getline(stream, line);)
				{
					const auto fields = utils::string::split(line, '\t');
					if (fields.size() == 5)
					{
						auto& entry = entries.try_emplace(fields[1], catalog_entry{fields[0]}).first->second;
						entry.templates[fields[2] == "1"] = {fields[3], fields[4]};
					}
				}

				return entries;
			}

			entries = scan_zones(zones);
			for (const auto& [techset, entry] : entries)
			{
				for (const auto is_decal : {false, true})
				{
					const auto& source = entry.templates[is_decal];
					if (!source.material.empty())
					{
						data += std::format("{}\t{}\t{:d}\t{}\t{}\n", entry.zone, techset, is_decal, source.zone, source.material);
					}
				}
			}

			utils::io::write_file(cache_path, data);
			return entries;
		}

		const catalog& get_catalog()
		{
			static const auto entries = load_catalog();
			return entries;
		}

		std::optional<techset_template> load_template(const std::string& name, const bool is_decal)
		{
			const auto entry = get_catalog().find(name);
			if (entry == get_catalog().end())
			{
				ZONETOOL_WARNING("IW7 techset \"%s\" has no stock material in a techsets zone", name.data());
				return {};
			}

			const auto& templates = entry->second.templates;
			const auto& source = templates[templates[is_decal].material.empty() ? !is_decal : is_decal];
			auto opened = opened_zones.find(source.zone);
			if (opened == opened_zones.end())
			{
				opened = opened_zones.emplace(source.zone, open_zone(source.zone)).first;
			}

			for (const auto& asset : opened->second.zone->assets)
			{
				const auto material = static_cast<target::Material*>(asset.header);
				if (!asset.referenced && asset.type == target::ASSET_TYPE_MATERIAL && source.material == material->name)
				{
					return techset_template{entry->second.zone, is_common_zone(entry->second.zone), &opened->second, material};
				}
			}

			return {};
		}

		weighted_names get_layer_tokens(const world_layer& layer)
		{
			if (layer.multiplies_color)
			{
				return {{"_m#c#", 0}};
			}

			const auto normals = layer.adds_normal ? weighted_names{{"nal#", 0}, {"nl#", 100}} : weighted_names{{"nl#", 0}};
			const auto weights = layer.uses_height ? weighted_names{{"v#p#", 0}, {"v#pa#", 0}}
				: layer.uses_mask ? weighted_names{{"pa#", 0}} : weighted_names{{"p#", 0}, {"pa#", 0}};

			weighted_names result;
			for (const auto& [occlusion, occlusion_penalty] : weighted_names{{"ol#", 0}, {"o#", 0}, {"", 10}})
			{
				for (const auto& [normal, normal_penalty] : normals)
				{
					for (const auto& [weight, weight_penalty] : weights)
					{
						result.emplace_back("_b#c#s#" + occlusion + normal + weight, occlusion_penalty + normal_penalty + weight_penalty);
					}
				}
			}

			return result;
		}

		std::string find_layered_world_name(const std::vector<world_layer>& layers, const bool is_decal)
		{
			auto names = is_decal ? weighted_names{{"w_l_sm_blend", 0}}
				: weighted_names{{"w_l_sm_replace_r0c0s0o0nl0p0", 0}, {"w_l_sm_replace_r0c0s0nl0p0", 10}};
			for (std::size_t layer = is_decal ? 0 : 1; layer < layers.size(); layer++)
			{
				weighted_names extended;
				for (auto [tokens, token_penalty] : get_layer_tokens(layers[layer]))
				{
					std::ranges::replace(tokens, '#', static_cast<char>('0' + layer));
					for (const auto& [name, penalty] : names)
					{
						extended.emplace_back(name + tokens, penalty + token_penalty);
					}
				}

				names = std::move(extended);
			}

			std::string best_name;
			std::pair best_score{std::numeric_limits<unsigned int>::max(), 0u};
			for (const auto& [name, penalty] : names)
			{
				const auto entry = get_catalog().find(name);
				if (entry == get_catalog().end())
				{
					continue;
				}

				if (const std::pair score{penalty, get_zone_rank(entry->second.zone)}; score < best_score)
				{
					best_name = name;
					best_score = score;
				}
			}

			return best_name;
		}

		void set_decal_offset(target::GfxStateBits& state, const bool is_decal)
		{
			if ((state.loadBits[1] & target::GFXS1_POLYGON_OFFSET_MASK) > target::GFXS1_POLYGON_OFFSET_1)
			{
				return;
			}

			state.loadBits[1] = (state.loadBits[1] & ~target::GFXS1_POLYGON_OFFSET_MASK) | (is_decal << target::GFXS1_POLYGON_OFFSET_SHIFT);
			state.rasterizerState = static_cast<unsigned char>((state.rasterizerState & ~target::RASTERIZER_STATE_POLYGON_OFFSET_MASK)
				| (is_decal << target::RASTERIZER_STATE_POLYGON_OFFSET_SHIFT));
		}
	}

	void set_iw7_folder(const std::filesystem::path& folder)
	{
		iw7_zone_folder = folder / "zone";
	}

	opened_zone open_zone(const std::string& name)
	{
		auto previous_files = game_files::exchange(game_files::open_folder(iw7_zone_folder));
		const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

		opened_zone result{db_create()};
		db_scope scope(*result.assets);
		result.zone = target::load_zone(get_zone_path(name));
		return result;
	}

	std::string get_layered_world_name(const std::vector<world_layer>& layers, const bool is_decal)
	{
		static std::map<std::pair<std::vector<world_layer>, bool>, std::string> names;
		const auto [name, inserted] = names.try_emplace({layers, is_decal});
		if (inserted)
		{
			name->second = find_layered_world_name(layers, is_decal);
		}

		return name->second;
	}

	const techset_template* find(const std::string& name, const bool is_decal)
	{
		const auto [found, inserted] = found_templates.try_emplace({name, is_decal});
		if (inserted)
		{
			found->second = load_template(name, is_decal);
		}

		return found->second ? &*found->second : nullptr;
	}

	void dump_states(const techset_template& stock, const std::string& material_name, const unsigned char state_flags)
	{
		db_scope scope(*stock.source->assets);

		auto material = *stock.material;
		std::vector states(material.stateBitsTable, material.stateBitsTable + material.stateBitsCount);
		for (auto& state : states)
		{
			set_decal_offset(state, (state_flags & target::STATE_FLAG_DECAL) != 0);
		}

		material.stateFlags = state_flags;

		const std::string techset_name = material.techniqueSet->name;
		target::techset::dump_stateinfo(techset_name, material_name, &material);
		target::techset::dump_statebits(techset_name, material_name, material.stateBitsEntry);
		target::techset::dump_statebits_map(techset_name, material_name, states.data(), material.stateBitsCount);
		target::techset::dump_constant_buffer_indexes(techset_name, material_name, material.constantBufferIndex);
		target::techset::dump_constant_buffer_def_array(techset_name, material_name, material.constantBufferCount, material.constantBufferTable);
	}

	void release()
	{
		found_templates.clear();
		opened_zones.clear();
	}
}
