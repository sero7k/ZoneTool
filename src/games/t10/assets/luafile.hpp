#pragma once
#include "../t10.hpp"

namespace zonetool::t10
{
	template <typename Walk, typename T>
	void walk_lua_file_assets(Walk& walk, const XAssetType type, T**& field, const unsigned int count)
	{
		if (const auto assets = walk.keyed(field, count, 7))
		{
			for (auto i = 0u; i < count; i++)
			{
				walk.asset(type, assets[i]);
			}
		}
	}

	template <typename Walk>
	void walk_lua_file_constants(Walk& walk, LuaFileConstant*& field, const unsigned int count) // sub_2881A70
	{
		if (const auto constants = walk.keyed(field, count, 7))
		{
			for (auto i = 0u; i < count; i++)
			{
				auto& data = constants[i].data;
				switch (constants[i].type)
				{
				case LUA_FILE_CONSTANT_STRING:
					walk.keyed_string(data.string);
					break;
				case LUA_FILE_CONSTANT_HASHES:
					walk.keyed(data.hashes, constants[i].count, 7);
					break;
				case LUA_FILE_CONSTANT_INTS:
					walk.keyed(data.ints, constants[i].count, 3);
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
		static void walk(Walk walk, LuaFile& asset) // sub_2881640
		{
			walk.array(asset.unknown10, asset.unknown10Count, 7);
			walk_lua_file_assets(walk, ASSET_TYPE_IMAGE, asset.images.images, asset.images.count);
			walk_lua_file_assets(walk, ASSET_TYPE_LUA_FILE, asset.luaFiles, asset.luaFileCount);
			walk.array(asset.buffer, asset.len, 15);
			walk_lua_file_constants(walk, asset.constants, asset.constantCount);
			walk_lua_file_constants(walk, asset.unknown60, asset.unknown60Count);
		}
	};
}
