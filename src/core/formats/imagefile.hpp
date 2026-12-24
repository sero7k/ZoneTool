#pragma once

#include "../zonetool.hpp"
#include "compression.hpp"

#include <io/output_cache.hpp>
#include <parallel.hpp>

#include <utils/string.hpp>
#include <utils/flags.hpp>
#include <utils/io.hpp>
#include <utils/cryptography.hpp>

namespace zonetool::imagefile
{
	struct reusable_streams_header
	{
		std::uint32_t magic;
		std::uint32_t revision;
		std::uint64_t inputs;
		std::uint64_t pak;
		std::uint16_t file_index;
		std::uint16_t reserved;
		std::int32_t ff_version;
		std::uint32_t entry_count;
		std::uint32_t reserved2;
	};

	struct reusable_stream_entry
	{
		std::uint64_t stream_key;
		XStreamFile stream;
	};

	std::uint64_t compute_stream_key(const std::string& path, std::uint16_t index, int ff_version, std::uint32_t codec_tag);

	std::optional<std::vector<XStreamFile>> find_reusable_streams(const std::string& fastfile, const std::string& pak_path, std::uint64_t inputs);
	std::unordered_map<std::uint64_t, XStreamFile> load_reusable_stream_map(const std::string& fastfile, const std::string& pak_path,
		std::uint16_t index, int ff_version);

	void save_reusable_streams(const std::string& fastfile, const std::string& pak_path, std::uint64_t inputs,
		const std::vector<XStreamFile>& streams);
	void save_reusable_streams(const std::string& fastfile, const std::string& pak_path, std::uint64_t inputs,
		std::uint16_t index, int ff_version, const std::vector<reusable_stream_entry>& entries);

	bool replace_file_atomic(const std::string& tmp_path, const std::string& target_path);

	class pak_writer
	{
	public:
		pak_writer(const std::string& pak_path, const void* placeholder_header, std::size_t header_size);
		pak_writer(const std::string& pak_path, const XPakHeader& placeholder_header);
		~pak_writer();

		pak_writer(const pak_writer&) = delete;
		pak_writer& operator=(const pak_writer&) = delete;

		std::pair<std::uint64_t, std::uint64_t> append(const void* data, std::size_t size);
		std::pair<std::uint64_t, std::uint64_t> append_from_file(FILE* src_fp, std::uint64_t src_offset, std::uint64_t size);

		void finish_raw(void* header, std::size_t header_size, std::size_t hash_offset);

		template <typename Header>
		void finish(Header header)
		{
			static_assert(sizeof(header.hash) == 32, "pak header hash must be 32 bytes (SHA-256)");
			this->finish_raw(&header, sizeof(Header), offsetof(Header, hash));
		}

	private:
		FILE* fp_{};
		std::vector<char> io_buffer_;
		std::vector<std::uint8_t> copy_buffer_;
		utils::cryptography::sha256::stream sha_stream_{};
		std::uint64_t offset_{};
	};

	template <typename T>
	bool has_new_stream(const T* image, const int stream)
	{
		return !image->image_stream_files[stream] && image->image_stream_blocks_paths[stream].has_value();
	}

	template <typename T>
	std::uint64_t get_stream_inputs(const std::vector<T*>& images, const std::uint16_t index, const int ff_version)
	{
		fingerprint result;
		result.add_value(cache_revision::pak_streams).add_value(index).add_value(ff_version);
		for (auto i = 0; i < 4; i++)
		{
			for (const auto& image : images)
			{
				result.add_value(has_new_stream(image, i));
				if (has_new_stream(image, i))
				{
					result.add_file_stamp(image->image_stream_blocks_paths[i].value());
				}
			}
		}

		return result.value();
	}

	template <typename T>
	bool reuse_streams(const std::vector<T*>& images, const std::vector<XStreamFile>& streams, zone_memory* mem)
	{
		std::size_t count{};
		for (auto i = 0; i < 4; i++)
		{
			count += std::ranges::count_if(images, [&](const T* image) { return has_new_stream(image, i); });
		}

		if (count != streams.size())
		{
			return false;
		}

		auto stream = streams.begin();
		for (auto i = 0; i < 4; i++)
		{
			for (const auto& image : images)
			{
				if (image->image_stream_files[i])
				{
					continue;
				}

				image->image_stream_files[i] = mem->allocate<XStreamFile>();
				if (image->image_stream_blocks_paths[i].has_value())
				{
					*image->image_stream_files[i] = *stream++;
				}
			}
		}

		return true;
	}

	template <typename T>
	void generate(const std::string& fastfile, std::uint16_t index, int ff_version, const std::string& ff_header,
		std::vector<T*> images, zone_memory* mem)
	{
		if (images.size() == 0)
		{
			return;
		}

		const auto pak_path = filesystem::get_output_path() + fastfile + ".pak";
		const auto inputs = get_stream_inputs(images, index, ff_version);
		if (const auto streams = find_reusable_streams(fastfile, pak_path, inputs); streams && reuse_streams(images, *streams, mem))
		{
			ZONETOOL_INFO("Streamed images are unchanged, reusing \"%s\"", pak_path.data());
			return;
		}

		struct stream_job
		{
			T* image;
			int stream;
			std::string path;
			std::uint64_t key;
			std::optional<XStreamFile> prev_slice;
		};

		const auto prev_map = load_reusable_stream_map(fastfile, pak_path, index, ff_version);
		std::uint64_t prev_pak_size = 0;
		if (!prev_map.empty())
		{
			std::error_code ec;
			prev_pak_size = std::filesystem::file_size(filesystem::long_path(pak_path), ec);
			if (ec)
			{
				prev_pak_size = 0;
			}
		}

		constexpr std::uint32_t codec_tag_s1_lz4 = 1;
		std::vector<stream_job> jobs;
		std::size_t reused_count = 0;
		for (auto i = 0; i < 4; i++)
		{
			for (const auto& image : images)
			{
				if (image->image_stream_files[i])
				{
					continue;
				}

				image->image_stream_files[i] = mem->allocate<XStreamFile>();
				if (image->image_stream_blocks_paths[i].has_value())
				{
					const auto& path = image->image_stream_blocks_paths[i].value();
					const auto key = compute_stream_key(path, index, ff_version, codec_tag_s1_lz4);
					std::optional<XStreamFile> prev_slice;
					if (prev_pak_size > sizeof(XPakHeader))
					{
						if (const auto it = prev_map.find(key); it != prev_map.end()
							&& it->second.offset >= sizeof(XPakHeader)
							&& it->second.offsetEnd > it->second.offset
							&& it->second.offsetEnd <= prev_pak_size)
						{
							prev_slice = it->second;
							reused_count++;
						}
					}
					jobs.push_back({image, i, path, key, prev_slice});
				}
			}
		}

		const bool incremental = reused_count > 0;
		FILE* prev_fp = nullptr;
		std::vector<char> prev_io_buf;
		if (incremental)
		{
			if (_wfopen_s(&prev_fp, filesystem::long_path(pak_path).c_str(), L"rb") == 0 && prev_fp)
			{
				prev_io_buf.resize(4 * 1024 * 1024);
				setvbuf(prev_fp, prev_io_buf.data(), _IOFBF, prev_io_buf.size());
			}
			else
			{
				for (auto& job : jobs)
				{
					job.prev_slice.reset();
				}
				reused_count = 0;
			}
		}
		const auto close_prev = gsl::finally([&]
		{
			if (prev_fp)
			{
				fclose(prev_fp);
				prev_fp = nullptr;
			}
		});

		if (reused_count > 0)
		{
			ZONETOOL_INFO("Writing imagefile (%zu streams: %zu reused, %zu compressing)...",
				jobs.size(), reused_count, jobs.size() - reused_count);
		}
		else
		{
			ZONETOOL_INFO("Compressing and writing imagefile (%zu streams)...", jobs.size());
		}

		XPakHeader header{};
		std::memcpy(&header.header, ff_header.data(), ff_header.size());
		header.version = ff_version;

		const auto write_path = prev_fp ? (pak_path + ".tmp") : pak_path;
		std::vector<reusable_stream_entry> written_entries;
		written_entries.reserve(jobs.size());

		{
			pak_writer writer(write_path, header);

			constexpr std::size_t max_batch_bytes = 128ull * 1024 * 1024;
			constexpr std::size_t max_batch_items = 256;

			std::size_t cursor = 0;
			while (cursor < jobs.size())
			{
				if (jobs[cursor].prev_slice && prev_fp)
				{
					const auto& job = jobs[cursor];
					const auto& slice = *job.prev_slice;
					const auto [offset, offset_end] = writer.append_from_file(prev_fp, slice.offset, slice.offsetEnd - slice.offset);

					auto* stream_file = job.image->image_stream_files[job.stream];
					stream_file->fileIndex = index;
					stream_file->offset = offset;
					stream_file->offsetEnd = offset_end;
					written_entries.push_back({job.key, *stream_file});
					cursor++;
					continue;
				}

				std::vector<std::size_t> batch_indices;
				std::size_t batch_bytes = 0;
				while (cursor < jobs.size() && !jobs[cursor].prev_slice && batch_indices.size() < max_batch_items
					&& (batch_indices.empty() || batch_bytes < max_batch_bytes))
				{
					std::error_code ec;
					const auto fsize = std::filesystem::file_size(filesystem::long_path(jobs[cursor].path), ec);
					batch_bytes += ec ? 0 : fsize;
					batch_indices.push_back(cursor);
					cursor++;
				}

				std::vector<std::string> compressed_blocks(batch_indices.size());
				zonetool::parallel::for_each(batch_indices.size(), 1, [&](const std::size_t begin, const std::size_t end)
				{
					for (std::size_t i = begin; i < end; i++)
					{
						auto raw = utils::io::read_file(jobs[batch_indices[i]].path);
						compressed_blocks[i] = compression::lz4::compress_lz4_block(raw);
					}
				});

				for (std::size_t i = 0; i < batch_indices.size(); i++)
				{
					const auto& job = jobs[batch_indices[i]];
					const auto& data = compressed_blocks[i];
					const auto [offset, offset_end] = writer.append(data.data(), data.size());

					auto* stream_file = job.image->image_stream_files[job.stream];
					stream_file->fileIndex = index;
					stream_file->offset = offset;
					stream_file->offsetEnd = offset_end;
					written_entries.push_back({job.key, *stream_file});
				}
			}

			writer.finish(header);
		}

		if (prev_fp)
		{
			fclose(prev_fp);
			prev_fp = nullptr;
			if (!replace_file_atomic(write_path, pak_path))
			{
				throw std::runtime_error(std::format("failed to replace imagefile \"{}\"", pak_path));
			}
		}

		save_reusable_streams(fastfile, pak_path, inputs, index, ff_version, written_entries);
	}
}
