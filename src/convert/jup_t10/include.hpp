#pragma once

#include <jup/jup.hpp>
#include <t10/t10.hpp>
#include <t10/zone/loader.hpp>

#include <game.hpp>

namespace zonetool::t10
{
	const game& definition();
}

namespace zonetool::jup::converter::t10
{
	void add_csv_row(std::string_view type, std::string_view name);
	void add_server_asset(std::string_view type, std::string_view name);

	template <typename T>
	T* name_reference(const std::uint64_t name, utils::memory::allocator& allocator)
	{
		auto* reference = allocator.allocate<T>();
		reference->name.value = name;
		return reference;
	}
	const std::filesystem::path& t10_folder();

	struct t10_zone
	{
		std::shared_ptr<database> db;
		std::unique_ptr<zonetool::t10::loaded_zone> zone;
	};

	bool has_t10_zone(const std::string& name);
	t10_zone load_t10_zone(const std::string& name, const zonetool::t10::load_stop& stop = {});
}
