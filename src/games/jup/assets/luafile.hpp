#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class lua_file : public walked_asset<lua_file, LuaFile, ASSET_TYPE_LUA_FILE>
	{
	public:
		static constexpr auto folder = "luafile";
		static constexpr auto extension = ".luafileb";

		template <typename Walk>
		static void walk(Walk walk, LuaFile& asset)
		{
			walk.array(asset.buffer, asset.len, 15);
		}
	};
}
