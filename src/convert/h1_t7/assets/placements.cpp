#include <std_include.hpp>
#include "map_script.hpp"
#include "placements.hpp"

namespace zonetool::h1::converter::t7::placements
{
	namespace
	{
		struct placement
		{
			std::string kind; // function that makes it
			geometry::vec3 origin{};
			geometry::vec3 angles{};
			std::map<std::string, std::string> values;

			std::string get_text(const std::string& key) const
			{
				const auto value = this->values.find(key);
				return value != this->values.end() ? value->second : "";
			}

			float get_number(const std::string& key) const
			{
				return std::strtof(this->get_text(key).data(), nullptr);
			}
		};

		std::vector<placement> read_placements(const std::string& source)
		{
			static const std::regex creation(R"re(= \S*::(create\w+)\()re", std::regex::icase);
			static const std::regex place(R"re(set_origin_and_angles\( \( (\S+), (\S+), (\S+) \), \( (\S+), (\S+), (\S+) \) \))re", std::regex::icase);
			static const std::regex value(R"re(\.v\["(\w+)"\] = "?([^";]*)"?;)re");
			std::vector<placement> result;
			std::istringstream stream(source);
			for (std::string line; std::getline(stream, line);)
			{
				std::smatch match;
				if (std::regex_search(line, match, creation))
				{
					result.emplace_back().kind = match[1].str();
				}
				else if (!result.empty() && std::regex_search(line, match, place))
				{
					for (auto axis = 0; axis < 3; axis++)
					{
						result.back().origin[axis] = std::strtof(match[1 + axis].str().data(), nullptr);
						result.back().angles[axis] = std::strtof(match[4 + axis].str().data(), nullptr);
					}
				}
				else if (!result.empty() && std::regex_search(line, match, value))
				{
					result.back().values[match[1].str()] = match[2].str();
				}
			}

			return result;
		}

		std::map<std::string, std::string> read_effect_names(const std::string& source)
		{
			static const std::regex effect(R"re(_effect\["([^"]+)"\] = loadfx\( "([^"]+)" \))re", std::regex::icase);
			std::map<std::string, std::string> names;
			for (std::sregex_iterator match(source.begin(), source.end(), effect), end; match != end; ++match)
			{
				names.emplace((*match)[1].str(), (*match)[2].str());
			}

			return names;
		}

		list read_list(const std::string& map_name)
		{
			const auto names = read_effect_names(map_script::read(std::format("maps/mp/{}_fx", map_name)));
			list result;
			std::map<std::string, std::uint32_t> left_out;
			for (const auto& source : read_placements(map_script::read(std::format("maps/createfx/{}_fx", map_name))))
			{
				const auto name = names.find(source.get_text("fxid"));
				const auto alias = source.get_text("soundalias");
				if (source.kind == "createoneshoteffect" && name != names.end())
				{
					result.effects.push_back({name->second, source.origin, source.angles, source.get_number("delay")});
				}
				else if (source.kind == "createloopsound" && !alias.empty())
				{
					result.sounds.push_back({alias, source.origin});
				}
				else if (source.kind == "createintervalsound" && !alias.empty())
				{
					result.sounds.push_back({alias, source.origin, std::array{source.get_number("delay_min"), source.get_number("delay_max")}});
				}
				else
				{
					left_out[source.kind]++;
				}
			}

			for (const auto& [kind, count] : left_out)
			{
				ZONETOOL_WARNING("placements \"%s\": %u of \"%s\" are not converted", map_name.data(), count, kind.data());
			}

			ZONETOOL_INFO("placements \"%s\": %zu effects, %zu sounds", map_name.data(), result.effects.size(), result.sounds.size());
			return result;
		}
	}

	const list& read(const std::string& map_name)
	{
		static std::map<std::string, list> lists;
		const auto known = lists.find(map_name);
		return known != lists.end() ? known->second : lists.emplace(map_name, read_list(map_name)).first->second;
	}
}
