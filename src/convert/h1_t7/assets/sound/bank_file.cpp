#include <std_include.hpp>
#include "bank_file.hpp"

#include <tomcrypt.h>

namespace zonetool::h1::converter::t7::sound::bank_file
{
	namespace
	{
		namespace target = zonetool::t7;

		struct stream_info
		{
			std::uint32_t rate;
			std::uint32_t channels;
			std::uint32_t bits;
			std::uint32_t frames;
		};

		constexpr std::array frame_rates{8000u, 12000u, 16000u, 24000u, 32000u, 44100u, 48000u, 96000u, 192000u};

		std::optional<stream_info> read_info(const std::string& flac)
		{
			constexpr auto info_offset = 18u; // rate 20 bits, channels 3, sample bits 5, frames 36
			if (!flac.starts_with("fLaC") || flac.size() < info_offset + 8)
			{
				return {};
			}

			std::uint64_t packed{};
			for (auto i = 0u; i < sizeof(packed); i++)
			{
				packed = packed << 8 | static_cast<std::uint8_t>(flac[info_offset + i]);
			}

			return stream_info{static_cast<std::uint32_t>(packed >> 44), static_cast<std::uint32_t>(packed >> 41 & 7) + 1,
				static_cast<std::uint32_t>(packed >> 36 & 0x1F) + 1, static_cast<std::uint32_t>(packed)};
		}

		std::string md5(const std::string_view data)
		{
			std::string digest(16, '\0');
			hash_state state{};
			md5_init(&state);
			md5_process(&state, reinterpret_cast<const unsigned char*>(data.data()), static_cast<unsigned long>(data.size()));
			md5_done(&state, reinterpret_cast<unsigned char*>(digest.data()));
			return digest;
		}

		target::SndAssetBankEntry make_record(const entry& source, const std::uint64_t offset)
		{
			const auto info = read_info(source.flac).value();
			target::SndAssetBankEntry record{};
			record.id = hash_name(source.name);
			record.size = static_cast<std::uint32_t>(source.flac.size());
			record.frameCount = info.frames;
			record.offset = offset;
			record.frameRateIndex = static_cast<std::uint8_t>(std::ranges::find(frame_rates, info.rate) - frame_rates.begin());
			record.channelCount = static_cast<std::uint8_t>(info.channels);
			record.looping = source.looping;
			record.format = target::SND_ASSET_FORMAT_FLAC;
			return record;
		}

		std::string make_file(const std::vector<entry>& entries, const bool streamed, const std::string& map_name)
		{
			constexpr auto section_size = 0x800u;
			constexpr auto name_size = 0x80u;
			std::string file(section_size, '\0');
			std::string records;
			std::string checksums;
			std::string names;
			target::SndAssetBankHeader header{};
			for (const auto& source : entries)
			{
				if (source.streamed != streamed)
				{
					continue;
				}

				const auto record = make_record(source, file.size());
				records.append(reinterpret_cast<const char*>(&record), sizeof(record));
				file += source.flac;
				checksums += md5(source.flac);
				names += source.name.substr(0, name_size - 1);
				names.resize(++header.entryCount * name_size);
			}

			const auto add_section = [&](const std::string& section)
			{
				file.resize((file.size() + section_size - 1) / section_size * section_size);
				const auto offset = file.size();
				file += section;
				return offset;
			};

			header.magic = target::SND_ASSET_BANK_MAGIC;
			header.version = target::SND_ASSET_BANK_VERSION;
			header.entrySize = sizeof(target::SndAssetBankEntry);
			header.checksumSize = 16;
			header.dependencySize = sizeof(header.dependencies[0]);
			header.dependencyCount = 8;
			header.buildVersion = 2;
			header.entryOffset = add_section(records);
			header.checksumOffset = add_section(checksums);
			header.unknownHashOffset = add_section(checksums); // TODO: meaning unknown, the game does not check it
			header.nameOffset = add_section(names);
			header.fileSize = file.size();
			std::ranges::copy(md5(checksums), header.checksum);
			std::ranges::copy(std::string_view("mp_common"), header.dependencies[0]);
			map_name.copy(header.zoneName, sizeof(header.zoneName) - 1);
			std::ranges::copy(std::string_view("pc"), header.platform);
			std::ranges::copy(std::string_view("al\x0c"), header.language);
			std::memcpy(file.data(), &header, sizeof(header));
			return file;
		}
	}

	std::uint32_t hash_name(const std::string_view name)
	{
		auto hash = 0x1505u;
		for (const auto c : name)
		{
			hash = hash * 0x1003F + static_cast<std::uint32_t>(std::tolower(static_cast<unsigned char>(c)));
		}

		return hash;
	}

	std::optional<float> find_length(const std::string& flac)
	{
		const auto info = read_info(flac);
		if (!info || info->bits != 16 || info->channels > 2 || std::ranges::find(frame_rates, info->rate) == frame_rates.end())
		{
			return {};
		}

		return static_cast<float>(info->frames) / static_cast<float>(info->rate);
	}

	std::vector<std::uint32_t> make_index(const std::vector<std::uint32_t>& ids) // low word: list, high word: next slot
	{
		constexpr auto empty = 0xFFFFFFFFu;
		constexpr auto last = 0xFFFF0000u;
		std::vector<std::uint32_t> index(ids.size(), empty);
		std::vector<std::uint32_t> pending;
		for (auto i = 0u; i < ids.size(); i++)
		{
			auto& slot = index[ids[i] % ids.size()];
			if (slot == empty)
			{
				slot = last | i;
			}
			else
			{
				pending.push_back(i);
			}
		}

		for (const auto i : pending)
		{
			const auto free_slot = static_cast<std::uint32_t>(std::ranges::find(index, empty) - index.begin());
			auto tail = ids[i] % ids.size();
			while (index[tail] < last)
			{
				tail = index[tail] >> 16;
			}

			index[tail] = (index[tail] & 0xFFFF) | free_slot << 16;
			index[free_slot] = last | i;
		}

		return index;
	}

	void dump(const std::vector<entry>& entries, const std::string& map_name)
	{
		for (const auto& [extension, streamed] : {std::pair("sabl", false), std::pair("sabs", true)})
		{
			filesystem::file file(std::format("zone_source/snd/all/{}.all.{}", map_name, extension));
			file.open("wb");
			file.write(make_file(entries, streamed, map_name));
			file.close();
		}
	}
}
