#pragma once
#include "Data/UnitDefines.h"
#include "Utils/Cocos2dxHelper.hpp"
#include "Enums/Character.h"

extern "C"
{
#include "lua.h"
#include "lauxlib.h"
}

/**
 * Jembatan Lua -> C++ untuk CharacterBase::setMon (CloneMon monster/summon).
 *
 * Mendaftarkan tabel global `CloneMon` ke Lua:
 *   CloneMon.set(name, ai)   -> boolean  (monster `name` memakai perilaku spawn milik `ai`)
 *   CloneMon.set(name, nil)  -> boolean  (hapus alias, sama dengan CloneMon.remove)
 *   CloneMon.setAll(tbl)     -> integer  ({Chibaku = 'JibakuEX', ...}; return jumlah yang masuk)
 *   CloneMon.remove(name)    -> boolean
 *   CloneMon.clear()
 *   CloneMon.get(name)       -> string|nil  (AI yang dipakai, nil kalau tidak ada alias)
 *   CloneMon.resolve(name)   -> string      (AI efektif; = name kalau tidak ada alias)
 *   CloneMon.has(name)       -> boolean
 *   CloneMon.count()         -> integer
 *
 * Contoh di Lua:
 *   CloneMon.set('Chibaku', 'JibakuEX')
 *   -- setMon("Chibaku") => perilaku spawn JibakuEX, tapi nama unit tetap "Chibaku"
 *
 * Juga mendaftarkan tabel global `MonAttack` (CharacterBase::setMonAttack, lihat MonAttackRegistry):
 *   MonAttack.set(master, { Karasu = { [1]='SKILL1', [2]='SKILL2' } })   -- ganti semua aturan master
 *   MonAttack.setAll({ Kankuro = {...}, Chiyo = {...} })  -> integer
 *   MonAttack.remove(master)  MonAttack.clear()  MonAttack.has(master)  MonAttack.count()
 *   Isi aturan: [namaUnit | '*'] = { [1]=atk, [2]=atk, any=atk }
 *     atk = 'SKILL1' | 'SKILL2' | 'SKILL3' | 'OUGIS1' | 'OUGIS2' | 'NAttack' (atau angka ABType),
 *           atau tabel { 'SKILL1', notBuffed = true }  (hanya kalau _skillChangeBuffValue unit itu 0)
 *
 * Harus dipanggil sebelum pertandingan dimulai (sebelum CharacterBase::setMon dijalankan).
 * Dipanggil sekali dari Internal::initAllSystems(), sebelum main.lua dijalankan.
 */
namespace MonsterSystem
{
	static int aiSet(lua_State *L)
	{
		const char *name = luaL_checkstring(L, 1);
		if (lua_isnoneornil(L, 2))
		{
			MonRegistry::remove(name);
			lua_pushboolean(L, 1);
			return 1;
		}
		const char *ai = luaL_checkstring(L, 2);
		lua_pushboolean(L, MonRegistry::set(name, ai) ? 1 : 0);
		return 1;
	}

	static int aiSetAll(lua_State *L)
	{
		luaL_checktype(L, 1, LUA_TTABLE);
		int added = 0;
		lua_pushnil(L);
		while (lua_next(L, 1) != 0)
		{
			// Hanya pasangan string -> string (jangan lua_tostring ke key angka: mengubah key asli)
			if (lua_type(L, -2) == LUA_TSTRING && lua_type(L, -1) == LUA_TSTRING)
			{
				if (MonRegistry::set(lua_tostring(L, -2), lua_tostring(L, -1)))
					added++;
			}
			lua_pop(L, 1);
		}
		lua_pushinteger(L, (lua_Integer)added);
		return 1;
	}

	static int aiRemove(lua_State *L)
	{
		lua_pushboolean(L, MonRegistry::remove(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int aiClear(lua_State *)
	{
		MonRegistry::clear();
		return 0;
	}

	static int aiGet(lua_State *L)
	{
		const char *name = luaL_checkstring(L, 1);
		if (MonRegistry::has(name))
			lua_pushstring(L, MonRegistry::resolve(name).c_str());
		else
			lua_pushnil(L);
		return 1;
	}

	static int aiResolve(lua_State *L)
	{
		const std::string name = luaL_checkstring(L, 1);
		lua_pushstring(L, MonRegistry::resolve(name).c_str());
		return 1;
	}

	static int aiHas(lua_State *L)
	{
		lua_pushboolean(L, MonRegistry::has(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int aiCount(lua_State *L)
	{
		lua_pushinteger(L, (lua_Integer)MonRegistry::count());
		return 1;
	}

	// ---------- MonAttack ----------

	// LuaJIT = Lua 5.1: tidak ada lua_absindex
	static int absIdx(lua_State *L, int i) { return (i > 0 || i <= LUA_REGISTRYINDEX) ? i : lua_gettop(L) + i + 1; }

	static bool parseAtk(const char *s, ABType &out)
	{
		static const struct
		{
			const char *name;
			ABType v;
		} kTable[] = {
			{"NAttack", NAttack}, {"Item1", Item1}, {"GearItem", GearItem}, {"GearBtn", GearBtn},
			{"SKILL1", SKILL1}, {"SKILL2", SKILL2}, {"SKILL3", SKILL3}, {"OUGIS1", OUGIS1}, {"OUGIS2", OUGIS2}};
		for (const auto &e : kTable)
		{
			const char *a = s;
			const char *b = e.name;
			for (; *a && *b; ++a, ++b)
				if (std::tolower((unsigned char)*a) != std::tolower((unsigned char)*b))
					break;
			if (!*a && !*b)
			{
				out = e.v;
				return true;
			}
		}
		return false;
	}

	// Baca nilai atk di stack index `idx` (string / angka / tabel {atk, notBuffed=true}).
	static bool readAtk(lua_State *L, int idx, MonAttackRegistry::Rule &r)
	{
		idx = absIdx(L, idx);
		if (lua_type(L, idx) == LUA_TSTRING)
			return parseAtk(lua_tostring(L, idx), r.type);
		if (lua_type(L, idx) == LUA_TNUMBER)
		{
			const int n = (int)lua_tointeger(L, idx);
			if (n < (int)NAttack || n > (int)OUGIS2)
				return false;
			r.type = (ABType)n;
			return true;
		}
		if (lua_type(L, idx) == LUA_TTABLE)
		{
			lua_rawgeti(L, idx, 1);
			bool ok = false;
			if (lua_type(L, -1) == LUA_TSTRING)
				ok = parseAtk(lua_tostring(L, -1), r.type);
			else if (lua_type(L, -1) == LUA_TNUMBER)
			{
				const int n = (int)lua_tointeger(L, -1);
				ok = n >= (int)NAttack && n <= (int)OUGIS2;
				if (ok)
					r.type = (ABType)n;
			}
			lua_pop(L, 1);
			lua_getfield(L, idx, "notBuffed");
			r.notBuffed = lua_toboolean(L, -1) != 0;
			lua_pop(L, 1);
			return ok;
		}
		return false;
	}

	// Tabel aturan di `idx`: { [mon] = { [1]=atk, [2]=atk, any=atk }, ... } -> daftarkan untuk `master`.
	static int readMonRules(lua_State *L, const char *master, int idx)
	{
		idx = absIdx(L, idx);
		int added = 0;
		lua_pushnil(L);
		while (lua_next(L, idx) != 0)
		{
			if (lua_type(L, -2) == LUA_TSTRING && lua_type(L, -1) == LUA_TTABLE)
			{
				const std::string mon = lua_tostring(L, -2);
				const int slots = lua_gettop(L);
				static const struct
				{
					const char *key;
					int slot;
				} kSlots[] = {{"any", 0}};
				// slot 1 / 2 (kunci angka) dan any (kunci string)
				for (int slot = 1; slot <= 2; ++slot)
				{
					lua_rawgeti(L, slots, slot);
					if (!lua_isnil(L, -1))
					{
						MonAttackRegistry::Rule r;
						r.mon = mon;
						r.slot = slot;
						if (readAtk(L, -1, r) && MonAttackRegistry::add(master, r))
							added++;
						else
							CCLOG("[MonAttack] %s.%s[%d]: tipe serangan tidak dikenal", master, mon.c_str(), slot);
					}
					lua_pop(L, 1);
				}
				for (const auto &k : kSlots)
				{
					lua_getfield(L, slots, k.key);
					if (!lua_isnil(L, -1))
					{
						MonAttackRegistry::Rule r;
						r.mon = mon;
						r.slot = k.slot;
						if (readAtk(L, -1, r) && MonAttackRegistry::add(master, r))
							added++;
						else
							CCLOG("[MonAttack] %s.%s.%s: tipe serangan tidak dikenal", master, mon.c_str(), k.key);
					}
					lua_pop(L, 1);
				}
			}
			lua_pop(L, 1);
		}
		return added;
	}

	static int maSet(lua_State *L)
	{
		const char *master = luaL_checkstring(L, 1);
		MonAttackRegistry::remove(master);
		if (lua_isnoneornil(L, 2))
		{
			lua_pushinteger(L, 0);
			return 1;
		}
		luaL_checktype(L, 2, LUA_TTABLE);
		lua_pushinteger(L, (lua_Integer)readMonRules(L, master, 2));
		return 1;
	}

	static int maSetAll(lua_State *L)
	{
		luaL_checktype(L, 1, LUA_TTABLE);
		int masters = 0;
		lua_pushnil(L);
		while (lua_next(L, 1) != 0)
		{
			if (lua_type(L, -2) == LUA_TSTRING && lua_type(L, -1) == LUA_TTABLE)
			{
				const std::string master = lua_tostring(L, -2);
				MonAttackRegistry::remove(master);
				if (readMonRules(L, master.c_str(), lua_gettop(L)) > 0)
					masters++;
			}
			lua_pop(L, 1);
		}
		lua_pushinteger(L, (lua_Integer)masters);
		return 1;
	}

	static int maRemove(lua_State *L)
	{
		lua_pushboolean(L, MonAttackRegistry::remove(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int maClear(lua_State *)
	{
		MonAttackRegistry::clear();
		return 0;
	}

	static int maHas(lua_State *L)
	{
		lua_pushboolean(L, MonAttackRegistry::get(luaL_checkstring(L, 1)) ? 1 : 0);
		return 1;
	}

	static int maCount(lua_State *L)
	{
		lua_pushinteger(L, (lua_Integer)MonAttackRegistry::count());
		return 1;
	}

	static void registerLua()
	{
		if (!LuaBridge::isReady())
		{
			CCLOG("[MonsterSystem] Lua engine not ready, CloneMon not registered");
			return;
		}

		lua_getL;
		static const struct
		{
			const char *name;
			lua_CFunction func;
		} kFuncs[] = {
			{"set", aiSet},
			{"setAll", aiSetAll},
			{"remove", aiRemove},
			{"clear", aiClear},
			{"get", aiGet},
			{"resolve", aiResolve},
			{"has", aiHas},
			{"count", aiCount},
		};

		lua_newtable(L);
		for (const auto &f : kFuncs)
		{
			lua_pushcfunction(L, f.func);
			lua_setfield(L, -2, f.name);
		}
		lua_setglobal(L, "CloneMon");

		static const struct
		{
			const char *name;
			lua_CFunction func;
		} kMonAttack[] = {
			{"set", maSet},
			{"setAll", maSetAll},
			{"remove", maRemove},
			{"clear", maClear},
			{"has", maHas},
			{"count", maCount},
		};
		lua_newtable(L);
		for (const auto &f : kMonAttack)
		{
			lua_pushcfunction(L, f.func);
			lua_setfield(L, -2, f.name);
		}
		lua_setglobal(L, "MonAttack");
	}
} // namespace MonsterSystem
