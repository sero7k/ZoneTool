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

		void load_zone(const std::string_view name)
		{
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

			zones.push_back(std::move(zone));
		}
	}

	std::optional<shell> find_shell(const std::string& techset_name)
	{
		constexpr std::array shell_zones{"core_common", "mp_banzai", "mp_kung_fu", "mp_common", "mp_aerospace"};
		const auto is_complete = [&techset_name]
		{
			const auto found = shells.find(techset_name);
			return found != shells.end() && found->second.techset && found->second.material;
		};
		while (!is_complete() && zones.size() < shell_zones.size())
		{
			load_zone(shell_zones[zones.size()]);
		}

		return is_complete() ? std::optional(shells.at(techset_name)) : std::nullopt;
	}
}
