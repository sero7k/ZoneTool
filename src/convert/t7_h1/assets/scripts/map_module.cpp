#include <std_include.hpp>
#include "map_module.hpp"
#include "maps/maps.hpp"

namespace zonetool::t7::converter::h1::scripts::map_module
{
	namespace
	{
		std::optional<output> made;

		bool has_script(const map_source& source, const std::string& name)
		{
			return std::ranges::any_of(source.others, [&](const std::pair<std::int32_t, const void*>& asset)
			{
				const auto* script = asset.first == ASSET_TYPE_SCRIPTPARSETREE ? static_cast<const ScriptParseTree*>(asset.second) : nullptr;
				return script && script->name && name == script->name;
			});
		}
	}

	const map_module* find(const map_source& source)
	{
		const std::array modules{&metro, &mountain, &nuketown_x};
		const auto found = std::ranges::find_if(modules, [&](const map_module* module) { return has_script(source, module->script); });
		return found == modules.end() ? nullptr : *found;
	}

	const output& get(const map_source& source)
	{
		if (!made)
		{
			const auto* module = find(source);
			made = module ? module->make(source) : output{};
		}

		return *made;
	}

	void clear()
	{
		made.reset();
	}
}
