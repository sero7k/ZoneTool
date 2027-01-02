#include <std_include.hpp>
#include "stock.hpp"

#include <t7/zone/loader.hpp>

namespace zonetool::h1::converter::t7::stock
{
	namespace
	{
		namespace target = zonetool::t7;

		std::vector<std::unique_ptr<target::loaded_zone>> zones;
		std::unordered_map<std::string, shell> shells;
		std::unordered_map<std::string, const target::loaded_zone*> loaded;

		constexpr std::array shell_zones{"core_common", "mp_banzai", "mp_kung_fu", "core_frontend", "mp_aerospace", "mp_nuketown_x", "mp_freerun_01", "core_pre_gfx"};

		const target::loaded_zone& load_zone(const std::string& name)
		{
			if (const auto known = loaded.find(name); known != loaded.end())
			{
				return *known->second;
			}

			auto zone = target::load_zone(get_t7_folder() / "zone" / std::format("{}.ff", name));
			for (const auto& asset : zone->assets)
			{
				if (asset.type == target::ASSET_TYPE_TECHNIQUE_SET)
				{
					const auto* techset = static_cast<const target::MaterialTechniqueSet*>(asset.header);
					if (techset->name && techset->name[0] != ',')
					{
						auto& entry = shells[techset->name];
						entry.techset = entry.techset ? entry.techset : techset;
					}
				}
				else if (asset.type == target::ASSET_TYPE_MATERIAL)
				{
					const auto* material = static_cast<const target::Material*>(asset.header);
					if (material->techniqueSet && material->techniqueSet->name)
					{
						const std::string_view techset = material->techniqueSet->name;
						auto& entry = shells[std::string(techset.substr(techset.starts_with(',')))];
						entry.material = entry.material ? entry.material : material;
					}
				}
			}

			loaded.emplace(name, zone.get());
			zones.push_back(std::move(zone));
			return *zones.back();
		}
	}

	const void* find_first(const target::XAssetType type, const std::function<bool(const void* header)>& matches)
	{
		for (const auto* zone_name : shell_zones)
		{
			load_zone(zone_name);
			for (const auto& zone : zones)
			{
				const auto found = std::ranges::find_if(zone->assets, [&](const target::loaded_asset& asset) { return asset.type == type && asset.header && matches(asset.header); });
				if (found != zone->assets.end())
				{
					return found->header;
				}
			}
		}

		return nullptr;
	}

	const void* find_asset(const target::XAssetType type, const std::string& name)
	{
		for (const auto* zone_name : {"core_common", "core_patch"})
		{
			const auto& assets = load_zone(zone_name).assets;
			const auto found = std::ranges::find_if(assets, [&](const target::loaded_asset& asset)
			{
				return asset.type == type && asset.header && target::get_asset_name(type, asset.header) == name;
			});
			if (found != assets.end())
			{
				return found->header;
			}
		}

		return nullptr;
	}

	std::optional<shell> find_shell(const std::string& techset_name)
	{
		const auto is_complete = [&techset_name]
		{
			const auto found = shells.find(techset_name);
			return found != shells.end() && found->second.techset && found->second.material;
		};
		for (const auto* zone : shell_zones)
		{
			if (is_complete())
			{
				break;
			}

			load_zone(zone);
		}

		return is_complete() ? std::optional(shells.at(techset_name)) : std::nullopt;
	}
}
