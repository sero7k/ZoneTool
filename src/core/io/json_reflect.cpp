#include <std_include.hpp>
#include "json_reflect.hpp"

namespace zonetool::json_reflect::detail
{
	namespace
	{
		template <typename Json>
		Json& open_field_impl(Json& data, const std::string_view key)
		{
			return data[std::string(key)];
		}

		template <typename Json>
		Json& open_element_impl(Json& data, const std::size_t index)
		{
			return data[index];
		}

		template <typename Json>
		const Json* find_field_impl(const Json& data, const std::string_view key)
		{
			const auto entry = data.find(key);
			if (entry == data.end() || entry->is_null())
			{
				return nullptr;
			}
			return &(*entry);
		}

		template <typename Json>
		const Json* find_element_impl(const Json& data, const std::size_t index)
		{
			const auto& entry = data[index];
			return entry.is_null() ? nullptr : &entry;
		}

		template <typename Json>
		std::size_t array_size_impl(const Json& data)
		{
			return data.is_array() ? data.size() : 0;
		}

		template <typename Json>
		void write_string_impl(Json& data, const char* value, const null_string mode)
		{
			if (value)
			{
				data = value;
			}
			else if (mode == null_string::empty)
			{
				data = "";
			}
			else
			{
				data = nullptr;
			}
		}

		template <typename Json>
		void write_char_array_impl(Json& data, const char* value, const std::size_t size)
		{
			data = std::string(value, strnlen(value, size));
		}

		template <typename Json, typename CharPtr>
		void read_string_impl(const Json& data, CharPtr& value, zone_memory* mem, const null_string mode)
		{
			const auto string = data.template get<std::string>();
			if (string.empty() && mode == null_string::empty)
			{
				value = nullptr;
			}
			else
			{
				value = mem->duplicate_string(string);
			}
		}

		template <typename Json>
		void read_char_array_impl(const Json& data, char* value, const std::size_t size)
		{
			const auto string = data.template get<std::string>();
			const auto length = std::min(string.size(), size - 1);
			std::memcpy(value, string.data(), length);
			value[length] = 0;
		}
	}

	json& open_field(json& data, const std::string_view key) { return open_field_impl(data, key); }
	ordered_json& open_field(ordered_json& data, const std::string_view key) { return open_field_impl(data, key); }

	json& open_element(json& data, const std::size_t index) { return open_element_impl(data, index); }
	ordered_json& open_element(ordered_json& data, const std::size_t index) { return open_element_impl(data, index); }

	const json* find_field(const json& data, const std::string_view key) { return find_field_impl(data, key); }
	const ordered_json* find_field(const ordered_json& data, const std::string_view key) { return find_field_impl(data, key); }

	const json* find_element(const json& data, const std::size_t index) { return find_element_impl(data, index); }
	const ordered_json* find_element(const ordered_json& data, const std::size_t index) { return find_element_impl(data, index); }

	std::size_t array_size(const json& data) { return array_size_impl(data); }
	std::size_t array_size(const ordered_json& data) { return array_size_impl(data); }

	std::size_t element_size(const json& data) { return data.size(); }
	std::size_t element_size(const ordered_json& data) { return data.size(); }

	void write_bool(json& data, const bool value) { data = value; }
	void write_bool(ordered_json& data, const bool value) { data = value; }

	void write_i64(json& data, const std::int64_t value) { data = value; }
	void write_i64(ordered_json& data, const std::int64_t value) { data = value; }

	void write_u64(json& data, const std::uint64_t value) { data = value; }
	void write_u64(ordered_json& data, const std::uint64_t value) { data = value; }

	void write_f32(json& data, const float value) { data = value; }
	void write_f32(ordered_json& data, const float value) { data = value; }

	void write_f64(json& data, const double value) { data = value; }
	void write_f64(ordered_json& data, const double value) { data = value; }

	void write_string(json& data, const char* value, const null_string mode) { write_string_impl(data, value, mode); }
	void write_string(ordered_json& data, const char* value, const null_string mode) { write_string_impl(data, value, mode); }

	void write_std_string(json& data, const std::string& value) { data = value; }
	void write_std_string(ordered_json& data, const std::string& value) { data = value; }

	void write_char_array(json& data, const char* value, const std::size_t size) { write_char_array_impl(data, value, size); }
	void write_char_array(ordered_json& data, const char* value, const std::size_t size) { write_char_array_impl(data, value, size); }

	void read_bool(const json& data, bool& value) { data.get_to(value); }
	void read_bool(const ordered_json& data, bool& value) { data.get_to(value); }

	void read_i64(const json& data, std::int64_t& value) { data.get_to(value); }
	void read_i64(const ordered_json& data, std::int64_t& value) { data.get_to(value); }

	void read_u64(const json& data, std::uint64_t& value) { data.get_to(value); }
	void read_u64(const ordered_json& data, std::uint64_t& value) { data.get_to(value); }

	void read_f32(const json& data, float& value) { data.get_to(value); }
	void read_f32(const ordered_json& data, float& value) { data.get_to(value); }

	void read_f64(const json& data, double& value) { data.get_to(value); }
	void read_f64(const ordered_json& data, double& value) { data.get_to(value); }

	void read_string(const json& data, const char*& value, zone_memory* mem, const null_string mode) { read_string_impl(data, value, mem, mode); }
	void read_string(const ordered_json& data, const char*& value, zone_memory* mem, const null_string mode) { read_string_impl(data, value, mem, mode); }

	void read_string(const json& data, char*& value, zone_memory* mem, const null_string mode) { read_string_impl(data, value, mem, mode); }
	void read_string(const ordered_json& data, char*& value, zone_memory* mem, const null_string mode) { read_string_impl(data, value, mem, mode); }

	void read_char_array(const json& data, char* value, const std::size_t size) { read_char_array_impl(data, value, size); }
	void read_char_array(const ordered_json& data, char* value, const std::size_t size) { read_char_array_impl(data, value, size); }

	std::string read_std_string(const json& data) { return data.get<std::string>(); }
	std::string read_std_string(const ordered_json& data) { return data.get<std::string>(); }
}
