#pragma once
#include "Data/UnitDefines.h"
#include "Utils/Cocos2dxHelper.hpp"

extern "C"
{
#include "lua.h"
#include "lauxlib.h"
}

/**
 * Jembatan Lua -> C++ untuk gambar hero (IconRegistry): _rp.png, _rpf.png, _CutIn.png
 * (plus _avator / _small). Aturannya sama dengan GameOver (half.png), tetapi gambarnya
 * dari plist (frame), bukan dari file.
 *
 * Mendaftarkan tabel global `Icons` ke Lua:
 *   Icons.setAll(cfg)                  -> integer  (lihat format di bawah; return jumlah entri)
 *   Icons.setBind(kind, unit, source)  -> boolean  (unit memakai gambar hero `source`; source nil = hapus)
 *   Icons.setFile(kind, unit, frame)   -> boolean  (nama frame LENGKAP di plist; frame nil = hapus)
 *   Icons.setFrame(kind, template)     -> boolean  (templat nama frame, "{}" = hero sumber)
 *   Icons.getFrame(kind)               -> string   (templat nama frame yang aktif)
 *   Icons.setDefaultScale(kind, n)     -> boolean  (skala umum jenis ini; bawaan 1.0)
 *   Icons.getDefaultScale(kind)        -> number
 *   Icons.setScale(kind, unit, n)      -> boolean  (skala khusus unit; n nil = hapus)
 *   Icons.getScale(kind, unit)         -> number   (skala yang dipakai unit; skala hanya rp, rpf, CutIn)
 *   Icons.resolve(kind, unit)          -> string   (hero sumber; = unit kalau tidak ada binding)
 *   Icons.frame(kind, unit)            -> string   (nama frame yang dipakai, mis. 'Obito_rpf.png';
 *                                                   kembali ke frame unit sendiri kalau tidak ada di plist)
 *   Icons.half(unit)                   -> string|nil  (path half yang BENAR-BENAR ada: Img/Half/<n>_half.png
 *                                                   ikut GameOver.half/file/path, lalu half unit sendiri; nil kalau tidak ada)
 *   Icons.skill(unit, n)               -> string|nil  (path file ikon skill n (1..5): Img/UI/<hero>_skill<n>.png,
 *                                                   bind > unit sendiri; nil kalau filenya tidak ada -> pakai frame plist)
 *   Icons.skillFrame(unit, n)          -> string   (nama frame plist ikon skill n, mis. 'Obito_skill1.png')
 *   Icons.has(kind, unit)              -> boolean  (ada binding / file untuk unit ini)
 *   Icons.clear([kind])                           (kembalikan ke bawaan: tanpa binding, skala 1.0)
 *   Icons.count()                      -> integer
 *
 * Teks nama hero di laporan kill (khusus rpf):
 *   Icons.setText(t)                   -> integer  (gabung ke gaya teks; t = {font=, size=, color={r,g,b},
 *                                                   glow=true|false|{color=,blur=,intensity=}, strip={..}, names={..}})
 *   Icons.setStrip(list)               -> integer  (ganti daftar kata yang dibuang, mis. {'Sage','Rikudo'})
 *   Icons.setName(unit, text)          -> boolean  (teks tampil khusus unit; text nil = hapus)
 *   Icons.name(unit)                   -> string   (teks yang akan tampil di laporan kill)
 *
 * kind (tidak peka huruf besar/kecil): rp, rpf, CutIn, Avator, small, skill
 * cfg  = { rp = {frame=, file={}, bind={}, defaultScale=, scale={}}, rpf = {..., text={...}}, CutIn = {...}, ... }
 *
 *   Icons.setAnchor(kind, unit, x, y)   -> boolean  (anchor gambar per unit, khusus Avator; x nil = hapus)
 *   Icons.setDefaultAnchor(kind, x, y) -> boolean  (anchor umum, bawaan 0.5,0.5)
 *   Icons.getAnchor(kind, unit)        -> x, y
 *   Icons.setOffset(kind, unit, x, y)  -> boolean  (geser gambar dalam piksel, khusus Avator; x nil = hapus)
 *   Icons.getOffset(kind, unit)        -> x, y
 *
 * Khusus hero: nama banner kill-streak (DoubleKill, KillingSpree, ..., MonsterKill) dan Tower
 * ditolak (setBind / setFile / setScale mengembalikan false).
 *
 * Dipanggil sekali dari Internal::initAllSystems(), sebelum main.lua dijalankan.
 */
namespace IconSystem
{
	static inline bool isStr(lua_State *L, int idx) { return lua_type(L, idx) == LUA_TSTRING; }

	static inline int absIndex(lua_State *L, int idx)
	{
		return (idx > 0 || idx <= LUA_REGISTRYINDEX) ? idx : lua_gettop(L) + idx + 1;
	}

	static bool readKind(lua_State *L, int idx, IconRegistry::Kind &out)
	{
		const char *key = luaL_checkstring(L, idx);
		if (IconRegistry::findKind(key, out))
			return true;
		CCLOG("[IconSystem] jenis gambar tidak dikenal: %s (rp, rpf, CutIn, Avator, small, skill)", key);
		return false;
	}

	// {r, g, b} (0..255) di indeks `idx` -> out. Return false kalau bukan tabel angka.
	static bool readColor(lua_State *L, int idx, IconRegistry::RGB &out)
	{
		if (!lua_istable(L, idx))
			return false;
		idx = absIndex(L, idx);
		int v[3];
		for (int i = 0; i < 3; i++)
		{
			lua_rawgeti(L, idx, i + 1);
			if (lua_type(L, -1) != LUA_TNUMBER)
			{
				lua_pop(L, 1);
				return false;
			}
			v[i] = std::max(0, std::min(255, (int)lua_tonumber(L, -1)));
			lua_pop(L, 1);
		}
		out.r = (unsigned char)v[0];
		out.g = (unsigned char)v[1];
		out.b = (unsigned char)v[2];
		return true;
	}

	// {x, y} di indeks `idx` -> (x, y). Return false kalau bukan tabel dua angka.
	static bool readPair(lua_State *L, int idx, float &x, float &y)
	{
		if (!lua_istable(L, idx))
			return false;
		idx = absIndex(L, idx);
		lua_rawgeti(L, idx, 1);
		lua_rawgeti(L, idx, 2);
		const bool ok = lua_type(L, -2) == LUA_TNUMBER && lua_type(L, -1) == LUA_TNUMBER;
		if (ok)
		{
			x = (float)lua_tonumber(L, -2);
			y = (float)lua_tonumber(L, -1);
		}
		lua_pop(L, 2);
		return ok;
	}

	// Daftar string (array) di indeks `idx` -> out (menggantikan isi out).
	static void readStringList(lua_State *L, int idx, std::vector<std::string> &out)
	{
		idx = absIndex(L, idx);
		out.clear();
		const int n = (int)lua_objlen(L, idx);
		for (int i = 1; i <= n; i++)
		{
			lua_rawgeti(L, idx, i);
			if (isStr(L, -1) && lua_objlen(L, -1) > 0)
				out.emplace_back(lua_tostring(L, -1));
			lua_pop(L, 1);
		}
	}

	// Gabungkan tabel gaya teks di indeks `idx` ke IconRegistry::textStyle(). Field yang tidak ada tidak diubah.
	// Return jumlah field yang terbaca.
	static int applyText(lua_State *L, int idx)
	{
		idx = absIndex(L, idx);
		IconRegistry::TextStyle &t = IconRegistry::textStyle();
		int added = 0;

		lua_getfield(L, idx, "font");
		if (isStr(L, -1) && lua_objlen(L, -1) > 0)
		{
			t.font = lua_tostring(L, -1);
			added++;
		}
		lua_pop(L, 1);

		lua_getfield(L, idx, "size");
		if (lua_type(L, -1) == LUA_TNUMBER && lua_tonumber(L, -1) > 0)
		{
			t.size = (float)lua_tonumber(L, -1);
			added++;
		}
		lua_pop(L, 1);

		lua_getfield(L, idx, "color");
		if (readColor(L, -1, t.color))
			added++;
		lua_pop(L, 1);

		lua_getfield(L, idx, "glow");
		if (lua_type(L, -1) == LUA_TBOOLEAN)
		{
			t.glow = lua_toboolean(L, -1) != 0;
			added++;
		}
		else if (lua_istable(L, -1))
		{
			t.glow = true;
			added++;
			const int g = lua_gettop(L);
			lua_getfield(L, g, "color");
			readColor(L, -1, t.glowColor);
			lua_pop(L, 1);
			lua_getfield(L, g, "blur");
			if (lua_type(L, -1) == LUA_TNUMBER && lua_tonumber(L, -1) >= 0)
				t.glowBlur = (float)lua_tonumber(L, -1);
			lua_pop(L, 1);
			lua_getfield(L, g, "intensity");
			if (lua_type(L, -1) == LUA_TNUMBER)
				t.glowIntensity = std::max(0.0f, std::min(1.0f, (float)lua_tonumber(L, -1)));
			lua_pop(L, 1);
		}
		lua_pop(L, 1);

		lua_getfield(L, idx, "strip");
		if (lua_istable(L, -1))
		{
			readStringList(L, -1, t.strip);
			added += (int)t.strip.size();
		}
		lua_pop(L, 1);

		lua_getfield(L, idx, "names");
		if (lua_istable(L, -1))
		{
			const int n = lua_gettop(L);
			t.names.clear();
			lua_pushnil(L);
			while (lua_next(L, n) != 0)
			{
				if (isStr(L, -2) && isStr(L, -1) && IconRegistry::isHeroUnit(lua_tostring(L, -2)) && lua_objlen(L, -1) > 0)
				{
					t.names[lua_tostring(L, -2)] = lua_tostring(L, -1);
					added++;
				}
				lua_pop(L, 1);
			}
		}
		lua_pop(L, 1);

		return added;
	}

	// Isi satu jenis dari tabel cfg di indeks `idx`. Setelan jenis ini direset lebih dulu.
	// Return jumlah entri yang masuk.
	static int applyKind(lua_State *L, int idx, IconRegistry::Kind kind)
	{
		idx = absIndex(L, idx);
		IconRegistry::clear(kind);
		int added = 0;

		lua_getfield(L, idx, "frame");
		if (isStr(L, -1) && IconRegistry::setTemplate(kind, lua_tostring(L, -1)))
			added++;
		lua_pop(L, 1);

		lua_getfield(L, idx, "path");
		if (isStr(L, -1) && IconRegistry::setPathTemplate(kind, lua_tostring(L, -1)))
			added++;
		lua_pop(L, 1);

		lua_getfield(L, idx, "defaultScale");
		if (lua_type(L, -1) == LUA_TNUMBER && IconRegistry::setDefaultScale(kind, (float)lua_tonumber(L, -1)))
			added++;
		lua_pop(L, 1);

		lua_getfield(L, idx, "file");
		if (lua_istable(L, -1))
		{
			const int t = lua_gettop(L);
			lua_pushnil(L);
			while (lua_next(L, t) != 0)
			{
				// Hanya string -> string (jangan lua_tostring ke key angka: mengubah key asli)
				if (isStr(L, -2) && isStr(L, -1) && IconRegistry::setFile(kind, lua_tostring(L, -2), lua_tostring(L, -1)))
					added++;
				lua_pop(L, 1);
			}
		}
		lua_pop(L, 1);

		lua_getfield(L, idx, "bind");
		if (lua_istable(L, -1))
		{
			const int t = lua_gettop(L);
			lua_pushnil(L);
			while (lua_next(L, t) != 0)
			{
				if (isStr(L, -2) && isStr(L, -1) && IconRegistry::setBind(kind, lua_tostring(L, -2), lua_tostring(L, -1)))
					added++;
				lua_pop(L, 1);
			}
		}
		lua_pop(L, 1);

		// defaultAnchor = {x, y}
		lua_getfield(L, idx, "defaultAnchor");
		if (lua_istable(L, -1))
		{
			float ax, ay;
			if (readPair(L, -1, ax, ay) && IconRegistry::setDefaultAnchor(kind, ax, ay))
				added++;
		}
		lua_pop(L, 1);

		// anchor = { Naruto = {0.59, 0.5}, ... }
		lua_getfield(L, idx, "anchor");
		if (lua_istable(L, -1))
		{
			const int t = lua_gettop(L);
			lua_pushnil(L);
			while (lua_next(L, t) != 0)
			{
				float ax, ay;
				if (isStr(L, -2) && readPair(L, -1, ax, ay) && IconRegistry::setAnchor(kind, lua_tostring(L, -2), ax, ay))
					added++;
				lua_pop(L, 1);
			}
		}
		lua_pop(L, 1);

		// offset = { Chiyo = {-1, 0}, ... }  (piksel)
		lua_getfield(L, idx, "offset");
		if (lua_istable(L, -1))
		{
			const int t = lua_gettop(L);
			lua_pushnil(L);
			while (lua_next(L, t) != 0)
			{
				float ox, oy;
				if (isStr(L, -2) && readPair(L, -1, ox, oy) && IconRegistry::setOffset(kind, lua_tostring(L, -2), ox, oy))
					added++;
				lua_pop(L, 1);
			}
		}
		lua_pop(L, 1);

		lua_getfield(L, idx, "scale");
		if (lua_istable(L, -1))
		{
			const int t = lua_gettop(L);
			lua_pushnil(L);
			while (lua_next(L, t) != 0)
			{
				if (isStr(L, -2) && lua_type(L, -1) == LUA_TNUMBER &&
					IconRegistry::setScale(kind, lua_tostring(L, -2), (float)lua_tonumber(L, -1)))
					added++;
				lua_pop(L, 1);
			}
		}
		lua_pop(L, 1);

		if (kind == IconRegistry::Rpf)
		{
			lua_getfield(L, idx, "text");
			if (lua_istable(L, -1))
				added += applyText(L, -1);
			lua_pop(L, 1);
		}

		return added;
	}

	static int icSetAll(lua_State *L)
	{
		luaL_checktype(L, 1, LUA_TTABLE);
		int added = 0;
		lua_pushnil(L);
		while (lua_next(L, 1) != 0)
		{
			IconRegistry::Kind kind;
			if (isStr(L, -2) && lua_istable(L, -1) && IconRegistry::findKind(lua_tostring(L, -2), kind))
				added += applyKind(L, lua_gettop(L), kind);
			else if (isStr(L, -2))
				CCLOG("[IconSystem] jenis gambar dilewati: %s", lua_tostring(L, -2));
			lua_pop(L, 1);
		}
		lua_pushinteger(L, (lua_Integer)added);
		return 1;
	}

	static int icSetBind(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *unit = luaL_checkstring(L, 2);
		if (!readKind(L, 1, kind))
		{
			lua_pushboolean(L, 0);
			return 1;
		}
		if (lua_isnoneornil(L, 3))
		{
			IconRegistry::removeBind(kind, unit);
			lua_pushboolean(L, 1);
			return 1;
		}
		lua_pushboolean(L, IconRegistry::setBind(kind, unit, luaL_checkstring(L, 3)) ? 1 : 0);
		return 1;
	}

	static int icSetFile(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *unit = luaL_checkstring(L, 2);
		if (!readKind(L, 1, kind))
		{
			lua_pushboolean(L, 0);
			return 1;
		}
		if (lua_isnoneornil(L, 3))
		{
			IconRegistry::removeFile(kind, unit);
			lua_pushboolean(L, 1);
			return 1;
		}
		lua_pushboolean(L, IconRegistry::setFile(kind, unit, luaL_checkstring(L, 3)) ? 1 : 0);
		return 1;
	}

	static int icSetFrame(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *tpl = luaL_checkstring(L, 2);
		lua_pushboolean(L, readKind(L, 1, kind) && IconRegistry::setTemplate(kind, tpl) ? 1 : 0);
		return 1;
	}

	static int icGetFrame(lua_State *L)
	{
		IconRegistry::Kind kind;
		if (readKind(L, 1, kind))
			lua_pushstring(L, IconRegistry::config(kind).frameTemplate.c_str());
		else
			lua_pushnil(L);
		return 1;
	}

	static int icSetDefaultScale(lua_State *L)
	{
		IconRegistry::Kind kind;
		const lua_Number v = luaL_checknumber(L, 2);
		lua_pushboolean(L, readKind(L, 1, kind) && IconRegistry::setDefaultScale(kind, (float)v) ? 1 : 0);
		return 1;
	}

	static int icGetDefaultScale(lua_State *L)
	{
		IconRegistry::Kind kind;
		if (readKind(L, 1, kind))
			lua_pushnumber(L, IconRegistry::config(kind).defaultScale);
		else
			lua_pushnil(L);
		return 1;
	}

	static int icSetScale(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *unit = luaL_checkstring(L, 2);
		if (!readKind(L, 1, kind))
		{
			lua_pushboolean(L, 0);
			return 1;
		}
		if (lua_isnoneornil(L, 3))
		{
			IconRegistry::removeScale(kind, unit);
			lua_pushboolean(L, 1);
			return 1;
		}
		lua_pushboolean(L, IconRegistry::setScale(kind, unit, (float)luaL_checknumber(L, 3)) ? 1 : 0);
		return 1;
	}

	static int icGetScale(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *unit = luaL_checkstring(L, 2);
		lua_pushnumber(L, readKind(L, 1, kind) ? IconRegistry::scaleOf(kind, unit) : 1.0);
		return 1;
	}

	// Icons.setAnchor('Avator', 'Naruto', 0.59, 0.5)  (y opsional, bawaan 0.5; x nil = hapus)
	static int icSetAnchor(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *unit = luaL_checkstring(L, 2);
		if (!readKind(L, 1, kind))
		{
			lua_pushboolean(L, 0);
			return 1;
		}
		if (lua_isnoneornil(L, 3))
		{
			IconRegistry::removeAnchor(kind, unit);
			lua_pushboolean(L, 1);
			return 1;
		}
		lua_pushboolean(L, IconRegistry::setAnchor(kind, unit, (float)luaL_checknumber(L, 3), (float)luaL_optnumber(L, 4, 0.5)) ? 1 : 0);
		return 1;
	}

	// Icons.setDefaultAnchor('Avator', 0.5, 0.5)
	static int icSetDefaultAnchor(lua_State *L)
	{
		IconRegistry::Kind kind;
		const lua_Number x = luaL_checknumber(L, 2);
		const lua_Number y = luaL_optnumber(L, 3, 0.5);
		lua_pushboolean(L, readKind(L, 1, kind) && IconRegistry::setDefaultAnchor(kind, (float)x, (float)y) ? 1 : 0);
		return 1;
	}

	// Icons.getAnchor('Avator', 'Naruto') -> 0.59, 0.5
	static int icGetAnchor(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *unit = luaL_checkstring(L, 2);
		std::pair<float, float> a(0.5f, 0.5f);
		if (readKind(L, 1, kind))
			a = IconRegistry::anchorOf(kind, unit);
		lua_pushnumber(L, a.first);
		lua_pushnumber(L, a.second);
		return 2;
	}

	// Icons.setOffset('Avator', 'Chiyo', -1, 0)  (x nil = hapus)
	static int icSetOffset(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *unit = luaL_checkstring(L, 2);
		if (!readKind(L, 1, kind))
		{
			lua_pushboolean(L, 0);
			return 1;
		}
		if (lua_isnoneornil(L, 3))
		{
			IconRegistry::removeOffset(kind, unit);
			lua_pushboolean(L, 1);
			return 1;
		}
		lua_pushboolean(L, IconRegistry::setOffset(kind, unit, (float)luaL_checknumber(L, 3), (float)luaL_optnumber(L, 4, 0)) ? 1 : 0);
		return 1;
	}

	// Icons.getOffset('Avator', 'Chiyo') -> -1, 0
	static int icGetOffset(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *unit = luaL_checkstring(L, 2);
		std::pair<float, float> o(0.0f, 0.0f);
		if (readKind(L, 1, kind))
			o = IconRegistry::offsetOf(kind, unit);
		lua_pushnumber(L, o.first);
		lua_pushnumber(L, o.second);
		return 2;
	}

	static int icResolve(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *unit = luaL_checkstring(L, 2);
		if (readKind(L, 1, kind))
			lua_pushstring(L, IconRegistry::resolve(kind, unit).c_str());
		else
			lua_pushstring(L, unit);
		return 1;
	}

	static int icFrame(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *unit = luaL_checkstring(L, 2);
		if (readKind(L, 1, kind))
			lua_pushstring(L, iconFrameName(kind, unit).c_str());
		else
			lua_pushstring(L, unit);
		return 1;
	}

	static int icHalf(lua_State *L)
	{
		const char *unit = luaL_checkstring(L, 1);
		auto fu = FileUtils::sharedFileUtils();
		std::string path = GameOverRegistry::halfPath(unit);
		if (!fu->isFileExist(path.c_str()))
			path = GameOverRegistry::ownHalfPath(unit);
		if (fu->isFileExist(path.c_str()))
			lua_pushstring(L, path.c_str());
		else
			lua_pushnil(L);
		return 1;
	}

	// Icons.small('Hero') -> path file Img/Result/<Hero>_small.png (bind > unit sendiri), atau nil
	// kalau filenya tidak ada (pemanggil jatuh ke frame plist). Sama dengan GameOver.cpp.
	static int icSmall(lua_State *L)
	{
		const char *unit = luaL_checkstring(L, 1);
		auto fu = FileUtils::sharedFileUtils();
		std::string path = IconRegistry::filePathFor(IconRegistry::Small, unit);
		if (!path.empty() && !fu->isFileExist(path.c_str()))
			path = IconRegistry::ownFilePath(IconRegistry::Small, unit);
		if (!path.empty() && fu->isFileExist(path.c_str()))
			lua_pushstring(L, path.c_str());
		else
			lua_pushnil(L);
		return 1;
	}

	// Icons.skill('Hero', 1) -> path file Img/UI/<Hero>_skill1.png (bind > unit sendiri), atau nil
	static int icSkill(lua_State *L)
	{
		const char *unit = luaL_checkstring(L, 1);
		std::string index = luaL_checkstring(L, 2); // angka 1..5 atau tag "1_1" (bentuk kedua)
		std::string path = skillIconPath(unit, index);
		if (!path.empty())
			lua_pushstring(L, path.c_str());
		else
			lua_pushnil(L);
		return 1;
	}

	// Icons.skillFrame('Hero', 1) -> 'Hero_skill1.png' (atau frame hasil bind / file)
	static int icSkillFrame(lua_State *L)
	{
		const char *unit = luaL_checkstring(L, 1);
		std::string index = luaL_checkstring(L, 2);
		lua_pushstring(L, skillFrameName(unit, index).c_str());
		return 1;
	}

	static int icHas(lua_State *L)
	{
		IconRegistry::Kind kind;
		const char *unit = luaL_checkstring(L, 2);
		lua_pushboolean(L, readKind(L, 1, kind) && IconRegistry::has(kind, unit) ? 1 : 0);
		return 1;
	}

	static int icClear(lua_State *L)
	{
		IconRegistry::Kind kind;
		if (lua_isnoneornil(L, 1))
			IconRegistry::clearAll();
		else if (readKind(L, 1, kind))
			IconRegistry::clear(kind);
		return 0;
	}

	static int icCount(lua_State *L)
	{
		lua_pushinteger(L, (lua_Integer)IconRegistry::count());
		return 1;
	}

	static int icSetText(lua_State *L)
	{
		luaL_checktype(L, 1, LUA_TTABLE);
		lua_pushinteger(L, (lua_Integer)applyText(L, 1));
		return 1;
	}

	static int icSetStrip(lua_State *L)
	{
		luaL_checktype(L, 1, LUA_TTABLE);
		IconRegistry::TextStyle &t = IconRegistry::textStyle();
		readStringList(L, 1, t.strip);
		lua_pushinteger(L, (lua_Integer)t.strip.size());
		return 1;
	}

	static int icSetName(lua_State *L)
	{
		const char *unit = luaL_checkstring(L, 1);
		IconRegistry::TextStyle &t = IconRegistry::textStyle();
		if (lua_isnoneornil(L, 2))
		{
			lua_pushboolean(L, t.names.erase(unit) > 0 ? 1 : 0);
			return 1;
		}
		const char *text = luaL_checkstring(L, 2);
		if (!IconRegistry::isHeroUnit(unit) || *text == '\0')
		{
			lua_pushboolean(L, 0);
			return 1;
		}
		t.names[unit] = text;
		lua_pushboolean(L, 1);
		return 1;
	}

	static int icName(lua_State *L)
	{
		lua_pushstring(L, IconRegistry::displayName(luaL_checkstring(L, 1)).c_str());
		return 1;
	}

	static void registerLua()
	{
		if (!LuaBridge::isReady())
		{
			CCLOG("[IconSystem] Lua engine not ready, Icons not registered");
			return;
		}

		lua_getL;
		static const struct
		{
			const char *name;
			lua_CFunction func;
		} kFuncs[] = {
			{"setAll", icSetAll},
			{"setBind", icSetBind},
			{"setFile", icSetFile},
			{"setFrame", icSetFrame},
			{"getFrame", icGetFrame},
			{"setDefaultScale", icSetDefaultScale},
			{"getDefaultScale", icGetDefaultScale},
			{"setScale", icSetScale},
			{"getScale", icGetScale},
			{"setAnchor", icSetAnchor},
			{"setDefaultAnchor", icSetDefaultAnchor},
			{"getAnchor", icGetAnchor},
			{"setOffset", icSetOffset},
			{"getOffset", icGetOffset},
			{"resolve", icResolve},
			{"frame", icFrame},
			{"half", icHalf},
			{"small", icSmall},
			{"skill", icSkill},
			{"skillFrame", icSkillFrame},
			{"has", icHas},
			{"clear", icClear},
			{"count", icCount},
			{"setText", icSetText},
			{"setStrip", icSetStrip},
			{"setName", icSetName},
			{"name", icName},
		};

		lua_newtable(L);
		for (const auto &f : kFuncs)
		{
			lua_pushcfunction(L, f.func);
			lua_setfield(L, -2, f.name);
		}
		lua_setglobal(L, "Icons");
	}
} // namespace IconSystem
