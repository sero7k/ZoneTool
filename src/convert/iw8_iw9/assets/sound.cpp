#include <std_include.hpp>

#include "../include.hpp"
#include "scriptfile.hpp"
#include "sound.hpp"

#include <iw8/xpak.hpp>
#include <iw9/assets/sndasset.hpp>
#include <iw9/assets/sound.hpp>

#include <io/game_files.hpp>
#include <utils/string.hpp>

namespace zonetool::iw8::converter::iw9::sound
{
	namespace
	{
		namespace target = zonetool::iw9;

		constexpr unsigned char SND_ASSET_FORMAT_PCMS16 = 0;
		constexpr unsigned char SND_ASSET_FORMAT_FLAC = 8;
		constexpr unsigned char IW9_SND_LOAD_LOADED = 1;
		constexpr unsigned char IW9_SND_FORMAT_OPUS = 15;
		constexpr std::size_t IW9_OPUS_MAX_PACKET_SIZE = 0x500;
		constexpr unsigned int IW9_OPUS_FRAME_RATE = 48000;
		constexpr unsigned int IW9_OPUS_FRAME_SAMPLES = 960;

		struct sab_source
		{
			std::vector<SndAssetBankEntry> entries;
			std::function<bool(std::uint64_t, std::size_t, void*)> read;
		};

		struct bank_audio
		{
			bool opened{};
			std::string loaded_data;
			std::optional<sab_source> loaded;
			std::optional<sab_source> streamed;
		};

		struct alias_source
		{
			SndBank* bank{};
			const SndAliasList* list{};
		};

		struct audio_job
		{
			SndBank* bank{};
			unsigned int asset_id{};
			std::string iw9_name;
			SndAssetBankEntry entry{};
			std::vector<std::uint8_t> raw_input;
			bool is_pcm{};
			bool looping{};
			bool ok{};
			std::vector<std::uint8_t> resident_blob;
			unsigned int seek_table_size{};
			unsigned int opus_data_size{};
			unsigned int frame_count{};
			unsigned short pre_skip{};
			unsigned short end_pad{};
		};

		std::vector<SndBank*> map_banks;
		std::vector<std::string> required_aliases;
		std::unordered_set<std::string> required_alias_set;

		std::optional<sab_source> open_sab(std::function<bool(std::uint64_t, std::size_t, void*)> read, const char* label)
		{
			SndAssetBankHeader header{};
			if (!read(0, sizeof(header), &header) || std::memcmp(&header.magic, "2UX#", 4))
			{
				ZONETOOL_WARNING("Sound asset bank \"%s\" has no valid header", label);
				return {};
			}

			sab_source source{};
			source.entries.resize(header.entryCount);
			if (!header.entryCount || !read(header.entryOffset, source.entries.size() * sizeof(SndAssetBankEntry), source.entries.data()))
			{
				ZONETOOL_WARNING("Sound asset bank \"%s\" has no entries (count %u)", label, header.entryCount);
				return {};
			}

			source.read = std::move(read);
			return source;
		}

		std::optional<std::string> find_streamed_file(const SndBank* bank)
		{
			const auto zone = bank->zone ? std::string(bank->zone) : std::string{};
			const auto bank_name = bank->name ? std::string(bank->name) : std::string{};
			const auto stem = bank_name.substr(0, bank_name.rfind('.'));
			const auto files = game_files::get().list(".sabs");
			for (const auto* wanted : {&zone, &stem})
			{
				for (const auto& file : files)
				{
					if (!wanted->empty() && std::filesystem::path(file).filename() == *wanted + ".sabs")
					{
						return file;
					}
				}
			}

			return {};
		}

		bank_audio& open_audio(std::unordered_map<SndBank*, bank_audio>& cache, SndBank* bank)
		{
			auto& audio = cache[bank];
			if (audio.opened)
			{
				return audio;
			}

			audio.opened = true;

			if (const auto* key = bank->streamInfo.loadedStreamKey; key && key->dataSize)
			{
				if (key->flags & STREAM_KEY_RESIDENT)
				{
					audio.loaded_data.assign(key->data.residentData, key->dataSize);
				}
				else if (const auto data = xpak::read(key->xpakInfo.key, key->dataSize))
				{
					audio.loaded_data = *data;
				}
				else
				{
					ZONETOOL_WARNING("Stream key \"%s\" of bank \"%s\" has no data", key->name ? key->name : "", bank->name ? bank->name : "");
				}

				if (!audio.loaded_data.empty())
				{
					audio.loaded = open_sab([&audio](const std::uint64_t offset, const std::size_t size, void* buffer)
					{
						if (offset + size > audio.loaded_data.size())
						{
							return false;
						}

						std::memcpy(buffer, audio.loaded_data.data() + offset, size);
						return true;
					}, bank->name ? bank->name : "");
				}
			}

			if (const auto file = find_streamed_file(bank))
			{
				audio.streamed = open_sab([name = *file](const std::uint64_t offset, const std::size_t size, void* buffer)
				{
					return game_files::get().read(name, offset, size, buffer);
				}, file->data());
			}

			return audio;
		}

		std::vector<std::uint8_t> wrap_flac_stream(const SndAssetBankEntry& entry, const std::uint8_t* raw_frames, const std::size_t raw_size)
		{
			std::vector<std::uint8_t> flac;
			flac.reserve(42 + raw_size);

			const unsigned char header[8] = {'f', 'L', 'a', 'C', 0x80, 0x00, 0x00, 0x22};
			flac.insert(flac.end(), std::begin(header), std::end(header));

			const unsigned char block_sizes[10] = {0x00, 0x10, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
			flac.insert(flac.end(), std::begin(block_sizes), std::end(block_sizes));

			const std::uint64_t sr = static_cast<std::uint32_t>(entry.frameRate) & 0xFFFFFu;
			const std::uint64_t ch = static_cast<std::uint64_t>(std::max<int>(entry.channelCount, 1) - 1) & 0x7u;
			const std::uint64_t bps = 15ull;
			const std::uint64_t samples = static_cast<std::uint64_t>(entry.frameCount) & 0xFFFFFFFFFull;
			const std::uint64_t packed = (sr << 44) | (ch << 41) | (bps << 36) | samples;
			for (int shift = 56; shift >= 0; shift -= 8)
			{
				flac.push_back(static_cast<std::uint8_t>((packed >> shift) & 0xFF));
			}

			flac.resize(flac.size() + 16, 0);
			flac.insert(flac.end(), raw_frames, raw_frames + raw_size);
			return flac;
		}

		bool run_ffmpeg(const std::string& command_line, const std::vector<std::uint8_t>& input, std::vector<std::uint8_t>& output)
		{
			SECURITY_ATTRIBUTES sa{};
			sa.nLength = sizeof(sa);
			sa.bInheritHandle = TRUE;

			HANDLE stdin_read = nullptr, stdin_write = nullptr;
			HANDLE stdout_read = nullptr, stdout_write = nullptr;
			if (!CreatePipe(&stdin_read, &stdin_write, &sa, 0))
			{
				return false;
			}
			if (!CreatePipe(&stdout_read, &stdout_write, &sa, 0))
			{
				CloseHandle(stdin_read);
				CloseHandle(stdin_write);
				return false;
			}

			SetHandleInformation(stdin_write, HANDLE_FLAG_INHERIT, 0);
			SetHandleInformation(stdout_read, HANDLE_FLAG_INHERIT, 0);

			HANDLE nul_handle = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

			STARTUPINFOA si{};
			si.cb = sizeof(si);
			si.dwFlags = STARTF_USESTDHANDLES;
			si.hStdInput = stdin_read;
			si.hStdOutput = stdout_write;
			si.hStdError = nul_handle != INVALID_HANDLE_VALUE ? nul_handle : stdout_write;

			PROCESS_INFORMATION pi{};
			std::string cmd = command_line;
			const BOOL created = CreateProcessA(nullptr, cmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);

			CloseHandle(stdin_read);
			CloseHandle(stdout_write);
			if (nul_handle != INVALID_HANDLE_VALUE)
			{
				CloseHandle(nul_handle);
			}

			if (!created)
			{
				CloseHandle(stdin_write);
				CloseHandle(stdout_read);
				return false;
			}

			std::thread writer([stdin_write, &input]()
			{
				std::size_t written_total = 0;
				while (written_total < input.size())
				{
					const auto chunk = static_cast<DWORD>(std::min<std::size_t>(input.size() - written_total, 65536));
					DWORD written = 0;
					if (!WriteFile(stdin_write, input.data() + written_total, chunk, &written, nullptr) || written == 0)
					{
						break;
					}
					written_total += written;
				}
				CloseHandle(stdin_write);
			});

			output.clear();
			std::uint8_t buffer[16384];
			DWORD bytes_read = 0;
			while (ReadFile(stdout_read, buffer, sizeof(buffer), &bytes_read, nullptr) && bytes_read > 0)
			{
				output.insert(output.end(), buffer, buffer + bytes_read);
			}

			CloseHandle(stdout_read);
			writer.join();

			WaitForSingleObject(pi.hProcess, INFINITE);
			DWORD exit_code = 1;
			GetExitCodeProcess(pi.hProcess, &exit_code);
			CloseHandle(pi.hThread);
			CloseHandle(pi.hProcess);

			return exit_code == 0 && !output.empty();
		}

		bool parse_ogg_opus(const std::vector<std::uint8_t>& ogg, std::vector<std::vector<std::uint8_t>>& packets,
			std::uint16_t& pre_skip, std::uint64_t& last_granule)
		{
			packets.clear();
			pre_skip = 312;
			last_granule = 0;

			std::vector<std::uint8_t> current_packet;
			std::size_t packet_index = 0;
			std::size_t pos = 0;

			while (pos + 27 <= ogg.size())
			{
				if (std::memcmp(ogg.data() + pos, "OggS", 4) != 0)
				{
					return false;
				}

				std::int64_t granule = 0;
				std::memcpy(&granule, ogg.data() + pos + 6, sizeof(granule));
				if (granule > 0)
				{
					last_granule = static_cast<std::uint64_t>(granule);
				}

				const auto num_segments = ogg[pos + 26];
				const auto seg_table_pos = pos + 27;
				auto data_pos = seg_table_pos + num_segments;
				if (data_pos > ogg.size())
				{
					return false;
				}

				for (unsigned int s = 0; s < num_segments; s++)
				{
					const auto seg_len = ogg[seg_table_pos + s];
					if (data_pos + seg_len > ogg.size())
					{
						return false;
					}

					current_packet.insert(current_packet.end(), ogg.data() + data_pos, ogg.data() + data_pos + seg_len);
					data_pos += seg_len;

					if (seg_len < 255)
					{
						if (packet_index == 0)
						{
							if (current_packet.size() >= 12 && std::memcmp(current_packet.data(), "OpusHead", 8) == 0)
							{
								std::memcpy(&pre_skip, current_packet.data() + 10, sizeof(pre_skip));
							}
						}
						else if (packet_index >= 2 && !current_packet.empty())
						{
							packets.emplace_back(std::move(current_packet));
						}

						current_packet.clear();
						packet_index++;
					}
				}

				pos = data_pos;
			}

			return !packets.empty();
		}

		bool transcode_job(audio_job& job)
		{
			const int channels = std::clamp<int>(job.entry.channelCount, 1, 2);
			const int bitrate = channels > 1 ? 96 : 64;
			std::string cmd;
			if (job.is_pcm)
			{
				cmd = std::format("ffmpeg.exe -v error -f s16le -ar {} -ac {} -i pipe:0 -c:a libopus -ar 48000 -ac {} -frame_duration 20 -b:a {}k -vbr on -f ogg pipe:1",
					job.entry.frameRate > 0 ? job.entry.frameRate : 48000, channels, channels, bitrate);
			}
			else
			{
				cmd = std::format("ffmpeg.exe -v error -f flac -i pipe:0 -c:a libopus -ar 48000 -ac {} -frame_duration 20 -b:a {}k -vbr on -f ogg pipe:1",
					channels, bitrate);
			}

			std::vector<std::uint8_t> ogg;
			if (!run_ffmpeg(cmd, job.raw_input, ogg))
			{
				return false;
			}

			std::vector<std::vector<std::uint8_t>> packets;
			std::uint16_t pre_skip = 312;
			std::uint64_t last_granule = 0;
			if (!parse_ogg_opus(ogg, packets, pre_skip, last_granule))
			{
				return false;
			}

			std::vector<std::uint32_t> seek_table;
			seek_table.reserve(packets.size() + 1);
			std::vector<std::uint8_t> opus_stream;
			for (const auto& pkt : packets)
			{
				if (pkt.size() > IW9_OPUS_MAX_PACKET_SIZE)
				{
					return false;
				}

				seek_table.push_back(static_cast<std::uint32_t>(opus_stream.size()));
				const auto len = static_cast<std::uint16_t>(pkt.size());
				opus_stream.push_back(static_cast<std::uint8_t>(len & 0xFF));
				opus_stream.push_back(static_cast<std::uint8_t>((len >> 8) & 0xFF));
				opus_stream.insert(opus_stream.end(), pkt.begin(), pkt.end());
			}
			seek_table.push_back(static_cast<std::uint32_t>(opus_stream.size()));

			const auto seek_bytes = static_cast<unsigned int>(seek_table.size() * sizeof(std::uint32_t));
			const auto opus_bytes = static_cast<unsigned int>(opus_stream.size());
			const auto payload_bytes = seek_bytes + opus_bytes;

			target::SndAssetResidentHeader header{};
			header.lock = 0;
			header.dataPtr = 1;
			header.dataSize = payload_bytes;

			job.resident_blob.resize(sizeof(header) + payload_bytes);
			std::memcpy(job.resident_blob.data(), &header, sizeof(header));
			std::memcpy(job.resident_blob.data() + sizeof(header), seek_table.data(), seek_bytes);
			std::memcpy(job.resident_blob.data() + sizeof(header) + seek_bytes, opus_stream.data(), opus_bytes);

			const std::uint64_t total_samples = static_cast<std::uint64_t>(packets.size()) * IW9_OPUS_FRAME_SAMPLES;
			job.seek_table_size = seek_bytes;
			job.opus_data_size = opus_bytes;
			job.pre_skip = pre_skip;
			if (last_granule > pre_skip && last_granule <= total_samples)
			{
				job.frame_count = static_cast<unsigned int>(last_granule - pre_skip);
				job.end_pad = static_cast<unsigned short>(std::min<std::uint64_t>(total_samples - last_granule, 0xFFFF));
			}
			else
			{
				job.frame_count = static_cast<unsigned int>(total_samples);
				job.end_pad = 0;
			}

			job.ok = true;
			return true;
		}

		unsigned char convert_volmod(const int iw8_index)
		{
			if (iw8_index < 0 || static_cast<std::size_t>(iw8_index) >= std::size(volmod_names))
			{
				return 0xFF;
			}

			const auto name = volmod_names[iw8_index];
			for (std::size_t i = 0; i < std::size(target::volmod_names); i++)
			{
				if (target::volmod_names[i] == name)
				{
					return static_cast<unsigned char>(i);
				}
			}

			return 0xFF;
		}

		void fill_modifiers(target::SndAliasModifiers& mod, const SndAlias& src, const bool looping, const unsigned int frame_count)
		{
			std::memset(&mod, 0, sizeof(mod));
			mod.modifier = nullptr;

			const unsigned char vmod = convert_volmod(src.volModIndex);

			if (vmod == 9)
			{
				constexpr unsigned char element_flags[8] = {0x1E, 0x1C, 0x1B, 0x1D, 0x1D, 0xE1, 0x00, 0x00};
				std::memcpy(mod.flagsBytes, element_flags, sizeof(element_flags));
			}
			else if (looping || vmod == 7 || vmod == 10)
			{
				constexpr unsigned char loop_flags[8] = {0x22, 0x1C, 0x1B, 0x1D, 0x1D, 0xE1, 0x00, 0x00};
				std::memcpy(mod.flagsBytes, loop_flags, sizeof(loop_flags));
			}
			else
			{
				constexpr unsigned char oneshot_flags[8] = {0x3E, 0x1C, 0x1B, 0x1D, 0x1D, 0xE1, 0x00, 0x00};
				std::memcpy(mod.flagsBytes, oneshot_flags, sizeof(oneshot_flags));
			}

			const float dist_min = src.distMin > 0.0f ? src.distMin : 64.0f;
			const float dist_max = src.distMax > dist_min ? src.distMax : std::max(dist_min * 4.0f, 1000.0f);
			const float vol_min = std::clamp(src.volMin > 0.0f ? src.volMin : 0.0001f, 0.0001f, 1.0f);
			const float vol_max = std::clamp(src.volMax >= vol_min ? src.volMax : vol_min, vol_min, 1.0f);
			const float pitch_min = std::clamp(src.pitchMin > 0.0f ? src.pitchMin : 1.0f, 0.25f, 4.0f);
			const float pitch_max = std::clamp(src.pitchMax >= pitch_min ? src.pitchMax : pitch_min, pitch_min, 4.0f);

			mod.distMin = dist_min;
			mod.distMax = dist_max;
			mod.volMin = vol_min;
			mod.volMax = vol_max;
			mod.pitchMin = pitch_min;
			mod.pitchMax = pitch_max;
			mod.donutFadeEnd = src.donutFadeEnd > 0.0f ? src.donutFadeEnd : dist_min;

			mod.unknown40[0] = 1.0f;
			mod.unknown40[1] = 1.0f;
			mod.unknown5C[0] = 0.25f;
			mod.unknown5C[1] = 0.25f;
			mod.unknown6C[0] = 1.0f;
			mod.unknown6C[1] = 1.0f;
			mod.unknown6C[2] = 1.0f;
			mod.unknown90 = 1.0f;
			mod.unknownA0 = 1.0f;
			mod.unknownA4 = 0.25118863f;
			mod.unknownAC = 10;

			mod.loopFadeMsec = looping ? 0x0190 : 0;
			if (src.maxDuration_dsec > 0)
			{
				mod.maxDurationDsec = static_cast<unsigned short>(src.maxDuration_dsec);
			}
			else
			{
				const auto dsec = std::max<unsigned int>(1, (frame_count + 4799) / 4800);
				mod.maxDurationDsec = static_cast<unsigned short>(std::min<unsigned int>(dsec, 0xFFFF));
			}

			if (vmod == 7)
			{
				constexpr unsigned char amb_tail[0x20] = {
					0x62, 0x62, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x2E,
					0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00,
					0x07, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
					0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
				};
				std::memcpy(mod.tailBytes, amb_tail, sizeof(amb_tail));
			}
			else if (vmod == 9)
			{
				constexpr unsigned char elem_tail[0x20] = {
					0x6A, 0x6A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2F,
					0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00,
					0x09, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
					0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
				};
				std::memcpy(mod.tailBytes, elem_tail, sizeof(elem_tail));
			}
			else if (vmod == 11)
			{
				constexpr unsigned char phys_tail[0x20] = {
					0xCE, 0xCE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2E,
					0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
					0x0B, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
					0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
				};
				std::memcpy(mod.tailBytes, phys_tail, sizeof(phys_tail));
			}
			else
			{
				unsigned char emt_tail[0x20] = {
					0xC1, 0xC1, 0x00, static_cast<unsigned char>(looping ? 0x2D : 0x00), 0x00, 0x00, 0x00, 0x2E,
					0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
					vmod, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
					0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
				};
				std::memcpy(mod.tailBytes, emt_tail, sizeof(emt_tail));
			}
		}

		void build_alias_index(const target::SndAliasList* lists, const unsigned int count, target::SndIndexEntry* index)
		{
			for (auto i = 0u; i < count; i++)
			{
				index[i].value = 0xFFFF;
				index[i].next = 0xFFFF;
			}

			std::vector<unsigned short> overflow;
			for (auto i = 0u; i < count; i++)
			{
				const auto bucket = static_cast<unsigned int>(lists[i].aliasHash % count);
				if (index[bucket].value == 0xFFFF)
				{
					index[bucket].value = static_cast<unsigned short>(i);
				}
				else
				{
					overflow.push_back(static_cast<unsigned short>(i));
				}
			}

			unsigned int free_slot = 0;
			for (const auto idx : overflow)
			{
				while (free_slot < count && index[free_slot].value != 0xFFFF)
				{
					free_slot++;
				}

				const auto bucket = static_cast<unsigned int>(lists[idx].aliasHash % count);
				auto tail = bucket;
				while (index[tail].next != 0xFFFF)
				{
					tail = index[tail].next;
				}

				index[free_slot].value = idx;
				index[free_slot].next = 0xFFFF;
				index[tail].next = static_cast<unsigned short>(free_slot);
			}
		}

		void clear_state()
		{
			map_banks.clear();
			required_aliases.clear();
			required_alias_set.clear();
		}
	}

	std::uint64_t alias_hash(const std::string_view alias)
	{
		if (alias.empty())
		{
			return 0;
		}

		auto hash = 0xCBF29CE484222325ull;
		for (const auto c : alias)
		{
			hash ^= static_cast<std::uint8_t>(std::tolower(static_cast<unsigned char>(c)));
			hash *= 0x100000001B3ull;
		}

		return hash;
	}

	void require_alias(const std::string_view alias)
	{
		if (alias.empty())
		{
			return;
		}

		auto lower = utils::string::to_lower(std::string(alias));
		if (required_alias_set.insert(lower).second)
		{
			required_aliases.emplace_back(std::move(lower));
		}
	}

	void dump(SndBankResident* asset)
	{
		if (!asset || !asset->bank.aliasCount)
		{
			return;
		}

		map_banks.push_back(&asset->bank);

		const auto zone = asset->bank.zone ? utils::string::to_lower(asset->bank.zone) : std::string{};
		const auto amb_lr = zone.empty() ? std::string{} : "amb_" + zone + "_lr";
		const auto birds_alias = zone.empty() ? std::string{} : "emt_" + zone + "_birds_flyaway";
		for (auto i = 0u; asset->bank.alias && i < asset->bank.aliasCount; i++)
		{
			if (!asset->bank.alias[i].aliasName || !*asset->bank.alias[i].aliasName)
			{
				continue;
			}

			const auto lower = utils::string::to_lower(asset->bank.alias[i].aliasName);
			if (!amb_lr.empty() && lower == amb_lr)
			{
				constexpr vec3_t center{0.0f, 0.0f, 128.0f};
				require_alias(lower);
				scriptfile::add_loop_sound(center, lower);
			}
			else if (lower.starts_with("elm_") || (!birds_alias.empty() && lower == birds_alias))
			{
				require_alias(lower);
				scriptfile::add_ambient_element(lower);
			}
		}
	}

	void finish(const std::string& zone_name)
	{
		if (map_banks.empty() && required_aliases.empty())
		{
			clear_state();
			return;
		}

		std::unordered_map<std::string, alias_source> all_aliases;
		std::vector<SndBank*> all_banks;
		const auto index_bank = [&](SndBank* bank, const bool overwrite)
		{
			if (!bank || !bank->alias || !bank->aliasCount)
			{
				return;
			}

			if (std::ranges::find(all_banks, bank) == all_banks.end())
			{
				all_banks.push_back(bank);
			}

			for (auto i = 0u; i < bank->aliasCount; i++)
			{
				if (!bank->alias[i].aliasName || !*bank->alias[i].aliasName || !bank->alias[i].head || bank->alias[i].count <= 0)
				{
					continue;
				}

				auto key = utils::string::to_lower(bank->alias[i].aliasName);
				if (overwrite)
				{
					all_aliases[std::move(key)] = alias_source{bank, &bank->alias[i]};
				}
				else
				{
					all_aliases.try_emplace(std::move(key), alias_source{bank, &bank->alias[i]});
				}
			}
		};

		db_enum_assets(ASSET_TYPE_SOUND_BANK, [&](void* header)
		{
			index_bank(&static_cast<SndBankResident*>(header)->bank, false);
		});
		db_enum_assets(ASSET_TYPE_SOUND_BANK_TRANSIENT, [&](void* header)
		{
			index_bank(&static_cast<SndBankTransient*>(header)->bank, false);
		});
		for (auto* bank : map_banks)
		{
			index_bank(bank, true);
		}

		std::vector<std::string> queue;
		std::unordered_set<std::string> queued;
		const auto enqueue = [&](const std::string& lower_name)
		{
			if (!lower_name.empty() && queued.insert(lower_name).second)
			{
				queue.push_back(lower_name);
			}
		};

		for (auto* bank : map_banks)
		{
			for (auto i = 0u; i < bank->aliasCount; i++)
			{
				if (bank->alias[i].aliasName && *bank->alias[i].aliasName)
				{
					enqueue(utils::string::to_lower(bank->alias[i].aliasName));
				}
			}
		}
		for (const auto& name : required_aliases)
		{
			enqueue(name);
		}

		std::vector<alias_source> selected;
		std::size_t missing_aliases = 0;
		for (std::size_t qi = 0; qi < queue.size(); qi++)
		{
			const auto it = all_aliases.find(queue[qi]);
			if (it == all_aliases.end())
			{
				missing_aliases++;
				continue;
			}

			selected.push_back(it->second);
			const auto* list = it->second.list;
			for (int j = 0; j < list->count; j++)
			{
				if (list->head[j].secondaryAliasName && *list->head[j].secondaryAliasName)
				{
					enqueue(utils::string::to_lower(list->head[j].secondaryAliasName));
				}
			}
		}

		if (selected.empty())
		{
			ZONETOOL_WARNING("sound \"%s\": no IW8 aliases resolved (%zu missing)", zone_name.data(), missing_aliases);
			clear_state();
			return;
		}

		std::unordered_map<SndBank*, bank_audio> audio_cache;
		std::vector<audio_job> jobs;
		std::unordered_map<std::uint64_t, std::size_t> job_by_key;

		const auto make_clip_key = [](const unsigned int asset_id, const bool looping) -> std::uint64_t
		{
			return (static_cast<std::uint64_t>(asset_id) << 1) | (looping ? 1ull : 0ull);
		};

		std::size_t missing_audio = 0;
		for (const auto& src : selected)
		{
			auto& audio = open_audio(audio_cache, src.bank);
			const auto find_entry = [](std::optional<sab_source>& sab, const unsigned int asset_id) -> const SndAssetBankEntry*
			{
				if (!sab)
				{
					return nullptr;
				}
				const auto found = std::ranges::find(sab->entries, asset_id, &SndAssetBankEntry::id);
				return found == sab->entries.end() ? nullptr : &*found;
			};

			for (int j = 0; j < src.list->count; j++)
			{
				const auto& alias = src.list->head[j];
				if (!alias.assetId)
				{
					continue;
				}

				const auto flags = std::bit_cast<SndAliasFlags>(alias.flags);
				const bool looping = flags.looping != 0;
				const auto key = make_clip_key(alias.assetId, looping);
				if (job_by_key.contains(key))
				{
					continue;
				}

				const bool wants_stream = flags.type == SAT_STREAMED || flags.type == SAT_PRIMED;
				auto* sab = &audio.loaded;
				const auto* entry = wants_stream ? find_entry(audio.streamed, alias.assetId) : nullptr;
				if (entry)
				{
					sab = &audio.streamed;
				}
				else
				{
					entry = find_entry(audio.loaded, alias.assetId);
				}

				if (!entry && required_alias_set.contains(utils::string::to_lower(src.list->aliasName)))
				{
					for (auto* other_bank : all_banks)
					{
						if (other_bank == src.bank)
						{
							continue;
						}
						auto& other_audio = open_audio(audio_cache, other_bank);
						if (const auto* e = wants_stream ? find_entry(other_audio.streamed, alias.assetId) : nullptr)
						{
							entry = e;
							sab = &other_audio.streamed;
							break;
						}
						if (const auto* e = find_entry(other_audio.loaded, alias.assetId))
						{
							entry = e;
							sab = &other_audio.loaded;
							break;
						}
					}
				}

				if (!entry || !entry->size)
				{
					missing_audio++;
					continue;
				}

				const auto fmt = static_cast<unsigned char>(entry->format);
				if (fmt != SND_ASSET_FORMAT_FLAC && fmt != SND_ASSET_FORMAT_PCMS16)
				{
					missing_audio++;
					continue;
				}

				std::vector<std::uint8_t> raw(entry->size);
				if (!(*sab)->read(entry->offset + entry->seekTableSize, entry->size, raw.data()))
				{
					missing_audio++;
					continue;
				}

				audio_job job{};
				job.bank = src.bank;
				job.asset_id = alias.assetId;
				job.entry = *entry;
				job.is_pcm = fmt == SND_ASSET_FORMAT_PCMS16;
				job.looping = looping || entry->looping != 0;
				job.iw9_name = std::format("iw8_{}_snd_{:08x}{}", zone_name, alias.assetId, job.looping ? "_lp" : "");
				job.raw_input = job.is_pcm ? std::move(raw) : wrap_flac_stream(*entry, raw.data(), raw.size());

				job_by_key.emplace(key, jobs.size());
				jobs.emplace_back(std::move(job));
			}
		}

		ZONETOOL_INFO("Transcoding %zu IW8 sound assets to IW9 Opus for \"%s\"...", jobs.size(), zone_name.data());

		std::atomic<std::size_t> next_job{0};
		const auto thread_count = std::min<std::size_t>(std::max<std::size_t>(1, std::thread::hardware_concurrency()), std::min<std::size_t>(jobs.size(), 8));
		std::vector<std::thread> workers;
		workers.reserve(thread_count);
		for (std::size_t t = 0; t < thread_count; t++)
		{
			workers.emplace_back([&]()
			{
				for (;;)
				{
					const auto idx = next_job.fetch_add(1);
					if (idx >= jobs.size())
					{
						break;
					}
					transcode_job(jobs[idx]);
					jobs[idx].raw_input.clear();
					jobs[idx].raw_input.shrink_to_fit();
				}
			});
		}
		for (auto& worker : workers)
		{
			worker.join();
		}

		std::size_t transcoded_ok = 0;
		for (auto& job : jobs)
		{
			if (!job.ok)
			{
				continue;
			}

			target::SndAsset snd{};
			snd.name = target::xhash_named(job.iw9_name);
			snd.data.data = job.resident_blob.data();
			snd.data.size = static_cast<unsigned int>(job.resident_blob.size());
			snd.data.flags = 0x80000000u;
			snd.hybridPcmSize = 0;
			snd.seekTableSize = job.seek_table_size;
			snd.opusDataSize = job.opus_data_size;
			snd.frameCount = job.frame_count;
			snd.frameRate = IW9_OPUS_FRAME_RATE;
			snd.preSkip = job.pre_skip;
			snd.endPad = job.end_pad;
			snd.loadType = IW9_SND_LOAD_LOADED;
			snd.format = IW9_SND_FORMAT_OPUS;
			snd.looping = job.looping ? 1 : 0;
			snd.channelCount = static_cast<unsigned char>(std::clamp<int>(job.entry.channelCount, 1, 2));
			snd.envelopeLoudness[0] = static_cast<unsigned char>(job.entry.EnvelopeLoudness0);
			snd.envelopeLoudness[1] = static_cast<unsigned char>(job.entry.EnvelopeLoudness1);
			snd.envelopeLoudness[2] = static_cast<unsigned char>(job.entry.EnvelopeLoudness2);
			snd.envelopeLoudness[3] = static_cast<unsigned char>(job.entry.EnvelopeLoudness3);
			if (!snd.envelopeLoudness[0] && !snd.envelopeLoudness[1] && !snd.envelopeLoudness[2])
			{
				snd.envelopeLoudness[0] = 0x40;
				snd.envelopeLoudness[1] = 0x40;
				snd.envelopeLoudness[2] = 0x40;
			}

			zonetool::iw9::snd_asset::dump(&snd);
			add_csv_row("sndasset", job.iw9_name);
			transcoded_ok++;
		}

		utils::memory::allocator allocator;
		std::vector<target::SndAliasList> out_lists;
		std::unordered_set<std::uint64_t> seen_hashes;
		out_lists.reserve(selected.size());

		for (const auto& src : selected)
		{
			const auto h = alias_hash(src.list->aliasName);
			if (!h || !seen_hashes.insert(h).second)
			{
				continue;
			}

			std::vector<target::SndAlias> aliases;
			float list_dist_min = 0.0f;
			float list_dist_max = 0.0f;
			bool list_looping = false;

			for (int j = 0; j < src.list->count; j++)
			{
				const auto& sa = src.list->head[j];
				const auto flags = std::bit_cast<SndAliasFlags>(sa.flags);
				const bool looping = flags.looping != 0;
				const auto key = make_clip_key(sa.assetId, looping);
				const auto it = job_by_key.find(key);
				if (it == job_by_key.end() || !jobs[it->second].ok)
				{
					continue;
				}

				const auto& job = jobs[it->second];
				auto* mod = allocator.allocate<target::SndAliasModifiers>();
				fill_modifiers(*mod, sa, job.looping, job.frame_count);
				list_looping |= job.looping;

				auto* asset_ref = allocator.allocate<target::SndAsset>();
				asset_ref->name = target::xhash_named(job.iw9_name);

				target::SndAlias out_alias{};
				out_alias.modifiers = mod;
				out_alias.aliasHash = h;
				out_alias.asset = asset_ref;
				out_alias.unknown38 = 0x1FFFFFFFull;

				if (aliases.empty())
				{
					list_dist_min = mod->distMin;
					list_dist_max = mod->distMax;
				}
				else
				{
					list_dist_min = std::min(list_dist_min, mod->distMin);
					list_dist_max = std::max(list_dist_max, mod->distMax);
				}

				aliases.push_back(out_alias);
			}

			if (aliases.empty())
			{
				continue;
			}

			auto* head = allocator.allocate_array<target::SndAlias>(aliases.size());
			std::memcpy(head, aliases.data(), aliases.size() * sizeof(target::SndAlias));

			target::SndAliasList list{};
			list.head = head;
			list.aliasHash = h;
			list.distMin = list_dist_min;
			list.distMax = list_dist_max;
			list.count = static_cast<unsigned short>(aliases.size());
			list.sequence = 0xFFFF;
			list.looping = list_looping ? 1 : 0;
			out_lists.push_back(list);
		}

		if (out_lists.empty())
		{
			ZONETOOL_WARNING("sound \"%s\": 0 sound aliases built (transcoded %zu/%zu clips; ensure ffmpeg.exe is in PATH)",
				zone_name.data(), transcoded_ok, jobs.size());
			clear_state();
			return;
		}

		const auto merged_stem = "merged_" + zone_name;
		const auto bank_name = merged_stem + ".all";

		auto* list_array = allocator.allocate_array<target::SndAliasList>(out_lists.size());
		std::memcpy(list_array, out_lists.data(), out_lists.size() * sizeof(target::SndAliasList));

		auto* index_array = allocator.allocate_array<target::SndIndexEntry>(out_lists.size());
		build_alias_index(list_array, static_cast<unsigned int>(out_lists.size()), index_array);

		target::SndBank bank{};
		bank.name = target::xhash_named(bank_name);
		bank.unknown8 = allocator.duplicate_string(merged_stem);
		bank.unknown10 = allocator.duplicate_string("eng");
		bank.unknown18 = allocator.duplicate_string("all");
		bank.aliasCount = static_cast<unsigned int>(out_lists.size());
		bank.alias = list_array;
		bank.aliasIndex = reinterpret_cast<unsigned int*>(index_array);
		bank.unknown170[8] = 1;

		zonetool::iw9::sound_bank::dump(&bank);
		add_csv_row("soundbank", bank_name);

		ZONETOOL_INFO("Converted %zu sound aliases (%zu/%zu Opus assets, %zu missing aliases, %zu missing clips) -> \"%s\"",
			out_lists.size(), transcoded_ok, jobs.size(), missing_aliases, missing_audio, bank_name.data());

		clear_state();
	}
}
