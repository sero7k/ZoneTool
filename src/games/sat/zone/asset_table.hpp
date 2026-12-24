#pragma once

namespace zonetool::sat
{
	std::vector<asset_table_entry> read_asset_table(std::string_view data);
	std::string write_asset_table(const std::vector<asset_table_entry>& entries, const shared_heap_totals& shared_heaps);
}
