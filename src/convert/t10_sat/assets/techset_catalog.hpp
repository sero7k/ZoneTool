#pragma once

#include "techset_features.hpp"

namespace zonetool::t10::converter::sat::techset_catalog
{
	struct signature
	{
		std::string layout;
		std::string flags;
		std::string type;
		std::string global_flags;
		std::string layer_flags;
	};

	struct techset
	{
		std::uint64_t name;
		techset_features features;
		std::array<unsigned int, 8> layout;
	};

	using techset_counts = std::map<std::uint64_t, std::size_t>;

	struct catalog
	{
		std::unordered_map<std::string, techset_counts> techsets;
		std::map<std::uint64_t, std::map<std::string, std::size_t>> features;
		std::map<std::uint64_t, std::string> map_techset_zones;
	};

	struct donor_map
	{
		std::string name;
		std::string source;
	};

	std::optional<techset> find_techset(const Material& source, const target::Material& converted);
	void dump_techsets(const std::string& zone_name);
}
