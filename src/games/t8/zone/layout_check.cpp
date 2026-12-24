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

	void check_pointers(const zone_reader& reader, const void* data, const std::size_t size, const std::initializer_list<const void*> fields)
	{
		for (std::size_t offset = 0; offset + sizeof(void*) <= size; offset += sizeof(void*))
		{
			const auto value = read_pointer(data, offset);
			const auto is_field = std::ranges::contains(fields, static_cast<const void*>(static_cast<const std::uint8_t*>(data) + offset));
			if (!is_field && reader.is_inline(value))
			{
				throw std::runtime_error(std::format("unmapped pointer at 0x{:X} of a 0x{:X} byte struct, inline pointers at {}",
					offset, size, describe_pointers(reader, data, size)));
			}

			if (is_field && value && !reader.is_inline(value) && !reader.is_offset(value))
			{
				throw std::runtime_error(std::format("field 0x{:X} of a 0x{:X} byte struct holds 0x{:X}, not a pointer",
					offset, size, reinterpret_cast<std::uintptr_t>(value)));
			}
		}
	}

	void require_empty(const std::string_view name, const std::uint64_t count, const void* pointer)
	{
		if (count && pointer)
		{
			throw std::runtime_error(std::format("{} has {} elements of unknown size", name, count));
		}
	}
}
