#include <std_include.hpp>
#include "keybinds.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void keybinds::walk(Walk walk, Keybinds& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0u; i < asset.entryCount; i++)
			{
				walk.string(entries[i].name);
			}
		}

		if (const auto commands = walk.array(asset.commands, asset.commandCount, 7))
		{
			for (auto i = 0u; i < asset.commandCount; i++)
			{
				walk.string(commands[i].name);
				walk.string(commands[i].unknown8);
				walk.string(commands[i].unknown10);
			}
		}

		for (auto& string : asset.unknown30)
		{
			walk.string(string);
		}
	}

	template class walked_asset<keybinds, Keybinds, ASSET_TYPE_KEYBINDS>;
}
