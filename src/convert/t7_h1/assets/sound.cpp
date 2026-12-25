#include <std_include.hpp>
#include "sound.hpp"
#include "sound/alias.hpp"
#include "sound/rooms.hpp"

#include <t7_iw7/assets/sound.hpp>

#include <utils/string.hpp>

namespace zonetool::t7::converter::h1::sound
{
	namespace
	{
		std::map<std::string, alias::sound_list> wanted;

		std::optional<played_sound> want(const std::string& alias, const std::optional<iw7::sound::played_sound>& played)
		{
			if (!played)
			{
				return {};
			}

			wanted.try_emplace(played->name, played->name, utils::string::to_lower(alias), played->loop);
			return played_sound{played->name, played->loop, played->range};
		}
	}

	std::optional<played_sound> use(const std::string& alias, const bool loop)
	{
		return want(alias, alias.empty() ? std::nullopt : iw7::sound::use(alias, loop));
	}

	std::string use_once(const std::string& alias)
	{
		const auto played = want(alias, alias.empty() ? std::nullopt : iw7::sound::use_once(alias));
		return played ? played->name : "";
	}

	std::string use(const std::string& alias)
	{
		const auto played = use(alias, false);
		return played ? played->name : "";
	}

	std::vector<std::string> used()
	{
		std::vector<std::string> names;
		std::ranges::copy(wanted | std::views::keys, std::back_inserter(names));
		return names;
	}

	std::optional<std::string> use_room(const map_source& source, const std::string& room)
	{
		return rooms::use(source, room);
	}

	bool has_map_zone(const map_source& source)
	{
		return rooms::find_default(source) != nullptr;
	}

	void dump(const map_source& source)
	{
		rooms::dump(source);

		std::set<std::string> done;
		auto dumped = 0u;
		for (auto next = wanted.begin(); next != wanted.end();)
		{
			const auto sound = next->second;
			done.insert(sound.name);
			dumped += alias::dump(sound, [](const std::string& secondary) { return use(secondary, false).has_value(); });
			next = std::ranges::find_if(wanted, [&](const auto& entry) { return !done.contains(entry.first); });
		}

		ZONETOOL_INFO("sound: %u of %zu sounds converted", dumped, wanted.size());
		alias::finish();
		wanted.clear();
	}

	void clear()
	{
		wanted.clear();
		rooms::clear();
	}
}
