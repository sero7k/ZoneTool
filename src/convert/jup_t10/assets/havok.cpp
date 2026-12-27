#include <std_include.hpp>

#include "../include.hpp"
#include "havok.hpp"

#include <formats/havok_tagfile.hpp>
#include <io/game_files.hpp>
#include <game.hpp>

namespace zonetool::jup::converter::t10::havok
{
	namespace
	{
		namespace tag = ::havok::tagfile;
		namespace target = zonetool::t10;

		struct raw_chunk
		{
			std::string tag;
			std::uint32_t flags;
			std::string body;
		};

		std::uint32_t read_big_endian(const std::string_view data, const std::size_t offset)
		{
			const auto* bytes = reinterpret_cast<const std::uint8_t*>(data.data() + offset);
			return (bytes[0] << 24) | (bytes[1] << 16) | (bytes[2] << 8) | bytes[3];
		}

		void append_big_endian(std::string& out, const std::uint32_t value)
		{
			for (auto shift = 24; shift >= 0; shift -= 8)
			{
				out.push_back(static_cast<char>((value >> shift) & 0xFF));
			}
		}

		std::vector<raw_chunk> read_chunks(const std::string_view data)
		{
			std::vector<raw_chunk> chunks;
			for (std::size_t offset = 0; offset + 8 <= data.size();)
			{
				const auto header = read_big_endian(data, offset);
				const auto size = header & 0x3FFFFFFF;
				if (size < 8 || offset + size > data.size())
				{
					throw std::runtime_error("havok tagfile: bad chunk size");
				}

				chunks.push_back({std::string(data.substr(offset + 4, 4)), header >> 30, std::string(data.substr(offset + 8, size - 8))});
				offset += size;
			}

			return chunks;
		}

		void write_chunk(std::string& out, const raw_chunk& chunk)
		{
			append_big_endian(out, static_cast<std::uint32_t>(chunk.body.size() + 8) | (chunk.flags << 30));
			out += chunk.tag;
			out += chunk.body;
		}

		raw_chunk* find_chunk(std::vector<raw_chunk>& chunks, const std::string_view name)
		{
			const auto found = std::ranges::find(chunks, name, &raw_chunk::tag);
			return found == chunks.end() ? nullptr : &*found;
		}

		template <typename T>
		T read_value(const std::string_view data, const std::size_t offset)
		{
			T value{};
			std::memcpy(&value, data.data() + offset, sizeof(T));
			return value;
		}

		template <typename T>
		void write_value(std::string& data, const std::size_t offset, const T value)
		{
			std::memcpy(data.data() + offset, &value, sizeof(T));
		}

		std::string full_name(const std::vector<tag::type_info>& types, const std::uint32_t type)
		{
			const auto& info = types.at(type);
			if (info.templates.empty())
			{
				return info.name;
			}

			auto name = info.name + "<";
			for (const auto& [template_name, value] : info.templates)
			{
				name += template_name.starts_with('t') ? full_name(types, value) : std::to_string(value);
				name += ",";
			}

			name.back() = '>';
			return name;
		}

		std::string load_source_compendium()
		{
			const auto path = game_files::find_zone("code_post_gfx");
			if (!path)
			{
				throw std::runtime_error("the JUP zone code_post_gfx is missing");
			}

			const auto is_compendium = [](const loaded_asset& asset)
			{
				return !asset.referenced && asset.type == ASSET_TYPE_PHYSICSLIBRARY
					&& static_cast<const PhysicsLibrary*>(asset.header)->isGlobalTypeCompendium;
			};

			const auto database = db_create();
			db_scope scope(*database);
			const auto zone = load_zone(*path, is_compendium);
			for (const auto& asset : zone->assets)
			{
				if (is_compendium(asset))
				{
					const auto* library = static_cast<const PhysicsLibrary*>(asset.header);
					return std::string(library->havokData, library->havokDataSize);
				}
			}

			throw std::runtime_error("the JUP zone code_post_gfx has no type compendium");
		}

		std::string load_target_compendium()
		{
			const auto is_compendium = [](const target::loaded_asset& asset)
			{
				return !asset.referenced && asset.type == target::ASSET_TYPE_PHYSICSLIBRARY
					&& static_cast<const target::PhysicsLibrary*>(asset.header)->isGlobalTypeCompendium;
			};

			const auto loaded = load_t10_zone("code_post_gfx", is_compendium);
			for (const auto& asset : loaded.zone->assets)
			{
				if (is_compendium(asset))
				{
					const auto* library = static_cast<const target::PhysicsLibrary*>(asset.header);
					return std::string(library->havokData, library->havokDataSize);
				}
			}

			throw std::runtime_error("the T10 zone code_post_gfx has no type compendium");
		}

		class compendium_map
		{
		public:
			compendium_map()
				: source_data_(load_source_compendium())
				, target_data_(load_target_compendium())
				, source_(this->source_data_)
				, target_(this->target_data_)
			{
				std::unordered_map<std::string, std::uint32_t> target_names;
				for (auto i = 1u; i < this->target_.types().size(); i++)
				{
					target_names.try_emplace(full_name(this->target_.types(), i), i);
				}

				this->types_.resize(this->source_.types().size());
				for (auto i = 1u; i < this->source_.types().size(); i++)
				{
					const auto entry = target_names.find(full_name(this->source_.types(), i));
					this->types_[i] = entry == target_names.end() ? 0 : entry->second;
				}
			}

			std::uint32_t target_type(const std::uint32_t source_type, const std::string_view owner) const
			{
				const auto type = source_type < this->types_.size() ? this->types_[source_type] : 0;
				if (!type)
				{
					throw std::runtime_error(std::format("havok type {} of \"{}\" has no T10 type",
						full_name(this->source_.types(), source_type), owner));
				}

				return type;
			}

			const tag::file& source() const
			{
				return this->source_;
			}

			const tag::file& target() const
			{
				return this->target_;
			}

		private:
			std::string source_data_;
			std::string target_data_;
			tag::file source_;
			tag::file target_;
			std::vector<std::uint32_t> types_;
		};

		const compendium_map& compendiums()
		{
			static const compendium_map map;
			return map;
		}

		struct item_layout
		{
			std::uint32_t source_type;
			std::uint32_t target_type;
			std::uint32_t flags;
			std::uint32_t source_offset;
			std::uint32_t target_offset;
			std::uint32_t count;
			std::uint32_t source_size;
			std::uint32_t target_size;
			bool changed;
		};

		bool same_layout(const tag::file& source, const std::uint32_t source_type, const tag::file& target, const std::uint32_t target_type)
		{
			const auto& a = source.type(source_type);
			const auto& b = target.type(target_type);
			if (source.type_size(source_type) != target.type_size(target_type) || a.members.size() != b.members.size())
			{
				return false;
			}

			for (auto i = 0u; i < a.members.size(); i++)
			{
				if (a.members[i].name != b.members[i].name || a.members[i].offset != b.members[i].offset)
				{
					return false;
				}
			}

			return true;
		}

		const tag::type_member* member_at(const tag::file& file, const std::uint32_t type, const std::uint32_t offset)
		{
			for (const auto& member : file.type(type).members)
			{
				if (offset >= member.offset && offset < member.offset + file.type_size(member.type))
				{
					return &member;
				}
			}

			return nullptr;
		}

		void convert_element(const compendium_map& map, const item_layout& item, const std::string_view source, std::string& target)
		{
			const auto start = target.size();
			target.append(item.target_size, '\0');
			for (const auto& member : map.target().type(item.target_type).members)
			{
				const auto* from = map.source().find_member(item.source_type, member.name);
				if (!from)
				{
					continue;
				}

				const auto size = map.target().type_size(member.type);
				std::memcpy(target.data() + start + member.offset, source.data() + from->offset, size);
			}
		}
	}

	const ::havok::tagfile::file& source_compendium()
	{
		return compendiums().source();
	}

	std::string convert_tagfile(const std::string_view data, const std::string_view owner)
	{
		auto root = read_chunks(data);
		if (root.size() != 1 || root[0].tag != "TAG0")
		{
			throw std::runtime_error(std::format("havok data of \"{}\" is not a tag file", owner));
		}

		auto contents = read_chunks(root[0].body);
		auto* reference = find_chunk(contents, "TCRF");
		if (!reference)
		{
			return std::string(data);
		}

		auto* data_chunk = find_chunk(contents, "DATA");
		auto* index_chunk = find_chunk(contents, "INDX");
		if (!data_chunk || !index_chunk)
		{
			throw std::runtime_error(std::format("havok data of \"{}\" has no DATA or INDX chunk", owner));
		}

		auto index = read_chunks(index_chunk->body);
		auto* items_chunk = find_chunk(index, "ITEM");
		auto* patches_chunk = find_chunk(index, "PTCH");
		if (!items_chunk || !patches_chunk)
		{
			throw std::runtime_error(std::format("havok data of \"{}\" has no ITEM or PTCH chunk", owner));
		}

		const auto& map = compendiums();
		std::vector<item_layout> items;
		for (std::size_t offset = 0; offset + 12 <= items_chunk->body.size(); offset += 12)
		{
			const auto type_and_flags = read_value<std::uint32_t>(items_chunk->body, offset);
			item_layout item{};
			item.source_type = type_and_flags & 0xFFFFFF;
			item.flags = type_and_flags >> 24;
			item.source_offset = read_value<std::uint32_t>(items_chunk->body, offset + 4);
			item.count = read_value<std::uint32_t>(items_chunk->body, offset + 8);
			if (item.source_type)
			{
				item.target_type = map.target_type(item.source_type, owner);
				item.source_size = map.source().type_size(item.source_type);
				item.target_size = map.target().type_size(item.target_type);
				item.changed = !same_layout(map.source(), item.source_type, map.target(), item.target_type);
			}

			items.emplace_back(item);
		}

		std::vector<std::size_t> order;
		for (auto i = 1u; i < items.size(); i++)
		{
			order.emplace_back(i);
		}

		std::ranges::sort(order, {}, [&items](const std::size_t i) { return items[i].source_offset; });

		const std::string_view source_data = data_chunk->body;
		std::string target_data;
		std::size_t source_cursor = 0;
		for (const auto i : order)
		{
			auto& item = items[i];
			if (item.source_offset < source_cursor)
			{
				throw std::runtime_error(std::format("havok data of \"{}\" has overlapping items", owner));
			}

			target_data.append(source_data.substr(source_cursor, item.source_offset - source_cursor));
			if ((target_data.size() - item.source_offset) % 16)
			{
				throw std::runtime_error(std::format("havok data of \"{}\" loses item alignment", owner));
			}

			item.target_offset = static_cast<std::uint32_t>(target_data.size());
			const auto source_end = item.source_offset + item.count * item.source_size;
			if (item.changed)
			{
				for (auto element = 0u; element < item.count; element++)
				{
					convert_element(map, item, source_data.substr(item.source_offset + element * item.source_size, item.source_size), target_data);
				}
			}
			else
			{
				target_data.append(source_data.substr(item.source_offset, source_end - item.source_offset));
			}

			source_cursor = source_end;
		}

		target_data.append(source_data.substr(source_cursor));

		const auto target_offset = [&](const std::uint32_t offset)
		{
			for (const auto& item : items)
			{
				if (!item.source_type || offset < item.source_offset || offset >= item.source_offset + item.count * item.source_size)
				{
					continue;
				}

				const auto relative = offset - item.source_offset;
				if (!item.changed)
				{
					return item.target_offset + relative;
				}

				const auto element = relative / item.source_size;
				const auto inside = relative % item.source_size;
				const auto* member = member_at(map.source(), item.source_type, inside);
				const auto* moved = member ? map.target().find_member(item.target_type, member->name) : nullptr;
				if (!moved)
				{
					throw std::runtime_error(std::format("havok data of \"{}\" has a pointer outside the T10 members", owner));
				}

				return item.target_offset + element * item.target_size + moved->offset + (inside - member->offset);
			}

			throw std::runtime_error(std::format("havok data of \"{}\" has a pointer outside its items", owner));
		};

		std::string items_body;
		for (const auto& item : items)
		{
			const auto type_and_flags = item.target_type | (item.flags << 24);
			items_body.append(reinterpret_cast<const char*>(&type_and_flags), 4);
			items_body.append(reinterpret_cast<const char*>(&item.target_offset), 4);
			items_body.append(reinterpret_cast<const char*>(&item.count), 4);
		}

		std::string patches_body = patches_chunk->body;
		for (std::size_t offset = 0; offset + 8 <= patches_body.size();)
		{
			const auto type = read_value<std::uint32_t>(patches_body, offset);
			const auto count = read_value<std::uint32_t>(patches_body, offset + 4);
			write_value(patches_body, offset, map.target_type(type, owner));
			offset += 8;
			for (auto i = 0u; i < count; i++, offset += 4)
			{
				write_value(patches_body, offset, target_offset(read_value<std::uint32_t>(patches_body, offset)));
			}
		}

		items_chunk->body = std::move(items_body);
		patches_chunk->body = std::move(patches_body);
		index_chunk->body.clear();
		for (const auto& chunk : index)
		{
			write_chunk(index_chunk->body, chunk);
		}

		data_chunk->body = std::move(target_data);
		write_value(reference->body, 0, 0x6D46A415FF05F4F5ull); // T10 physicsglobaltypecompendium

		root[0].body.clear();
		for (const auto& chunk : contents)
		{
			write_chunk(root[0].body, chunk);
		}

		std::string result;
		write_chunk(result, root[0]);
		return result;
	}
}
