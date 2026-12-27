#include <std_include.hpp>
#include "sat.hpp"
#include "zone.hpp"
#include "loader.hpp"
#include "asset_table.hpp"
#include "../xpak.hpp"

#include <charconv>
#include <game.hpp>
#include <io/game_files.hpp>
#include <xfile/structs.hpp>

#include <utils/flags.hpp>

namespace zonetool::sat
{
	const game& definition();

	namespace
	{
		std::string read_build_section(const std::filesystem::path& path, const std::size_t sections_offset)
		{
			std::array<char, 0x200> data{};
			if (!game_files::read(path, sections_offset, data.size(), data.data()))
			{
				return {};
			}

			const std::string_view magic(data.data(), 4);
			if (magic != "TAFF" && magic != "TAFA")
			{
				return {};
			}

			std::size_t offset = 8;
			const auto count = *reinterpret_cast<const std::uint32_t*>(&data[4]);
			for (auto i = 0u; i < count && offset + 8 <= data.size(); i++)
			{
				const auto tag = *reinterpret_cast<const std::uint32_t*>(&data[offset]);
				const auto size = *reinterpret_cast<const std::uint32_t*>(&data[offset + 4]);
				if (offset + 8 + size > data.size())
				{
					return {};
				}

				if (tag == ZONE_SECTION_BUILD)
				{
					return std::string(&data[offset], 8 + size);
				}

				offset += 8 + size;
			}

			return {};
		}

		std::string read_current_build_section()
		{
			const auto stock_zone = game_files::find_zone("code_pre_gfx");
			if (!stock_zone)
			{
				return {};
			}

			// the game checks zones against the build of its patches, base fastfiles keep the build they shipped with
			const auto patch = std::filesystem::path(*stock_zone).replace_extension(".fp");
			if (auto build = read_build_section(patch, sizeof(jup_patch_header)); !build.empty())
			{
				return build;
			}

			return read_build_section(*stock_zone, sizeof(jup_file_header));
		}

		std::string make_sections(const std::uint32_t key_capacity, const std::string& asset_table)
		{
			const auto build = read_current_build_section();
			if (build.empty())
			{
				throw std::runtime_error("cannot read the build section of code_pre_gfx");
			}

			std::string sections = "TAFF";
			const auto append = [&](const auto& value)
			{
				sections.append(reinterpret_cast<const char*>(&value), sizeof(value));
			};

			const auto script_string_capacity = static_cast<std::uint32_t>(get_built_script_strings().size());

			append(4u);
			sections.append(build);
			append(static_cast<std::uint32_t>(ZONE_SECTION_KEY_CAPACITY));
			append(static_cast<std::uint32_t>(sizeof(key_capacity)));
			append(key_capacity);
			append(static_cast<std::uint32_t>(ZONE_SECTION_SCRIPT_STRING_CAPACITY));
			append(static_cast<std::uint32_t>(sizeof(script_string_capacity)));
			append(script_string_capacity);

			jup_asset_table_section section{};
			section.size = asset_table.size();
			section.hash = asset_table_hash(asset_table);
			append(static_cast<std::uint32_t>(ZONE_SECTION_ASSET_TABLE));
			append(static_cast<std::uint32_t>(sizeof(section)));
			append(section);
			return sections;
		}

		void write_asset_list(zone_buffer* buf, const std::size_t asset_count)
		{
			const auto string_count = get_built_script_strings().size();

			XAssetList list{};
			if (string_count)
			{
				list.stringList.count = static_cast<int>(string_count + 1);
				list.stringList.strings = reinterpret_cast<const char**>(written_pointer(0));
			}

			list.assetCount = static_cast<unsigned int>(asset_count);
			list.assetBits = reinterpret_cast<unsigned int*>(written_pointer(0));
			list.assetBitWordCount = (list.assetCount + 31) / 32;
			list.assetBitCount = list.assetCount;
			list.assets = reinterpret_cast<XAsset*>(written_pointer(0));

			buf->write(&list);
		}

		std::uint64_t root_name_hash(const XAssetType type, const std::string& name)
		{
			return xhash_from_name(name.starts_with(',') ? name.substr(1) : name).value;
		}

		std::string resolve_asset_name(const std::int32_t type, const std::string& name)
		{
			if (!name.starts_with(',') && ignore_assets.contains({static_cast<std::uint32_t>(type), name}))
			{
				return renamed_asset_name(","s + name);
			}

			return renamed_asset_name(name);
		}

		void write_script_strings(zone_buffer* buf)
		{
			const auto& strings = get_built_script_strings();

			buf->push_stream(XFILE_BLOCK_VIRTUAL);
			buf->align(7);

			std::uintptr_t none{};
			buf->write<std::uintptr_t>(&none);
			for (std::size_t index = 0; index < strings.size(); index++)
			{
				const auto following = written_pointer(0);
				buf->write(&following);
			}

			for (const auto& string : strings)
			{
				buf->push_stream(XFILE_BLOCK_TEMP);
				buf->write_stream(string.data(), string.size() + 1);
				buf->pop_stream();
			}

			buf->pop_stream();
		}

		std::vector<std::string> read_encrypted_script_strings(const std::string& zone_name)
		{
			auto file = filesystem::file("scriptstrings\\" + zone_name + ".txt");
			if (!file.exists())
			{
				return {};
			}

			file.open("rb");
			const auto data = file.read_bytes(file.size());
			file.close();

			std::vector<std::string> strings;
			for (const auto line : std::string_view(reinterpret_cast<const char*>(data.data()), data.size()) | std::views::split('\n'))
			{
				std::string_view hex(line.begin(), line.end());
				if (hex.ends_with('\r'))
				{
					hex.remove_suffix(1);
				}

				std::string string;
				for (std::size_t i = 0; i + 1 < hex.size(); i += 2)
				{
					std::uint8_t value{};
					std::from_chars(hex.data() + i, hex.data() + i + 2, value, 16);
					string.push_back(static_cast<char>(value));
				}

				if (!string.empty())
				{
					strings.emplace_back(std::move(string));
				}
			}

			return strings;
		}

		std::size_t align_offset(const std::size_t offset, const std::size_t alignment)
		{
			return (offset + alignment) & ~alignment;
		}
	}

	asset_reference::asset_reference(const std::int32_t type, const std::string& name)
		: name_(name)
		, type_(type)
		, data_(get_asset_loader(static_cast<XAssetType>(type)).size)
	{
		const auto& loader = get_asset_loader(static_cast<XAssetType>(type));
		if (const auto hash = loader.hash(this->data_.data()))
		{
			const std::string_view hash_name = this->name_;
			*hash = xhash_reference(hash_name.starts_with(',') ? hash_name.substr(1) : hash_name);
		}
		else if (const auto field = loader.name(this->data_.data()))
		{
			*field = this->name_.data();
		}
	}

	void asset_reference::write(zone_base* zone, zone_buffer* buf)
	{
		auto* dest = buf->write(this->data_.data(), this->data_.size());

		const auto& loader = get_asset_loader(static_cast<XAssetType>(this->type_));
		const auto field = loader.name(dest);
		if (loader.hash(dest) || !field)
		{
			return;
		}

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		buf->write_stream(this->name_.data(), this->name_.size() + 1);
		buf->clear_pointer(field);
		buf->pop_stream();
	}

	asset_interface* zone_interface::find_asset(const std::int32_t type, const std::string& name)
	{
		if (name.empty())
		{
			return nullptr;
		}

		const auto* indices = this->find_asset_indices(type, renamed_asset_name(name));
		return indices ? this->m_assets[indices->front()].get() : nullptr;
	}

	void zone_interface::push_asset(const std::shared_ptr<asset_interface>& asset)
	{
		this->m_asset_indices[asset->type()][asset->name()].push_back(this->m_assets.size());
		this->m_assets.push_back(asset);
	}

	const std::vector<std::size_t>* zone_interface::find_asset_indices(const std::int32_t type, const std::string& name)
	{
		const auto names = this->m_asset_indices.find(type);
		if (names == this->m_asset_indices.end())
		{
			return nullptr;
		}

		const auto indices = names->second.find(name);
		return indices != names->second.end() ? &indices->second : nullptr;
	}

	void* zone_interface::get_asset_pointer(const std::int32_t type, const std::string& name)
	{
		if (name.empty())
		{
			return nullptr;
		}

		const auto renamed = renamed_asset_name(name);
		const auto full_name = renamed.starts_with(',') ? renamed.substr(1) : renamed;
		const auto reference_name = "," + full_name;

		std::optional<std::size_t> first;
		std::optional<std::size_t> last_written;
		for (const auto& asset_name : {full_name, reference_name})
		{
			const auto* indices = this->find_asset_indices(type, asset_name);
			for (auto i = 0u; indices && i < indices->size(); i++)
			{
				const auto asset_index = (*indices)[i];
				first = first ? std::min(*first, asset_index) : asset_index;
				if (asset_index < this->m_write_index)
				{
					last_written = last_written ? std::max(*last_written, asset_index) : asset_index;
				}
			}
		}

		const auto index = last_written ? last_written : first;
		if (!index)
		{
			return nullptr;
		}

		const auto offset = this->m_assetbase + sizeof(XAsset) * *index + offsetof(XAsset, header) + 1;
		return reinterpret_cast<void*>((static_cast<std::uint64_t>(XFILE_BLOCK_VIRTUAL) << 32) + static_cast<std::uint32_t>(offset));
	}

	void zone_interface::add_asset_of_type_by_pointer(const std::int32_t type, void* pointer)
	{
		if (!pointer)
		{
			return;
		}

		const std::string name = get_asset_name(static_cast<XAssetType>(type), pointer);
		if (this->find_asset(type, name))
		{
			return;
		}

		ZONETOOL_WARNING("Asset type %s cannot be added by pointer (\"%s\")", type_to_string(static_cast<XAssetType>(type)), name.data());
	}

	void zone_interface::add_asset_of_type(const std::int32_t type, const std::string& name)
	{
		const auto asset_name = resolve_asset_name(type, name);
		if (asset_name.empty() || asset_name.starts_with(',') || listed_assets.contains({static_cast<std::uint32_t>(type), asset_name}))
		{
			return;
		}

		if (!this->get_asset_pointer(type, asset_name))
		{
			this->create_asset(type, asset_name, false);
		}
	}

	void zone_interface::add_listed_asset(const std::int32_t type, const std::string& name)
	{
		const auto asset_name = resolve_asset_name(type, name);
		if (asset_name.empty())
		{
			return;
		}

		const auto exists = asset_name.starts_with(',') ? this->get_asset_pointer(type, asset_name) != nullptr : this->find_asset(type, asset_name) != nullptr;
		if (!exists)
		{
			this->create_asset(type, asset_name);
		}
	}

	void zone_interface::push_preload() // sub_3A5FC80
	{
		if (this->m_preload_depth++ == 0)
		{
			for (std::uint8_t block = 0; block < this->m_preload_positions.size(); block++)
			{
				this->m_preload_positions[block] = this->m_buffer->stream_position(block);
			}
		}
	}

	void zone_interface::pop_preload() // sub_3A5FD20
	{
		if (--this->m_preload_depth != 0)
		{
			return;
		}

		for (std::uint8_t block = 0; block < this->m_preload_positions.size(); block++)
		{
			if (this->m_buffer->stream_position(block) != this->m_preload_positions[block])
			{
				this->m_preload_walk_size += sizeof(std::uint8_t) + sizeof(std::uint32_t);
			}
		}

		this->m_preload_walk_size += sizeof(std::uint8_t);
	}

	void zone_interface::preload_asset_pointer(const std::int32_t type)
	{
		if (this->m_buffer && is_preload_record_type(type))
		{
			this->push_preload();
			this->pop_preload();
		}
	}

	void zone_interface::create_asset(const std::int32_t type, const std::string& name, const bool add_reference)
	{
#define ADD_ASSET(__type__, __class__, __struct__) \
		if (type == __type__) \
		{ \
			auto asset = std::make_shared<__class__>(); \
			asset->init(name, this->m_zonemem.get()); \
			if (!asset->pointer() && !asset->referenced()) \
			{ \
				if (!add_reference) \
				{ \
					return; \
				} \
				ZONETOOL_WARNING("%s \"%s\" not found, adding it as a reference", type_to_string(static_cast<XAssetType>(type)), name.data()); \
				asset->init(","s + name, this->m_zonemem.get()); \
			} \
			asset->load_depending(this); \
			this->push_asset(asset); \
			return; \
		}

		try
		{
			SAT_ASSETS(ADD_ASSET)
		}
		catch (const std::exception& ex)
		{
			ZONETOOL_FATAL("A fatal exception occured while adding asset \"%s\" of type %s, exception was: \n%s",
				name.data(), type_to_string(static_cast<XAssetType>(type)), ex.what());
		}
#undef ADD_ASSET

		if (!add_reference)
		{
			return;
		}

		if (!get_asset_loader(static_cast<XAssetType>(type)).size)
		{
			ZONETOOL_WARNING("Asset type %s is not supported for building (\"%s\")",
				type_to_string(static_cast<XAssetType>(type)), name.data());
			return;
		}

		ZONETOOL_WARNING("Asset type %s has no writer, adding \"%s\" as a reference", type_to_string(static_cast<XAssetType>(type)), name.data());
		this->push_asset(std::make_shared<asset_reference>(type, name.starts_with(',') ? name : ","s + name));
	}

	std::int32_t zone_interface::get_type_by_name(const std::string& type)
	{
		return type_to_int(type);
	}

	void zone_interface::add_asset_of_type(const std::string& type, const std::string& name)
	{
		this->add_asset_of_type(type_to_int(type), name);
	}

	void zone_interface::build(zone_buffer* buf)
	{
		const auto start_time = GetTickCount64();
		const auto& format = definition().format;

		buf->init_streams(format.block_count);
		buf->set_temp_stream(XFILE_BLOCK_TEMP);
		buf->set_pop_aligned_stream(XFILE_BLOCK_TEMP_PRELOAD, 31);
		buf->track_preload_walk();
		buf->set_heap_streams(heap_blocks);

		ZONETOOL_INFO("Compiling fastfile \"%s\"...", this->name_.data());

		add_encrypted_script_strings(read_encrypted_script_strings(this->name_));
		for (const auto& asset : this->m_assets)
		{
			asset->prepare(buf, this->m_zonemem.get());
		}

		this->m_buffer = buf;
		this->m_preload_walk_size = 0;

		buf->push_stream(XFILE_BLOCK_TEMP);
		write_asset_list(buf, this->m_assets.size());

		buf->track_preload_walk(align_offset(buf->preload_walk_position(), 31));
		if (!get_built_script_strings().empty())
		{
			write_script_strings(buf);
		}

		buf->push_stream(XFILE_BLOCK_RUNTIME);
		buf->align(3);
		buf->inc_stream(XFILE_BLOCK_RUNTIME, (this->m_assets.size() + 31) / 32 * sizeof(std::uint32_t));
		buf->pop_stream();

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		buf->align(7);
		this->m_assetbase = buf->stream_offset(XFILE_BLOCK_VIRTUAL);

		for (const auto& asset : this->m_assets)
		{
			XAsset entry{};
			entry.type = static_cast<XAssetType>(type_hash(static_cast<XAssetType>(asset->type())));
			entry.header.data = reinterpret_cast<void*>(0xFFFFFFFFFFFFFFFFull); // inline asset
			buf->write(&entry);
		}

		std::vector<asset_table_entry> table;
		for (this->m_write_index = 0; this->m_write_index < this->m_assets.size(); this->m_write_index++)
		{
			const auto& asset = this->m_assets[this->m_write_index];
			begin_written_asset();
			const auto walk_position = buf->preload_walk_position();
			const auto preload_region = is_preload_record_type(asset->type());
			if (preload_region)
			{
				this->push_preload();
			}

			const auto type = static_cast<XAssetType>(asset->type());
			auto& entry = table.emplace_back();
			entry.name_hash = root_name_hash(type, asset->name());
			entry.type_hash = type_hash(type);
			entry.has_heap = has_side_heap(type) && !asset->referenced();
			if (entry.has_heap)
			{
				buf->open_heap();
			}

			const auto start = buf->size();
			buf->push_stream(XFILE_BLOCK_TEMP);
			buf->align(7);
			buf->align(asset_alignment(type));
			asset->write(this, buf);
			buf->pop_stream();
			entry.stream_size = static_cast<std::uint32_t>(buf->size() - start);
			if (entry.has_heap)
			{
				std::tie(entry.heap_size, entry.heap_alignment) = buf->close_heap();
			}

			if (preload_region)
			{
				this->pop_preload();
				buf->track_preload_walk(walk_position);
			}
		}
		const auto preload_block_size = buf->preload_walk_position();
		buf->pop_stream();
		buf->pop_stream();
		this->m_buffer = nullptr;

		xfile::fastfile file{};
		file.jup_header.preload_walk_size = this->m_preload_walk_size;
		file.jup_asset_table = write_asset_table(table, get_shared_heap_totals());
		file.jup_sections = make_sections(finish_written_keys(), file.jup_asset_table);
		file.is_compressed = !utils::flags::has_flag("uncompressed");
		file.block_sizes.resize(format.block_count);
		for (std::size_t index = 0; index < format.block_count; index++)
		{
			file.block_sizes[index] = buf->stream_offset(static_cast<std::uint8_t>(index));
		}
		file.block_sizes[XFILE_BLOCK_TEMP_PRELOAD] = preload_block_size;

		const auto path = filesystem::get_output_path() + this->name_ + ".ff";
		xfile::write_iw8(path, format, file, std::string_view(reinterpret_cast<const char*>(buf->buffer()), buf->size()));

		ZONETOOL_INFO("Fastfile \"%s\" written to %s", this->name_.data(), path.data());

		xpak::write_build_entries(this->name_);
		ZONETOOL_INFO("Compiling took %llu msec.", GetTickCount64() - start_time);
	}

	zone_interface::zone_interface(std::string name)
		: m_assetbase(0)
		, m_write_index(std::numeric_limits<std::size_t>::max())
		, name_(std::move(name))
		, m_zonemem(std::make_shared<zone_memory>(utils::flags::has_flag("more_memory") ? max_zone_size * 2 : max_zone_size))
	{
	}

	zone_interface::~zone_interface()
	{
		this->m_assets.clear();
	}
}
