#include <std_include.hpp>
#include "output.hpp"

#include <t7/zone/loader.hpp>

namespace zonetool::h1::converter::t7
{
	namespace
	{
		namespace target = zonetool::t7;

		struct written_asset
		{
			target::XAssetType type;
			std::string name;
			std::set<std::string> references;
		};

		std::vector<written_asset> written_assets;
		std::set<std::pair<target::XAssetType, std::string>> written_names;
		std::set<std::pair<target::BGCacheTypes, std::string>> run_time_assets;
		std::string lost_parts;
		std::filesystem::path t7_folder;

		std::set<std::string> find_names(const std::string& data)
		{
			std::set<std::string> names;
			std::size_t start = 0;
			for (std::size_t i = 0; i <= data.size(); i++)
			{
				if (i < data.size() && data[i] >= ' ' && data[i] <= '~' && data[i] != '"')
				{
					continue;
				}

				if (i - start >= 3)
				{
					names.insert(data[start] == ',' ? data.substr(start + 1, i - start - 1) : data.substr(start, i - start));
				}

				start = i + 1;
			}

			return names;
		}

		bool is_map_part(const target::XAssetType type)
		{
			return type == target::ASSET_TYPE_GFXWORLD || type == target::ASSET_TYPE_CLIPMAP || type == target::ASSET_TYPE_COMWORLD
				|| type == target::ASSET_TYPE_GAMEWORLD || type == target::ASSET_TYPE_MAP_ENTS;
		}

		bool needs_user(const target::XAssetType type)
		{
			return type == target::ASSET_TYPE_TECHNIQUE_SET || type == target::ASSET_TYPE_IMAGE || type == target::ASSET_TYPE_XMODELMESH
				|| type == target::ASSET_TYPE_MATERIAL || type == target::ASSET_TYPE_XMODEL;
		}

		int get_order(const target::XAssetType type) // the T7 writer inlines a referenced asset listed after its user
		{
			switch (type)
			{
			case target::ASSET_TYPE_TECHNIQUE_SET: return 0;
			case target::ASSET_TYPE_IMAGE: return 1;
			case target::ASSET_TYPE_XMODELMESH: return 2;
			case target::ASSET_TYPE_MATERIAL: return 3;
			case target::ASSET_TYPE_XMODEL: return 4;
			case target::ASSET_TYPE_KEYVALUEPAIRS: return 5;
			case target::ASSET_TYPE_LOCALIZE_ENTRY: return 6;
			case target::ASSET_TYPE_MAP_ENTS: return 7;
			case target::ASSET_TYPE_COMWORLD: return 8;
			case target::ASSET_TYPE_CLIPMAP: return 9;
			case target::ASSET_TYPE_GAMEWORLD: return 10;
			case target::ASSET_TYPE_GFXWORLD: return 11;
			default: return 12;
			}
		}

		bool is_root(const written_asset& asset, const bool is_map)
		{
			return !is_map || !needs_user(asset.type) || asset.name.starts_with("compass_map_")
				|| run_time_assets.contains({target::BGCACHE_XMODEL, asset.name});
		}

		std::vector<const written_asset*> find_used(const bool is_map)
		{
			std::unordered_multimap<std::string, const written_asset*> by_name;
			std::vector<const written_asset*> used;
			std::unordered_set<const written_asset*> found;
			for (const auto& asset : written_assets)
			{
				by_name.emplace(asset.name, &asset);
				if (is_root(asset, is_map))
				{
					used.push_back(&asset);
					found.insert(&asset);
				}
			}

			for (std::size_t i = 0; i < used.size(); i++)
			{
				for (const auto& reference : used[i]->references)
				{
					const auto [first, last] = by_name.equal_range(reference);
					for (auto entry = first; entry != last; ++entry)
					{
						if (found.insert(entry->second).second)
						{
							used.push_back(entry->second);
						}
					}
				}
			}

			std::ranges::stable_sort(used, {}, [](const written_asset* asset) { return get_order(asset->type); });
			return used;
		}

		void dump_run_time_assets(const std::string& zone_name)
		{
			std::vector<target::BGCacheInfo> entries;
			for (const auto& [type, name] : run_time_assets)
			{
				auto& entry = entries.emplace_back();
				entry.type = type;
				name.copy(entry.name, sizeof(entry.name) - 1);
			}

			if (!entries.empty())
			{
				target::BGCache cache{zone_name.data(), entries.data(), static_cast<std::int32_t>(entries.size())};
				write_asset(target::ASSET_TYPE_BG_CACHE, &cache, zone_name);
			}
		}
	}

	void write_asset(const target::XAssetType type, void* header, const std::string& name)
	{
		try
		{
			const auto data = target::write_converted_asset_file({type, header});

			filesystem::file file(target::get_asset_file_path(type, name));
			file.open("wb");
			file.write(data);
			file.close();

			written_assets.emplace_back(type, name, type == target::ASSET_TYPE_IMAGE ? std::set<std::string>{} : find_names(data));
		}
		catch (const std::exception& e)
		{
			ZONETOOL_ERROR("Failed to write %s \"%s\": %s", target::type_to_string(type), name.data(), e.what());
			if (is_map_part(type))
			{
				lost_parts += std::format(" {}", target::type_to_string(type));
			}
		}
	}

	void write_stream(const std::uint64_t key, const std::string& data)
	{
		filesystem::file file(std::format("streams/{:016x}.bin", key));
		file.open("wb");
		file.write(data);
		file.close();
	}

	bool mark_written(const target::XAssetType type, const std::string& name)
	{
		return written_names.emplace(type, name).second;
	}

	void add_run_time_asset(const target::BGCacheTypes type, const std::string& name)
	{
		run_time_assets.emplace(type, name);
	}

	const std::filesystem::path& get_t7_folder()
	{
		return t7_folder;
	}

	void output::set_t7_folder(const std::filesystem::path& folder)
	{
		t7_folder = folder;
	}

	void output::finish(const std::string& zone_name, const bool is_map)
	{
		dump_run_time_assets(zone_name);
		const auto lost = std::exchange(lost_parts, {});
		if (!lost.empty())
		{
			throw std::runtime_error(std::format("zone \"{}\" is not usable, not written:{}", zone_name, lost));
		}

		std::string text = "template,mp_nuketown_x\n";
		const auto used = find_used(is_map);
		for (const auto* asset : used)
		{
			text += std::format("{},{}\n", target::type_to_string(asset->type), asset->name);
		}

		filesystem::file csv(std::format("zone_source/{}.csv", zone_name));
		csv.open("wb");
		csv.write(text);
		csv.close();

		ZONETOOL_INFO("zone \"%s\": %zu of %zu written assets are used", zone_name.data(), used.size(), written_assets.size());
		written_assets.clear();
		written_names.clear();
		run_time_assets.clear();
	}
}
