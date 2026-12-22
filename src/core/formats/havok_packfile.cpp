#include <std_include.hpp>
#include "havok_packfile.hpp"

namespace havok::packfile
{
	namespace
	{
		struct file_header
		{
			std::uint32_t magic[2];
			std::uint32_t user_tag;
			std::uint32_t version;
			std::uint8_t layout[4];
			std::uint32_t section_count;
			std::uint32_t contents_section;
			std::uint32_t contents_offset;
			std::uint32_t contents_class_section;
			std::uint32_t contents_class_offset;
			char contents_version[16];
			std::uint32_t flags;
			std::uint16_t max_predicate;
			std::uint16_t predicate_size;
		};

		struct section_header
		{
			char name[20];
			std::uint32_t start;
			std::uint32_t data_fixups;
			std::uint32_t object_fixups;
			std::uint32_t class_fixups;
			std::uint32_t exports;
			std::uint32_t imports;
			std::uint32_t end;
			std::uint8_t pad[16];
		};

		static_assert(sizeof(file_header) == 0x40);
		static_assert(sizeof(section_header) == 0x40);

		constexpr std::uint32_t contents_section = 2;

		struct class_signature
		{
			const char* name;
			std::uint32_t signature;
		};

		constexpr class_signature base_classes[] =
		{
			{"hkClass", 0x33D42383},
			{"hkClassMember", 0xB0EFA719},
			{"hkClassEnum", 0x8A3609CF},
			{"hkClassEnumItem", 0xCE6F8A6C},
		};

		constexpr class_signature class_signatures[] = // mp_sector
		{
			{"hkaiAabbTreeNavVolumeMediator", 0xACFC8E34},
			{"hkaiDirectedGraphExplicitCost", 0x2F02D92C},
			{"hkaiNavMesh", 0x6D493BDB},
			{"hkaiNavMeshClearanceCacheSeeder", 0x790131ED},
			{"hkaiNavMeshGenerationSettings", 0x182963B4},
			{"hkaiNavVolume", 0xF8223CA9},
			{"hkaiNavVolumeGenerationSettings", 0xCBB70F6D},
			{"hkaiStaticTreeNavMeshQueryMediator", 0x433A1E61},
			{"hkaiUserEdgePairArray", 0x7C464A7F},
			{"hkcdStaticAabbTree", 0x99E8D0CB},
			{"hkcdStaticTreeDefaultTreeStorage6", 0x33735476},
			{"hkStringObject", 0x21A4BC90},
		};

		std::uint32_t get_signature(const std::string& class_name)
		{
			for (const auto& entry : class_signatures)
			{
				if (class_name == entry.name)
				{
					return entry.signature;
				}
			}

			throw std::runtime_error("havok packfile: unknown class " + class_name);
		}

		void append_word(std::string& data, const std::size_t value)
		{
			const auto word = static_cast<std::uint32_t>(value);
			data.append(reinterpret_cast<const char*>(&word), sizeof(word));
		}

		void align(std::string& data, const char fill)
		{
			data.resize((data.size() + 15) & ~std::size_t{15}, fill);
		}

		std::size_t append_class_name(std::string& names, const std::string& name, const std::uint32_t signature)
		{
			append_word(names, signature);
			names.push_back('\t');
			const auto offset = names.size();
			names.append(name);
			names.push_back('\0');
			return offset;
		}

		section_header make_section(const char* name, const std::size_t start)
		{
			section_header section{};
			std::snprintf(section.name, sizeof(section.name), "%s", name);
			section.name[sizeof(section.name) - 1] = '\xFF';
			section.start = static_cast<std::uint32_t>(start);
			std::memset(section.pad, 0xFF, sizeof(section.pad));
			return section;
		}
	}

	std::size_t writer::add_object(const std::string& class_name, const std::size_t size)
	{
		align(this->data_, '\0');
		const auto offset = this->data_.size();
		this->data_.resize(offset + size);
		this->objects_.push_back({offset, class_name});
		return offset;
	}

	std::size_t writer::add_data(const std::string_view data)
	{
		align(this->data_, '\0');
		const auto offset = this->data_.size();
		this->data_.append(data);
		return offset;
	}

	void writer::set_value(const std::size_t offset, const std::string_view data)
	{
		this->data_.replace(offset, data.size(), data);
	}

	void writer::set_array(const std::size_t field, const std::string_view data, const std::size_t count)
	{
		const auto size = static_cast<std::uint32_t>(count);
		this->set<std::uint64_t>(field, 0);
		this->set<std::uint32_t>(field + 8, size);
		this->set<std::uint32_t>(field + 12, size | 0x80000000);
		if (count)
		{
			this->set_data(field, this->add_data(data));
		}
	}

	void writer::set_data(const std::size_t field, const std::size_t target)
	{
		this->data_fixups_.push_back({field, target});
	}

	void writer::set_object(const std::size_t field, const std::size_t target)
	{
		this->object_fixups_.push_back({field, target});
	}

	std::string writer::finish() const
	{
		std::string names;
		for (const auto& entry : base_classes)
		{
			append_class_name(names, entry.name, entry.signature);
		}

		const auto contents_class_offset = names.size() + 5;
		std::unordered_map<std::string, std::size_t> name_offsets;
		for (const auto& object : this->objects_)
		{
			if (!name_offsets.contains(object.class_name))
			{
				name_offsets[object.class_name] = append_class_name(names, object.class_name, get_signature(object.class_name));
			}
		}

		align(names, '\xFF');

		auto contents = this->data_;
		align(contents, '\0');

		const auto names_start = sizeof(file_header) + sizeof(section_header) * 3;
		auto name_section = make_section("__classnames__", names_start);
		name_section.data_fixups = name_section.object_fixups = name_section.class_fixups = static_cast<std::uint32_t>(names.size());
		name_section.exports = name_section.imports = name_section.end = static_cast<std::uint32_t>(names.size());

		const auto type_section = make_section("__types__", names_start + names.size());

		auto data_section = make_section("__data__", names_start + names.size());
		data_section.data_fixups = static_cast<std::uint32_t>(contents.size());
		for (const auto& fixup : this->data_fixups_)
		{
			append_word(contents, fixup.field);
			append_word(contents, fixup.target);
		}

		align(contents, '\xFF');
		data_section.object_fixups = static_cast<std::uint32_t>(contents.size());
		for (const auto& fixup : this->object_fixups_)
		{
			append_word(contents, fixup.field);
			append_word(contents, contents_section);
			append_word(contents, fixup.target);
		}

		align(contents, '\xFF');
		data_section.class_fixups = static_cast<std::uint32_t>(contents.size());
		for (const auto& object : this->objects_)
		{
			append_word(contents, object.offset);
			append_word(contents, 0);
			append_word(contents, name_offsets.at(object.class_name));
		}

		align(contents, '\xFF');
		data_section.exports = data_section.imports = data_section.end = static_cast<std::uint32_t>(contents.size());

		file_header header{};
		header.magic[0] = 0x57E0E057;
		header.magic[1] = 0x10C0C010;
		header.version = 11;
		header.layout[0] = 8;
		header.layout[1] = 1;
		header.layout[3] = 1;
		header.section_count = 3;
		header.contents_section = contents_section;
		header.contents_class_offset = static_cast<std::uint32_t>(contents_class_offset);
		std::memcpy(header.contents_version, "hk_2014.2.0-r1\0\xFF", sizeof(header.contents_version));
		header.max_predicate = 21;

		std::string file;
		file.append(reinterpret_cast<const char*>(&header), sizeof(header));
		file.append(reinterpret_cast<const char*>(&name_section), sizeof(name_section));
		file.append(reinterpret_cast<const char*>(&type_section), sizeof(type_section));
		file.append(reinterpret_cast<const char*>(&data_section), sizeof(data_section));
		return file + names + contents;
	}
}
