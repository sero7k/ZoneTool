#include <std_include.hpp>
#include "rawfile.hpp"

#include <zlib.h>

namespace zonetool::iw9
{
	namespace
	{
		int buffer_size(const RawFile* asset)
		{
			return asset->compressedLen ? asset->compressedLen : asset->len + 1;
		}
	}

	RawFile* rawfile::parse(const std::string& name, zone_memory* mem)
	{
		auto file = filesystem::file(name);
		file.open("rb");
		if (!file.get_fp())
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing rawfile \"%s\"...", name.data());

		const auto size = file.size();
		auto data = file.read_bytes(size);
		file.close();

		zone_buffer buf(data);
		const auto compressed = buf.compress_zlib();

		auto* asset = mem->allocate<RawFile>();
		asset->name = xhash_from_name(name);
		asset->len = static_cast<int>(size);
		asset->compressedLen = static_cast<int>(compressed.size());
		const auto buffer = mem->allocate<char>(compressed.size());
		std::memcpy(buffer, compressed.data(), compressed.size());
		asset->buffer = buffer;
		return asset;
	}

	void rawfile::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<RawFile>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void rawfile::prepare(zone_buffer* buf, zone_memory* mem)
	{
	}

	void rawfile::load_depending(zone_base* zone)
	{
	}

	std::string rawfile::name()
	{
		return this->name_;
	}

	std::int32_t rawfile::type()
	{
		return ASSET_TYPE_RAWFILE;
	}

	void rawfile::read(zone_reader& reader, RawFile* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		reader.read_array(asset->buffer, 0, buffer_size(asset));
		reader.pop_stream();
	}

	void rawfile::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		if (data->buffer)
		{
			buf->write(data->buffer, buffer_size(data));
			buf->clear_pointer(&dest->buffer);
		}
		buf->pop_stream();
	}

	void rawfile::dump(RawFile* asset)
	{
		auto file = filesystem::file(xhash_name(asset->name));
		file.open("wb");

		if (asset->compressedLen > 0)
		{
			std::vector<std::uint8_t> uncompressed(asset->len);
			auto size = static_cast<uLongf>(asset->len);
			uncompress(uncompressed.data(), &size, reinterpret_cast<const Bytef*>(asset->buffer), asset->compressedLen);
			file.write(uncompressed.data(), size, 1);
		}
		else if (asset->len > 0)
		{
			file.write(asset->buffer, asset->len, 1);
		}

		file.close();
	}

	namespace
	{
		template <typename Walk>
		void walk_bundle_object(Walk walk, ScriptBundleObject& object);

		template <typename Walk>
		void walk_bundle_value(Walk walk, ScriptBundleValue& value)
		{
			if (value.type == SCRIPT_BUNDLE_VALUE_OBJECT)
			{
				walk_bundle_object(walk, value.u.object);
			}
			else if (value.type == SCRIPT_BUNDLE_VALUE_ARRAY)
			{
				auto& array = value.u.array;
				if (const auto values = walk.array(array.values, array.valueCount, 7))
				{
					for (auto i = 0u; i < array.valueCount; i++)
					{
						walk_bundle_value(walk, values[i]);
					}
				}
			}
		}

		template <typename Walk>
		void walk_bundle_object(Walk walk, ScriptBundleObject& object)
		{
			if (const auto entries = walk.array(object.entries, object.entryCount, 7))
			{
				for (auto i = 0u; i < object.entryCount; i++)
				{
					walk_bundle_value(walk, entries[i].value);
				}
			}
		}
	}

	template <typename Walk>
	void script_bundle::walk(Walk walk, ScriptBundle& asset)
	{
		walk.array(asset.data.buffer, asset.data.bufferSize, 0);
		walk_bundle_object(walk, asset.data.root);
	}

	template class walked_asset<script_bundle, ScriptBundle, ASSET_TYPE_SCRIPT_BUNDLE>;
}
