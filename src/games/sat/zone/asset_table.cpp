#include <std_include.hpp>
#include "../sat.hpp"
#include "asset_table.hpp"

namespace zonetool::sat
{
	namespace
	{
		class flat_table
		{
		private:
			std::string_view data_;
			std::size_t position_;
			std::size_t fields_;

			std::size_t field_position(const std::size_t index) const
			{
				const auto offset = 4 + index * sizeof(std::uint16_t);
				if (offset >= this->read<std::uint16_t>(this->fields_))
				{
					return 0;
				}

				const auto field = this->read<std::uint16_t>(this->fields_ + offset);
				return field ? this->position_ + field : 0;
			}

			template <typename T>
			T read(const std::size_t position) const
			{
				if (position + sizeof(T) > this->data_.size())
				{
					throw std::runtime_error("the asset table is too small");
				}

				T value;
				std::memcpy(&value, this->data_.data() + position, sizeof(value));
				return value;
			}

		public:
			flat_table(const std::string_view data, const std::size_t offset_position)
				: data_(data)
			{
				this->position_ = offset_position + this->read<std::uint32_t>(offset_position);
				this->fields_ = this->position_ - this->read<std::int32_t>(this->position_);
			}

			template <typename T>
			T get(const std::size_t index) const
			{
				const auto position = this->field_position(index);
				return position ? this->read<T>(position) : T{};
			}

			std::optional<flat_table> table(const std::size_t index) const
			{
				const auto position = this->field_position(index);
				return position ? std::make_optional<flat_table>(this->data_, position) : std::nullopt;
			}

			std::vector<flat_table> tables(const std::size_t index) const
			{
				std::vector<flat_table> list;
				if (auto position = this->field_position(index))
				{
					position += this->read<std::uint32_t>(position);
					const auto count = this->read<std::uint32_t>(position);
					for (auto i = 0u; i < count; i++)
					{
						list.emplace_back(this->data_, position + sizeof(std::uint32_t) * (i + 1));
					}
				}

				return list;
			}
		};

		class flat_writer
		{
		private:
			std::string data_;

		public:
			std::size_t position() const
			{
				return this->data_.size();
			}

			void align(const std::size_t alignment, const std::size_t offset = 0)
			{
				while ((this->data_.size() + offset) % alignment)
				{
					this->data_.push_back(0);
				}
			}

			template <typename T>
			std::size_t append(const T value)
			{
				const auto position = this->data_.size();
				this->data_.append(reinterpret_cast<const char*>(&value), sizeof(value));
				return position;
			}

			template <typename T>
			void set(const std::size_t position, const T value)
			{
				std::memcpy(&this->data_[position], &value, sizeof(value));
			}

			void set_offset(const std::size_t position)
			{
				this->set(position, static_cast<std::uint32_t>(this->data_.size() - position));
			}

			std::size_t append_fields(const std::uint16_t size, const std::initializer_list<std::uint16_t> offsets)
			{
				this->align(sizeof(std::uint16_t));
				const auto position = this->append(static_cast<std::uint16_t>(sizeof(std::uint16_t) * (offsets.size() + 2)));
				this->append(size);
				for (const auto offset : offsets)
				{
					this->append(offset);
				}

				return position;
			}

			void begin_table(const std::size_t fields)
			{
				this->append(static_cast<std::int32_t>(this->data_.size() - fields));
			}

			std::string& data()
			{
				return this->data_;
			}
		};
	}

	std::vector<asset_table_entry> read_asset_table(const std::string_view data)
	{
		std::vector<asset_table_entry> entries;
		for (const auto& asset : flat_table(data, 0).tables(ASSET_TABLE_ASSETS))
		{
			asset_table_entry entry{};
			entry.name_hash = asset.get<std::uint64_t>(ASSET_TABLE_NAME_HASH);
			entry.type_hash = asset.get<std::uint32_t>(ASSET_TABLE_TYPE_HASH);
			entry.stream_size = asset.get<std::uint32_t>(ASSET_TABLE_STREAM_SIZE);
			entry.has_heap = asset.get<std::uint8_t>(ASSET_TABLE_HAS_HEAP) != 0;
			if (const auto heap = asset.table(ASSET_TABLE_HEAP))
			{
				entry.heap_size = heap->get<std::uint32_t>(ASSET_TABLE_HEAP_SIZE);
				entry.heap_alignment = heap->get<std::uint32_t>(ASSET_TABLE_HEAP_ALIGNMENT);
			}

			entries.push_back(entry);
		}

		return entries;
	}

	std::string write_asset_table(const std::vector<asset_table_entry>& entries, const shared_heap_totals& shared_heaps)
	{
		const auto heap_count = static_cast<std::uint32_t>(std::ranges::count_if(entries, &asset_table_entry::has_heap));

		flat_writer writer;
		const auto root_offset = writer.append(0u);
		const auto root_fields = heap_count ? writer.append_fields(20, {4, 8, 0, 12, 16}) : writer.append_fields(8, {4});
		const auto asset_fields = writer.append_fields(20, {4, 12, 16});
		const auto heap_asset_fields = writer.append_fields(28, {4, 12, 16, 24, 0, 20});
		const auto heap_fields = writer.append_fields(12, {4, 0, 0, 0, 0, 8});
		const auto root_heap_fields = writer.append_fields(8, {4});

		writer.align(4);
		writer.set_offset(root_offset);
		writer.begin_table(root_fields);
		const auto assets_offset = writer.append(0u);
		if (heap_count)
		{
			writer.append(heap_count);
			const auto heap_offset = writer.append(0u);
			writer.append(shared_heaps.count);

			auto heap_size = shared_heaps.size;
			for (const auto& entry : entries)
			{
				heap_size += entry.heap_size;
			}

			writer.set_offset(heap_offset);
			writer.begin_table(root_heap_fields);
			writer.append(heap_size);
		}

		writer.set_offset(assets_offset);
		writer.append(static_cast<std::uint32_t>(entries.size()));
		const auto offsets = writer.position();
		writer.data().resize(offsets + sizeof(std::uint32_t) * entries.size());

		for (std::size_t i = 0; i < entries.size(); i++)
		{
			const auto& entry = entries[i];
			writer.align(8, 4);
			writer.set_offset(offsets + sizeof(std::uint32_t) * i);
			writer.begin_table(entry.has_heap ? heap_asset_fields : asset_fields);
			writer.append(entry.name_hash);
			writer.append(entry.type_hash);
			writer.append(entry.stream_size);
			if (entry.has_heap)
			{
				const auto heap_offset = writer.append(0u);
				writer.append(1u);
				writer.set_offset(heap_offset);
				writer.begin_table(heap_fields);
				writer.append(entry.heap_size);
				writer.append(entry.heap_alignment);
			}
		}

		writer.align(8);
		return std::move(writer.data());
	}
}
