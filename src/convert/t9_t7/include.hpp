#pragma once

#include <t9/t9.hpp>
#include <t9/assets/image.hpp>
#include <t7/t7.hpp>
#include <t7/xpak.hpp>

namespace zonetool::t9::converter::t7
{
	void write_asset(zonetool::t7::XAssetType type, void* header, const std::string& name);
	void add_run_time_model(const std::string& name);
	void add_run_time_asset(zonetool::t7::BGCacheTypes type, const std::string& name);
	bool reuse_asset(zonetool::t7::XAssetType type, const std::string& name, std::uint64_t source);
	void cache_asset(zonetool::t7::XAssetType type, const std::string& name, std::uint64_t source);
	void dump_xpak_list(const std::string& zone_name);
	void dump_display_name(const std::string& zone_name);
	void dump_language_zone(const std::string& zone_name);
	void dump_workshop_json(const std::string& zone_name);
	void dump_loading_image(const std::string& zone_name);
	bool mark_written(zonetool::t7::XAssetType type, const std::string& name);
	void write_stream(std::uint64_t key, const std::string& data);
}
