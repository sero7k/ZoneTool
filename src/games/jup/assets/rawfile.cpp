#include <std_include.hpp>
#include "rawfile.hpp"

#include <zlib.h>

namespace zonetool::jup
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

	template <typename Walk>
	void script_bundle::walk(Walk walk, ScriptBundle& asset)
	{
		walk_bundle_data(walk, asset.data);
	}

	template class walked_asset<script_bundle, ScriptBundle, ASSET_TYPE_SCRIPT_BUNDLE>;

	namespace
	{
		template <typename Walk>
		void walk_character_list(Walk& walk, AITypeCharacterList& list)
		{
			walk_asset_array(walk, ASSET_TYPE_CHARACTER, list.characters, list.count);
			walk.array(list.unknown18, list.count, 3);
		}
	}

	template <typename Walk>
	void ai_type::walk(Walk walk, AIType& asset)
	{
		walk.asset(ASSET_TYPE_FOOTSTEPSFXTABLE, asset.unknown8);
		walk.asset(ASSET_TYPE_FOLIAGESFXTABLE, asset.unknown10);
		walk.asset(ASSET_TYPE_HANDPLANTSFXTABLE, asset.unknown18);
		walk.asset(ASSET_TYPE_AIIMPACTVFXTABLE, asset.unknown20);
		walk.asset(ASSET_TYPE_XANIMNODE, asset.unknown28);
		walk.string(asset.unknown30);
		walk.script_string(asset.unknown3C);
		walk.asset(ASSET_TYPE_WEAPONACCURACY, asset.unknown50);
		walk_bundle_data(walk, asset.unknownA0);

		if (const auto lists = walk.array(asset.unknownE8, asset.numUnknownE8, 7))
		{
			for (auto i = 0; i < asset.numUnknownE8; i++)
			{
				walk_character_list(walk, lists[i]);
			}
		}
		walk_character_list(walk, asset.unknownC8);
	}

	template class walked_asset<ai_type, AIType, ASSET_TYPE_AITYPE>;
}
