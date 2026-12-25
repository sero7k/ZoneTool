#include <std_include.hpp>
#include "../s2.hpp"
#include "image_pak.hpp"

#include <formats/imagefile.hpp>

namespace zonetool::s2::image_pak
{
	namespace
	{
		std::uint64_t get_stream_inputs(const std::span<const std::filesystem::path> streams)
		{
			fingerprint result;
			result.add_value(cache_revision::pak_streams).add(toc_magic);
			for (const auto& stream : streams)
			{
				result.add_file_stamp(stream);
			}

			return result.value();
		}

		std::vector<XStreamFile> write_streams(const std::string& zone_name, const std::filesystem::path& pak_path,
			const std::span<const std::filesystem::path> streams)
		{
			const auto path = pak_path.string();
			const auto inputs = get_stream_inputs(streams);
			if (auto written = imagefile::find_reusable_streams(zone_name, path, inputs); written && written->size() == streams.size())
			{
				ZONETOOL_INFO("Streamed images are unchanged, reusing \"%s\"", path.data());
				return *std::move(written);
			}

			ZONETOOL_INFO("Writing %zu image streams to \"%s\"...", streams.size(), path.data());

			std::vector<XStreamFile> written;
			written.reserve(streams.size());
			for (const auto& location : xfile::write_s2_pak(pak_path, toc_magic, streams))
			{
				written.emplace_back(XStreamFile{.offset = location.offset, .offsetEnd = location.offset + location.size});
			}

			imagefile::save_reusable_streams(zone_name, path, inputs, written);
			return written;
		}
	}

	std::optional<std::vector<toc_entry>> parse_toc(const std::string_view data)
	{
		if (data.size() < sizeof(toc_header))
		{
			return {};
		}

		const auto* header = reinterpret_cast<const toc_header*>(data.data());
		if (std::string_view(header->magic, sizeof(header->magic)) != toc_magic
			|| sizeof(toc_header) + std::size_t{header->entry_count} * sizeof(toc_entry) > data.size())
		{
			return {};
		}

		const auto* entries = reinterpret_cast<const toc_entry*>(data.data() + sizeof(toc_header));
		return std::vector<toc_entry>(entries, entries + header->entry_count);
	}

	std::string get_pak_name(const std::string& zone_name)
	{
		return zone_name + ".pak";
	}

	void write(const std::string& zone_name, const std::filesystem::path& folder, const std::span<const image_streams> images,
		std::vector<XStreamFileKey>& keys)
	{
		const auto pak_path = folder / get_pak_name(zone_name);

		std::vector<std::filesystem::path> streams;
		for (const auto& image : images)
		{
			for (const auto& pixels : image.pixels)
			{
				if (pixels)
				{
					streams.emplace_back(*pixels);
				}
			}
		}

		if (streams.empty())
		{
			std::filesystem::remove(pak_path);
			return;
		}

		const auto written = write_streams(zone_name, pak_path, streams);
		auto location = written.begin();
		for (const auto& image : images)
		{
			for (auto i = 0u; i < toc_stream_count; i++)
			{
				if (!image.pixels[i])
				{
					continue;
				}

				XStreamFileLocation stream{};
				stream.offset = location->offset;
				stream.size = static_cast<std::uint32_t>(location->offsetEnd - location->offset);
				stream.fileIndex = XStreamFileLocation::zone_pak_index;
				keys.at(image.first_key + i) = std::bit_cast<XStreamFileKey>(stream);
				++location;
			}
		}
	}
}
