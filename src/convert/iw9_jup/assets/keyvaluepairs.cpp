#include <std_include.hpp>

#include "../include.hpp"
#include "keyvaluepairs.hpp"

namespace zonetool::iw9::converter::jup::keyvaluepairs
{
	namespace
	{
		void add_xpak_names(std::vector<std::string>& names, std::string name)
		{
			if (name.ends_with("_shader_default"))
			{
				return;
			}

			if (name.starts_with("mp22"))
			{
				name.replace(0, 4, "mp23");
			}

			names.emplace_back(name);
			if (name.ends_with("_ccs"))
			{
				names.emplace_back(name + "_cdn");
			}
		}
	}

	void dump(KeyValuePairs* asset)
	{
		utils::memory::allocator allocator;

		std::vector<zonetool::jup::KeyValuePair> pairs;
		for (auto i = 0; i < asset->numVariables; i++)
		{
			const auto& pair = asset->keyValuePairs[i];
			if (pair.keyHash != zonetool::jup::KVP_XPAK_READ || !pair.value)
			{
				pairs.emplace_back(zonetool::jup::KeyValuePair{pair.keyHash, pair.value});
				continue;
			}

			std::vector<std::string> names;
			add_xpak_names(names, pair.value);
			for (const auto& name : names)
			{
				pairs.emplace_back(zonetool::jup::KeyValuePair{pair.keyHash, allocator.duplicate_string(name)});
			}
		}

		zonetool::jup::KeyValuePairs converted{};
		converted.name.value = asset->name.value;
		converted.numVariables = static_cast<int>(pairs.size());
		converted.keyValuePairs = pairs.data();

		zonetool::jup::key_value_pairs::dump(&converted);
		add_csv_row(zonetool::jup::type_to_string(zonetool::jup::ASSET_TYPE_KEY_VALUE_PAIRS), zonetool::jup::get_asset_name(zonetool::jup::ASSET_TYPE_KEY_VALUE_PAIRS, &converted));
	}
}
