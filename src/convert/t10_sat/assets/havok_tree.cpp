#include <std_include.hpp>
#include "havok_tree.hpp"

namespace zonetool::t10::converter::sat::havok
{
	namespace
	{
		template <typename T>
		T read_value(const std::string_view data, const std::size_t offset)
		{
			if (offset + sizeof(T) > data.size())
			{
				throw std::runtime_error("havok tree: read out of range");
			}

			T value{};
			std::memcpy(&value, data.data() + offset, sizeof(T));
			return value;
		}

		template <typename T>
		void write_value(std::string& data, const std::size_t offset, const T value)
		{
			if (offset + sizeof(T) > data.size())
			{
				throw std::runtime_error("havok tree: write out of range");
			}

			std::memcpy(data.data() + offset, &value, sizeof(T));
		}
	}

	node node::make_integer(const std::int64_t value)
	{
		node result{node_kind::integer};
		result.integer = value;
		return result;
	}

	node node::make_real(const double value)
	{
		node result{node_kind::real};
		result.real = value;
		return result;
	}

	node node::make_array(std::vector<node> elements)
	{
		node result{node_kind::array};
		result.elements = std::move(elements);
		return result;
	}

	node node::make_record(std::string type, std::vector<std::pair<std::string, node>> members)
	{
		node result{node_kind::record, std::move(type)};
		result.members = std::move(members);
		return result;
	}

	node node::make_pointer(node target)
	{
		node result{node_kind::pointer};
		result.target = std::make_shared<node>(std::move(target));
		return result;
	}

	bool node::has(const std::string_view member) const
	{
		return std::ranges::find(this->members, member, &std::pair<std::string, node>::first) != this->members.end();
	}

	const node& node::operator[](const std::string_view member) const
	{
		const auto found = std::ranges::find(this->members, member, &std::pair<std::string, node>::first);
		if (found == this->members.end())
		{
			throw std::runtime_error(std::format("havok tree: {} has no member {}", this->type, member));
		}

		return found->second;
	}

	node& node::operator[](const std::string_view member)
	{
		return const_cast<node&>(std::as_const(*this)[member]);
	}

	void node::set(const std::string_view member, node value)
	{
		if (this->has(member))
		{
			(*this)[member] = std::move(value);
			return;
		}

		this->members.emplace_back(member, std::move(value));
	}

	node node::take(const std::string_view member)
	{
		auto result = std::move((*this)[member]);
		std::erase_if(this->members, [&](const auto& entry) { return entry.first == member; });
		return result;
	}

	type_table::type_table(const std::vector<tag::type_info>& types)
		: types_(types)
	{
	}

	std::uint32_t type_table::find(const std::string_view name) const
	{
		for (auto i = 1u; i < this->types_.size(); i++)
		{
			if (this->types_[i].name == name)
			{
				return i;
			}
		}

		throw std::runtime_error(std::format("havok tree: no BO7 type {}", name));
	}

	const tag::type_info& type_table::get(const std::uint32_t type) const
	{
		return this->types_.at(type);
	}

	std::uint32_t type_table::resolve(std::uint32_t type) const
	{
		while (this->kind(type) == tag::kind_void && this->types_[type].parent)
		{
			type = this->types_[type].parent;
		}

		return type;
	}

	std::uint32_t type_table::size(std::uint32_t type) const
	{
		while (!this->types_.at(type).size && this->types_[type].parent)
		{
			type = this->types_[type].parent;
		}

		return this->types_[type].size;
	}

	std::uint32_t type_table::kind(const std::uint32_t type) const
	{
		return this->types_.at(type).format & tag::format_kind_mask;
	}

	bool type_table::is_fixed(const std::uint32_t type) const
	{
		return (this->types_.at(type).format & tag::format_fixed_size) != 0;
	}

	bool type_table::is_relative(const std::uint32_t type) const
	{
		return this->types_.at(type).name.starts_with("hkRel") || this->types_[type].name == "hkFreeListRelArrayStorage";
	}

	bool type_table::is_plain(const std::uint32_t type) const
	{
		const auto resolved = this->resolve(type);
		switch (this->kind(resolved))
		{
		case tag::kind_bool:
		case tag::kind_int:
		case tag::kind_float:
			return true;
		case tag::kind_array:
			return this->is_fixed(resolved) && this->is_plain(this->element_type(resolved));
		case tag::kind_record:
			return std::ranges::all_of(this->members(resolved), [this](const auto* member) { return this->is_plain(member->type); });
		default:
			return false;
		}
	}

	std::uint32_t type_table::element_type(const std::uint32_t type) const
	{
		const auto& info = this->types_.at(type);
		return info.subtype ? info.subtype : this->find_template(type, "tT").value_or(0);
	}

	std::uint32_t type_table::fixed_count(const std::uint32_t type) const
	{
		return this->find_template(type, "vN").value_or(this->types_.at(type).format >> 8);
	}

	std::vector<const tag::type_member*> type_table::members(const std::uint32_t type) const
	{
		const auto& info = this->types_.at(type);
		auto result = info.parent ? this->members(info.parent) : std::vector<const tag::type_member*>{};
		for (const auto& member : info.members)
		{
			result.push_back(&member);
		}

		return result;
	}

	std::optional<std::uint32_t> type_table::find_template(const std::uint32_t type, const std::string_view name) const
	{
		for (const auto& [template_name, value] : this->types_.at(type).templates)
		{
			if (template_name == name)
			{
				return value;
			}
		}

		return {};
	}

	bool same_plain_layout(const type_table& source, const std::uint32_t source_type, const type_table& target, const std::uint32_t target_type)
	{
		const auto a = source.resolve(source_type);
		const auto b = target.resolve(target_type);
		if (source.kind(a) != target.kind(b) || source.size(a) != target.size(b))
		{
			return false;
		}

		if (source.kind(a) == tag::kind_array)
		{
			return source.fixed_count(a) == target.fixed_count(b)
				&& same_plain_layout(source, source.element_type(a), target, target.element_type(b));
		}

		if (source.kind(a) != tag::kind_record)
		{
			return true;
		}

		return std::ranges::equal(source.members(a), target.members(b), [&](const auto* x, const auto* y)
		{
			return x->name == y->name && x->offset == y->offset && same_plain_layout(source, x->type, target, y->type);
		});
	}

	tree_reader::tree_reader(const tag::file& file)
		: file_(file)
		, types_(file.types())
	{
		const auto& items = file.items();
		for (auto i = 1u; i < items.size(); i++)
		{
			const auto [entry, inserted] = this->items_by_offset_.try_emplace(items[i].offset, i);
			if (!inserted && (items[i].flags & tag::item_object))
			{
				entry->second = i;
			}
		}
	}

	const type_table& tree_reader::types() const
	{
		return this->types_;
	}

	node tree_reader::read_root()
	{
		const auto& root = this->file_.get_item(1);
		return this->read(root.type, root.offset);
	}

	node tree_reader::read_scalar(const std::uint32_t type, const std::string_view data, const std::size_t offset) const
	{
		const auto size = this->types_.size(type);
		if (this->types_.kind(type) == tag::kind_float)
		{
			switch (size)
			{
			case 2:
				return node::make_real(std::bit_cast<float>(static_cast<std::uint32_t>(read_value<std::uint16_t>(data, offset)) << 16));
			case 4:
				return node::make_real(read_value<float>(data, offset));
			default:
				return node::make_real(read_value<double>(data, offset));
			}
		}

		const auto is_signed = (this->types_.get(type).format & tag::format_signed) != 0;
		switch (size)
		{
		case 1:
			return node::make_integer(is_signed ? read_value<std::int8_t>(data, offset) : read_value<std::uint8_t>(data, offset));
		case 2:
			return node::make_integer(is_signed ? read_value<std::int16_t>(data, offset) : read_value<std::uint16_t>(data, offset));
		case 4:
			return node::make_integer(is_signed ? read_value<std::int32_t>(data, offset) : read_value<std::uint32_t>(data, offset));
		case 8:
			return node::make_integer(read_value<std::int64_t>(data, offset));
		default:
			throw std::runtime_error(std::format("havok tree: {} is not a scalar", this->types_.get(type).name));
		}
	}

	node tree_reader::read_plain(const std::uint32_t type, const std::string_view data, const std::size_t offset) const
	{
		const auto resolved = this->types_.resolve(type);
		if (this->types_.kind(resolved) == tag::kind_record)
		{
			node result{node_kind::record, this->types_.get(resolved).name};
			for (const auto* member : this->types_.members(resolved))
			{
				result.members.emplace_back(member->name, this->read_plain(member->type, data, offset + member->offset));
			}
			return result;
		}

		if (this->types_.kind(resolved) == tag::kind_array)
		{
			const auto element = this->types_.element_type(resolved);
			node result{node_kind::array};
			for (auto i = 0u; i < this->types_.fixed_count(resolved); i++)
			{
				result.elements.push_back(this->read_plain(element, data, offset + i * this->types_.size(element)));
			}
			return result;
		}

		return this->read_scalar(resolved, data, offset);
	}

	void tree_reader::unpack(node& value) const
	{
		if (value.kind != node_kind::packed_array)
		{
			return;
		}

		std::vector<node> elements;
		const auto size = this->types_.size(value.packed_type);
		for (std::size_t offset = 0; offset < value.bytes.size(); offset += size)
		{
			elements.push_back(this->read_plain(value.packed_type, value.bytes, offset));
		}
		value = node::make_array(std::move(elements));
	}

	node tree_reader::read_array(const std::uint32_t element_type, const std::size_t offset, const std::size_t count)
	{
		const auto size = this->types_.size(element_type);
		if (this->types_.is_plain(element_type))
		{
			const auto data = this->file_.data();
			if (offset + count * size > data.size())
			{
				throw std::runtime_error("havok tree: array out of range");
			}

			node result{node_kind::packed_array};
			result.packed_type = element_type;
			result.bytes = data.substr(offset, count * size);
			return result;
		}

		node result{node_kind::array};
		result.elements.reserve(count);
		for (std::size_t i = 0; i < count; i++)
		{
			result.elements.push_back(this->read(element_type, offset + i * size));
		}
		return result;
	}

	node tree_reader::read_item(const std::uint32_t item)
	{
		auto& object = this->objects_[item];
		if (!object)
		{
			const auto& info = this->file_.get_item(item);
			object = std::make_shared<node>(this->read(info.type, info.offset));
		}

		node result{node_kind::pointer};
		result.target = object;
		return result;
	}

	node tree_reader::read(const std::uint32_t type, const std::size_t offset)
	{
		const auto data = this->file_.data();
		const auto resolved = this->types_.resolve(type);
		switch (this->types_.kind(resolved))
		{
		case tag::kind_bool:
		case tag::kind_int:
		case tag::kind_float:
			return this->read_scalar(resolved, data, offset);
		case tag::kind_record:
		{
			node result{node_kind::record, this->types_.get(resolved).name};
			for (const auto* member : this->types_.members(resolved))
			{
				result.members.emplace_back(member->name, this->read(member->type, offset + member->offset));
			}
			return result;
		}
		case tag::kind_array:
		{
			const auto element = this->types_.element_type(resolved);
			if (this->types_.is_fixed(resolved))
			{
				node result{node_kind::array};
				for (auto i = 0u; i < this->types_.fixed_count(resolved); i++)
				{
					result.elements.push_back(this->read(element, offset + i * this->types_.size(element)));
				}
				return result;
			}

			if (this->types_.is_relative(resolved))
			{
				const auto is_view = this->types_.size(resolved) == 8;
				const auto start = is_view ? read_value<std::int32_t>(data, offset) : read_value<std::int64_t>(data, offset);
				const auto count = read_value<std::uint32_t>(data, offset + (is_view ? 4 : 8));
				return this->read_array(element, offset + static_cast<std::size_t>(start), count);
			}

			const auto index = read_value<std::uint64_t>(data, offset);
			if (!index)
			{
				return node::make_array({});
			}

			const auto& item = this->file_.get_item(index);
			return this->read_array(item.type, item.offset, item.count);
		}
		case tag::kind_pointer:
		{
			const auto value = read_value<std::int64_t>(data, offset);
			if (!value)
			{
				return node{node_kind::pointer};
			}

			if (!this->types_.is_relative(resolved))
			{
				return this->read_item(static_cast<std::uint32_t>(value));
			}

			const auto item = this->items_by_offset_.find(offset + static_cast<std::size_t>(value));
			if (item == this->items_by_offset_.end())
			{
				throw std::runtime_error("havok tree: relative pointer without an item");
			}
			return this->read_item(item->second);
		}
		case tag::kind_string:
		{
			node result{node_kind::text};
			const auto index = read_value<std::uint64_t>(data, offset);
			if (index)
			{
				const auto& item = this->file_.get_item(index);
				const auto text = data.substr(item.offset, item.count);
				result.bytes = text.substr(0, text.find('\0'));
			}
			return result;
		}
		default:
			throw std::runtime_error(std::format("havok tree: cannot read type {}", this->types_.get(resolved).name));
		}
	}

	node tree_reader::make_bytes(std::string bytes) const
	{
		node result{node_kind::packed_array};
		result.packed_type = this->types_.find("hkUint8");
		result.bytes = std::move(bytes);
		return result;
	}

	std::size_t tree_reader::count(const node& value) const
	{
		switch (value.kind)
		{
		case node_kind::array:
			return value.elements.size();
		case node_kind::packed_array:
			return value.bytes.size() / this->types_.size(value.packed_type);
		case node_kind::text:
			return value.bytes.empty() ? 0 : value.bytes.size() + 1;
		default:
			throw std::runtime_error("havok tree: value is not an array");
		}
	}

	tree_writer::tree_writer(const std::vector<tag::type_info>& types, const tree_reader& source)
		: types_(types)
		, source_(source)
		, writer_(types)
	{
		this->writer_.set_sdk_version("20240200");
	}

	std::string tree_writer::write(const node& root)
	{
		const auto type = this->types_.find(root.type);
		std::string data(this->types_.size(type), '\0');
		std::vector<pending_reference> pending;
		this->encode(data, 0, type, root, pending);
		const auto target = this->writer_.add_object(type, data.data());
		for (const auto& reference : pending)
		{
			this->write_reference(target.offset + reference.offset, reference.type, *reference.value);
		}

		return this->writer_.finish(target.item);
	}

	void tree_writer::encode_scalar(std::string& data, const std::size_t offset, const std::uint32_t type, const node& value) const
	{
		const auto size = this->types_.size(type);
		if (this->types_.kind(type) == tag::kind_float)
		{
			if (value.kind != node_kind::real)
			{
				throw std::runtime_error(std::format("havok tree: no float value for {}", this->types_.get(type).name));
			}

			switch (size)
			{
			case 2:
				write_value(data, offset, static_cast<std::uint16_t>(std::bit_cast<std::uint32_t>(static_cast<float>(value.real)) >> 16));
				break;
			case 4:
				write_value(data, offset, static_cast<float>(value.real));
				break;
			default:
				write_value(data, offset, value.real);
				break;
			}
			return;
		}

		if (value.kind != node_kind::integer)
		{
			throw std::runtime_error(std::format("havok tree: no integer value for {}", this->types_.get(type).name));
		}

		switch (size)
		{
		case 1:
			write_value(data, offset, static_cast<std::uint8_t>(value.integer));
			break;
		case 2:
			write_value(data, offset, static_cast<std::uint16_t>(value.integer));
			break;
		case 4:
			write_value(data, offset, static_cast<std::uint32_t>(value.integer));
			break;
		default:
			write_value(data, offset, value.integer);
			break;
		}
	}

	void tree_writer::encode(std::string& data, const std::size_t offset, const std::uint32_t type, const node& value,
		std::vector<pending_reference>& pending)
	{
		if (value.kind == node_kind::zero)
		{
			return;
		}

		const auto resolved = this->types_.resolve(type);
		switch (this->types_.kind(resolved))
		{
		case tag::kind_bool:
		case tag::kind_int:
		case tag::kind_float:
			this->encode_scalar(data, offset, resolved, value);
			return;
		case tag::kind_record:
		{
			const auto members = this->types_.members(resolved);
			if (value.kind != node_kind::record && members.size() == 1)
			{
				this->encode(data, offset + members[0]->offset, members[0]->type, value, pending);
				return;
			}

			for (const auto* member : members)
			{
				this->encode(data, offset + member->offset, member->type, value[member->name], pending);
			}

			for (const auto& [name, member_value] : value.members)
			{
				if (std::ranges::none_of(members, [&](const auto* member) { return member->name == name; }))
				{
					throw std::runtime_error(std::format("havok tree: BO7 {} has no member {}", value.type, name));
				}
			}
			return;
		}
		case tag::kind_array:
			if (this->types_.is_fixed(resolved))
			{
				const auto element = this->types_.element_type(resolved);
				if (value.kind != node_kind::array || value.elements.size() != this->types_.fixed_count(resolved))
				{
					throw std::runtime_error(std::format("havok tree: wrong element count for {}", this->types_.get(resolved).name));
				}

				for (auto i = 0u; i < value.elements.size(); i++)
				{
					this->encode(data, offset + i * this->types_.size(element), element, value.elements[i], pending);
				}
				return;
			}

			if (this->types_.is_relative(resolved))
			{
				const auto size_offset = this->types_.size(resolved) - (this->types_.size(resolved) == 8 ? 4 : 8);
				write_value(data, offset + size_offset, static_cast<std::uint32_t>(this->source_.count(value)));
			}
			pending.push_back({offset, resolved, &value});
			return;
		case tag::kind_pointer:
		case tag::kind_string:
			pending.push_back({offset, resolved, &value});
			return;
		default:
			throw std::runtime_error(std::format("havok tree: cannot write type {}", this->types_.get(resolved).name));
		}
	}

	tag::writer::reference tree_writer::write_object(const std::shared_ptr<node>& value)
	{
		const auto found = this->objects_.find(value.get());
		if (found != this->objects_.end())
		{
			return found->second;
		}

		const auto type = this->types_.find(value->type);
		std::string data(this->types_.size(type), '\0');
		std::vector<pending_reference> pending;
		this->encode(data, 0, type, *value, pending);
		const auto target = this->writer_.add_object(type, data.data());
		this->objects_.emplace(value.get(), target);
		for (const auto& reference : pending)
		{
			this->write_reference(target.offset + reference.offset, reference.type, *reference.value);
		}

		return target;
	}

	tag::writer::reference tree_writer::write_elements(const std::uint32_t element_type, const node& value)
	{
		if (value.kind == node_kind::text)
		{
			return this->writer_.add_array(element_type, value.bytes.c_str(), value.bytes.size() + 1);
		}

		if (value.kind == node_kind::packed_array)
		{
			if (same_plain_layout(this->source_.types(), value.packed_type, this->types_, element_type))
			{
				return this->writer_.add_array(element_type, value.bytes.data(), this->source_.count(value));
			}

			auto unpacked = value;
			this->source_.unpack(unpacked);
			return this->write_elements(element_type, unpacked);
		}

		const auto size = this->types_.size(element_type);
		std::string data(value.elements.size() * size, '\0');
		std::vector<pending_reference> pending;
		for (std::size_t i = 0; i < value.elements.size(); i++)
		{
			this->encode(data, i * size, element_type, value.elements[i], pending);
		}

		const auto target = this->writer_.add_array(element_type, data.data(), value.elements.size());
		for (const auto& reference : pending)
		{
			this->write_reference(target.offset + reference.offset, reference.type, *reference.value);
		}

		return target;
	}

	void tree_writer::write_reference(const std::size_t offset, const std::uint32_t type, const node& value)
	{
		const auto kind = this->types_.kind(type);
		if (kind == tag::kind_pointer ? !value.target : !this->source_.count(value))
		{
			return;
		}

		const auto element_type = kind == tag::kind_string ? this->types_.find("char") : this->types_.element_type(type);
		const auto target = kind == tag::kind_pointer ? this->write_object(value.target) : this->write_elements(element_type, value);
		if (this->types_.is_relative(type))
		{
			this->writer_.set_relative(offset, this->types_.size(type) == 8 && kind == tag::kind_array ? 4 : 8, target.offset);
		}
		else
		{
			this->writer_.set_pointer(offset, type, target.item);
		}
	}
}
