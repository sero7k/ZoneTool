#include <std_include.hpp>

#include "../include.hpp"
#include "netconststrings.hpp"

namespace zonetool::iw8::converter::iw9::netconststrings
{
	namespace
	{
		const std::array<std::string_view, zonetool::iw9::NETCONSTSTRINGTYPE_COUNT> level_tags
		{
			"mdl", "mat", "img", "rmb", "rmg", "veh", "vfx", "loc", "shk", "tag", "sic", "hic", "obj", "mic",
			"wep", "hnt", "anm", "acl", "nms", "lui", "sut", "cam", "hol", "ges", "vsn", "vsf", "atr", "ccr",
			"xac", "cin", "acc", "bs2", "cmo", "pas", "ait", "sbd", "xcm", "exx", "cob", "stk", "vcm", "qed",
			"bem", "cur", "xca", "tre", "mov", "sev", "rop", "gpr", "cmp", "aid", "sbe", "sbs", "sbk", "sbh",
			"hwc",
		};

		std::map<std::size_t, std::vector<std::string>> level_strings;

		std::string level_name(const std::size_t type)
		{
			return std::format("ncs_{}_level", level_tags[type]);
		}

		std::optional<std::size_t> find_type(const std::string_view name)
		{
			for (auto type = 0u; type < level_tags.size(); type++)
			{
				if (name == level_name(type))
				{
					return type;
				}
			}

			return {};
		}

		std::uint64_t list_checksum(const std::vector<std::string>& strings)
		{
			if (strings.empty())
			{
				return 0;
			}

			auto hash = 0x811C9DC5u;
			for (const auto& string : strings)
			{
				for (const auto c : string)
				{
					hash ^= static_cast<std::uint8_t>(std::tolower(static_cast<unsigned char>(c)));
					hash *= 0x1000193u;
				}

				hash *= 0x1000193u;
			}

			return hash;
		}

		void dump_table(const std::size_t type, const std::vector<std::string>& strings)
		{
			const auto name = level_name(type);

			std::vector<const char*> string_list;
			for (const auto& string : strings)
			{
				string_list.emplace_back(string.data());
			}

			zonetool::iw9::NetConstStrings asset{};
			asset.name = zonetool::iw9::xhash_named(name);
			asset.stringType = static_cast<zonetool::iw9::NetConstStringType>(type);
			asset.sourceType = zonetool::iw9::NETCONSTSTRINGSOURCE_MAP;
			asset.entryCount = static_cast<unsigned int>(string_list.size());
			asset.unknown18 = list_checksum(strings);
			asset.stringList = string_list.empty() ? nullptr : string_list.data();
			zonetool::iw9::net_const_strings::dump(&asset);

			add_csv_row("netconststrings", name);
		}
	}

	void dump(NetConstStrings* asset)
	{
		const std::string_view name = asset->name;
		if (!name.ends_with("_level"))
		{
			return;
		}

		const auto type = find_type(name);
		if (!type)
		{
			if (asset->entryCount)
			{
				ZONETOOL_WARNING("netconststrings \"%s\": %u strings have no IW9 type and are dropped", asset->name, asset->entryCount);
			}

			return;
		}

		if (*type == zonetool::iw9::NETCONSTSTRINGTYPE_WEAPON)
		{
			if (asset->entryCount)
			{
				ZONETOOL_WARNING("netconststrings \"%s\": %u IW8 weapon names dropped (DEV ERROR 1146)", asset->name, asset->entryCount);
			}

			return;
		}

		auto& strings = level_strings[*type];
		for (auto i = 0u; i < asset->entryCount; i++)
		{
			if (asset->stringList[i] && std::ranges::find(strings, asset->stringList[i]) == strings.end())
			{
				strings.emplace_back(asset->stringList[i]);
			}
		}
	}

	void dump_level_strings()
	{
		if (level_strings.empty())
		{
			return;
		}

		for (auto type = 0u; type < level_tags.size(); type++)
		{
			dump_table(type, level_strings[type]);
		}

		level_strings.clear();
	}
}
