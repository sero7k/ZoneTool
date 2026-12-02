#include <std_include.hpp>
#include "xpak.hpp"

#include <log.hpp>

#include <utils/cryptography.hpp>

#include <xxhash.h>

namespace zonetool::xpak
{
	namespace
	{
		std::uint64_t align(const std::uint64_t value, const std::uint64_t alignment)
		{
			return (value + alignment - 1) & ~(alignment - 1);
		}

		void fill_to(std::ofstream& stream, const std::uint64_t end)
		{
			const auto position = static_cast<std::uint64_t>(stream.tellp());
			if (end > position)
			{
				const std::string padding(end - position, '\xA7');
				stream.write(padding.data(), padding.size());
			}
		}

		file_header make_header(const file_type type, const std::uint16_t version, const std::uint64_t id)
		{
			file_header header{};
			header.magic = 'IPAK';
			header.version = version;
			header.headerVersion = 0x17;
			header.unknown8 = 1;
			header.type = type;
			header.id = id;
			return header;
		}

		void write_index(std::ofstream& stream, file_header& header, const std::vector<index_entry>& index)
		{
			const auto size = index.size() * sizeof(index_entry);
			header.index = {index.size(), static_cast<std::uint64_t>(stream.tellp()), size};
			stream.write(reinterpret_cast<const char*>(index.data()), size);

			const auto hash = XXH64(index.data(), size, 0);
			const auto digest = utils::cryptography::sha256::compute(reinterpret_cast<const std::uint8_t*>(&hash), sizeof(hash));
			std::memcpy(header.indexHash, digest.data(), sizeof(header.indexHash));
		}

		void finish_file(std::ofstream& stream, file_header& header)
		{
			fill_to(stream, align(stream.tellp(), 0x8000));
			header.fileSize = stream.tellp();
			stream.seekp(0);
			stream.write(reinterpret_cast<const char*>(&header), sizeof(header));
		}

		class xsub_writer
		{
		public:
			xsub_writer(const std::filesystem::path& path, const std::uint16_t number, const std::uint64_t id)
				: stream_(path, std::ios::binary | std::ios::trunc)
				, number_(number)
				, header_(make_header(XPAK_FILE_XSUB, 1, id))
			{
				this->stream_.write(reinterpret_cast<const char*>(&this->header_), sizeof(this->header_));
				fill_to(this->stream_, 0x8000);
			}

			bool is_open() const
			{
				return this->stream_.is_open();
			}

			bool has_room(const std::size_t size)
			{
				return this->index_.empty() || align(this->position(), 0x80) + size <= 0x40000000;
			}

			index_entry add(const std::uint64_t key, const std::string& data)
			{
				fill_to(this->stream_, align(this->position(), 0x80));

				index_entry entry{};
				entry.key = key;
				entry.storedSize = static_cast<std::uint32_t>(data.size());
				entry.location = (static_cast<std::uint32_t>(this->number_) << 23) | static_cast<std::uint32_t>(this->position() >> 7);
				entry.size = static_cast<std::uint32_t>(data.size());

				this->stream_.write(data.data(), data.size());
				this->data_end_ = this->position();
				this->index_.emplace_back(entry);
				return entry;
			}

			void finish()
			{
				this->header_.data = {this->index_.size(), 0x8000, this->data_end_ - 0x8000};
				fill_to(this->stream_, align(this->data_end_, 0x8000));
				write_index(this->stream_, this->header_, this->index_);
				finish_file(this->stream_, this->header_);
				this->stream_.close();
			}

		private:
			std::uint64_t position()
			{
				return this->stream_.tellp();
			}

			std::ofstream stream_;
			std::uint16_t number_;
			file_header header_;
			std::vector<index_entry> index_;
			std::uint64_t data_end_{0x8000};
		};
	}

	std::uint64_t make_key(const std::string_view data)
	{
		return XXH64(data.data(), data.size(), 0) & 0x7FFFFFFFFFFFFFFF;
	}

	std::string get_entry_name(const std::uint64_t key)
	{
		return std::format("xpak\\{:016x}.bin", key);
	}

	bool write(const std::filesystem::path& folder, const std::string& name, const std::vector<std::uint64_t>& keys, const entry_reader& read_entry,
		const write_settings& settings)
	{
		auto sorted_keys = keys;
		std::sort(sorted_keys.begin(), sorted_keys.end());
		sorted_keys.erase(std::unique(sorted_keys.begin(), sorted_keys.end()), sorted_keys.end());

		std::filesystem::create_directories(folder);

		std::vector<xsub_record> records;
		std::vector<index_entry> index;
		std::unique_ptr<xsub_writer> xsub;

		for (const auto key : sorted_keys)
		{
			const auto data = read_entry(key);
			if (!data)
			{
				ZONETOOL_WARNING("xpak entry %016llX of \"%s\" is not found", key, name.data());
				continue;
			}

			if (!xsub || !xsub->has_room(data->size()))
			{
				if (xsub)
				{
					xsub->finish();
				}

				const auto number = static_cast<std::uint16_t>(records.size());
				const auto id = XXH64(name.data(), name.size(), number);
				xsub = std::make_unique<xsub_writer>(folder / std::format("{}-{:05}.xsub", name, number), number, id);
				if (!xsub->is_open())
				{
					ZONETOOL_ERROR("Cannot write the xsub files of \"%s\"", name.data());
					return false;
				}

				records.emplace_back(xsub_record{id, settings.xsub_flags, number});
			}

			index.emplace_back(xsub->add(key, *data));
		}

		if (!xsub)
		{
			return false;
		}

		xsub->finish();

		std::ofstream stream(folder / (name + ".xpak"), std::ios::binary | std::ios::trunc);
		if (!stream.is_open())
		{
			ZONETOOL_ERROR("Cannot write \"%s.xpak\"", name.data());
			return false;
		}

		auto header = make_header(XPAK_FILE_LOCAL, settings.version, records.front().id);
		header.xsubIndexBits = 9;
		header.xsubCount = static_cast<std::uint32_t>(records.size());
		for (auto* section : {&header.unknown7B8, &header.unknown7D0, &header.unknown7E8})
		{
			section->offset = ~0ull;
		}

		stream.write(reinterpret_cast<const char*>(&header), sizeof(header));
		stream.write(reinterpret_cast<const char*>(records.data()), records.size() * sizeof(xsub_record));
		fill_to(stream, 0x8000);
		write_index(stream, header, index);
		finish_file(stream, header);

		ZONETOOL_INFO("xpak \"%s\" written with %zu entries in %zu xsub files", name.data(), index.size(), records.size());
		return true;
	}
}
