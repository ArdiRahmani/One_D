#include <algorithm>
extern "C"
{
#include "lua.h"
#include "lauxlib.h"
}
#include "StartMenu.h"
#include "UI/GameModeLayer.h"
#include "UI/ModeMenuButton.hpp"
#include "Constants/UiFlowKeys.hpp"

// Flag dari StartMenu.cpp (tombol Yes di kotak HardCore)
extern bool enableCustomSelect;

extern const GameData kDefaultGameData;

// Pilihan Gear (true = gear aktif). static: tetap tersimpan selama aplikasi hidup,
// jadi tidak reset saat layar mode dibuka lagi.
static bool s_gearEnabled = true;
static bool s_guardEnabled = true; // Guardian (Juubi), default aktif seperti perilaku sebelumnya

// ---- Tombol Gear / Guardian bergambar png, diatur dari lua/Hook/Toggle.lua ----

struct ToggleSpec
{
	string onImg;
	string offImg;
	float scale = 0.80f;
	bool hasX = false, hasY = false; // false = posisi dihitung otomatis
	float x = 0, y = 0;
	float offsetX = 0, offsetY = 0;
	float anchorX = 0.5f, anchorY = 0.5f;
	float gap = 10.0f; // khusus Guardian: jarak ke tepi kanan Gear
	bool visible = true;
};

static bool tgNum(lua_State *L, int t, const char *key, float &out)
{
	lua_getfield(L, t, key);
	const bool ok = lua_isnumber(L, -1) != 0;
	if (ok)
		out = (float)lua_tonumber(L, -1);
	lua_pop(L, 1);
	return ok;
}

static bool tgStr(lua_State *L, int t, const char *key, string &out)
{
	lua_getfield(L, t, key);
	const bool ok = lua_type(L, -1) == LUA_TSTRING && *lua_tostring(L, -1);
	if (ok)
		out = lua_tostring(L, -1);
	lua_pop(L, 1);
	return ok;
}

static void tgBool(lua_State *L, int t, const char *key, bool &out)
{
	lua_getfield(L, t, key);
	if (lua_isboolean(L, -1))
		out = lua_toboolean(L, -1) != 0;
	lua_pop(L, 1);
}

static void readToggleSpec(lua_State *L, int cfg, const char *key, ToggleSpec &s)
{
	lua_getfield(L, cfg, key);
	if (lua_istable(L, -1))
	{
		const int t = lua_gettop(L);
		tgStr(L, t, "on", s.onImg);
		tgStr(L, t, "off", s.offImg);
		float v;
		if (tgNum(L, t, "scale", v) && v > 0)
			s.scale = v;
		if (tgNum(L, t, "x", v))
		{
			s.x = v;
			s.hasX = true;
		}
		if (tgNum(L, t, "y", v))
		{
			s.y = v;
			s.hasY = true;
		}
		tgNum(L, t, "offsetX", s.offsetX);
		tgNum(L, t, "offsetY", s.offsetY);
		tgNum(L, t, "anchorX", s.anchorX);
		tgNum(L, t, "anchorY", s.anchorY);
		tgNum(L, t, "gap", s.gap);
		tgBool(L, t, "visible", s.visible);
	}
	lua_pop(L, 1);
}

// Memuat ulang lua/Hook/Toggle.lua (setiap layar mode dibuka, jadi edit Lua langsung berlaku).
// `gear` / `guard` sudah berisi nilai bawaan; yang ada di Lua menimpanya. Kalau gagal, bawaan dipakai.
static void loadToggleConfig(float width, float height, float gapX, float btnBottom, float btnTop,
							 ToggleSpec &gear, ToggleSpec &guard)
{
	lua_State *L = get_luastack->getLuaState();
	const int top = lua_gettop(L);

	lua_newtable(L);
	lua_pushnumber(L, width);
	lua_setfield(L, -2, "width");
	lua_pushnumber(L, height);
	lua_setfield(L, -2, "height");
	lua_pushnumber(L, gapX);
	lua_setfield(L, -2, "gapX");
	lua_pushnumber(L, btnBottom);
	lua_setfield(L, -2, "buttonsBottom");
	lua_pushnumber(L, btnTop);
	lua_setfield(L, -2, "buttonsTop");
	lua_setglobal(L, "ToggleContext");

	const char *src = "package.loaded['Hook.Toggle'] = nil; return require('Hook.Toggle')";
	if (luaL_loadstring(L, src) != 0 || lua_pcall(L, 0, 1, 0) != 0)
	{
		CCLOG("[Toggle] gagal memuat lua/Hook/Toggle.lua, memakai nilai bawaan: %s", lua_tostring(L, -1));
		lua_settop(L, top);
		return;
	}
	if (lua_istable(L, -1))
	{
		const int cfg = lua_gettop(L);
		readToggleSpec(L, cfg, "gear", gear);
		readToggleSpec(L, cfg, "guardian", guard);
	}
	else
	{
		CCLOG("[Toggle] lua/Hook/Toggle.lua harus me-return tabel, memakai nilai bawaan");
	}
	lua_settop(L, top);
}

static bool fileExists(const string &path)
{
	auto fu = CCFileUtils::sharedFileUtils();
	return !path.empty() && fu->isFileExist(fu->fullPathForFilename(path.c_str()));
}

// Tombol bergambar: dua sprite (on/off) ditumpuk, yang tampil diganti lewat refreshToggle.
// Skala dipasang di sprite (bukan item) supaya area sentuh pas dengan gambar. nullptr kalau png tidak ada (tombol tidak ditampilkan, tanpa cadangan teks).
static MenuItemSprite *createImageToggle(const ToggleSpec &s, Ref *target, SEL_MenuHandler selector,
										 Sprite *&on, Sprite *&off)
{
	if (!fileExists(s.onImg) || !fileExists(s.offImg))
	{
		CCLOG("[Toggle] png tidak ditemukan (%s / %s), tombol tidak ditampilkan", s.onImg.c_str(), s.offImg.c_str());
		return nullptr;
	}
	on = Sprite::create(s.onImg.c_str());
	off = Sprite::create(s.offImg.c_str());
	if (!on || !off)
	{
		on = off = nullptr;
		return nullptr;
	}
	on->setScale(s.scale);
	off->setScale(s.scale);
	const Size sz(on->getContentSize().width * s.scale, on->getContentSize().height * s.scale);

	auto hit = Sprite::create(); // area sentuh kosong seukuran gambar (setelah skala)
	hit->setContentSize(sz);
	auto item = MenuItemSprite::create(hit, nullptr, nullptr, target, selector);
	item->setAnchorPoint(Vec2(s.anchorX, s.anchorY));

	for (Sprite *sp : {on, off})
	{
		sp->setAnchorPoint(Vec2(0.5f, 0.5f));
		sp->setPosition(Vec2(sz.width / 2, sz.height / 2));
		item->addChild(sp);
	}
	return item;
}

// const GameModeData &GameModeData::from(const char *path)
// {
//     GameModeData data = {}
//     return data;
// }

// Gambar tombol tiap mode (urut sesuai enum GameMode).
// 2v2 memakai GameMode/2v2.png; kalau file itu belum ada, sementara memakai gambar Boss lama (5.png).
static string getModeImage(GameMode mode)
{
	static const char *kImages[] = {
		"GameMode/1v1.png",	// OneVsOne
		"GameMode/2v2.png", // TwoVsTwo
		"GameMode/3v3.png",	// Classic
		"GameMode/4v4.png",	// FourVsFour
		"GameMode/5v5.png",	// FiveVsFive
		"GameMode/Chaos.png",	// Chaos (10 VS 10)
		"GameMode/Clone.png",	// Clone
		"GameMode/Mirror.png",	// Mirror
		"GameMode/RandomDeathmatch.png",	// RandomDeathmatch
	};
	string path = kImages[(size_t)mode];
	if (!CCFileUtils::sharedFileUtils()->isFileExist(CCFileUtils::sharedFileUtils()->fullPathForFilename(path.c_str())))
		path = "GameMode/Mode.png";
	return path;
}

bool GameModeLayer::init()
{
	auto bgSprite = Sprite::create("red_bg.png");
	FULL_SCREEN_SPRITE(bgSprite);
	bgSprite->setAnchorPoint(Vec2(0, 0));
	bgSprite->setPosition(Vec2(0, 0));
	addChild(bgSprite, -100);

	// menu bars
	auto menu_bar_b = Sprite::create("menu_bar2.png");
	menu_bar_b->setAnchorPoint(Vec2(0, 0));
	FULL_SCREEN_SPRITE(menu_bar_b);
	addChild(menu_bar_b, 2);

	auto menu_bar_t = Sprite::create("menu_bar3.png");
	menu_bar_t->setAnchorPoint(Vec2(0, 0));
	menu_bar_t->setPosition(Vec2(0, winSize.height - menu_bar_t->getContentSize().height));
	FULL_SCREEN_SPRITE(menu_bar_t);
	addChild(menu_bar_t, 2);

	auto modemenu_title = Sprite::createWithSpriteFrameName("startmenu_title.png");
	modemenu_title->setAnchorPoint(Vec2(0, 0));
	modemenu_title->setPosition(Vec2(2, winSize.height - modemenu_title->getContentSize().height - 2));
	addChild(modemenu_title, 3);

	initModeData();

	// init menus (semua tombol dibuat sekali, posisinya diatur per halaman di showPage)
	for (size_t i = 0; i < (size_t)GameMode::__Internal_Max_Length; i++)
	{
		auto mode_btn = ModeMenuButton::create(getModeImage((GameMode)i));
		mode_btn->mode = (GameMode)i;
		mode_btn->setDelegate(this);
		menuButtons[i] = mode_btn;
		addChild(mode_btn);
	}

	for (size_t i = 0; i < menuButtons.size(); i++)
	{
		if (modes[i].isLocked)
		{
			menuButtons.at(i)->useMask2 = modes.at(i).useMask2;
			menuButtons.at(i)->lock();
		}
	}

	menuLabel = CCLabelTTF::create();
	menuLabel->setAnchorPoint(Vec2(0, 0));
	menuLabel->setPosition(Vec2(10, 2));
	addChild(menuLabel, 5);

	// tombol Page Prev / Page Next (ikon sama seperti SelectLayer.lua: Img/Prev.png & Img/Next.png)
	const float arrowY = winSize.height / 2 + 30;

	auto prev_btn = MenuItemSprite::create(Sprite::create("Img/Prev.png"), Sprite::create("Img/Prev_1.png"), nullptr, this, menu_selector(GameModeLayer::prevPage));
	prev_btn->setAnchorPoint(Vec2(0.5f, 0.5f));
	prev_btn->setScale(0.60f);
	prev_btn->setPosition(Vec2(45, arrowY));
	auto mvPrev = MoveBy::create(1.0f, Vec2(-8, 0));
	prev_btn->runAction(RepeatForever::create(Sequence::createWithTwoActions(mvPrev, mvPrev->reverse())));

	auto next_btn = MenuItemSprite::create(Sprite::create("Img/Next.png"), Sprite::create("Img/Next_1.png"), nullptr, this, menu_selector(GameModeLayer::nextPage));
	next_btn->setAnchorPoint(Vec2(0.5f, 0.5f));
	next_btn->setScale(0.60f);
	next_btn->setPosition(Vec2(winSize.width - 45, arrowY));
	auto mvNext = MoveBy::create(1.0f, Vec2(8, 0));
	next_btn->runAction(RepeatForever::create(Sequence::createWithTwoActions(mvNext, mvNext->reverse())));

	Menu *page_menu = Menu::create(prev_btn, next_btn, nullptr);
	page_menu->setAnchorPoint(Vec2(0, 0));
	page_menu->setPosition(Vec2(0, 0));
	addChild(page_menu, 10);

	showPage(0);

	// tombol Gear & Guardian (png, diatur dari lua/Hook/Toggle.lua). Setelah showPage(0) karena
	// posisi bawaannya mengikuti letak tombol 1 VS 1 dan 2 VS 2.
	createToggleButtons();

	// init return button
	auto return_img = MenuItemSprite::create(Sprite::create("UI/return_btn.png"), nullptr, nullptr, this, menu_selector(GameModeLayer::backToMenu));
	Menu *return_btn = Menu::create(return_img, nullptr);
	return_btn->setAnchorPoint(Vec2(1, 0.5f));
	return_btn->setPosition(winSize.width - 38, 65);
	addChild(return_btn, 5);

	return Layer::init();
}

void GameModeLayer::createToggleButtons()
{
	// Konteks untuk Toggle.lua: celah antara tombol mode ke-1 dan ke-2 pada halaman pertama
	float gapX = winSize.width / 2, btnBottom = 130, btnTop = 250;
	if (menuButtons.size() >= 2 && menuButtons[0] && menuButtons[1])
	{
		auto a = menuButtons[0], b = menuButtons[1];
		gapX = ((a->getPositionX() + a->getContentSize().width / 2) + (b->getPositionX() - b->getContentSize().width / 2)) / 2;
		btnBottom = a->getPositionY() - a->getContentSize().height / 2;
		btnTop = a->getPositionY() + a->getContentSize().height / 2;
	}

	// Nilai bawaan (dipakai kalau Toggle.lua tidak ada / error / tidak mengisinya)
	ToggleSpec gear, guard;
	gear.onImg = "Img/Btn/Gears_on.png";
	gear.offImg = "Img/Btn/Gears_off.png";
	gear.hasX = gear.hasY = true;
	gear.x = gapX;
	gear.y = btnBottom - 50;
	guard.onImg = "Img/Btn/Guardian_on.png";
	guard.offImg = "Img/Btn/Guardian_off.png";

	loadToggleConfig(winSize.width, winSize.height, gapX, btnBottom, btnTop, gear, guard);

	// Hanya png. Kalau file tidak ada, tombol itu tidak dibuat (nullptr) dan ada log.
	auto makeItem = [this](const ToggleSpec &spec, bool enabled, SEL_MenuHandler selector,
						   ToggleView &view) -> MenuItemSprite *
	{
		MenuItemSprite *item = createImageToggle(spec, this, selector, view.on, view.off);
		if (!item)
			return nullptr;
		view.item = item;
		refreshToggle(view, enabled);
		if (!spec.visible)
		{
			item->setVisible(false);
			item->setEnabled(false);
		}
		return item;
	};

	auto gearItem = makeItem(gear, s_gearEnabled, menu_selector(GameModeLayer::toggleGear), gearView);
	auto guardItem = makeItem(guard, s_guardEnabled, menu_selector(GameModeLayer::toggleGuardian), guardView);

	// Gear: posisi tengah (x, y) + offset
	float gearX = gear.x + gear.offsetX, gearY = gear.y + gear.offsetY;
	Size gs(0, 0);
	Vec2 ga(0.5f, 0.5f);
	if (gearItem)
	{
		gearItem->setPosition(Vec2(gearX, gearY));
		gs = gearItem->getContentSize();
		ga = gearItem->getAnchorPoint();
	}

	// Guardian: x kosong -> menempel di kanan Gear; y kosong -> sejajar Gear
	if (guardItem)
	{
		const Size ds = guardItem->getContentSize();
		const Vec2 da = guardItem->getAnchorPoint();
		float gx = guard.x, gy = guard.y;
		if (!guard.hasX)
			gx = gearX + gs.width * (1 - ga.x) + guard.gap + ds.width * da.x;
		if (!guard.hasY)
			gy = (gearY + gs.height * (0.5f - ga.y)) - ds.height * (0.5f - da.y);
		guardItem->setPosition(Vec2(gx + guard.offsetX, gy + guard.offsetY));
	}

	Menu *toggle_menu = Menu::create();
	if (gearItem)
		toggle_menu->addChild(gearItem);
	if (guardItem)
		toggle_menu->addChild(guardItem);
	toggle_menu->setAnchorPoint(Vec2(0, 0));
	toggle_menu->setPosition(Vec2(0, 0));
	addChild(toggle_menu, 6);
}

void GameModeLayer::refreshToggle(const ToggleView &view, bool enabled)
{
	if (view.on)
		view.on->setVisible(enabled);
	if (view.off)
		view.off->setVisible(!enabled);
}

void GameModeLayer::toggleGear(Ref *sender)
{
	s_gearEnabled = !s_gearEnabled;
	refreshToggle(gearView, s_gearEnabled);
}

void GameModeLayer::toggleGuardian(Ref *sender)
{
	s_guardEnabled = !s_guardEnabled;
	refreshToggle(guardView, s_guardEnabled);
}

void GameModeLayer::backToMenu(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");

	auto menuScene = Scene::create();
	auto menuLayer = StartMenu::create();
	menuScene->addChild(menuLayer);
	Director::sharedDirector()->replaceScene(TransitionFade::create(1.0f, menuScene));
}

int GameModeLayer::getPageCount() const
{
	const int total = (int)GameMode::__Internal_Max_Length;
	return (total + kModesPerPage - 1) / kModesPerPage;
}

void GameModeLayer::prevPage(Ref *sender)
{
	const int count = getPageCount();
	showPage((currentPage + count - 1) % count); // loop ke halaman terakhir
}

void GameModeLayer::nextPage(Ref *sender)
{
	const int count = getPageCount();
	showPage((currentPage + 1) % count); // loop ke halaman pertama
}

void GameModeLayer::showPage(int page)
{
	const int total = (int)GameMode::__Internal_Max_Length;
	currentPage = page;

	const int first = page * kModesPerPage;
	const int last = std::min(first + kModesPerPage, total); // halaman terakhir bisa kurang dari 3

	// lebar tombol berbeda-beda, jadi spasi dihitung dari lebar sebenarnya
	const float gap = 20.0f;
	float totalWidth = 0;
	for (int i = first; i < last; i++)
		totalWidth += menuButtons[i]->getContentSize().width;
	totalWidth += gap * (last - first - 1);

	const float posY = (winSize.height / 2) + 30;
	float x = (winSize.width - totalWidth) / 2;

	for (int i = 0; i < total; i++)
		menuButtons[i]->setVisible(i >= first && i < last);

	for (int i = first; i < last; i++)
	{
		auto btn = menuButtons[i];
		const float w = btn->getContentSize().width;
		btn->setPosition(Vec2(x + w / 2, posY));
		x += w + gap;
	}

	if (menuLabel)
		menuLabel->setString("");
}

void GameModeLayer::initModeData()
{
	// init mode text data
	auto lang = Application::sharedApplication()->getCurrentLanguage();
	if (lang == LanguageType::kLanguageChinese)
	{
		modes[GameMode::OneVsOne] = {"1 VS 1", ""};
		modes[GameMode::TwoVsTwo] = {"2 VS 2", ""};
		modes[GameMode::Classic] = {"3 VS 3", "经典模式"};
		modes[GameMode::FourVsFour] = {"4 VS 4", ""};
		modes[GameMode::FiveVsFive] = {"5 VS 5", ""};
		modes[GameMode::Chaos] = {"Chaos (10 VS 10)", ""};
		modes[GameMode::Clone] = {"克隆模式 (3 VS 3)", ""};
		modes[GameMode::Mirror] = {"镜像模式 (3 VS 3)", ""};
		modes[GameMode::RandomDeathmatch] = {"随机死亡竞赛 (3 VS 3)", ""};
	}
	else // English
	{
		modes[GameMode::OneVsOne] = {"1 VS 1", ""};
		modes[GameMode::TwoVsTwo] = {"2 VS 2", ""};
		modes[GameMode::Classic] = {"3 VS 3", "Classic Mode"};
		modes[GameMode::FourVsFour] = {"4 VS 4", ""};
		modes[GameMode::FiveVsFive] = {"5 VS 5", ""};
		modes[GameMode::Chaos] = {"Chaos (10 VS 10)", ""};
		modes[GameMode::Clone] = {"Clone (3 VS 3)", ""};
		modes[GameMode::Mirror] = {"Mirror (3 VS 3)", "Same heroes on both teams"};
		modes[GameMode::RandomDeathmatch] = {"Random Deathmatch (3 VS 3)", ""};
	}

	// (Tidak ada mode yang terkunci lagi: slot Deathmatch yang terkunci sudah diganti Mirror.)

	// init mode handlers
	for (size_t i = 0; i < GameMode::__Internal_Max_Length; i++)
	{
		auto &data = modes.at(i);
		if (data.isLocked)
			data.description += " (In developtment)";
		// data.handler = s_ModeHandlers[i];
	}
}

bool GameModeLayer::pushMode(const GameModeData &data)
{
	return true;
}

void GameModeLayer::removeMode(const GameModeData &data)
{
}

void GameModeLayer::selectMode(GameMode mode)
{
	auto data = modes[(size_t)mode];
	string label = data.title;
	if (data.description.size() > 0)
	{
		label += " | ";
		label += data.description;
	}
	menuLabel->setString(label.c_str());

	if (setSelect(mode))
	{
		for (size_t i = 0; i < modes.size(); i++)
			modes.at(i).isLocked = true;
		CCLOG("Selected %s mode", data.title.c_str());

		s_GameMode = mode;
		bool customSelect = false;
		if (Cheats < kMaxCheats && (mode == GameMode::FourVsFour || mode == GameMode::FiveVsFive || mode == GameMode::Chaos))
		{
			customSelect = false;
		}
		else if (mode != GameMode::RandomDeathmatch)
		{
			customSelect = Cheats >= kMaxCheats;
		}

		// Dari tombol Yes di kotak HardCore (StartMenu): aktifkan pilih tim
		if (enableCustomSelect && mode != GameMode::RandomDeathmatch)
		{
			customSelect = true;
		}
		enableCustomSelect = false; // sekali pakai

		// call lua global function StartMenu.enterSelectLayer
		auto pStack = get_luastack;
		auto state = pStack->getLuaState();
		lua_getglobal(state, UiFlowKeys::kEnterSelectLayer);
		pStack->pushInt(mode);
		pStack->pushBoolean(customSelect);
		pStack->executeFunction(2);

		auto handler = getGameModeHandler();
		handler->setOldCheats(Cheats);
		handler->init();
		// Pilihan tombol Gear menimpa nilai bawaan mode (semua mode ikut true/false)
		handler->setEnableGear(s_gearEnabled);
		handler->setEnableGuardian(s_guardEnabled);
	}
}

bool GameModeLayer::setSelect(GameMode mode)
{
	auto &data = modes.at(mode);
	if (!data.isLocked && data.hasSelected)
		return true;

	for (size_t i = 0; i < modes.size(); i++)
		modes.at(i).hasSelected = false;
	data.hasSelected = true;
	return false;
}
