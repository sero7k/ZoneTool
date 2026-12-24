#include <std_include.hpp>
#include "gscobj.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void gsc_obj::walk(Walk walk, GscObj& asset)
	{
		walk.push_stream(XFILE_BLOCK_SCRIPT);
		walk.array(asset.buffer, asset.len, 7);
		walk.pop_stream();
	}

	GscObj* gsc_obj::parse_compiled(const std::string& name, zone_memory* mem)
	{
		auto file = filesystem::file(std::string(folder) + "\\" + asset_file_name(name) + ".gscc");
		if (!file.exists())
		{
			return nullptr;
		}

		file.open("rb");
		const auto data = file.read_bytes(file.size());
		file.close();

		auto* asset = mem->allocate<GscObj>();
		asset->name = xhash_from_name(name);
		asset->len = static_cast<unsigned int>(data.size());
		asset->buffer = mem->allocate<unsigned char>(data.size());
		std::memcpy(asset->buffer, data.data(), data.size());
		return asset;
	}

	void gsc_obj::dump(GscObj* asset)
	{
		auto name = asset_name_string(asset->name);
		if (name.ends_with(".gsc"))
		{
			name.resize(name.size() - 4);
		}

		auto file = filesystem::file(name + ".gscc");
		file.open("wb");
		if (!file.get_fp())
		{
			return;
		}

		file.write(asset->buffer, asset->len);
		file.close();
	}

	template class walked_asset<gsc_obj, GscObj, ASSET_TYPE_GSCOBJ>;
}
