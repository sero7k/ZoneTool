#pragma once
#include "../../include.hpp"

namespace zonetool::h1::converter::t7::sound::bank_file
{
	struct entry
	{
		std::string name;
		std::string flac;
		bool looping;
		bool streamed;
	};

	std::uint32_t hash_name(std::string_view name); // sub_142595ED0
	std::optional<float> find_length(const std::string& flac); // seconds, none: BO3 cannot play it
	std::vector<std::uint32_t> make_index(const std::vector<std::uint32_t>& ids);
	void dump(const std::vector<entry>& entries, const std::string& map_name);
}
