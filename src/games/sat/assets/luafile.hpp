#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void walk_lua_file_constants(Walk& walk, LuaFileConstant*& field, const unsigned int count)
	{
		if (const auto constants = walk.shared_array(field, count, 7))
		{
			for (auto i = 0u; i < count; i++)
			{
				auto& data = constants[i].data;
				switch (constants[i].type)
				{
				case LUA_FILE_CONSTANT_STRING:
					walk.string(data.string);
					break;
				case LUA_FILE_CONSTANT_IMAGE:
					walk.asset(ASSET_TYPE_IMAGE, data.image);
					break;
				case LUA_FILE_CONSTANT_LOCALIZE:
					walk.asset(ASSET_TYPE_LOCALIZE_ENTRY, data.localize);
					break;
				case LUA_FILE_CONSTANT_HASHES:
					walk.shared_array(data.hashes, constants[i].count, 7);
					break;
				case LUA_FILE_CONSTANT_INTS:
					walk.array(data.ints, constants[i].count, 3);
					break;
				default:
					break;
				}
			}
		}
	}

	class lua_file : public walked_asset<lua_file, LuaFile, ASSET_TYPE_LUA_FILE>
	{
	public:
		static constexpr auto folder = "luafile";
		static constexpr auto extension = ".luafileb";

		template <typename Walk>
		static void walk(Walk walk, LuaFile& asset)
		{
			walk.array(asset.unknown10, asset.unknown10Count, 7);
			walk_shared_asset_array(walk, ASSET_TYPE_IMAGE, asset.images.images, asset.images.count);
			walk_shared_asset_array(walk, ASSET_TYPE_LUA_FILE, asset.luaFiles, asset.luaFileCount);
			walk.array(asset.buffer, asset.len, 15);
			walk_lua_file_constants(walk, asset.constants, asset.constantCount);
			walk_lua_file_constants(walk, asset.unknown58, asset.unknown58Count);
		}
	};
}
