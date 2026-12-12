#pragma once
#include "Data/UnitDefines.h"
#include "Utils/Cocos2dxHelper.hpp"

extern "C"
{
#include "lua.h"
#include "lauxlib.h"
}

/**
 * Jembatan Lua -> C++ untuk kunai teleport baru (KunaiRegistry), seperti MarkSystem / BuffSystem.
 *
 * Mendaftarkan tabel global `Kunais` ke Lua:
 *   Kunais.define(name, {hitDealloc=, teleport=}) -> boolean   (kunai BARU, bukan clone HiraishinKunai)
 *   Kunais.define(name, nil)  -> boolean  (hapus)
 *   Kunais.defineAll(tbl)     -> integer  ({HiraishinKunai2 = {...}, ...})
 *   Kunais.remove(name)  Kunais.has(name)  Kunais.clear()  Kunais.count()
 *
 *   hitDealloc (default true)  kena Player/Com (bukan Guardian) -> kunai langsung dealloc
 *   teleport   (default true)  kunai hilang saat pemilik SATTACK -> _markPoint, changeAction2(), sAttack(SKILL2)
 *
 * Contoh:  Kunais.define('HiraishinKunai2', {})
 *   -- setBullet("HiraishinKunai2") dari XML aksi skill2 memakai cabang spawn HiraishinKunai.
 *
 * Dipanggil sekali dari Internal::initAllSystems(), sebelum main.lua dijalankan.
 */
namespace KunaiSystem
{
	static bool boolField(lua_State *L, int idx, const char *key, bool def)
	{
		lua_getfield(L, idx, key);
		bool v = lua_isnil(L, -1) ? def : (lua_toboolean(L, -1) != 0);
		lua_pop(L, 1);
		return v;
	}

	static bool readDef(lua_State *L, int idx, KunaiRegistry::KunaiDef &def)
	{
		if (lua_type(L, idx) != LUA_TTABLE)
			return false;
		def.hitDealloc = boolField(L, idx, "hitDealloc", true);
		def.teleport = boolField(L, idx, "teleport", true);
		return true;
	}

	static int knDefine(lua_State *L)
	{
		const char *name = luaL_checkstring(L, 1);
		if (lua_isnoneornil(L, 2))
		{
			KunaiRegistry::undefine(name);
			lua_pushboolean(L, 1);
			return 1;
		}
		KunaiRegistry::KunaiDef def;
		if (!readDef(L, 2, def))
			return luaL_error(L, "Kunais.define: butuh tabel {hitDealloc=, teleport=}");
		lua_pushboolean(L, KunaiRegistry::define(name, def) ? 1 : 0);
		return 1;
	}

	static int knDefineAll(lua_State *L)
	{
		luaL_checktype(L, 1, LUA_TTABLE);
		int added = 0;
		lua_pushnil(L);
		while (lua_next(L, 1) != 0)
		{
			KunaiRegistry::KunaiDef def;
			if (lua_type(L, -2) == LUA_TSTRING && readDef(L, lua_gettop(L), def))
			{
				if (KunaiRegistry::define(lua_tostring(L, -2), def))
					added++;
			}
			lua_pop(L, 1);
		}
		lua_pushinteger(L, (lua_Integer)added);
		return 1;
	}

	static int knRemove(lua_State *L)
	{
		lua_pushboolean(L, KunaiRegistry::undefine(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int knHas(lua_State *L)
	{
		lua_pushboolean(L, KunaiRegistry::has(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int knClear(lua_State *)
	{
		KunaiRegistry::clear();
		return 0;
	}

	static int knCount(lua_State *L)
	{
		lua_pushinteger(L, (lua_Integer)KunaiRegistry::count());
		return 1;
	}

	static void registerLua()
	{
		if (!LuaBridge::isReady())
		{
			CCLOG("[KunaiSystem] Lua engine not ready, Kunais not registered");
			return;
		}

		lua_getL;
		static const struct
		{
			const char *name;
			lua_CFunction func;
		} kFuncs[] = {
			{"define", knDefine},
			{"defineAll", knDefineAll},
			{"remove", knRemove},
			{"has", knHas},
			{"clear", knClear},
			{"count", knCount},
		};

		lua_newtable(L);
		for (const auto &f : kFuncs)
		{
			lua_pushcfunction(L, f.func);
			lua_setfield(L, -2, f.name);
		}
		lua_setglobal(L, "Kunais");
	}
} // namespace KunaiSystem
