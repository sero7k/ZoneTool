#pragma once

namespace havok::packfile
{
	class writer // hk_2014.2.0-r1, 64-bit
	{
	public:
		static constexpr std::size_t object_header_size = 0x10;

		std::size_t add_object(const std::string& class_name, std::size_t size);
		std::size_t add_data(std::string_view data);
		void set_value(std::size_t offset, std::string_view data);
		void set_array(std::size_t field, std::string_view data, std::size_t count);
		void set_data(std::size_t field, std::size_t target);
		void set_object(std::size_t field, std::size_t target);
		std::string finish() const;

		template <typename T>
		void set(const std::size_t offset, const T& value)
		{
			this->set_value(offset, {reinterpret_cast<const char*>(&value), sizeof(T)});
		}

	private:
		struct fixup
		{
			std::size_t field;
			std::size_t target;
		};

		struct object
		{
			std::size_t offset;
			std::string class_name;
		};

		std::string data_;
		std::vector<fixup> data_fixups_;
		std::vector<fixup> object_fixups_;
		std::vector<object> objects_;
	};
}
