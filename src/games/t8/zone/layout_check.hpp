#pragma once

namespace zonetool::t8
{
	bool has_inline_pointers(const zone_reader& reader, const void* data, std::size_t size);
	std::string describe_pointers(const zone_reader& reader, const void* data, std::size_t size);
	void check_pointers(const zone_reader& reader, const void* data, std::size_t size, std::initializer_list<const void*> fields);
	void require_empty(std::string_view name, std::uint64_t count, const void* pointer);

	template <typename T>
	void check_layout(const zone_reader& reader, const T& value, const std::initializer_list<const void*> fields)
	{
		check_pointers(reader, &value, sizeof(T), fields);
	}
}
