#include <std_include.hpp>
#include "layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		const void* read_pointer(const void* data, const std::size_t offset)
		{
			const void* value{};
			std::memcpy(&value, static_cast<const std::uint8_t*>(data) + offset, sizeof(value));
			return value;
		}
	}

	bool has_inline_pointers(const zone_reader& reader, const void* data, const std::size_t size)
	{
		for (std::size_t offset = 0; offset + sizeof(void*) <= size; offset += sizeof(void*))
		{
			if (reader.is_inline(read_pointer(data, offset)))
			{
				return true;
			}
		}

		return false;
	}

	std::string describe_pointers(const zone_reader& reader, const void* data, const std::size_t size)
	{
		std::string text;
		for (std::size_t offset = 0; offset + sizeof(void*) <= size; offset += sizeof(void*))
		{
			if (reader.is_inline(read_pointer(data, offset)))
			{
				text += std::format("{}0x{:X}", text.empty() ? "" : ", ", offset);
			}
		}

		return text.empty() ? "none" : text;
	}
}
