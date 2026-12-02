#pragma once

namespace zonetool::xpak
{
	struct file_section
	{
		std::uint64_t count;
		std::uint64_t offset;
		std::uint64_t size;
	};

	struct file_header
	{
		std::uint32_t magic;
		std::uint16_t version;
		std::uint16_t headerVersion;
		std::uint32_t unknown8;
		std::uint32_t unknownC;
		std::uint32_t type;
		std::uint32_t xsubIndexBits;
		std::uint64_t fileSize;
		std::uint64_t id;
		std::uint32_t xsubCount;
		std::uint8_t unknown2C[0x104];
		std::uint8_t indexHash[0x20];
		std::uint8_t signature[0x100];
		std::uint8_t unknown250[0x538];
		file_section data;
		file_section index;
		file_section unknown7B8;
		file_section unknown7D0;
		file_section unknown7E8;
	};
	static_assert(sizeof(file_header) == 0x800);
	static_assert(offsetof(file_header, indexHash) == 0x130);
	static_assert(offsetof(file_header, data) == 0x788);

#pragma pack(push, 2)
	struct xsub_record
	{
		std::uint64_t id;
		std::uint32_t flags;
		std::uint16_t number;
	};
	static_assert(sizeof(xsub_record) == 0xE);
#pragma pack(pop)

#pragma pack(push, 4)
	struct index_entry
	{
		std::uint64_t key;
		std::uint32_t compressed : 1;
		std::uint32_t storedSize : 31;
		std::uint32_t location;
		std::uint32_t size;
	};
	static_assert(sizeof(index_entry) == 0x14);
#pragma pack(pop)

	enum file_type : std::uint32_t
	{
		XPAK_FILE_LOCAL = 0x2,
		XPAK_FILE_XSUB = 0x3,
	};

	struct write_settings
	{
		std::uint16_t version;
		std::uint32_t xsub_flags;
	};

	using entry_reader = std::function<std::optional<std::string>(std::uint64_t key)>;

	std::uint64_t make_key(std::string_view data);
	std::string get_entry_name(std::uint64_t key);
	bool write(const std::filesystem::path& folder, const std::string& name, const std::vector<std::uint64_t>& keys, const entry_reader& read_entry,
		const write_settings& settings);
}
