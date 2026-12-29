#pragma once

namespace zonetool::t7::sound_files
{
	std::set<std::string> find_strings(const asset_file& file, const std::string& data);

	void keep_aliases(SndBank& bank, const std::set<std::string>& used, utils::memory::allocator& allocator);
	void write_bank_files(const SndBank& bank, const std::string& source, const std::string& target);
}
