#include <std_include.hpp>
#include "xpak.hpp"
#include "structs.hpp"

#include <formats/xpak.hpp>
#include <io/filesystem.hpp>
#include <io/game_files.hpp>
#include <io/output_cache.hpp>
#include <log.hpp>
#include <utils/io.hpp>
#include <xfile/oodle.hpp>

namespace zonetool::sat::xpak
{
	namespace
	{
		struct entry_location
		{
			std::string xsub;
			std::uint64_t offset;
			std::size_t stored_size;
			std::size_t size;
			bool compressed;
		};

		std::unordered_map<std::uint64_t, entry_location> load_index()
		{
			const auto& files = game_files::get();

			std::unordered_map<std::uint64_t, entry_location> index;
			for (const auto& pak : files.list(".xpak"))
			{
				zonetool::xpak::file_header header{};
				if (!files.read(pak, 0, sizeof(header), &header) || header.magic != 'IPAK' || header.type != zonetool::xpak::XPAK_FILE_LOCAL
					|| !header.index.count)
				{
					continue;
				}

				std::vector<zonetool::xpak::xsub_record> xsubs(header.xsubCount);
				std::vector<zonetool::xpak::index_entry> entries(header.index.count);
				if (header.index.size != entries.size() * sizeof(zonetool::xpak::index_entry)
					|| !files.read(pak, sizeof(header), xsubs.size() * sizeof(zonetool::xpak::xsub_record), xsubs.data())
					|| !files.read(pak, header.index.offset, header.index.size, entries.data()))
				{
					ZONETOOL_ERROR("Cannot read the index of \"%s\"", pak.data());
					continue;
				}

				const auto base = pak.substr(0, pak.size() - std::strlen(".xpak"));
				const auto offset_bits = 32 - header.xsubIndexBits;
				for (const auto& entry : entries)
				{
					const auto xsub = entry.location >> offset_bits;
					if (!entry.location || xsub >= xsubs.size())
					{
						continue;
					}

					const auto offset = static_cast<std::uint64_t>(entry.location & ((1u << offset_bits) - 1)) << 7;
					index.try_emplace(entry.key, entry_location{std::format("{}-{:05}.xsub", base, xsubs[xsub].number), offset,
						entry.storedSize, entry.size, entry.compressed != 0});
				}
			}

			ZONETOOL_INFO("Loaded %zu xpak entries", index.size());
			return index;
		}

		const std::unordered_map<std::uint64_t, entry_location>& get_index()
		{
			static const auto index = load_index();
			return index;
		}

		void decompress_chunk(const std::uint64_t key, const std::string_view data, std::string& output)
		{
			if (data.size() < sizeof(XSubRecordHeader))
			{
				throw std::runtime_error("xsub record is too small");
			}

			const auto header = reinterpret_cast<const XSubRecordHeader*>(data.data());
			if (header->magic != 0xF01D || header->key != key)
			{
				throw std::runtime_error("xsub record has a bad header");
			}

			const auto blocks = reinterpret_cast<const XSubBlock*>(data.data() + sizeof(XSubRecordHeader));
			if (sizeof(XSubRecordHeader) + header->blockCount * sizeof(XSubBlock) > data.size())
			{
				throw std::runtime_error("xsub record blocks are out of bounds");
			}

			for (auto i = 0u; i < header->blockCount; i++)
			{
				const auto& block = blocks[i];
				if (block.type != XSUB_BLOCK_OODLE)
				{
					throw std::runtime_error(std::format("unsupported xsub block type {}", static_cast<int>(block.type)));
				}

				if (static_cast<std::size_t>(block.dataOffset) + block.compressedSize > data.size()
					|| static_cast<std::size_t>(block.outputOffset) + block.size > output.size())
				{
					throw std::runtime_error("xsub block is out of bounds");
				}

				xfile::oodle::decompress(std::string_view(data.data() + block.dataOffset, block.compressedSize), output.data() + block.outputOffset,
					block.size);
			}
		}

		void decompress_record(const std::uint64_t key, const std::string_view data, std::string& output)
		{
			for (std::size_t offset = 0; offset < data.size(); offset += 0x100000)
			{
				decompress_chunk(key, data.substr(offset, 0x100000), output);
			}
		}

		std::unordered_map<std::uint64_t, std::string>& get_build_entries()
		{
			static std::unordered_map<std::uint64_t, std::string> entries;
			return entries;
		}

		std::vector<std::filesystem::path> get_written_files(const std::filesystem::path& folder, const std::string& zone_name)
		{
			const auto xpak = folder / (zone_name + ".xpak");
			zonetool::xpak::file_header header{};
			std::ifstream stream(xpak, std::ios::binary);
			if (!stream.read(reinterpret_cast<char*>(&header), sizeof(header)) || header.magic != 'IPAK')
			{
				return {};
			}

			std::vector<std::filesystem::path> files{xpak};
			for (auto i = 0u; i < header.xsubCount; i++)
			{
				files.emplace_back(folder / std::format("{}-{:05}.xsub", zone_name, i));
			}

			return files;
		}

		std::optional<std::string> read_build_entry(const std::uint64_t key)
		{
			std::string data;
			if (!utils::io::read_file(get_build_entries().at(key), &data))
			{
				return {};
			}

			return data;
		}
	}

	std::optional<std::string> read(const std::uint64_t key)
	{
		const auto& index = get_index();
		const auto location = index.find(key);
		if (location == index.end())
		{
			return {};
		}

		const auto& entry = location->second;
		std::string data(entry.stored_size, '\0');
		if (!game_files::get().read(entry.xsub, entry.offset, data.size(), data.data()))
		{
			return {};
		}

		if (!entry.compressed)
		{
			data.resize(std::min(data.size(), entry.size));
			return data;
		}

		std::string output(entry.size, '\0');
		decompress_record(key, data, output);
		return output;
	}

	std::string find_package(const std::uint64_t key)
	{
		const auto location = get_index().find(key);
		if (location == get_index().end())
		{
			return {};
		}

		const auto name = std::filesystem::path(location->second.xsub).stem().string();
		return name.substr(0, name.rfind('-'));
	}

	void add_build_entry(const std::uint64_t key)
	{
		const auto name = zonetool::xpak::get_entry_name(key);
		const auto folder = key ? filesystem::get_file_path(name) : std::string{};
		if (!folder.empty())
		{
			get_build_entries().try_emplace(key, folder + name);
		}
	}

	void write_build_entries(const std::string& zone_name)
	{
		auto& entries = get_build_entries();
		if (!entries.empty())
		{
			std::vector<std::uint64_t> keys;
			for (const auto& [key, path] : entries)
			{
				keys.emplace_back(key);
			}

			std::sort(keys.begin(), keys.end());

			fingerprint inputs;
			inputs.add_value(cache_revision::jup_xpak).add(zone_name);
			for (const auto key : keys)
			{
				inputs.add_value(key).add_file_stamp(entries.at(key));
			}

			const std::filesystem::path folder = filesystem::get_output_path();
			output_cache cache(filesystem::get_cache_path(zone_name + ".xpak.cache"));
			const auto outputs = get_written_files(folder, zone_name);
			if (!outputs.empty() && std::ranges::all_of(outputs, [&](const auto& output) { return cache.is_current(output, inputs.value()); }))
			{
				ZONETOOL_INFO("xpak \"%s\" is current, %zu entries reused", zone_name.data(), keys.size());
			}
			else if (zonetool::xpak::write(folder, zone_name, keys, read_build_entry, {3, 1}))
			{
				for (const auto& output : get_written_files(folder, zone_name))
				{
					cache.update(output, inputs.value());
				}

				cache.save();
			}
		}

		entries.clear();
	}
}
