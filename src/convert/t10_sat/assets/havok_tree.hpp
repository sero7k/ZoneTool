#pragma once

#include <formats/havok_tagfile.hpp>

namespace zonetool::t10::converter::sat::havok
{
	namespace tag = ::havok::tagfile;

	enum class node_kind
	{
		zero,
		integer,
		real,
		text,
		record,
		array,
		packed_array,
		pointer,
	};

	struct node
	{
		node_kind kind{};
		std::string type;
		std::int64_t integer{};
		double real{};
		std::string bytes;
		std::uint32_t packed_type{};
		std::vector<node> elements;
		std::vector<std::pair<std::string, node>> members;
		std::shared_ptr<node> target;

		static node make_integer(std::int64_t value);
		static node make_real(double value);
		static node make_array(std::vector<node> elements);
		static node make_record(std::string type, std::vector<std::pair<std::string, node>> members);
		static node make_pointer(node target);

		bool has(std::string_view member) const;
		node& operator[](std::string_view member);
		const node& operator[](std::string_view member) const;
		void set(std::string_view member, node value);
		node take(std::string_view member);
	};

	class type_table
	{
	public:
		explicit type_table(const std::vector<tag::type_info>& types);

		std::uint32_t find(std::string_view name) const;
		std::uint32_t resolve(std::uint32_t type) const;
		std::uint32_t size(std::uint32_t type) const;
		std::uint32_t kind(std::uint32_t type) const;
		bool is_fixed(std::uint32_t type) const;
		bool is_relative(std::uint32_t type) const;
		bool is_plain(std::uint32_t type) const;
		std::uint32_t element_type(std::uint32_t type) const;
		std::uint32_t fixed_count(std::uint32_t type) const;
		std::vector<const tag::type_member*> members(std::uint32_t type) const;
		const tag::type_info& get(std::uint32_t type) const;

	private:
		std::optional<std::uint32_t> find_template(std::uint32_t type, std::string_view name) const;

		const std::vector<tag::type_info>& types_;
	};

	bool same_plain_layout(const type_table& source, std::uint32_t source_type, const type_table& target, std::uint32_t target_type);

	class tree_reader
	{
	public:
		explicit tree_reader(const tag::file& file);

		node read_root();
		void unpack(node& value) const;
		node make_bytes(std::string bytes) const;
		std::size_t count(const node& value) const;
		const type_table& types() const;

	private:
		node read(std::uint32_t type, std::size_t offset);
		node read_plain(std::uint32_t type, std::string_view data, std::size_t offset) const;
		node read_scalar(std::uint32_t type, std::string_view data, std::size_t offset) const;
		node read_array(std::uint32_t element_type, std::size_t offset, std::size_t count);
		node read_item(std::uint32_t item);

		const tag::file& file_;
		type_table types_;
		std::unordered_map<std::size_t, std::uint32_t> items_by_offset_;
		std::unordered_map<std::uint32_t, std::shared_ptr<node>> objects_;
	};

	struct pending_reference
	{
		std::size_t offset;
		std::uint32_t type;
		const node* value;
	};

	class tree_writer
	{
	public:
		tree_writer(const std::vector<tag::type_info>& types, const tree_reader& source);

		std::string write(const node& root);

	private:
		void encode(std::string& data, std::size_t offset, std::uint32_t type, const node& value, std::vector<pending_reference>& pending);
		void encode_scalar(std::string& data, std::size_t offset, std::uint32_t type, const node& value) const;
		void write_reference(std::size_t offset, std::uint32_t type, const node& value);
		tag::writer::reference write_elements(std::uint32_t element_type, const node& value);
		tag::writer::reference write_object(const std::shared_ptr<node>& value);

		type_table types_;
		const tree_reader& source_;
		tag::writer writer_;
		std::unordered_map<const node*, tag::writer::reference> objects_;
	};
}
