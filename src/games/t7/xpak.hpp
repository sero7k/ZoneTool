#pragma once

namespace zonetool::t7::xpak
{
	struct file
	{
		std::filesystem::path path;
		std::uint64_t size;
		std::int64_t write_time;
		std::uint64_t data_offset;
		std::vector<XPakHashEntry> hashes;
	};

	struct entry
	{
		const file* source;
		std::uint64_t offset;
		std::uint64_t size;
	};

	using shared_data = std::shared_ptr<const std::vector<std::uint8_t>>;

	struct shared_entry
	{
		std::uint64_t key;
		shared_data data;
	};

	std::vector<std::uint8_t> read(std::uint64_t key, std::size_t size, bool allow_short = false);
	shared_data read_shared(std::uint64_t key, std::size_t size);
	void preload(const std::vector<std::uint64_t>& keys);
	void add_folder(const std::filesystem::path& folder);
	std::vector<std::filesystem::path> folders();
	void clear();

	std::uint64_t make_key(std::string_view data);
	void write(const std::filesystem::path& path, const std::vector<std::uint64_t>& keys, const std::function<std::string(std::uint64_t)>& read_entry);
}
