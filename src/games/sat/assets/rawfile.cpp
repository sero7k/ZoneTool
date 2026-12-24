#include <std_include.hpp>
#include "rawfile.hpp"

#include <zlib.h>

namespace zonetool::sat
{
	namespace
	{
		int buffer_size(const RawFile* asset)
		{
			return asset->compressedLen ? asset->compressedLen : asset->len + 1;
		}

		std::string extension_hash_path(const std::string& name)
		{
			return "rawfile\\"s + name + ".extension.json"s;
		}

		std::uint32_t parse_extension_hash(const std::string& name)
		{
			auto file = filesystem::file(extension_hash_path(name));
			if (!file.exists())
			{
				const auto extension = std::filesystem::path(name).extension().string();
				return extension.empty() ? 0 : text_hash(extension);
			}

			file.open("rb");
			const auto data = json::parse(file.read_bytes(file.size()));
			file.close();
			return data["extensionHash"].get<std::uint32_t>();
		}

		void dump_extension_hash(const RawFile* asset)
		{
			auto file = filesystem::file(extension_hash_path(xhash_name(asset->name)));
			file.open("wb");
			file.write(ordered_json{{"extensionHash", asset->extensionHash}}.dump(4));
			file.close();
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
		asset->extensionHash = parse_extension_hash(name);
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
		read_walk{reader}.array(asset->buffer, buffer_size(asset), 0);
		reader.pop_stream();
	}

	void rawfile::write(zone_base* zone, zone_buffer* buf)
	{
		auto* dest = buf->write(this->asset_);
		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		write_walk{zone, buf}.array(dest->buffer, buffer_size(this->asset_), 0);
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
		dump_extension_hash(asset);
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
			walk.array(list.unknown8, list.count, 3);
		}
	}

	template <typename Walk>
	void ai_type::walk(Walk walk, AIType& asset)
	{
		walk.asset(ASSET_TYPE_FOOTSTEPSFXTABLE, asset.footstepSfxTable);
		walk.asset(ASSET_TYPE_FOLIAGEIMPACTFXTABLE, asset.foliageImpactFxTable);
		walk.asset(ASSET_TYPE_HANDPLANTSFXTABLE, asset.handplantSfxTable);
		walk.asset(ASSET_TYPE_AIIMPACTVFXTABLE, asset.impactVfxTable);
		walk.asset(ASSET_TYPE_VFX, asset.unknown60);
		walk.asset(ASSET_TYPE_VFX, asset.unknown68);
		walk.asset(ASSET_TYPE_DISMEMBERMENT, asset.dismemberment);
		walk.string(asset.unknown78);
		walk.script_string(asset.unknown100);
		walk.asset(ASSET_TYPE_WEAPONACCURACY, asset.weaponAccuracy);
		walk_bundle_data(walk, asset.bundleData);

		if (const auto lists = walk.array(asset.characterLists, asset.characterListCount, 7))
		{
			for (auto i = 0; i < asset.characterListCount; i++)
			{
				walk_character_list(walk, lists[i]);
			}
		}

		walk_character_list(walk, asset.characterList);
		walk.array(asset.unknown90, asset.unknown90Count, 7);

		if (const auto lists = walk.array(asset.scriptStringLists, asset.scriptStringListCount, 7))
		{
			for (auto i = 0; i < asset.scriptStringListCount; i++)
			{
				walk.script_string(lists[i].name);
				walk.script_strings(lists[i].strings, lists[i].count);
			}
		}

		walk.asset(ASSET_TYPE_SCRIPT_BUNDLE, asset.scriptBundle);
		walk.asset(ASSET_TYPE_CALLOUTMARKERPING, asset.calloutMarkerPing);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown168);
		walk.asset(ASSET_TYPE_IMAGE, asset.unknown170);
	}

	template class walked_asset<ai_type, AIType, ASSET_TYPE_AITYPE>;
}
