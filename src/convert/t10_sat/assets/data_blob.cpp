#include <std_include.hpp>
#include "data_blob.hpp"

#include "gfximage.hpp"
#include "streamed_data.hpp"

namespace zonetool::t10::converter::sat::data_blob
{
	namespace
	{
		std::uint64_t get_stream_key(const DataBlob& blob)
		{
			return blob.size | static_cast<std::uint64_t>(blob.flags) << 32;
		}

		std::string read_data(const DataBlob& blob)
		{
			if (blob.flags & DATA_BLOB_RESIDENT)
			{
				return {blob.data, blob.data + blob.size};
			}

			auto data = streamed_data::read(get_stream_key(blob));
			if (!data)
			{
				throw std::runtime_error(std::format("blob {:016X} is missing", get_stream_key(blob)));
			}
			return std::move(*data);
		}

		target::DataBlobPage convert_page(const DataBlobPage& source, const std::size_t offset)
		{
			target::DataBlobPage result{};
			copy_field(result, source);
			result.offset = static_cast<unsigned int>(offset);

			const auto format = gfximage::convert_format(source.format);
			if (!format)
			{
				throw std::runtime_error(std::format("blob page format {:#x} has no BO7 format", source.format));
			}
			result.format = static_cast<unsigned char>(*format);
			return result;
		}

		void set_data(target::DataBlob& blob, const std::string& data, const bool resident, utils::memory::allocator& allocator)
		{
			if (!resident)
			{
				const auto key = streamed_data::dump(data);
				blob.size = static_cast<unsigned int>(key);
				blob.flags = static_cast<target::DataBlobFlags>(key >> 32);
				return;
			}

			blob.size = static_cast<unsigned int>(data.size());
			blob.flags = target::DATA_BLOB_RESIDENT;
			blob.data = allocator.allocate_array<unsigned char>(data.size());
			std::memcpy(blob.data, data.data(), data.size());
		}
	}

	void convert(const DataBlob& source, target::DataBlob& result)
	{
		copy_field(result, source);
		result.layout = static_cast<target::DataBlobLayout>(source.layout & ~DATA_BLOB_LAYOUT_NO_TEMP);
		streamed_data::dump_blob(source);
	}

	bool convert_texture(const DataBlob& source, target::DataBlob& result, utils::memory::allocator& allocator)
	{
		copy_field(result, source);
		result.pages = convert_array<target::DataBlobPage>(source.pages, source.layout >> 9, allocator, [](const DataBlobPage& from, target::DataBlobPage& to)
		{
			to = convert_page(from, from.offset);
		});
		return streamed_data::dump_blob(source);
	}

	target::DataBlob* merge(const std::span<DataBlob* const> blobs, const std::function<void(std::size_t page, std::string& data)>& convert_data, utils::memory::allocator& allocator)
	{
		const auto& first = *blobs.front();
		auto* result = allocator.allocate<target::DataBlob>();
		result->pages = allocator.allocate_array<target::DataBlobPage>(blobs.size());

		std::string data;
		for (std::size_t i = 0; i < blobs.size(); i++)
		{
			if (blobs[i]->layout >> 9 != 1)
			{
				throw std::runtime_error("blob with more than one page cannot be merged");
			}

			result->pages[i] = convert_page(blobs[i]->pages[0], data.size());
			auto page_data = read_data(*blobs[i]);
			if (convert_data)
			{
				convert_data(i, page_data);
			}
			data += page_data;
		}

		set_data(*result, data, first.flags & DATA_BLOB_RESIDENT, allocator);
		result->layout = static_cast<target::DataBlobLayout>((first.layout & 0x1FF & ~DATA_BLOB_LAYOUT_NO_TEMP) | blobs.size() << 9);
		copy_field(result->unknown24, first.unknown24);
		return result;
	}
}
