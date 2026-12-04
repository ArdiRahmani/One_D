#pragma once
#include "Data/UnitDefines.h"
#include "Utils/Cocos2dxHelper.hpp"

extern "C"
{
#include "lua.h"
#include "lauxlib.h"
}

/**
 * Jembatan Lua -> C++ untuk owner skill (CloneOwner).
 *
 *   CloneOwner.set(owner, skill_acuan) -> boolean  (owner jadi pemilik skill_acuan, berdiri sendiri)
 *   CloneOwner.remove(owner)           -> boolean
 *   CloneOwner.clear()
 *
 * Tidak ada pemetaan ke hero asli: owner baru TIDAK menjadi alias Ino/Shikamaru/Itachi.
 * Contoh:  CloneOwner.set('Fuu', 'Shintenshin')
 */
namespace OwnerSystem
{
	static int ownerSet(lua_State *L)
	{
		lua_pushboolean(L, OwnerRegistry::add(luaL_checkstring(L, 1), luaL_checkstring(L, 2)) ? 1 : 0);
		return 1;
	}

	static int ownerRemove(lua_State *L)
	{
		lua_pushboolean(L, OwnerRegistry::remove(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int ownerClear(lua_State *)
	{
		OwnerRegistry::clear();
		return 0;
	}

	static void registerLua()
	{
		if (!LuaBridge::isReady())
		{
			CCLOG("[OwnerSystem] Lua engine not ready, CloneOwner not registered");
			return;
		}

		lua_getL;
		lua_newtable(L);
		lua_pushcfunction(L, ownerSet);
		lua_setfield(L, -2, "set");
		lua_pushcfunction(L, ownerRemove);
		lua_setfield(L, -2, "remove");
		lua_pushcfunction(L, ownerClear);
		lua_setfield(L, -2, "clear");
		lua_setglobal(L, "CloneOwner");
	}
} // namespace OwnerSystem
