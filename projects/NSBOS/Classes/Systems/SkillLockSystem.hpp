#pragma once
#include "Data/UnitDefines.h"
#include "Utils/Cocos2dxHelper.hpp"

extern "C"
{
#include "lua.h"
#include "lauxlib.h"
}

/**
 * Jembatan Lua -> C++ untuk kunci skill 4 / skill 5 per karakter (SkillLockRegistry).
 *
 * Mendaftarkan tabel global `SkillLock` ke Lua:
 *   SkillLock.set(name, 4 [, 5])          -> boolean  (menambah kunci; boleh banyak argumen)
 *   SkillLock.set(name, {4, 5})           -> boolean  (versi tabel)
 *   SkillLock.set(name, nil)              -> boolean  (hapus semua kunci unit, = remove)
 *   SkillLock.setAll({ Naruto = {4, 5}, Sasuke = 5 }) -> integer
 *   SkillLock.remove(name)  SkillLock.clear()  SkillLock.count()
 *   SkillLock.has(name [, n])             -> boolean  (n = 4 atau 5; tanpa n = salah satunya terkunci)
 *   SkillLock.get(name)                   -> {4, 5}   (nomor skill yang terkunci)
 *
 * Dipanggil sekali dari Internal::initAllSystems(), sebelum main.lua dijalankan.
 */
namespace SkillLockSystem
{
	// Baca nomor skill dari stack index `idx`: angka tunggal (4 / 5) atau tabel array angka.
	static bool readMask(lua_State *L, int idx, unsigned &out, lua_Integer *bad)
	{
		out = 0;
		auto one = [&](int i) -> bool {
			if (lua_type(L, i) != LUA_TNUMBER)
			{
				*bad = -1;
				return false;
			}
			const lua_Integer n = lua_tointeger(L, i);
			if (n == 4)
				out |= SkillLockRegistry::Skill4;
			else if (n == 5)
				out |= SkillLockRegistry::Skill5;
			else
			{
				*bad = n;
				return false;
			}
			return true;
		};

		if (lua_type(L, idx) == LUA_TNUMBER)
			return one(idx);
		if (lua_type(L, idx) == LUA_TTABLE)
		{
			const int n = (int)lua_objlen(L, idx);
			for (int i = 1; i <= n; ++i)
			{
				lua_rawgeti(L, idx, i);
				const bool ok = one(lua_gettop(L));
				lua_pop(L, 1);
				if (!ok)
					return false;
			}
			return true;
		}
		*bad = -1;
		return false;
	}

	static int slSet(lua_State *L)
	{
		const char *name = luaL_checkstring(L, 1);
		if (lua_isnoneornil(L, 2))
		{
			SkillLockRegistry::remove(name);
			lua_pushboolean(L, 1);
			return 1;
		}
		unsigned mask = 0;
		const int top = lua_gettop(L);
		for (int i = 2; i <= top; ++i)
		{
			unsigned m = 0;
			lua_Integer bad = 0;
			if (!readMask(L, i, m, &bad))
				return luaL_error(L, "SkillLock: nomor skill harus 4 atau 5 (dapat '%d')", (int)bad);
			mask |= m;
		}
		lua_pushboolean(L, SkillLockRegistry::add(name, mask) ? 1 : 0);
		return 1;
	}

	static int slSetAll(lua_State *L)
	{
		luaL_checktype(L, 1, LUA_TTABLE);
		int added = 0;
		lua_pushnil(L);
		while (lua_next(L, 1) != 0)
		{
			if (lua_type(L, -2) == LUA_TSTRING)
			{
				unsigned m = 0;
				lua_Integer bad = 0;
				if (readMask(L, lua_gettop(L), m, &bad))
				{
					if (SkillLockRegistry::add(lua_tostring(L, -2), m))
						added++;
				}
				else
					CCLOG("[SkillLock] %s: nomor skill harus 4 atau 5 (dapat '%d')", lua_tostring(L, -2), (int)bad);
			}
			lua_pop(L, 1);
		}
		lua_pushinteger(L, (lua_Integer)added);
		return 1;
	}

	static int slRemove(lua_State *L)
	{
		lua_pushboolean(L, SkillLockRegistry::remove(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int slClear(lua_State *)
	{
		SkillLockRegistry::clear();
		return 0;
	}

	static int slCount(lua_State *L)
	{
		lua_pushinteger(L, (lua_Integer)SkillLockRegistry::count());
		return 1;
	}

	static int slHas(lua_State *L)
	{
		const char *name = luaL_checkstring(L, 1);
		if (lua_isnoneornil(L, 2))
		{
			lua_pushboolean(L, SkillLockRegistry::get(name) != 0);
			return 1;
		}
		lua_pushboolean(L, SkillLockRegistry::isLocked(name, (int)luaL_checkinteger(L, 2)) ? 1 : 0);
		return 1;
	}

	static int slGet(lua_State *L)
	{
		const unsigned have = SkillLockRegistry::get(luaL_checkstring(L, 1));
		lua_newtable(L);
		int i = 1;
		if (have & SkillLockRegistry::Skill4) { lua_pushinteger(L, 4); lua_rawseti(L, -2, i++); }
		if (have & SkillLockRegistry::Skill5) { lua_pushinteger(L, 5); lua_rawseti(L, -2, i++); }
		return 1;
	}

	static void registerLua()
	{
		if (!LuaBridge::isReady())
		{
			CCLOG("[SkillLockSystem] Lua engine not ready, SkillLock not registered");
			return;
		}

		lua_getL;
		static const struct
		{
			const char *name;
			lua_CFunction func;
		} kFuncs[] = {
			{"set", slSet},
			{"setAll", slSetAll},
			{"remove", slRemove},
			{"clear", slClear},
			{"count", slCount},
			{"has", slHas},
			{"get", slGet},
		};

		lua_newtable(L);
		for (const auto &f : kFuncs)
		{
			lua_pushcfunction(L, f.func);
			lua_setfield(L, -2, f.name);
		}
		lua_setglobal(L, "SkillLock");
	}
} // namespace SkillLockSystem
