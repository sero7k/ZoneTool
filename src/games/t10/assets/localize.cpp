#include <std_include.hpp>
#include "localize.hpp"

namespace zonetool::t10
{
	void localize::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<LocalizeEntry>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		auto file = filesystem::file("localizedstrings\\"s + name);
		file.open("rb");
		if (!file.get_fp())
		{
			return;
		}

		const auto data = file.read_bytes(file.size());
		file.close();

		this->asset_ = mem->allocate<LocalizeEntry>();
		this->asset_->name = xhash_from_name(name);
		this->asset_->value = mem->duplicate_string(std::string(data.begin(), data.end()));
	}

	std::string localize::name()
	{
		return this->name_;
	}

	std::int32_t localize::type()
	{
		return ASSET_TYPE_LOCALIZE_ENTRY;
	}

	void localize::read(zone_reader& reader, LocalizeEntry* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		read_walk{reader}.keyed_string(asset->value);
		reader.pop_stream();
	}

	void localize::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		write_walk{zone, buf}.keyed_string(dest->value);
		buf->pop_stream();
	}

	void localize::dump(LocalizeEntry* asset)
	{
		auto file = filesystem::file("localizedstrings\\"s + xhash_name(asset->name));
		file.open("wb");
		if (asset->value)
		{
			file.write(asset->value, std::strlen(asset->value), 1);
		}
		file.close();
	}
}
