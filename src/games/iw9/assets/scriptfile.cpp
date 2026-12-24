#include <std_include.hpp>
#include "scriptfile.hpp"

namespace zonetool::iw9
{
	namespace
	{
		std::string bin_path(const std::string& name)
		{
			const auto stem = name.ends_with(".gsc") ? name.substr(0, name.size() - 4) : name;
			return stem + ".gscbin";
		}
	}

	ScriptFile* scriptfile::parse(const std::string& name, zone_memory* mem)
	{
		auto file = filesystem::file(bin_path(name));
		if (!file.exists())
		{
			file = filesystem::file(name + ".gscbin"s);
			if (!file.exists())
			{
				return nullptr;
			}
		}

		ZONETOOL_INFO("Parsing scriptfile \"%s\"...", name.data());

		file.open("rb");
		auto* asset = mem->allocate<ScriptFile>();
		std::string file_name;
		file.read_string(&file_name);
		asset->name = parsed_asset_hash(xhash_from_name(file_name), name);
		file.read(&asset->compressedLen);
		file.read(&asset->len);
		file.read(&asset->bytecodeLen);
		const auto buffer = mem->allocate<char>(asset->compressedLen);
		file.read(buffer, asset->compressedLen, 1);
		asset->buffer = buffer;
		asset->bytecode = mem->allocate<char>(asset->bytecodeLen);
		file.read(asset->bytecode, asset->bytecodeLen, 1);
		file.close();
		return asset;
	}

	void scriptfile::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<ScriptFile>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	std::string scriptfile::name()
	{
		return this->name_;
	}

	std::int32_t scriptfile::type()
	{
		return ASSET_TYPE_SCRIPTFILE;
	}

	void scriptfile::read(zone_reader& reader, ScriptFile* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		reader.push_stream(XFILE_BLOCK_SCRIPT);
		reader.read_array(asset->buffer, 0, asset->compressedLen);
		reader.pop_stream();
		reader.push_stream(XFILE_BLOCK_SCRIPT);
		reader.read_array(asset->bytecode, 0, asset->bytecodeLen);
		reader.pop_stream();
		reader.pop_stream();
	}

	void scriptfile::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		buf->push_stream(XFILE_BLOCK_SCRIPT);
		if (data->buffer)
		{
			buf->write(data->buffer, data->compressedLen);
			buf->clear_pointer(&dest->buffer);
		}
		buf->pop_stream();

		buf->push_stream(XFILE_BLOCK_SCRIPT);
		if (data->bytecode)
		{
			buf->write(data->bytecode, data->bytecodeLen);
			buf->clear_pointer(&dest->bytecode);
		}
		buf->pop_stream();
		buf->pop_stream();
	}

	void scriptfile::dump(ScriptFile* asset)
	{
		const auto name = xhash_name(asset->name);
		auto file = filesystem::file(bin_path(name));
		file.open("wb");
		if (!file.get_fp())
		{
			return;
		}

		file.write_string(name);
		file.write(&asset->compressedLen);
		file.write(&asset->len);
		file.write(&asset->bytecodeLen);
		file.write(asset->buffer, asset->compressedLen);
		file.write(asset->bytecode, asset->bytecodeLen);
		file.close();
	}
}
