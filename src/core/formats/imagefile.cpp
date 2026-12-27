#include <std_include.hpp>

#include "imagefile.hpp"

#include <utils/flags.hpp>

namespace zonetool::imagefile
{
	namespace
	{
		constexpr std::uint32_t reusable_streams_magic = 0x54534B50u; // 'PKST'

		std::string get_reusable_streams_path(const std::string& fastfile)
		{
			return filesystem::get_cache_path(fastfile + ".pak.streams");
		}
	}

	std::uint64_t compute_stream_key(const std::string& path, const std::uint16_t index, const int ff_version, const std::uint32_t codec_tag)
	{
		fingerprint fp;
		fp.add_value(cache_revision::pak_streams)
			.add_value(index)
			.add_value(ff_version)
			.add_value(codec_tag)
			.add(utils::string::to_lower(path))
			.add_file_stamp(path);
		const auto val = fp.value();
		return val == 0 ? 1 : val;
	}

	std::optional<std::vector<XStreamFile>> find_reusable_streams(const std::string& fastfile, const std::string& pak_path, const std::uint64_t inputs)
	{
		std::string data;
		if (utils::flags::has_flag("no_cache") || !utils::io::read_file(get_reusable_streams_path(fastfile), &data)
			|| data.size() < sizeof(reusable_streams_header))
		{
			return {};
		}

		const auto* header = reinterpret_cast<const reusable_streams_header*>(data.data());
		if (header->magic != reusable_streams_magic || header->revision != cache_revision::pak_streams)
		{
			return {};
		}

		const auto expected_size = sizeof(reusable_streams_header) + static_cast<std::size_t>(header->entry_count) * sizeof(reusable_stream_entry);
		if (data.size() != expected_size)
		{
			return {};
		}

		if (header->inputs != inputs || header->pak != fingerprint().add_file_stamp(pak_path).value())
		{
			return {};
		}

		const auto* entries = reinterpret_cast<const reusable_stream_entry*>(data.data() + sizeof(reusable_streams_header));
		std::vector<XStreamFile> streams(header->entry_count);
		for (std::uint32_t i = 0; i < header->entry_count; i++)
		{
			streams[i] = entries[i].stream;
		}
		return streams;
	}

	std::unordered_map<std::uint64_t, XStreamFile> load_reusable_stream_map(const std::string& fastfile, const std::string& pak_path,
		const std::uint16_t index, const int ff_version)
	{
		std::unordered_map<std::uint64_t, XStreamFile> result;
		std::string data;
		if (utils::flags::has_flag("no_cache") || !utils::io::read_file(get_reusable_streams_path(fastfile), &data)
			|| data.size() < sizeof(reusable_streams_header))
		{
			return result;
		}

		const auto* header = reinterpret_cast<const reusable_streams_header*>(data.data());
		if (header->magic != reusable_streams_magic || header->revision != cache_revision::pak_streams
			|| header->file_index != index || header->ff_version != ff_version)
		{
			return result;
		}

		const auto expected_size = sizeof(reusable_streams_header) + static_cast<std::size_t>(header->entry_count) * sizeof(reusable_stream_entry);
		if (data.size() != expected_size || header->pak != fingerprint().add_file_stamp(pak_path).value())
		{
			return result;
		}

		const auto* entries = reinterpret_cast<const reusable_stream_entry*>(data.data() + sizeof(reusable_streams_header));
		result.reserve(header->entry_count);
		for (std::uint32_t i = 0; i < header->entry_count; i++)
		{
			if (entries[i].stream_key != 0)
			{
				result.emplace(entries[i].stream_key, entries[i].stream);
			}
		}

		return result;
	}

	bool replace_file_atomic(const std::string& tmp_path, const std::string& target_path)
	{
		const auto src = filesystem::long_path(tmp_path);
		const auto dst = filesystem::long_path(target_path);
		return MoveFileExW(src.c_str(), dst.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
	}

	pak_writer::pak_writer(const std::string& pak_path, const void* placeholder_header, const std::size_t header_size)
		: io_buffer_(4 * 1024 * 1024)
	{
		const auto path = std::filesystem::path(pak_path);
		if (path.has_parent_path())
		{
			filesystem::create_directory(path.parent_path().string());
		}

		if (_wfopen_s(&this->fp_, filesystem::long_path(path).c_str(), L"wb") != 0 || !this->fp_)
		{
			throw std::runtime_error(std::format("failed to open imagefile \"{}\" for writing", pak_path));
		}

		setvbuf(this->fp_, this->io_buffer_.data(), _IOFBF, this->io_buffer_.size());
		if (fwrite(placeholder_header, 1, header_size, this->fp_) != header_size)
		{
			throw std::runtime_error(std::format("failed to write imagefile header \"{}\"", pak_path));
		}
		this->offset_ = header_size;
	}

	pak_writer::pak_writer(const std::string& pak_path, const XPakHeader& placeholder_header)
		: pak_writer(pak_path, &placeholder_header, sizeof(XPakHeader))
	{
	}

	pak_writer::~pak_writer()
	{
		if (this->fp_)
		{
			fclose(this->fp_);
			this->fp_ = nullptr;
		}
	}

	std::pair<std::uint64_t, std::uint64_t> pak_writer::append(const void* data, const std::size_t size)
	{
		const auto start = this->offset_;
		if (size > 0)
		{
			this->sha_stream_.update(data, size);
			if (fwrite(data, 1, size, this->fp_) != size)
			{
				throw std::runtime_error("failed to write imagefile stream data");
			}
			this->offset_ += size;
		}

		return {start, this->offset_};
	}

	std::pair<std::uint64_t, std::uint64_t> pak_writer::append_from_file(FILE* src_fp, const std::uint64_t src_offset, std::uint64_t size)
	{
		const auto start = this->offset_;
		if (size == 0)
		{
			return {start, this->offset_};
		}

		if (this->copy_buffer_.empty())
		{
			this->copy_buffer_.resize(4 * 1024 * 1024);
		}

		if (_fseeki64(src_fp, static_cast<long long>(src_offset), SEEK_SET) != 0)
		{
			throw std::runtime_error("failed to seek source imagefile for stream reuse");
		}

		while (size > 0)
		{
			const auto chunk = static_cast<std::size_t>(std::min<std::uint64_t>(size, this->copy_buffer_.size()));
			if (fread(this->copy_buffer_.data(), 1, chunk, src_fp) != chunk)
			{
				throw std::runtime_error("failed to read source imagefile for stream reuse");
			}
			this->append(this->copy_buffer_.data(), chunk);
			size -= chunk;
		}

		return {start, this->offset_};
	}

	void pak_writer::finish_raw(void* header, const std::size_t header_size, const std::size_t hash_offset)
	{
		if (!this->fp_)
		{
			return;
		}

		this->sha_stream_.finish(reinterpret_cast<std::uint8_t*>(header) + hash_offset);
		_fseeki64(this->fp_, 0, SEEK_SET);
		if (fwrite(header, 1, header_size, this->fp_) != header_size)
		{
			throw std::runtime_error("failed to finalize imagefile header");
		}
		fclose(this->fp_);
		this->fp_ = nullptr;
	}

	void save_reusable_streams(const std::string& fastfile, const std::string& pak_path, const std::uint64_t inputs,
		const std::vector<XStreamFile>& streams)
	{
		std::vector<reusable_stream_entry> entries(streams.size());
		for (std::size_t i = 0; i < streams.size(); i++)
		{
			entries[i] = {0, streams[i]};
		}
		save_reusable_streams(fastfile, pak_path, inputs, 0, 0, entries);
	}

	void save_reusable_streams(const std::string& fastfile, const std::string& pak_path, const std::uint64_t inputs,
		const std::uint16_t index, const int ff_version, const std::vector<reusable_stream_entry>& entries)
	{
		const reusable_streams_header header{
			reusable_streams_magic,
			cache_revision::pak_streams,
			inputs,
			fingerprint().add_file_stamp(pak_path).value(),
			index,
			0,
			ff_version,
			static_cast<std::uint32_t>(entries.size()),
			0,
		};
		std::string data;
		data.reserve(sizeof(header) + entries.size() * sizeof(reusable_stream_entry));
		data.append(reinterpret_cast<const char*>(&header), sizeof(header));
		if (!entries.empty())
		{
			data.append(reinterpret_cast<const char*>(entries.data()), entries.size() * sizeof(reusable_stream_entry));
		}
		utils::io::write_file(get_reusable_streams_path(fastfile), data);
	}
}
