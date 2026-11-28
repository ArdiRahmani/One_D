#pragma once
#include "Data/UnitDefines.h"
#include "Utils/Cocos2dxHelper.hpp"

extern "C"
{
#include "lua.h"
#include "lauxlib.h"
}

/**
 * Jembatan Lua -> C++ untuk LoadLayer::setLoadingAnimation (jumlah frame jalan avatar loading).
 *
 * Mendaftarkan tabel global `LoadingWalk` ke Lua:
 *   LoadingWalk.set(name, frames)   -> boolean  (frames >= 1; jumlah frame Walk_01..Walk_N yang ada)
 *   LoadingWalk.set(name, nil)      -> boolean  (hapus, sama dengan remove)
 *   LoadingWalk.setAll(tbl)         -> integer  ({Onoki = 1, Kaguya = 2, ...}; return jumlah yang masuk)
 *   LoadingWalk.setDefault(frames)  -> boolean  (untuk hero yang tidak terdaftar, bawaan 6)
 *   LoadingWalk.remove(name)        -> boolean
 *   LoadingWalk.clear()
 *   LoadingWalk.get(name)           -> integer|nil
 *   LoadingWalk.has(name)           -> boolean
 *   LoadingWalk.count()             -> integer
 *
 * Dipanggil sekali dari Internal::initAllSystems(), sebelum main.lua dijalankan.
 */
namespace LoadingSystem
{
	static int wSet(lua_State *L)
	{
		const char *name = luaL_checkstring(L, 1);
		if (lua_isnoneornil(L, 2))
		{
			LoadingRegistry::remove(name);
			lua_pushboolean(L, 1);
			return 1;
		}
		lua_pushboolean(L, LoadingRegistry::set(name, (int)luaL_checkinteger(L, 2)) ? 1 : 0);
		return 1;
	}

	static int wSetAll(lua_State *L)
	{
		luaL_checktype(L, 1, LUA_TTABLE);
		int added = 0;
		lua_pushnil(L);
		while (lua_next(L, 1) != 0)
		{
			// Hanya pasangan string -> number
			if (lua_type(L, -2) == LUA_TSTRING && lua_type(L, -1) == LUA_TNUMBER)
			{
				if (LoadingRegistry::set(lua_tostring(L, -2), (int)lua_tointeger(L, -1)))
					added++;
			}
			lua_pop(L, 1);
		}
		lua_pushinteger(L, (lua_Integer)added);
		return 1;
	}

	static int wSetDefault(lua_State *L)
	{
		const int n = (int)luaL_checkinteger(L, 1);
		if (n < 1)
		{
			lua_pushboolean(L, 0);
			return 1;
		}
		LoadingRegistry::defaultFrames() = n;
		lua_pushboolean(L, 1);
		return 1;
	}

	static int wRemove(lua_State *L)
	{
		lua_pushboolean(L, LoadingRegistry::remove(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int wClear(lua_State *)
	{
		LoadingRegistry::clear();
		return 0;
	}

	static int wGet(lua_State *L)
	{
		const char *name = luaL_checkstring(L, 1);
		if (LoadingRegistry::has(name))
			lua_pushinteger(L, (lua_Integer)LoadingRegistry::get(name, 0));
		else
			lua_pushnil(L);
		return 1;
	}

	static int wHas(lua_State *L)
	{
		lua_pushboolean(L, LoadingRegistry::has(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int wCount(lua_State *L)
	{
		lua_pushinteger(L, (lua_Integer)LoadingRegistry::count());
		return 1;
	}

	static void registerLua()
	{
		if (!LuaBridge::isReady())
		{
			CCLOG("[LoadingSystem] Lua engine not ready, LoadingWalk not registered");
			return;
		}

		lua_getL;
		static const struct
		{
			const char *name;
			lua_CFunction func;
		} kFuncs[] = {
			{"set", wSet},
			{"setAll", wSetAll},
			{"setDefault", wSetDefault},
			{"remove", wRemove},
			{"clear", wClear},
			{"get", wGet},
			{"has", wHas},
			{"count", wCount},
		};

		lua_newtable(L);
		for (const auto &f : kFuncs)
		{
			lua_pushcfunction(L, f.func);
			lua_setfield(L, -2, f.name);
		}
		lua_setglobal(L, "LoadingWalk");
	}
} // namespace LoadingSystem
