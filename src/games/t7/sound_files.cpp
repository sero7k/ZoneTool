#include <std_include.hpp>
#include "t7.hpp"
#include "zone/loader.hpp"
#include "sound_files.hpp"

#include <tomcrypt.h>

namespace zonetool::t7::sound_files
{
	namespace
	{
		constexpr auto checksum_size = 16ull;
		constexpr auto name_size = 0x80ull;

		std::string to_lower(const char* text)
		{
			return text ? utils::string::to_lower(text) : std::string{};
		}

		std::string md5(const std::string_view data)
		{
			std::string digest(checksum_size, '\0');
			hash_state state;
			md5_init(&state);
			md5_process(&state, reinterpret_cast<const unsigned char*>(data.data()), static_cast<unsigned long>(data.size()));
			md5_done(&state, reinterpret_cast<unsigned char*>(digest.data()));
			return digest;
		}

		std::size_t align_up(const std::size_t value)
		{
			return (value + 0x7FF) & ~std::size_t{0x7FF};
		}

		std::vector<std::uint32_t> build_alias_index(const SndAliasList* lists, const std::uint32_t count) // list index, next slot
		{
			std::vector<std::uint32_t> index(count, 0xFFFFFFFF);
			std::vector<std::uint32_t> pending;
			for (auto i = 0u; i < count; i++)
			{
				auto& slot = index[lists[i].id % count];
				if (slot == 0xFFFFFFFF)
				{
					slot = 0xFFFF0000 | i;
				}
				else
				{
					pending.push_back(i);
				}
			}

			auto free_slot = 0u;
			for (const auto i : pending)
			{
				while (index[free_slot] != 0xFFFFFFFF)
				{
					free_slot++;
				}

				auto tail = lists[i].id % count;
				while (index[tail] >> 16 != 0xFFFF)
				{
					tail = index[tail] >> 16;
				}

				index[tail] = (index[tail] & 0xFFFF) | free_slot << 16;
				index[free_slot] = 0xFFFF0000 | i;
			}

			return index;
		}

		template <typename T>
		T read_value(std::ifstream& stream, const std::uint64_t offset)
		{
			T value{};
			stream.seekg(static_cast<std::streamoff>(offset));
			stream.read(reinterpret_cast<char*>(&value), sizeof(T));
			if (!stream)
			{
				throw std::runtime_error("the sound file is truncated");
			}

			return value;
		}

		std::string read_bytes(std::ifstream& stream, const std::uint64_t offset, const std::uint64_t size)
		{
			std::string data(size, '\0');
			stream.seekg(static_cast<std::streamoff>(offset));
			stream.read(data.data(), static_cast<std::streamsize>(size));
			if (!stream)
			{
				throw std::runtime_error("the sound file is truncated");
			}

			return data;
		}

		void write_bank_file(const std::set<std::uint32_t>& ids, const std::string& bank_name, const std::string& source, const std::string& target)
		{
			std::ifstream stream(source, std::ios::binary);
			if (!stream)
			{
				throw std::runtime_error(std::format("sound file \"{}\" not found", source));
			}

			auto header = read_value<SndAssetBankHeader>(stream, 0);
			if (header.magic != SND_ASSET_BANK_MAGIC || header.entrySize != sizeof(SndAssetBankEntry) || header.checksumSize != checksum_size)
			{
				throw std::runtime_error(std::format("\"{}\" is not a BO3 sound file", source));
			}

			std::vector<SndAssetBankEntry> entries;
			std::set<std::uint64_t> ends{header.entryOffset, header.checksumOffset, header.unknownHashOffset, header.nameOffset, header.fileSize};
			for (auto i = 0u; i < header.entryCount; i++)
			{
				entries.emplace_back(read_value<SndAssetBankEntry>(stream, header.entryOffset + i * sizeof(SndAssetBankEntry)));
				ends.insert(entries.back().offset);
			}

			std::string file(0x800, '\0');
			std::string records;
			std::string checksums;
			std::string hashes;
			std::string names;
			auto count = 0u;
			for (auto i = 0u; i < header.entryCount; i++)
			{
				auto entry = entries[i];
				if (!ids.contains(entry.id))
				{
					continue;
				}

				const auto end = ends.upper_bound(entry.offset);
				if (end == ends.end() || *end - entry.offset < entry.size)
				{
					throw std::runtime_error(std::format("sound {:08x} of \"{}\" has no valid size", entry.id, source));
				}

				const auto data = read_bytes(stream, entry.offset, *end - entry.offset);
				while (file.size() % 0x800 != entry.offset % 0x800)
				{
					file.push_back('\0');
				}

				entry.offset = file.size();
				file += data;
				records.append(reinterpret_cast<const char*>(&entry), sizeof(entry));
				checksums += read_bytes(stream, header.checksumOffset + i * checksum_size, checksum_size);
				hashes += read_bytes(stream, header.unknownHashOffset + i * checksum_size, checksum_size);
				names += read_bytes(stream, header.nameOffset + i * name_size, name_size);
				count++;
			}

			const auto write_section = [&file](const std::string& section)
			{
				file.resize(align_up(file.size()), '\0');
				const auto offset = file.size();
				file += section;
				return offset;
			};

			header.entryOffset = write_section(records);
			header.checksumOffset = write_section(checksums);
			header.unknownHashOffset = write_section(hashes);
			header.nameOffset = write_section(names);
			header.entryCount = count;
			header.fileSize = file.size();
			std::memcpy(header.checksum, md5(checksums).data(), checksum_size);
			std::memset(header.zoneName, 0, sizeof(header.zoneName));
			bank_name.copy(header.zoneName, sizeof(header.zoneName) - 1);
			std::memcpy(file.data(), &header, sizeof(header));

			std::filesystem::create_directories(std::filesystem::path(target).parent_path());
			std::ofstream output(target, std::ios::binary);
			output.write(file.data(), static_cast<std::streamsize>(file.size()));
			ZONETOOL_INFO("%u of %zu sounds written to %s (%zu bytes)", count, entries.size(), target.data(), file.size());
		}
	}

	std::set<std::string> find_strings(const asset_file& file, const std::string& data)
	{
		std::set<std::string> strings;
		const auto add = [&strings](const std::string_view text)
		{
			for (const auto& part : utils::string::split(utils::string::to_lower(std::string(text)), '#')) // sound notetracks are "sndnt#<alias>"
			{
				strings.insert(part);
			}
		};

		for (const auto id : file.zone->script_strings)
		{
			if (const auto* text = SL_ConvertToString(id))
			{
				add(text);
			}
		}

		std::string text;
		for (const auto c : data)
		{
			if (c > 0x20 && c < 0x7F)
			{
				text.push_back(c);
				continue;
			}

			if (text.size() > 3)
			{
				add(text);
			}

			text.clear();
		}

		return strings;
	}

	void keep_aliases(SndBank& bank, const std::set<std::string>& used, utils::memory::allocator& allocator)
	{
		std::map<std::string, const SndAliasList*> lists;
		for (auto i = 0; i < bank.aliasCount; i++)
		{
			lists.emplace(to_lower(bank.alias[i].name), &bank.alias[i]);
		}

		std::set<const SndAliasList*> kept;
		std::vector<std::string> wanted(used.begin(), used.end());
		for (auto i = 0ull; i < wanted.size(); i++)
		{
			const auto list = lists.find(wanted[i]);
			if (list == lists.end() || !kept.insert(list->second).second)
			{
				continue;
			}

			for (auto k = 0; k < list->second->count; k++)
			{
				const auto& alias = list->second->head[k];
				for (const auto* name : {alias.unknown10, alias.secondary, alias.unknown28})
				{
					wanted.emplace_back(to_lower(name));
				}
			}
		}

		if (kept.empty())
		{
			throw std::runtime_error(std::format("no sound of bank \"{}\" is used", bank.name));
		}

		std::string dropped;
		auto* converted = allocator.allocate_array<SndAliasList>(kept.size());
		auto count = 0u;
		for (auto i = 0; i < bank.aliasCount; i++)
		{
			if (kept.contains(&bank.alias[i]))
			{
				converted[count++] = bank.alias[i];
			}
			else
			{
				dropped += std::format(" {}", bank.alias[i].name);
			}
		}

		ZONETOOL_INFO("%u of %d sounds of bank \"%s\" are used, not used:%s", count, bank.aliasCount, bank.name, dropped.data());
		const auto index = build_alias_index(converted, count);
		bank.aliasIndex = allocator.allocate_array<std::uint32_t>(count);
		std::ranges::copy(index, bank.aliasIndex);
		bank.alias = converted;
		bank.aliasCount = static_cast<std::int32_t>(count);
	}

	void write_bank_files(const SndBank& bank, const std::string& source, const std::string& target)
	{
		std::set<std::uint32_t> ids;
		for (auto i = 0; i < bank.aliasCount; i++)
		{
			for (auto k = 0; k < bank.alias[i].count; k++)
			{
				const auto& alias = bank.alias[i].head[k];
				ids.insert({alias.assetId, alias.loopAssetId, alias.stopAssetId});
			}
		}

		ids.erase(0);
		for (const auto* extension : {"sabl", "sabs"})
		{
			write_bank_file(ids, bank.unknown8, std::format("{}.{}", source, extension), std::format("{}{}.{}", target, bank.name, extension));
		}
	}
}
