#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::streamed_data
{
	std::optional<std::string> read(std::uint64_t key);
	std::string find_target_package(std::uint64_t key);
	std::uint64_t dump(std::string_view data);
	bool dump_entry(std::uint64_t key);
	bool dump_blob(const DataBlob& blob);
}
