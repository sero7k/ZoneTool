#include <std_include.hpp>
#include "entities.hpp"

#include <utils/string.hpp>

#include <xsk/gsc/engine/h1.hpp>

namespace zonetool::h1::converter::t7::mapents
{
	namespace
	{
		std::string get_key_name(std::string key)
		{
			static const xsk::gsc::h1::context tokens{xsk::gsc::instance::server};
			if (key.starts_with("0 ")) // not in the token table
			{
				key.erase(0, 2);
			}

			std::erase(key, '"');
			return utils::string::to_lower(utils::string::is_numeric(key) ? tokens.token_name(std::strtoul(key.data(), nullptr, 10)) : key);
		}
	}

	entity::entity(const std::initializer_list<std::pair<std::string, std::string>> keys) : keys_(keys)
	{
	}

	const std::string& entity::get(const std::string_view key) const
	{
		static const std::string empty;
		const auto found = std::ranges::find(this->keys_, key, &std::pair<std::string, std::string>::first);
		return found != this->keys_.end() ? found->second : empty;
	}

	bool entity::is(const std::string_view key, const std::string_view value) const
	{
		return this->get(key) == value;
	}

	void entity::set(const std::string& key, const std::string& value)
	{
		const auto found = std::ranges::find(this->keys_, key, &std::pair<std::string, std::string>::first);
		if (found != this->keys_.end())
		{
			found->second = value;
			return;
		}

		this->keys_.emplace_back(key, value);
	}

	void entity::erase(const std::string_view key)
	{
		std::erase_if(this->keys_, [&](const auto& entry) { return entry.first == key; });
	}

	vector entity::get_vector(const std::string_view key) const
	{
		vector value{};
		std::istringstream stream(this->get(key));
		stream >> value[0] >> value[1] >> value[2];
		return value;
	}

	std::string entity::make_text() const
	{
		std::string text = "{\n";
		for (const auto& [key, value] : this->keys_)
		{
			text += std::format("\"{}\" \"{}\"\n", key, value);
		}

		return text + "}\n";
	}

	std::string make_text(const vector& value)
	{
		return std::format("{} {} {}", value[0], value[1], value[2]);
	}

	float get_distance(const vector& a, const vector& b)
	{
		return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
	}

	std::vector<entity> read_entities(const MapEnts* asset)
	{
		std::vector<entity> entities;
		if (!asset || !asset->entityString)
		{
			return entities;
		}

		std::istringstream stream(asset->entityString);
		for (std::string line; std::getline(stream, line);)
		{
			if (line.starts_with('{'))
			{
				entities.emplace_back();
				continue;
			}

			const auto end = line.rfind('"');
			const auto begin = end != std::string::npos && end ? line.rfind('"', end - 1) : std::string::npos;
			if (begin != std::string::npos && begin && !entities.empty())
			{
				entities.back().set(get_key_name(line.substr(0, begin - 1)), line.substr(begin + 1, end - begin - 1));
			}
		}

		return entities;
	}
}
