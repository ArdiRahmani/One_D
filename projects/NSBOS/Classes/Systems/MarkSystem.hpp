#pragma once
#include "Data/UnitDefines.h"
#include "Utils/Cocos2dxHelper.hpp"

extern "C"
{
#include "lua.h"
#include "lauxlib.h"
}

/**
 * Jembatan Lua -> C++ untuk mark teleport baru (MarkRegistry), seperti BuffSystem untuk Buffs.define.
 *
 * Mendaftarkan tabel global `Marks` ke Lua:
 *   Marks.define(name, {unlockSkill1=, endResume=, endIcon=}) -> boolean   (mark BARU, bukan clone HiraishinMark)
 *   Marks.define(name, nil)  -> boolean  (hapus)
 *   Marks.defineAll(tbl)     -> integer  ({HiraishinMarkSarada = {...}, ...})
 *   Marks.remove(name)       -> boolean
 *   Marks.has(name)          -> boolean
 *   Marks.clear()
 *   Marks.count()            -> integer
 *
 *   unlockSkill1 (default true)  mark muncul -> master._isCanSkill1 = true (klik ke-2 / teleport bisa)
 *   endResume    (default true)  mark hilang -> master:setActionResume(), cooldown skill1, ikon, bersihkan mark
 *   endIcon      (default "")    frame ikon skill1 setelah mark hilang
 *
 * Contoh:  Marks.define('HiraishinMarkSarada', { endIcon = 'AdultSarada_skill1.png' })
 *   -- setMon("HiraishinMarkSarada") dari XML aksi skill1 AdultSarada memasang mark itu.
 *
 * Dipanggil sekali dari Internal::initAllSystems(), sebelum main.lua dijalankan.
 */
namespace MarkSystem
{
	static bool boolField(lua_State *L, int idx, const char *key, bool def)
	{
		lua_getfield(L, idx, key);
		bool v = lua_isnil(L, -1) ? def : (lua_toboolean(L, -1) != 0);
		lua_pop(L, 1);
		return v;
	}

	static bool readDef(lua_State *L, int idx, MarkRegistry::MarkDef &def)
	{
		if (lua_type(L, idx) != LUA_TTABLE)
			return false;
		def.unlockSkill1 = boolField(L, idx, "unlockSkill1", true);
		def.endResume = boolField(L, idx, "endResume", true);
		lua_getfield(L, idx, "endIcon");
		if (lua_type(L, -1) == LUA_TSTRING)
			def.endIcon = lua_tostring(L, -1);
		lua_pop(L, 1);
		return true;
	}

	static int mkDefine(lua_State *L)
	{
		const char *name = luaL_checkstring(L, 1);
		if (lua_isnoneornil(L, 2))
		{
			MarkRegistry::undefine(name);
			lua_pushboolean(L, 1);
			return 1;
		}
		MarkRegistry::MarkDef def;
		if (!readDef(L, 2, def))
			return luaL_error(L, "Marks.define: butuh tabel {unlockSkill1=, endResume=, endIcon=}");
		lua_pushboolean(L, MarkRegistry::define(name, def) ? 1 : 0);
		return 1;
	}

	static int mkDefineAll(lua_State *L)
	{
		luaL_checktype(L, 1, LUA_TTABLE);
		int added = 0;
		lua_pushnil(L);
		while (lua_next(L, 1) != 0)
		{
			MarkRegistry::MarkDef def;
			if (lua_type(L, -2) == LUA_TSTRING && readDef(L, lua_gettop(L), def))
			{
				if (MarkRegistry::define(lua_tostring(L, -2), def))
					added++;
			}
			lua_pop(L, 1);
		}
		lua_pushinteger(L, (lua_Integer)added);
		return 1;
	}

	static int mkRemove(lua_State *L)
	{
		lua_pushboolean(L, MarkRegistry::undefine(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int mkHas(lua_State *L)
	{
		lua_pushboolean(L, MarkRegistry::has(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int mkClear(lua_State *)
	{
		MarkRegistry::clear();
		return 0;
	}

	static int mkCount(lua_State *L)
	{
		lua_pushinteger(L, (lua_Integer)MarkRegistry::count());
		return 1;
	}

	static void registerLua()
	{
		if (!LuaBridge::isReady())
		{
			CCLOG("[MarkSystem] Lua engine not ready, Marks not registered");
			return;
		}

		lua_getL;
		static const struct
		{
			const char *name;
			lua_CFunction func;
		} kFuncs[] = {
			{"define", mkDefine},
			{"defineAll", mkDefineAll},
			{"remove", mkRemove},
			{"has", mkHas},
			{"clear", mkClear},
			{"count", mkCount},
		};

		lua_newtable(L);
		for (const auto &f : kFuncs)
		{
			lua_pushcfunction(L, f.func);
			lua_setfield(L, -2, f.name);
		}
		lua_setglobal(L, "Marks");
	}
} // namespace MarkSystem
