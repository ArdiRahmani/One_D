extern "C"
{
#include "lua.h"
#include "lauxlib.h"
}
#include <functional>
#include "Core/Hero.hpp"
#include "GameLayer.h"
#include "HudLayer.h"
#include "MyUtils/CCShake.h"
#include "UI/ModeMenuLayer.hpp"
#include "UI/ScoreBoardLayer.hpp"

// ---- Status bar (HP / CKR) bergambar file, diatur dari lua/Hook/HudLayer.lua ----
struct StatusSpec
{
	bool enabled = true;
	string file;
	bool horizontal = false;
	bool clip = false; // status_hpbar horizontal: true = dipotong, false = ScaleTo seperti HPBar hero
	bool hasX = false, hasY = false, hasTop = false, hasRight = false;
	float x = 0, y = 0, top = 0, right = 0;
	float offsetX = 0, offsetY = 0;
	bool hasAnchor = false;
	float anchorX = 0, anchorY = 0;
	float scale = 1.0f;
	int z = 0;
	string parent;
	bool visible = true;
	float duration = 0.2f;
	float cd = 15000; // khusus tombol gear (ms)
	// khusus teks TTF (status_heroName)
	string font;
	float size = 0;
	float outline = 1;
};

static bool statusNum(lua_State *L, int t, const char *key, float &out)
{
	lua_getfield(L, t, key);
	bool ok = lua_type(L, -1) == LUA_TNUMBER;
	if (ok)
		out = (float)lua_tonumber(L, -1);
	lua_pop(L, 1);
	return ok;
}

static void readStatusSpec(lua_State *L, int cfg, const char *key, StatusSpec &s)
{
	lua_getfield(L, cfg, key);
	if (lua_type(L, -1) == LUA_TBOOLEAN)
	{
		if (!lua_toboolean(L, -1))
			s.enabled = false;
	}
	else if (lua_istable(L, -1))
	{
		const int t = lua_gettop(L);
		lua_getfield(L, t, "enabled");
		if (lua_type(L, -1) == LUA_TBOOLEAN && !lua_toboolean(L, -1))
			s.enabled = false;
		lua_pop(L, 1);

		lua_getfield(L, t, "file");
		if (lua_type(L, -1) == LUA_TSTRING)
			s.file = lua_tostring(L, -1);
		lua_pop(L, 1);

		lua_getfield(L, t, "horizontal");
		if (lua_type(L, -1) == LUA_TBOOLEAN)
			s.horizontal = lua_toboolean(L, -1) != 0;
		lua_pop(L, 1);

		lua_getfield(L, t, "mode");
		if (lua_type(L, -1) == LUA_TSTRING)
			s.clip = strcmp(lua_tostring(L, -1), "clip") == 0;
		lua_pop(L, 1);

		lua_getfield(L, t, "parent");
		if (lua_type(L, -1) == LUA_TSTRING)
			s.parent = lua_tostring(L, -1);
		lua_pop(L, 1);

		lua_getfield(L, t, "visible");
		if (lua_type(L, -1) == LUA_TBOOLEAN)
			s.visible = lua_toboolean(L, -1) != 0;
		lua_pop(L, 1);

		s.hasX = statusNum(L, t, "x", s.x);
		s.hasY = statusNum(L, t, "y", s.y);
		s.hasTop = statusNum(L, t, "top", s.top);
		s.hasRight = statusNum(L, t, "right", s.right);
		statusNum(L, t, "offsetX", s.offsetX);
		statusNum(L, t, "offsetY", s.offsetY);
		statusNum(L, t, "scale", s.scale);
		statusNum(L, t, "duration", s.duration);
		statusNum(L, t, "cd", s.cd);
		statusNum(L, t, "size", s.size);
		statusNum(L, t, "outline", s.outline);

		lua_getfield(L, t, "font");
		if (lua_type(L, -1) == LUA_TSTRING)
			s.font = lua_tostring(L, -1);
		lua_pop(L, 1);

		float zf = 0;
		if (statusNum(L, t, "z", zf))
			s.z = (int)zf;

		bool ax = statusNum(L, t, "anchorX", s.anchorX);
		bool ay = statusNum(L, t, "anchorY", s.anchorY);
		if (ax || ay)
		{
			// salah satu saja yang diisi: sumbu lain memakai 0.5
			if (!ax)
				s.anchorX = 0.5f;
			if (!ay)
				s.anchorY = 0.5f;
			s.hasAnchor = true;
		}
	}
	lua_pop(L, 1);
}

// Memuat ulang lua/Hook/HudLayer.lua (setiap HUD dibuat, jadi edit Lua langsung berlaku) lalu
// memanggil `reader(L, cfg)` dengan tabel hasil return-nya. Kalau gagal, reader tidak dipanggil
// dan spec tetap memakai nilai bawaan.
static void withHudLua(float width, float height, const std::function<void(lua_State *, int)> &reader)
{
	lua_State *L = get_luastack->getLuaState();
	const int top = lua_gettop(L);

	lua_newtable(L);
	lua_pushnumber(L, width);
	lua_setfield(L, -2, "width");
	lua_pushnumber(L, height);
	lua_setfield(L, -2, "height");
	lua_setglobal(L, "HudContext");

	const char *src = "package.loaded['Hook.HudLayer'] = nil; return require('Hook.HudLayer')";
	if (luaL_loadstring(L, src) != 0 || lua_pcall(L, 0, 1, 0) != 0)
	{
		CCLOG("[HudLayer] gagal memuat lua/Hook/HudLayer.lua, memakai nilai bawaan: %s", lua_tostring(L, -1));
		lua_settop(L, top);
		return;
	}
	if (lua_istable(L, -1))
		reader(L, lua_gettop(L));
	else
		CCLOG("[HudLayer] lua/Hook/HudLayer.lua harus me-return tabel, memakai nilai bawaan");
	lua_settop(L, top);
}

// Spec sudah berisi nilai bawaan; yang ada di Lua menimpanya.
static void loadStatusConfig(float width, float height, StatusSpec &bar, StatusSpec &hp, StatusSpec &mark, StatusSpec &ckr,
							 StatusSpec &lblHp, StatusSpec &lblExp, StatusSpec &lblCoin, StatusSpec &coinIcon)
{
	withHudLua(width, height, [&](lua_State *L, int cfg)
			   {
		readStatusSpec(L, cfg, "status_bar", bar);
		readStatusSpec(L, cfg, "status_hpbar", hp);
		readStatusSpec(L, cfg, "status_hpMark", mark);
		readStatusSpec(L, cfg, "status_ckrbar", ckr);
		readStatusSpec(L, cfg, "status_hpLabel", lblHp);
		readStatusSpec(L, cfg, "status_expLabel", lblExp);
		readStatusSpec(L, cfg, "status_coinLabel", lblCoin);
		readStatusSpec(L, cfg, "status_coinIcon", coinIcon); });
}

// Tombol gear 1-3 (kiri atas, bawah portrait): lua/Hook/HudLayer.lua -> status_gear1 / 2 / 3
static void loadGearConfig(float width, float height, StatusSpec &g1, StatusSpec &g2, StatusSpec &g3, StatusSpec &sign)
{
	withHudLua(width, height, [&](lua_State *L, int cfg)
			   {
		readStatusSpec(L, cfg, "status_gear1", g1);
		readStatusSpec(L, cfg, "status_gear2", g2);
		readStatusSpec(L, cfg, "status_gear3", g3);
		readStatusSpec(L, cfg, "status_gearSign", sign); });
}

// Binding ke HeroData.displayName (lua/ui/HeroData.lua). Kalau gagal, dipakai nama unit apa adanya.
static string heroDisplayName(const string &charName)
{
	lua_State *L = get_luastack->getLuaState();
	const int top = lua_gettop(L);
	string result = charName;

	const char *src = "local name = ...; return require('ui.HeroData').displayName(name)";
	if (luaL_loadstring(L, src) == 0)
	{
		lua_pushstring(L, charName.c_str());
		if (lua_pcall(L, 1, 1, 0) == 0 && lua_type(L, -1) == LUA_TSTRING)
			result = lua_tostring(L, -1);
		else
			CCLOG("[HudLayer] HeroData.displayName gagal untuk %s", charName.c_str());
	}
	lua_settop(L, top);
	return result;
}

static bool statusFileExists(const string &path)
{
	auto fu = CCFileUtils::sharedFileUtils();
	return !path.empty() && fu->isFileExist(fu->fullPathForFilename(path.c_str()));
}

// File dari Lua kalau ada, kalau tidak frame plist bawaan. fromFile = true kalau dari file.
static Sprite *createStatusSprite(const StatusSpec &s, const char *frame, bool &fromFile)
{
	fromFile = false;
	Sprite *sp = nullptr;
	if (!s.file.empty())
	{
		if (statusFileExists(s.file))
			sp = Sprite::create(s.file.c_str());
		if (sp)
			fromFile = true;
		else
			CCLOG("[HudLayer] png tidak ditemukan (%s), memakai frame %s", s.file.c_str(), frame);
	}
	if (!sp)
		sp = Sprite::createWithSpriteFrameName(frame);
	return sp;
}

static Vec2 statusPosition(const StatusSpec &s, float W, float H, Vec2 def)
{
	float px = s.hasX ? s.x : (s.hasRight ? W - s.right : def.x);
	float py = s.hasY ? s.y : (s.hasTop ? H - s.top : def.y);
	return Vec2(px + s.offsetX, py + s.offsetY);
}

// Terapkan spec Lua ke label angka HUD (HP / EXP "Max" / Coin).
// Label yang di-disable tetap dibuat tapi disembunyikan, karena kode lain memanggil setString() padanya.
static void applyLabelSpec(CCLabelBMFont *lbl, const StatusSpec &s, float W, float H, Vec2 def)
{
	lbl->setScale(s.scale);
	lbl->setAnchorPoint(Vec2(s.anchorX, s.anchorY));
	lbl->setPosition(statusPosition(s, W, H, def));
	lbl->setVisible(s.enabled && s.visible);
}

MiniIcon::MiniIcon()
{
}

MiniIcon::~MiniIcon()
{
	CCNotificationCenter::sharedNotificationCenter()->removeObserver(this, "updateMap");
}

bool MiniIcon::init(const char *szImage, bool isNotification)
{
	RETURN_FALSE_IF(!Sprite::init());

	initWithSpriteFrameName(szImage);

	if (isNotification)
	{
		setAnchorPoint(Vec2(0.5f, 0));
		CCNotificationCenter::sharedNotificationCenter()->addObserver(this, callfuncO_selector(MiniIcon::updateMap), "updateMap", nullptr);
	}
	else
	{
		setAnchorPoint(Vec2(0.5f, 0.5f));
	}

	return true;
}

void MiniIcon::updateMap(Ref *sender)
{
	auto poster = (CharacterBase *)sender;

	if (getCharId() == poster->getCharId())
	{
		if (poster->getState() == State::DEAD || poster->_isVisable == false)
		{
			setVisible(false);
		}
		else
		{
			setVisible(true);
			updatePosition(poster->getPosition());
		}
	}
}

void MiniIcon::updateState()
{
	auto frame = getSpriteFrame("tower_icon3.png");
	setDisplayFrame(frame);
}

void MiniIcon::updatePosition(Vec2 location)
{
	int x = floor(location.x / 32);
	int y = floor(location.y / 32) * 5;

	setPosition(Vec2(x, y));
	getGameLayer()->reorderChild(this, 500);
}

MiniIcon *MiniIcon::create(const char *szImage, bool isNotification)
{
	MiniIcon *mi = new MiniIcon();
	if (mi && mi->init(szImage, isNotification))
	{
		mi->autorelease();
		return mi;
	}
	else
	{
		delete mi;
		return nullptr;
	}
}

HudLayer::HudLayer()
{
	status_bar = nullptr;
	status_hpbar = nullptr;
	status_hpMark = nullptr;
	status_expbar = nullptr;
	nAttackButton = nullptr;
	skill1Button = nullptr;
	skill2Button = nullptr;
	skill3Button = nullptr;
	gearMenuSprite = nullptr;
	reportSprite = nullptr;
	heroNameNode = nullptr;
	hpLabel = nullptr;
	expLabel = nullptr;
	coinLabel = nullptr;
	killLabel = nullptr;
	deadLabel = nullptr;
	KonoLabel = nullptr;
	AkaLabel = nullptr;
	gameClock = nullptr;
	pauseNenu = nullptr;
	texUI = nullptr;
	uiBatch = nullptr;
	miniLayer = nullptr;
	_joyStick = nullptr;

	reportSPCSprite = nullptr;

	_isAllButtonLocked = false;

	skill4Button = nullptr;
	skill5Button = nullptr;
	ougisLayer = nullptr;

	gear1Button = nullptr;
	gear2Button = nullptr;
	gear3Button = nullptr;
	gearMenu = nullptr;

	item1Button = nullptr;
	item2Button = nullptr;
	item3Button = nullptr;
	item4Button = nullptr;
	openingSprite = nullptr;

	bcdLabel1 = nullptr;
	bcdLabel2 = nullptr;
}

void HudLayer::onEnter()
{
	if (getGameLayer()->_isExiting)
	{
		return;
	}
	Layer::onEnter();
}

void HudLayer::onExit()
{
	Layer::onExit();
	if (getGameLayer()->_isExiting)
	{
		_reportListArray.clear();
		_towerIconArray.clear();
	}
}

int HudLayer::s_aiDelay = -1;
uint32_t HudLayer::s_hpPreset = 0;
bool HudLayer::s_noCD[9] = {false, false, false, false, false, false, false, false, false};
bool HudLayer::s_trueDmg[6] = {false, false, false, false, false, false};
bool HudLayer::s_godAll = false;
bool HudLayer::s_coinAll = false;
bool HudLayer::s_cdAll = false;
bool HudLayer::s_aiOffEnemy[5] = {false, false, false, false, false};
bool HudLayer::s_aiOffTeam[4] = {false, false, false, false};

bool HudLayer::init()
{
	RETURN_FALSE_IF(!Layer::init());

	// Semua fitur Mode Menu selalu mati di awal game
	s_aiDelay = -1;
	s_hpPreset = 0;
	s_godAll = false;
	s_coinAll = false;
	s_cdAll = false;
	for (auto &b : s_noCD)
		b = false;
	for (auto &b : s_trueDmg)
		b = false;
	for (auto &b : s_aiOffEnemy)
		b = false;
	for (auto &b : s_aiOffTeam)
		b = false;

	texUI = TextureCache::sharedTextureCache()->addImage("UI.png");
	// TODO: Remove batch node when upgrading to cocos2d-x V4
	uiBatch = SpriteBatchNode::createWithTexture(texUI);
	addChild(uiBatch);

	return true;
}

void HudLayer::JoyStickRelease()
{
	_joyHeld = false;
	onPlayerInput();
	if (_autoAIOn && s_aiDelay == 0)
		return;
	getGameLayer()->JoyStickRelease();
}

void HudLayer::JoyStickUpdate(Vec2 direction)
{
	_joyHeld = true;
	onPlayerInput();
	if (_autoAIOn && s_aiDelay == 0)
		return; // AI Mode 0s: pemain langsung digantikan AI, input diabaikan
	getGameLayer()->JoyStickUpdate(direction);
}

void HudLayer::initGearButton(const string &charName)
{
	// Avatar dimuat dari file Img/Avator/<Hero>_avator.png (bind > unit sendiri), fallback frame plist
	gearMenuSprite = MenuItemSprite::create(createIconFileSprite(IconRegistry::Avator, charName), nullptr, nullptr, this, menu_selector(HudLayer::gearButtonClick));
	if (gearMenuSprite == nullptr)
	{
		CCLOGERROR("Not found %s avator sprite", charName.c_str());
		return;
	}
	applyIconAnchor(gearMenuSprite->getNormalImage(), IconRegistry::Avator, charName);

	if (gearMenu)
		gearMenu->removeFromParent();
	gearMenuSprite->setAnchorPoint(Vec2(0, 0));
	gearMenu = Menu::create(gearMenuSprite, nullptr);
	gearMenu->setPosition(Vec2(0, winSize.height - gearMenuSprite->getContentSize().height));
	gearMenu->setTouchPriority(10);
	addChild(gearMenu, 100);
}

void HudLayer::playGameOpeningAnimation()
{
	Vector<SpriteFrame *> spriteFrames;
	int i = 1;
	while (i < kComCount)
	{
		auto frame = getSpriteFrame("gameStart_00{}.png", i);
		spriteFrames.pushBack(frame);
		i += 1;
	}

	auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
	auto tempAction = Animate::create(tempAnimation);

	openingSprite = Sprite::createWithSpriteFrameName("gameStart_001.png");
	openingSprite->setPosition(Vec2(winSize.width / 2 + 32, winSize.height / 2));
	addChild(openingSprite, 5000);
	openingSprite->runAction(tempAction);
}

void HudLayer::initHeroInterface()
{
	auto winWidth = winSize.width;
	auto winHeight = winSize.height;
	float mScaleX = 1.0f;
	float mScaleY = 1.0f;

#if DEBUG || CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID || CC_TARGET_PLATFORM == CC_PLATFORM_IOS
	mScaleX = winWidth / 570;
	mScaleY = winHeight / 320;
	// init the joyStick
	_joyStick = JoyStick::create();
	// set relative position in large screen and small screen
	_joyStick->setPosition(Vec2(mScaleX * 28, mScaleY * 16));
	_joyStick->setDelegate(this);
	uiBatch->addChild(_joyStick);
#endif

	// produce status bar (diatur dari lua/Hook/HudLayer.lua; yang tidak diatur memakai bawaan lama)
	StatusSpec specBar, specHp, specMark, specCkr;
	specBar.parent = "batch";
	specBar.z = 0;
	specHp.parent = "layer";
	specHp.z = 40;
	specMark.parent = "layer";
	specMark.z = 45;
	specCkr.parent = "layer";
	specCkr.z = 50;
	// label angka (bawaan = nilai lama yang dulu hard-coded)
	StatusSpec lblHp, lblExp, lblCoin, lblCoinIcon;
	lblCoinIcon.file = "Img/coin.png";
	lblCoinIcon.z = 5000;
	lblHp.scale = 0.35f;
	lblHp.anchorX = 0, lblHp.anchorY = 0, lblHp.hasAnchor = true;
	lblHp.z = 5000;
	lblExp.scale = 0.35f;
	lblExp.anchorX = 0.5f, lblExp.anchorY = 0, lblExp.hasAnchor = true;
	lblExp.z = 5000;
	lblCoin.scale = 1.0f;
	lblCoin.anchorX = 0, lblCoin.anchorY = 0, lblCoin.hasAnchor = true;
	lblCoin.z = 5000;
	loadStatusConfig(winWidth, winHeight, specBar, specHp, specMark, specCkr, lblHp, lblExp, lblCoin, lblCoinIcon);

	_hpHorizontal = false;
	_expHorizontal = false;
	_hpScale = 1.0f;
	_statusAnimTime = 0.2f;

	// -- status_bar (latar)
	if (specBar.enabled)
	{
		bool fromFile = false;
		status_bar = createStatusSprite(specBar, "status_bar_bg.png", fromFile);
		const Size bs = status_bar->getContentSize();
		status_bar->setAnchorPoint(specBar.hasAnchor ? Vec2(specBar.anchorX, specBar.anchorY) : Vec2(0, 0));
		status_bar->setPosition(statusPosition(specBar, winWidth, winHeight, Vec2(0, winHeight - bs.height * specBar.scale)));
		status_bar->setScale(specBar.scale);
		status_bar->setVisible(specBar.visible);
		if (!fromFile && specBar.parent != "layer")
			uiBatch->addChild(status_bar, specBar.z);
		else
			addChild(status_bar, specBar.z);
	}

	// -- status_hpbar
	if (specHp.enabled)
	{
		bool fromFile = false;
		status_hpbar = createStatusSprite(specHp, "status_hpbar.png", fromFile);
		_hpHorizontal = specHp.horizontal && fromFile;
		_hpScale = specHp.scale;
		_statusAnimTime = specHp.duration;
		const Vec2 defAnchor = _hpHorizontal ? Vec2(0, 0.5f) : Vec2(0.5f, 0.5f);
		status_hpbar->setAnchorPoint(specHp.hasAnchor ? Vec2(specHp.anchorX, specHp.anchorY) : defAnchor);
		status_hpbar->setPosition(statusPosition(specHp, winWidth, winHeight, Vec2(53, winHeight - 54)));
		status_hpbar->setScale(specHp.scale);
		status_hpbar->setVisible(specHp.visible);
		if (_hpHorizontal && specHp.clip)
			_hpClip = true;
		else
			_hpClip = false;
		if (_hpClip)
			_hpFullRect = status_hpbar->getTextureRect();
		if (!fromFile && specHp.parent == "batch")
			uiBatch->addChild(status_hpbar, specHp.z);
		else
			addChild(status_hpbar, specHp.z);
	}

	// -- status_hpMark
	if (specMark.enabled)
	{
		bool fromFile = false;
		status_hpMark = createStatusSprite(specMark, "status_hpMark.png", fromFile);
		status_hpMark->setAnchorPoint(specMark.hasAnchor ? Vec2(specMark.anchorX, specMark.anchorY) : Vec2(0, 0));
		status_hpMark->setPosition(statusPosition(specMark, winWidth, winHeight, Vec2(54, winHeight - 105)));
		status_hpMark->setScale(specMark.scale);
		status_hpMark->setVisible(specMark.visible);
		if (!fromFile && specMark.parent == "batch")
			uiBatch->addChild(status_hpMark, specMark.z);
		else
			addChild(status_hpMark, specMark.z);
	}

	// -- status_ckrbar
	if (specCkr.enabled)
	{
		bool fromFile = false;
		Sprite *tmpSprite = createStatusSprite(specCkr, "status_ckrbar.png", fromFile);
		_expHorizontal = specCkr.horizontal && fromFile;
		_expAnimTime = specCkr.duration;
		status_expbar = ProgressTimer::create(tmpSprite);
		if (_expHorizontal)
		{
			// bar mendatar: pangkal di KIRI, naik ke kanan, turun ke kiri
			status_expbar->setType(kCCProgressTimerTypeBar);
			status_expbar->setMidpoint(Vec2(0, 0.5f));
			status_expbar->setBarChangeRate(Vec2(1, 0));
			status_expbar->setReverseDirection(false);
		}
		else
		{
			status_expbar->setType(kCCProgressTimerTypeRadial);
			status_expbar->setReverseDirection(true);
		}
		status_expbar->setPercentage(0);
		const Vec2 defAnchor = _expHorizontal ? Vec2(0, 0.5f) : Vec2(0.5f, 0.5f);
		status_expbar->setAnchorPoint(specCkr.hasAnchor ? Vec2(specCkr.anchorX, specCkr.anchorY) : defAnchor);
		status_expbar->setPosition(statusPosition(specCkr, winWidth, winHeight, Vec2(54, winHeight - 54)));
		status_expbar->setScale(specCkr.scale);
		status_expbar->setVisible(specCkr.visible);
		addChild(status_expbar, specCkr.z);
	}
	MenuItem *menu_button = MenuItemSprite::create(Sprite::createWithSpriteFrameName("minimap_bg.png"), nullptr, nullptr, this, menu_selector(HudLayer::pauseButtonClick));
	menu_button->setAnchorPoint(Vec2(1, 1));
	pauseNenu = Menu::create(menu_button, nullptr);
	pauseNenu->setPosition(Vec2(winWidth, winHeight));
	addChild(pauseNenu);

	Sprite *killIcon = Sprite::createWithSpriteFrameName("kill_icon.png");
	killIcon->setAnchorPoint(Vec2(0, 1));
	killIcon->setPosition(Vec2(winWidth - 114, winHeight - 46));
	addChild(killIcon, 5000);

	killLabel = CCLabelBMFont::create("0", Fonts::Default);
	killLabel->setScale(0.26f);
	killLabel->setAnchorPoint(Vec2(0, 1));
	killLabel->setPosition(Vec2(killIcon->getPositionX() + killIcon->getContentSize().width / 2 + 5, winHeight - 56));
	addChild(killLabel, 5001);

	Sprite *deadIcon = Sprite::createWithSpriteFrameName("dead_icon.png");
	deadIcon->setAnchorPoint(Vec2(0, 1));
	deadIcon->setPosition(Vec2(winWidth - 114 + 26, winHeight - 47));
	addChild(deadIcon, 5000);

	deadLabel = CCLabelBMFont::create("0", Fonts::Default);
	deadLabel->setScale(0.26f);
	deadLabel->setAnchorPoint(Vec2(0, 1));
	deadLabel->setPosition(Vec2(deadIcon->getPositionX() + deadIcon->getContentSize().width / 2 + 5, winHeight - 56));
	addChild(deadLabel, 5001);

	KonoLabel = CCLabelBMFont::create("0", Fonts::Blue);
	KonoLabel->setScale(0.35f);

	AkaLabel = CCLabelBMFont::create("0", Fonts::Red);
	AkaLabel->setScale(0.35f);

	if (getGameLayer()->playerGroup == Group::Konoha)
	{
		KonoLabel->setAnchorPoint(Vec2(1, 1));
		AkaLabel->setAnchorPoint(Vec2(0, 1));
		KonoLabel->setPosition(Vec2(winWidth - 42, winHeight - 46));
		AkaLabel->setPosition(Vec2(winWidth - 32, winHeight - 46));
	}
	else
	{
		AkaLabel->setAnchorPoint(Vec2(1, 1));
		KonoLabel->setAnchorPoint(Vec2(0, 1));
		AkaLabel->setPosition(Vec2(winWidth - 42, winHeight - 46));
		KonoLabel->setPosition(Vec2(winWidth - 32, winHeight - 46));
	}

	addChild(KonoLabel, 5000);
	addChild(AkaLabel, 5000);
	auto hengLabel = CCLabelBMFont::create(":", Fonts::Default);
	hengLabel->setScale(0.5f);
	hengLabel->setAnchorPoint(Vec2(0.5f, 1));
	hengLabel->setPosition(Vec2(winWidth - 37, KonoLabel->getPositionY() + 2));
	addChild(hengLabel, 5000);

	// Tap angka total kill "Konoha : Akatsuki" -> papan skor (list Konoha & Akatsuki beserta isinya).
	{
		// Angka bisa memanjang saat skor bertambah (Konoha ke kiri, Akatsuki ke kanan), jadi area dilebarkan.
		const CCRect a = KonoLabel->boundingBox(), b = AkaLabel->boundingBox(), c = hengLabel->boundingBox();
		const float minX = std::min(a.getMinX(), std::min(b.getMinX(), c.getMinX())) - 30.0f;
		const float maxX = std::max(a.getMaxX(), std::max(b.getMaxX(), c.getMaxX())) + 30.0f;
		const float minY = std::min(a.getMinY(), std::min(b.getMinY(), c.getMinY())) - 8.0f;
		const float maxY = std::max(a.getMaxY(), std::max(b.getMaxY(), c.getMaxY())) + 8.0f;
		const CCRect r(minX, minY, maxX - minX, maxY - minY);
		if (auto tap = ScoreTapArea::create(r, [this]() { onScoreBoardClick(); }))
			addChild(tap, 5000);
	}

	// Tombol Mode Menu (Img/ModeMenu.png / Img/ModMenu.png) di bawah skor total kill Konoha : Akatsuki, bisa digeser.
	// Kalau gambarnya tidak ditemukan, dipakai tombol teks "MODE" supaya menu tetap bisa dibuka.
	{
		static const char *kBtnPaths[] = {"Img/ModeMenu.png", "Img/ModMenu.png", "ModeMenu.png", "ModMenu.png"};
		Node *modeNode = nullptr;
		float modeScale = 0.10f; // 512x512 -> ~77 unit, sebesar joystick
		if (auto path = modeMenuFindFile(kBtnPaths, 4))
{
    modeNode = Sprite::create(path);
    if (modeNode)
        modeNode->runAction(RepeatForever::create(RotateBy::create(2.0f, -360.0f)));
}
		if (!modeNode)
		{
			CCLOGERROR("Img/ModeMenu.png not found, using text button");
			auto label = CCLabelTTF::create("MODE", "Fonts/njNaruto.ttf", 15);
			label->setColor(ccc3(255, 160, 50));
			modeNode = label;
			modeScale = 1.0f;
		}
		// Tombol bisa digeser ke mana saja (tahan lalu geser); tap singkat membuka Mode Menu.
		auto modeBtn = ModeMenuDragButton::create(modeNode, modeScale, [this]() { onModeMenuClick(nullptr); });
		// Posisi awal: tengah baris kill, di bawah baris itu (kalau belum pernah digeser).
		// Baris kill: x = winWidth-114 .. winWidth-32, y = winHeight-46 .. kira-kira winHeight-66.
		modeBtn->restoreOr(Vec2(winWidth - 73, winHeight - 100 - modeBtn->getContentSize().height * modeScale / 2));
		addChild(modeBtn, 5000);
	}
	schedule(schedule_selector(HudLayer::updateAutoAI), 0.1f);

	auto currentPlayer = getGameLayer()->currentPlayer;
	auto currCharName = currentPlayer->getName();
	initGearButton(currCharName);

	// -- status_heroName: Klan + nama hero di atas status_hpbar
	StatusSpec specName;
	specName.font = _heroNameFont;
	specName.size = _heroNameSize;
	specName.scale = 0.5f;
	specName.z = 5000;
	specName.anchorX = 0, specName.anchorY = 0, specName.hasAnchor = true;
	withHudLua(winWidth, winHeight, [&](lua_State *L, int cfg)
			   { readStatusSpec(L, cfg, "status_heroName", specName); });
	if (specName.enabled)
	{
		_heroNameFont = specName.font;
		_heroNameSize = specName.size;
		_heroNameOutline = specName.outline;
		_heroNameShown.clear();
		heroNameNode = Node::create();
		heroNameNode->setAnchorPoint(Vec2(specName.anchorX, specName.anchorY));
		heroNameNode->ignoreAnchorPointForPosition(false);
		heroNameNode->setPosition(statusPosition(specName, winWidth, winHeight, Vec2(100, winHeight - 35)));
		heroNameNode->setScale(specName.scale);
		heroNameNode->setVisible(specName.visible);
		addChild(heroNameNode, specName.z);
		updateHeroName(0);
		// dicek berkala supaya ikut berubah saat transformasi / pindah kendali
		schedule(schedule_selector(HudLayer::updateHeroName), 0.1f);
	}

	hpLabel = CCLabelBMFont::create(currentPlayer->getHP_Value().asString().c_str(), Fonts::Default);
	applyLabelSpec(hpLabel, lblHp, winWidth, winHeight, Vec2(0, winHeight - 54));

	addChild(hpLabel, lblHp.z);

	int exp = currentPlayer->getEXP() - ((currentPlayer->getLV() - 1) * 500) / 500;
	expLabel = CCLabelBMFont::create(format("{}%", exp).c_str(), Fonts::Default);
	applyLabelSpec(expLabel, lblExp, winWidth, winHeight, Vec2(94, winHeight - 54));

	addChild(expLabel, lblExp.z);

	gameClock = CCLabelBMFont::create("00:00", Fonts::Default);
	gameClock->setAnchorPoint(Vec2(0.5f, 0));
	gameClock->setScale(0.4f);
	gameClock->setPosition(Vec2(mScaleX * 25, 0));
	addChild(gameClock, 5000);

	coinLabel = CCLabelBMFont::create(currentPlayer->getCoin_Value().asString().c_str(), Fonts::Arial);
	applyLabelSpec(coinLabel, lblCoin, winWidth, winHeight, Vec2(121, winHeight - 61));

	addChild(coinLabel, lblCoin.z);

	// -- status_coinIcon: ikon koin di sebelah KIRI coinLabel (default: menempel di tepi kiri label, sejajar tengah)
	if (lblCoinIcon.enabled && statusFileExists(lblCoinIcon.file))
	{
		if (auto coinIcon = Sprite::create(lblCoinIcon.file.c_str()))
		{
			const CCRect bb = coinLabel->boundingBox();
			coinIcon->setAnchorPoint(lblCoinIcon.hasAnchor ? Vec2(lblCoinIcon.anchorX, lblCoinIcon.anchorY) : Vec2(1, 0.5f));
			coinIcon->setPosition(statusPosition(lblCoinIcon, winWidth, winHeight, Vec2(bb.getMinX() - 4, bb.getMidY())));
			coinIcon->setScale(lblCoinIcon.scale);
			coinIcon->setVisible(lblCoin.enabled && lblCoin.visible && lblCoinIcon.visible);
			addChild(coinIcon, lblCoinIcon.z);
		}
	}
	else if (lblCoinIcon.enabled)
		CCLOG("[HudLayer] status_coinIcon: png tidak ditemukan (%s)", lblCoinIcon.file.c_str());

	// init NATTACK Button
	nAttackButton = ActionButton::create("n_attack.png");
	nAttackButton->setDelegate(this);
	nAttackButton->setABType(NAttack);
	uiBatch->addChild(nAttackButton);

	// init SKIll Button

	skill1Button = createSkillButton(currCharName, 1);
	skill1Button->setDelegate(this);
	skill1Button->setABType(SKILL1);
	addActionButton(skill1Button);

	skill2Button = createSkillButton(currCharName, 2);
	skill2Button->setDelegate(this);
	skill2Button->setABType(SKILL2);
	addActionButton(skill2Button);

	skill3Button = createSkillButton(currCharName, 3);
	skill3Button->setDelegate(this);
	skill3Button->setABType(SKILL3);
	addActionButton(skill3Button);

	skill4Button = createSkillButton(currCharName, 4);
	skill4Button->setDelegate(this);
	skill4Button->setABType(OUGIS1);
	addActionButton(skill4Button);

	skill5Button = createSkillButton(currCharName, 5);
	skill5Button->setDelegate(this);
	skill5Button->setABType(OUGIS2);
	addActionButton(skill5Button);

	// init Item
	item1Button = ActionButton::create("item1.png");
	if (getGameLayer()->_isHardCoreGame)
	{
		item1Button->setCD(5000);
	}
	else
	{
		item1Button->setCD(3000);
	}

	item1Button->setDelegate(this);
	item1Button->setABType(Item1);
	item1Button->_cost = "50";
	uiBatch->addChild(item1Button);

	// init Item
	item2Button = ActionButton::create("item2.png");
	item2Button->setCD(15000);
	item2Button->setDelegate(this);
	item2Button->setABType(GearItem);
	item2Button->_gearType = GearType::None;
	item2Button->_isLock = true;
	uiBatch->addChild(item2Button);
	item2Button->setVisible(false);

	item3Button = ActionButton::create("item3.png");
	item3Button->setCD(15000);
	item3Button->setDelegate(this);
	item3Button->setABType(GearItem);
	item3Button->_gearType = GearType::None;
	item3Button->_isLock = true;
	uiBatch->addChild(item3Button);
	item3Button->setVisible(false);

	item4Button = ActionButton::create("item4.png");
	item4Button->setCD(15000);
	item4Button->setDelegate(this);
	item4Button->setABType(GearItem);
	item4Button->_gearType = GearType::None;
	item4Button->_isLock = true;
	uiBatch->addChild(item4Button);
	item4Button->setVisible(false);

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID) || (CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
	nAttackButton->setPosition(Vec2(winWidth - 60, 8));
	skill1Button->setPosition(Vec2(winWidth - skill1Button->getContentSize().width - 64, 2));
	skill2Button->setPosition(Vec2(winWidth - 95, 50));
	skill3Button->setPosition(Vec2(winWidth - 44, 8 + nAttackButton->getContentSize().height + 8));
	skill4Button->setPosition(Vec2(skill1Button->getPositionX() - skill4Button->getContentSize().width - 8, 2));
	skill5Button->setPosition(Vec2(skill4Button->getPositionX() - skill5Button->getContentSize().width - 8, 2));

	item1Button->setPosition(Vec2(8, skill3Button->getPositionY() + skill3Button->getContentSize().height));
	item2Button->setPosition(Vec2(winWidth - 44, skill3Button->getPositionY() + skill3Button->getContentSize().height + 8));
	if (skill5Button)
		item3Button->setPosition(Vec2(skill5Button->getPositionX() - skill5Button->getContentSize().width - 8, 2));
	else if (skill4Button)
		item3Button->setPosition(Vec2(skill4Button->getPositionX() - skill4Button->getContentSize().width - 8, 2));
	else
		item3Button->setPosition(Vec2(skill1Button->getPositionX() - skill1Button->getContentSize().width - 8, 2));
	item4Button->setPosition(Vec2(skill2Button->getPositionX() - skill2Button->getContentSize().width - 8, skill2Button->getPositionY()));
#else
	float width = skill1Button->getContentSize().width;

	nAttackButton->setPosition(Vec2(winWidth + 100, -100));

	skill1Button->setPosition(Vec2(winWidth / 2 - (width + 8) * 2, 2));
	skill1Button->setScale(DESKTOP_UI_SCALE);
	skill2Button->setPosition(Vec2(winWidth / 2 - width - 8, 2));
	skill2Button->setScale(DESKTOP_UI_SCALE);
	skill3Button->setPosition(Vec2(winWidth / 2, 2));
	skill3Button->setScale(DESKTOP_UI_SCALE);
	skill4Button->setPosition(Vec2(winWidth / 2 + width + 8, 2));
	skill4Button->setScale(DESKTOP_UI_SCALE);
	skill5Button->setPosition(Vec2(winWidth / 2 + (width + 8) * 2, 2));
	skill5Button->setScale(DESKTOP_UI_SCALE);

	item1Button->setScale(DESKTOP_UI_SCALE);
	item2Button->setScale(DESKTOP_UI_SCALE);
	item3Button->setScale(DESKTOP_UI_SCALE);
	item4Button->setScale(DESKTOP_UI_SCALE);

	// Ramen	Item
	item1Button->setPosition(Vec2(8, 8 + nAttackButton->getContentSize().height + skill1Button->getContentSize().height));
	// First 	Item (Speed Up & Stealth)
	item3Button->setPosition(Vec2(winWidth - skill1Button->getContentSize().width - 64, 2));
	// Second 	Item (変わり身の術)
	item4Button->setPosition(Vec2(winWidth - 95, 50));
	// Third 	Item (Trap)
	item2Button->setPosition(Vec2(winWidth - 44, 8 + nAttackButton->getContentSize().height + 8));
#endif

	// Set mask
	skill1Button->setMarkSprite("skill_freeze.png");
	skill2Button->setMarkSprite("skill_freeze.png");
	skill3Button->setMarkSprite("skill_freeze.png");
	skill4Button->setOugisMark();
	skill5Button->setOugisMark();

	item1Button->setMarkSprite("skill_freeze.png");
	item2Button->setMarkSprite("skill_freeze.png");
	item3Button->setMarkSprite("skill_freeze.png");
	item4Button->setMarkSprite("skill_freeze.png");

	// Kunci skill 4 / 5 per hero (lua/Hook/SkillLock.lua): tombol + ougis mark disembunyikan
	applySkillLock(currCharName);

	// init gear
	updateGears();
	miniLayer = Layer::create();
	miniLayer->setAnchorPoint(Vec2(0, 0));
	miniLayer->setPosition(Vec2(winWidth - 112, winHeight - 38));

	for (auto tower : getGameLayer()->_TowerArray)
	{
		const char *path = "";
		MiniIcon *mi;
		if (tower->getGroup() == currentPlayer->getGroup())
			path = "tower_icon1.png";
		else
			path = "tower_icon2.png";
		mi = MiniIcon::create(path, false);
		mi->_delegate = miniLayer;
		miniLayer->addChild(mi);
		mi->updatePosition(tower->getSpawnPoint());
		mi->setCharId(tower->getCharId());

		_towerIconArray.push_back(mi);
	}

	for (auto player : getGameLayer()->_CharacterArray)
	{
		if (player->isPlayerOrCom())
		{
			MiniIcon *mi;
			const char *path = "";
			if (player->isPlayer())
			{
				path = "player_icon.png";
			}
			else if (player->isCom())
			{
				if (player->isGuardian())
				{
					path = "guardian_icon.png";
				}
				else
				{
					if (player->getGroup() == currentPlayer->getGroup())
					{
						path = "com_icon.png";
					}
					else
					{
						path = "enemy_icon.png";
					}
				}
			}

			mi = MiniIcon::create(path, true);
			mi->_delegate = miniLayer;
			miniLayer->addChild(mi);
			mi->updatePosition(player->getSpawnPoint());
			mi->setCharId(player->getCharId());
		}
	}

	addChild(miniLayer, 500);
	// Call after all addChild functions
	// thats can make ActionButton::setLock -> setMask work
	updateSpecialSkillButtons();

	_isInitPlayerHud = true;
}

// Isi heroNameNode = teks putih + garis hitam (8 arah); dibuat ulang hanya kalau hero berganti.
void HudLayer::updateHeroName(float dt)
{
	auto player = getGameLayer()->currentPlayer;
	if (!heroNameNode || !player || player->getName() == _heroNameShown)
		return;

	_heroNameShown = player->getName();
	heroNameNode->removeAllChildren();

	const string text = heroDisplayName(_heroNameShown);
	auto label = CCLabelTTF::create(text.c_str(), _heroNameFont.c_str(), _heroNameSize);
	const CCSize size = label->getContentSize();
	heroNameNode->setContentSize(size);
	const Vec2 center(size.width / 2, size.height / 2);

	// tebal garis dalam satuan layar, jadi dibagi skala node
	const float d = heroNameNode->getScale() > 0 ? _heroNameOutline / heroNameNode->getScale() : 0;
	if (d > 0)
	{
		static const int kDir[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
		for (const auto &o : kDir)
		{
			auto stroke = CCLabelTTF::create(text.c_str(), _heroNameFont.c_str(), _heroNameSize);
			stroke->setColor(ccc3(0, 0, 0));
			stroke->setPosition(center + Vec2(o[0] * d, o[1] * d));
			heroNameNode->addChild(stroke);
		}
	}

	label->setPosition(center);
	heroNameNode->addChild(label);
}

void HudLayer::addMapIcon()
{
	for (auto player : getGameLayer()->_CharacterArray)
	{
		if (player->isGuardian())
		{
			MiniIcon *mi;
			const char *path = "guardian_icon.png";
			mi = MiniIcon::create(path, true);
			mi->_delegate = miniLayer;
			miniLayer->addChild(mi);
			mi->updatePosition(player->getSpawnPoint());
			mi->setCharId(player->getCharId());
		}
	}
}

// dipanggil setelah gear dijual: kosongkan tombol HUD lalu isi ulang
void HudLayer::removeGear(GearType type)
{
	if (!gear1Button || !gear2Button || !gear3Button)
		return;

	gear1Button->clearGearType();
	gear2Button->clearGearType();
	gear3Button->clearGearType();

	ActionButton *item = nullptr;
	if (type == GearType::Gear06)
		item = getItem2Button();
	else if (type == GearType::Gear00)
		item = getItem3Button();
	else if (type == GearType::Gear03)
		item = getItem4Button();

	if (item)
	{
		item->reset();
		item->_gearType = GearType::None;
		item->_isLock = true;
		item->setVisible(false);
	}

	updateGears();
}

void HudLayer::updateGears()
{
	if (!gear1Button && !gear2Button && !gear3Button)
	{
		// posisi / skala / urutan / CD diatur dari lua/Hook/HudLayer.lua (status_gear1..3);
		// bawaan = nilai lama yang dulu hard-coded.
		StatusSpec g1, g2, g3;
		for (StatusSpec *g : {&g1, &g2, &g3})
		{
			g->scale = 0.80f;
			g->z = 200;
			g->cd = 15000;
		}
		StatusSpec gs; // ikon + (gearsign.png) di tengah tombol: offsetX/offsetY/scale/visible
		loadGearConfig(winSize.width, winSize.height, g1, g2, g3, gs);

		// posisi bawaan dipakai untuk x / y yang tidak diisi di Lua
		auto makeGear = [this, &gs](ActionButton *&btn, const StatusSpec &sp, float defX)
		{
			btn = ActionButton::create("gearbg.png");
			btn->setPosition(statusPosition(sp, winSize.width, winSize.height, Vec2(defX, winSize.height - 110)));
			btn->setDelegate(this);
			btn->setCD((int)sp.cd);
			btn->setABType(GearBtn);
			btn->setMarkSprite("gear_freeze.png");
			btn->_gearType = GearType::None;
			btn->setScale(sp.scale);
			// dibuat tetap ada (kode lain memakainya), hanya disembunyikan kalau enabled/visible = false
			btn->setVisible(sp.enabled && sp.visible);
			addChild(btn, sp.z);
			btn->adjustGearSign(gs.offsetX, gs.offsetY, gs.scale, gs.enabled && gs.visible);
		};
		makeGear(gear1Button, g1, 0);
		makeGear(gear2Button, g2, 35);
		makeGear(gear3Button, g3, 70);

		return;
	}

	int i = 0;
	for (auto gear : getGameLayer()->currentPlayer->getGearArray())
	{
		if (gear != gear1Button->_gearType && i == 0)
		{
			gear1Button->setGearType(gear);
		}
		else if (gear != gear2Button->_gearType && i == 1)
		{
			gear2Button->setGearType(gear);
		}
		else if (gear != gear3Button->_gearType && i == 2)
		{
			gear3Button->setGearType(gear);
		}

		if (gear == GearType::Gear06 && getItem2Button()->_gearType == GearType::None)
		{
			getItem2Button()->_gearType = gear;
			getItem2Button()->setVisible(true);
			getItem2Button()->_isLock = false;
		}
		else if (gear == GearType::Gear00 && getItem3Button()->_gearType == GearType::None)
		{
			getItem3Button()->_gearType = gear;
			getItem3Button()->_isLock = false;
			getItem3Button()->setVisible(true);
		}
		else if (gear == GearType::Gear03 && getItem4Button()->_gearType == GearType::None)
		{
			getItem4Button()->setVisible(true);
			getItem4Button()->_gearType = gear;
			getItem4Button()->_isLock = false;
		}

		i++;
	}
}

void HudLayer::setHPLose(float percent)
{
	if (status_hpbar)
	{
		if (_hpHorizontal)
		{
			// horizontal: naik ke kanan, turun ke kiri (pangkal di kiri)
			percent = std::max(0.0f, std::min(1.0f, percent));
			status_hpbar->stopAllActions();
			if (_hpClip)
			{
				// gambar dipotong dari kanan, tidak menyempit
				Rect r = _hpFullRect;
				r.size.width = _hpFullRect.size.width * percent;
				status_hpbar->setTextureRect(r);
			}
			else
			{
				// sama seperti HPBar hero: ScaleTo di sumbu X
				status_hpbar->runAction(ScaleTo::create(_statusAnimTime, _hpScale * percent, _hpScale));
			}
		}
		else
		{
			RotateTo *ra = RotateTo::create(0.2f, -((1 - percent) * 180), -((1 - percent) * 180));
			status_hpbar->runAction(ra);
		}
	}

	uint32_t hp = getGameLayer()->currentPlayer->getHP();
	hpLabel->setString(to_cstr(hp));
}

void HudLayer::resetStatusBar()
{
	if (!status_hpbar)
		return;
	if (_hpHorizontal)
	{
		status_hpbar->stopAllActions();
		if (_hpClip)
			status_hpbar->setTextureRect(_hpFullRect);
		else
			status_hpbar->setScale(_hpScale);
	}
	else
	{
		status_hpbar->setRotation(0);
	}
}

void HudLayer::setCKRLose(bool isCRK2)
{
	if (!isCRK2)
	{
		if (skill4Button)
		{
			if (skill4Button->lockLabel1)
			{
				skill4Button->ougismarkSprite->setVisible(false);
				skill4Button->_isMarkVisable = false;
				auto su = ScaleBy::create(0.2f, 1.1f);
				auto call = CallFunc::create(std::bind(&ActionButton::setProgressMark, skill4Button));
				auto seq = newSequence(su, su->reverse(), call);
				skill4Button->runAction(seq);
			}
			else
			{
				skill4Button->updateProgressMark();
			}
		}
	}
	else
	{
		if (skill5Button)
		{
			if (skill5Button->lockLabel1)
			{
				skill5Button->ougismarkSprite->setVisible(false);
				skill5Button->_isMarkVisable = false;
				auto su = ScaleBy::create(0.2f, 1.1f);
				auto call = CallFunc::create(std::bind(&ActionButton::setProgressMark, skill5Button));
				auto seq = newSequence(su, su->reverse(), call);
				skill5Button->runAction(seq);
			}
			else
			{
				skill5Button->updateProgressMark();
			}
		}
	}
}

void HudLayer::setEXPLose()
{
	int exp = getGameLayer()->currentPlayer->getEXP();
	int lvExp = (getGameLayer()->currentPlayer->getLV() - 1) * 500;
	float Percent = (exp - lvExp) / 500.0f * 100;
	if (Percent > 100)
		Percent = 100;

	if (status_expbar)
	{
		float target;
		if (_expHorizontal)
			target = (exp >= 2500) ? 100.0f : Percent; // mendatar: 0..100, kiri -> kanan
		else
			target = (exp >= 2500) ? 100.0f : (1 + Percent / 100) * 50;

		if (_expHorizontal)
		{
			status_expbar->stopAllActions();
			status_expbar->runAction(ProgressTo::create(_expAnimTime, target));
		}
		else
		{
			status_expbar->setPercentage(target);
		}
	}

	if (expLabel)
	{
		if (exp >= 2500)
			expLabel->setString("Max");
		else
			expLabel->setString(format("{}%", (int)Percent).c_str());
	}
}

void HudLayer::setTowerState(int charId)
{
	for (auto mi : _towerIconArray)
	{
		if (mi->getCharId() == charId)
		{
			mi->updateState();
		}
	}
}

void HudLayer::setCoin(const char *value)
{
	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl) + to_int(value);
	coinLabel->setString(to_cstr(tempCoin));
}

bool HudLayer::offCoin(const char *value)
{
	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl);
	if (tempCoin - to_int(value) >= 0)
	{
		tempCoin -= to_int(value);
		coinLabel->setString(to_cstr(tempCoin));
		getGameLayer()->currentPlayer->minusCoin(to_uint(value));
		return true;
	}
	else
	{
		return false;
	}
}

void HudLayer::setReport(const string &slayer, const string &dead, uint32_t killNum)
{
	bool isDisplay = _reportListArray.empty();

	if (isDisplay)
	{
		float length;
		reportSprite = createReport(slayer, dead, length);
		reportSprite->setPosition(Vec2(winSize.width / 2 - length / 2, winSize.height - 80));
		addChild(reportSprite, 500);

		auto su = ScaleBy::create(0.2f, 1.0f);
		auto delay = DelayTime::create(2.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::setReportCache, this));
		auto seq = newSequence(su, su->reverse(), delay, call);
		reportSprite->runAction(seq);
	}

	_reportListArray.push_back({
		.slayer = slayer,
		// .char1Id = charId,
		.dead = dead,
		.num = 1,
		.kills = killNum,
		.isDisplay = isDisplay,
	});
}

void HudLayer::setReportCache()
{
	reportSprite->removeFromParent();

	for (auto &data : _reportListArray)
	{
		if (data.isDisplay) // TODO: Improve performance
			continue;

		float length;
		reportSprite = createReport(data.slayer, data.dead, length);
		reportSprite->setPosition(Vec2(winSize.width / 2 - length / 2, winSize.height - 80));
		addChild(reportSprite, 500);

		auto su = ScaleBy::create(0.2f, 1.1f);
		auto delay = DelayTime::create(2.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::setReportCache, this));
		auto seq = newSequence(su, su->reverse(), delay, call);
		reportSprite->runAction(seq);

		if (data.dead != kRoleTower)
		{
			int num2 = 0;
			for (auto &data2 : _reportListArray)
			{
				if (data2.slayer == data.slayer &&
					data2.dead != kRoleTower &&
					// data2.charId == data.charId &&
					data2.isDisplay)
				{
					num2 += 1;
				}
			}

			if (num2 == 1)
			{
				if (reportSPCSprite)
				{
					reportSPCSprite->stopAllActions();
					reportSPCSprite->removeFromParent();
				}
				reportSPCSprite = createSPCReport(data.kills, num2);
				reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 115));
				addChild(reportSPCSprite, 500);
				auto fn = FadeIn::create(0.8f);
				auto mv = MoveBy::create(0.8f, Vec2(0, 10));
				auto sp = Spawn::createWithTwoActions(fn, mv);
				auto delay2 = DelayTime::create(1.6f);
				auto call2 = CallFunc::create(std::bind(&HudLayer::clearSPCReport, this));
				auto seq2 = newSequence(sp, delay2, call2);
				reportSPCSprite->runAction(seq2);
			}
			else if (num2 >= 2)
			{
				if (reportSPCSprite)
				{
					reportSPCSprite->stopAllActions();
					reportSPCSprite->removeFromParent();
				}
				reportSPCSprite = createSPCReport(data.kills, num2);
				reportSPCSprite->setScale(2.0);
				reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 105));
				addChild(reportSPCSprite, 500);
				auto st = ScaleTo::create(0.8f, 1.0f, 1.0f);
				auto call2 = CallFunc::create(std::bind(&HudLayer::stopSPCReport, this));
				auto seq2 = newSequence(st, call2);
				reportSPCSprite->runAction(seq2);

				auto sk = RepeatForever::create(CCShake::create(0.2f, 4));
				reportSPCSprite->runAction(sk);

				schedule(schedule_selector(HudLayer::updateSPCReprot), 0.2f);
			}
		}

		data.isDisplay = true;
		return;
	}

	_reportListArray.clear();
}

void HudLayer::setBuffDisplay(const char *buffName, float buffStayTime)
{
	// TODO: Display buff sprite
	return;

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID || CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
	float scale = 0.35f;
#else
	float scale = 0.40f;
#endif

	auto buffSprite = Sprite::createWithSpriteFrameName(format("{}_{}.png", getGameLayer()->currentPlayer->getName(), buffName).c_str());
	if (buffSprite == nullptr)
		return;
	buffSprite->setAnchorPoint(Vec2(0, 0));
	buffSprite->setPosition(Vec2(8, item1Button->getPositionY() + 76 - 28 * _buffCount));
	if (buffStayTime != 0)
	{
		if (_buffCount == 0)
		{
			bcdLabel1 = CCLabelBMFont::create(to_cstr(buffStayTime), Fonts::Default);
			bcdLabel1->setScale(scale);
			bcdLabel1->setPosition(Vec2(5, 5));
			bcdLabel1->setAnchorPoint(Vec2(0.5, 0.5));
			buffSprite->addChild(bcdLabel1);
			schedule(schedule_selector(HudLayer::updateBuffDisplay), 1.0f);
		}
		else
		{
			bcdLabel2 = CCLabelBMFont::create(to_cstr(buffStayTime), Fonts::Default);
			bcdLabel2->setScale(scale);
			bcdLabel2->setPosition(Vec2(5, 5));
			bcdLabel2->setAnchorPoint(Vec2(0.5, 0.5));
			buffSprite->addChild(bcdLabel2);
			schedule(schedule_selector(HudLayer::updateBuffDisplay2), 1.0f);
		}
	}

	auto delay = DelayTime::create(buffStayTime - 3);
	auto call = CallFunc::create(std::bind(&HudLayer::clearBuffDisplay, this, buffSprite));
	auto seq = newSequence(delay, call);
	buffSprite->runAction(seq);
	buffSprite->setTag(0);

	addChild(buffSprite, 500);
	_buffCount++;
}

void HudLayer::updateBuffDisplay(float dt)
{
	if (bcdLabel1)
	{
		int bcdValue1 = to_int(bcdLabel1->getString());
		if (bcdValue1 > 0)
		{
			bcdLabel1->setString(to_cstr(bcdValue1 - 1));
		}
		else
		{
			bcdLabel1->removeFromParent();
			bcdLabel1 = nullptr;
			_buffCount--;
		}
	}
}

void HudLayer::updateBuffDisplay2(float dt)
{
	if (bcdLabel2)
	{
		int bcdValue2 = to_int(bcdLabel2->getString());
		if (bcdValue2 > 0)
		{
			bcdLabel2->setString(to_cstr(bcdValue2 - 1));
		}
		else
		{
			bcdLabel2->removeFromParent();
			bcdLabel2 = nullptr;
			_buffCount--;
		}
	}
}

void HudLayer::clearBuffDisplay(Sprite *bs)
{
	if (bs->getTag() == 0)
	{
		auto call = CallFunc::create(std::bind(&HudLayer::clearBuffDisplay, this, bs));
		auto delay = DelayTime::create(4.0f);
		bs->setTag(1);
		auto fade = FadeOut::create(0.5f);
		auto fadeseq = RepeatForever::create(newSequence(fade, fade->reverse()));
		auto seq = newSequence(delay, call);
		bs->runAction(seq);
		bs->runAction(fadeseq);
	}
	else
	{
		bs->removeFromParent();
	}
}

void HudLayer::clearSPCReport()
{
	if (reportSPCSprite)
	{
		reportSPCSprite->stopAllActions();
		reportSPCSprite->removeFromParent();
		reportSPCSprite = nullptr;
	}
}

void HudLayer::stopSPCReport()
{
	if (reportSPCSprite)
	{
		reportSPCSprite->stopAllActions();
		unschedule(schedule_selector(HudLayer::updateSPCReprot));
		reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 105));
		reportSPCSprite->setScale(1.0f);
		auto delay = DelayTime::create(1.6f);
		auto call = CallFunc::create(std::bind(&HudLayer::clearSPCReport, this));
		reportSPCSprite->runAction(newSequence(delay, call));
	}
}

void HudLayer::updateSPCReprot(float dt)
{
	if (reportSPCSprite)
	{
		reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 105));
	}
}

Sprite *HudLayer::createSPCReport(uint32_t killNum, int num)
{
	bool isBrocast = false;
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		isBrocast = true;
	}

	if (num == 1)
	{
		if (killNum < 10)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("DoubleKill_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_1.ogg");
		}
		else if (killNum < 20)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("KillingSpree_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_2.ogg");
		}
		else if (killNum < 30)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Unstoppable_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_3.ogg");
		}
		else
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Godlike_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_4.ogg");
		}
	}
	else if (num == 2)
	{
		if (killNum < 10)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("TripeKill_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_1.ogg");
		}
		else if (killNum < 20)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Domination_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_2.ogg");
		}
		else if (killNum < 30)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Rampage_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_3.ogg");
		}
		else if (killNum >= 30)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Holyshit_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_4.ogg");
		}
	}
	else
	{
		reportSPCSprite = Sprite::createWithSpriteFrameName("MonsterKill_rpf.png");
		if (isBrocast)
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill4.ogg");
	}

	return reportSPCSprite;
}

// Nama hero di laporan kill (pengganti <Hero>_rpf.png), digambar sebagai teks.
// SEMUA pengaturannya dari Lua (lua/Hook/Icons.lua -> rpf.text), tidak ada lagi yang hard-coded di sini:
//   font / size / color     -> font .ttf, ukuran, warna teks
//   glow                    -> aktif/tidak, warna, blur, intensitas
//   strip                   -> kata yang dibuang dari nama (mis. "Sage", "Rikudo": SageNaruto -> "Naruto")
//   names                   -> teks tampil khusus per unit
// Glow dibuat dari salinan tekstur teks yang digeser (3 lingkaran sampai radius = blur) dan diwarnai,
// jadi tidak butuh shader / RenderTexture.
//
// Pengaturan `rpf` lain dari lua/Hook/Icons.lua tetap berlaku:
//   bind / file / frame -> teks diambil dari nama frame hasilnya tanpa ".png" dan "_rpf"
//                          (mis. TobiMasked = 'Tobi' -> "Tobi"; file Madara = 'MadaraEdo_rpf.png' -> "MadaraEdo")
//   defaultScale / scale -> skala seluruh teks + glow
// Teks bergaya rpf (font, ukuran, warna, glow dari Lua) dengan skala `scale`.
// Dipakai untuk nama hero DAN kata penghubung laporan kill ("has slain" / "has destroyed").
static Sprite *createGlowText(const string &text, float scale)
{
	const IconRegistry::TextStyle &style = IconRegistry::textStyle();

	auto label = CCLabelTTF::create(text.c_str(), style.font.c_str(), style.size);
	label->setColor(ccc3(style.color.r, style.color.g, style.color.b));
	const CCSize textSize = label->getContentSize();

	const bool glow = style.glow && style.glowBlur > 0 && style.glowIntensity > 0;
	const float blur = glow ? style.glowBlur : 0.0f;
	const float pad = blur + 1;
	auto holder = Sprite::create();
	holder->setContentSize(CCSize(textSize.width + pad * 2, textSize.height + pad * 2));
	const Vec2 center(holder->getContentSize().width / 2, holder->getContentSize().height / 2);

	if (glow)
	{
		const ccColor3B glowColor = ccc3(style.glowColor.r, style.glowColor.g, style.glowColor.b);
		// jumlah salinan: 1 (tengah) + 8 (radius 1/2 blur) + 12 (radius blur)
		const int kRings[3] = {1, 8, 12};
		const float kRadius[3] = {0.0f, blur * 0.5f, blur};
		const int total = kRings[0] + kRings[1] + kRings[2];
		// opacity per salinan supaya tumpukan salinan di dalam teks mencapai intensitas glow
		const float intensity = std::min(style.glowIntensity, 0.999f);
		const float perCopy = 1.0f - powf(1.0f - intensity, 1.0f / total);

		for (int r = 0; r < 3; r++)
		{
			for (int k = 0; k < kRings[r]; k++)
			{
				float angle = 2.0f * (float)M_PI * k / kRings[r];
				auto copy = Sprite::createWithTexture(label->getTexture());
				copy->setColor(glowColor);
				copy->setOpacity((GLubyte)(perCopy * 255.0f + 0.5f));
				copy->setPosition(center + Vec2(cosf(angle) * kRadius[r], sinf(angle) * kRadius[r]));
				holder->addChild(copy, 0);
			}
		}
	}

	label->setPosition(center);
	holder->addChild(label, 1);
	holder->setScale(scale);
	return holder;
}

// Nama hero di laporan kill: teks rpf dengan skala rpf milik unit tsb.
static Sprite *createNameGlowLabel(const string &unit)
{
	return createGlowText(IconRegistry::displayName(unit), iconScale(IconRegistry::Rpf, unit));
}

Sprite *HudLayer::createReport(const string &slayer, const string &dead, float &length)
{
	Sprite *reportSprite = Sprite::create();

	// Lebar tampil sprite ikon (ikut skala dari Lua; bawaan 1.0 = sama dengan getContentSize)
	auto iconWidth = [](Sprite *icon) { return icon->getContentSize().width * icon->getScaleX(); };

	Sprite *slain_p = createIconSprite(IconRegistry::Rp, slayer);
	slain_p->setAnchorPoint(Vec2(0, 0.5f));
	slain_p->setPosition(Vec2(0, 0));
	reportSprite->addChild(slain_p);

	Sprite *slain_pf = createNameGlowLabel(slayer);
	slain_pf->setPosition(Vec2(iconWidth(slain_p), 0));
	slain_pf->setAnchorPoint(Vec2(0, 0.5f));
	reportSprite->addChild(slain_pf);

	// Pengganti slain.png / destroy.png: teks dengan font + skala rpf (skala rpf milik si pembunuh).
	// Diberi jarak kecil kiri-kanan supaya tidak menempel ke nama.
	const float verbGap = IconRegistry::textStyle().size * 0.3f * iconScale(IconRegistry::Rpf, slayer);
	Sprite *slain = createGlowText(dead != kRoleTower ? "has slain" : "has destroyed", iconScale(IconRegistry::Rpf, slayer));
	slain->setAnchorPoint(Vec2(0, 0.5f));
	slain->setPosition(Vec2(slain_pf->getPositionX() + iconWidth(slain_pf) + verbGap, 0));
	reportSprite->addChild(slain);

	Sprite *death_pf = createNameGlowLabel(dead);
	death_pf->setAnchorPoint(Vec2(0, 0.5f));
	death_pf->setPosition(Vec2(slain->getPositionX() + iconWidth(slain) + verbGap, 0));
	reportSprite->addChild(death_pf);
	Sprite *death_p;
	if (dead != kRoleTower)
	{
		death_p = createIconSprite(IconRegistry::Rp, dead);
		death_p->setAnchorPoint(Vec2(0, 0.5f));
		death_p->setPosition(Vec2(death_pf->getPositionX() + iconWidth(death_pf), 0));
		reportSprite->addChild(death_p);
	}

	if (dead != kRoleTower)
	{
		length = iconWidth(slain_p) + iconWidth(slain_pf) + verbGap * 2 + iconWidth(slain) + iconWidth(death_pf) + iconWidth(death_p);
	}
	else
	{
		length = iconWidth(slain_p) + iconWidth(slain_pf) + verbGap * 2 + iconWidth(slain) + iconWidth(death_pf);
	}

	return reportSprite;
}

void HudLayer::attackButtonClick(ABType type)
{
	if (type == NAttack)
		_atkHeld = true;
	onPlayerInput();
	if (_autoAIOn && s_aiDelay == 0)
		return;
	getGameLayer()->attackButtonClick(type);
}

void HudLayer::gearButtonClick(GearType type)
{
	getGameLayer()->gearButtonClick(type);
}

void HudLayer::attackButtonRelease()
{
	_atkHeld = false;
	onPlayerInput();
	if (_autoAIOn && s_aiDelay == 0)
		return;
	getGameLayer()->attackButtonRelease();
}

void HudLayer::pauseButtonClick(Ref *sender)
{
	getGameLayer()->onPause();
}

void HudLayer::gearButtonClick(Ref *sender)
{
	if (!_isAllButtonLocked)
	{
		getGameLayer()->onGear();
	}
}

bool HudLayer::getSkillFinish()
{
	return getGameLayer()->getSkillFinish();
}

bool HudLayer::getOugisEnable(bool isCKR2)
{
	// Tanpa cooldown: ougis (skill04/05) tidak butuh CKR
	if (s_noCD[isCKR2 ? 4 : 3])
		return true;

	if (!isCKR2)
	{
		uint32_t ckr = getGameLayer()->currentPlayer->getCKR();
		return ckr >= 15000;
	}
	else
	{
		uint32_t ckr2 = getGameLayer()->currentPlayer->getCKR2();
		return ckr2 >= 25000;
	}
}

void HudLayer::costCKR(uint32_t value, bool isCKR2)
{
	// Tanpa cooldown: ougis tidak memotong CKR
	if (s_noCD[isCKR2 ? 4 : 3])
		return;

	if (!isCKR2)
	{
		uint32_t ckr = getGameLayer()->currentPlayer->getCKR();
		ckr = ckr >= value ? ckr - value : 0;

		getGameLayer()->currentPlayer->setCKR(ckr);
		setCKRLose(false);
	}
	else
	{
		uint32_t ckr2 = getGameLayer()->currentPlayer->getCKR2();
		ckr2 = ckr2 >= value ? ckr2 - value : 0;

		getGameLayer()->currentPlayer->setCKR2(ckr2);
		setCKRLose(true);
	}
}

void HudLayer::setOugis(const string &name, Group group)
{
	if (!ougisLayer)
	{
		Ref *pObject;
		CCArray *childArray = getChildren();
		CCARRAY_FOREACH(childArray, pObject)
		{
			Node *object = (Node *)pObject;
			object->pauseSchedulerAndActions();
		}

		ougisLayer = Layer::create();
		int startPosY = 0;
		int startPosX = 0;
		int endPosX = 0;
		Sprite *CutBg;
		const char *cutPath1;
		const char *cutPath2;
		if (getGameLayer()->playerGroup == Group::Konoha)
		{
			cutPath1 = "CutBg.png";
			cutPath2 = "CutBg2.png";
		}
		else
		{
			cutPath1 = "CutBg2.png";
			cutPath2 = "CutBg.png";
		}

		bool isKonohaGroup = group == Group::Konoha;
		if (isKonohaGroup)
		{
			startPosY = 0;
			startPosX = -48;
			endPosX = 0;
			CutBg = Sprite::createWithSpriteFrameName(cutPath1);
			CutBg->setAnchorPoint(Vec2(0, 0));
		}
		else
		{
			startPosY = winSize.height / 2;
			startPosX = winSize.width + 48;
			endPosX = winSize.width;
			CutBg = Sprite::createWithSpriteFrameName(cutPath2);
			CutBg->setFlipX(true);
			CutBg->setAnchorPoint(Vec2(1, 0.5f));
		}

		CutBg->setPosition(Vec2(startPosX, startPosY));
		CutBg->runAction(MoveTo::create(0.3f, Vec2(endPosX, startPosY)));
		ougisLayer->addChild(CutBg);

		Vector<SpriteFrame *> spriteFrames;
		for (int i = 1; i <= 8; i++)
		{
			auto frame = getSpriteFrame("CutLine_{:02d}.png", i);
			spriteFrames.pushBack(frame);
		}

		auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
		auto tempAction = Animate::create(tempAnimation);

		Sprite *CutLine = Sprite::createWithSpriteFrameName("CutLine_01.png");
		if (isKonohaGroup)
		{
			CutLine->setAnchorPoint(Vec2(0, 0));
			CutLine->setPosition(Vec2(-48, 0));
			CutLine->runAction(tempAction);
			CutLine->runAction(MoveTo::create(0.3f, Vec2(0, 0)));
		}
		else
		{
			CutLine->setFlipX(true);
			CutLine->setAnchorPoint(Vec2(1, 0.5f));
			CutLine->setPosition(Vec2(winSize.width + 48, winSize.height / 2));
			CutLine->runAction(tempAction);
			CutLine->runAction(MoveTo::create(0.3f, Vec2(winSize.width, winSize.height / 2)));
		}

		ougisLayer->addChild(CutLine);

		Sprite *CutLineUP = Sprite::createWithSpriteFrameName("CutLineUP.png");
		if (isKonohaGroup)
		{
			CutLineUP->setAnchorPoint(Vec2(0, 0));
			CutLineUP->setPosition(Vec2(-48, 2));
			CutLineUP->runAction(MoveTo::create(0.3f, Vec2(-1, 1)));
		}
		else
		{
			CutLineUP->setFlipX(true);
			CutLineUP->setAnchorPoint(Vec2(1, 0.5f));
			CutLineUP->setPosition(Vec2(winSize.width + 48, winSize.height / 2 + 2));
			CutLineUP->runAction(MoveTo::create(0.3f, Vec2(winSize.width + 1, winSize.height / 2 + 1)));
		}

		ougisLayer->addChild(CutLineUP);

		// Urutan CutIn: file Img/CutIn/{}.png (ikut binding Icons.lua: bind / path) ->
		// frame plist {}_CutIn.png -> Img/Half/{}.png (ikut Portrait.lua: half / file / path,
		// skala = skala CutIn).
		Sprite *CutIn = nullptr;
		const string cutInFile = iconExistingFilePath(IconRegistry::CutIn, name);
		if (!cutInFile.empty())
		{
			CutIn = Sprite::create(cutInFile.c_str());
			// CutIn asli selalu skala 1.0 (skala Portrait hanya untuk half pengganti)
			if (CutIn != nullptr)
				CutIn->setScale(1.0f);
		}
		if (CutIn == nullptr && getSpriteFrame(iconFrameName(IconRegistry::CutIn, name)) != nullptr)
		{
			CutIn = Sprite::createWithSpriteFrameName(iconFrameName(IconRegistry::CutIn, name).c_str());
			if (CutIn != nullptr)
				CutIn->setScale(1.0f);
		}
		if (CutIn == nullptr)
		{
			auto fileUtils = FileUtils::sharedFileUtils();
			string halfPath = GameOverRegistry::halfPath(name);
			if (!fileUtils->isFileExist(halfPath.c_str()))
				halfPath = GameOverRegistry::ownHalfPath(name);
			if (fileUtils->isFileExist(halfPath.c_str()))
			{
				CCLOG("[HudLayer] Img/CutIn/%s.png dan frame %s_CutIn.png tidak ada, pakai %s", name.c_str(), name.c_str(), halfPath.c_str());
				CutIn = Sprite::create(halfPath.c_str());
				if (CutIn != nullptr)
					CutIn->setScale(iconScale(IconRegistry::CutIn, name));
			}
			if (CutIn == nullptr)
				CutIn = Sprite::createWithSpriteFrameName(iconFrameName(IconRegistry::CutIn, name).c_str()); // perilaku lama
		}
		if (isKonohaGroup)
		{
			CutIn->setAnchorPoint(Vec2(0, 0));
			CutIn->setPosition(Vec2(-200, 10));
			CutIn->runAction(MoveTo::create(0.3f, Vec2(0, 10)));
		}
		else
		{
			CutIn->setAnchorPoint(Vec2(1, 0));
			CutIn->setPosition(Vec2(winSize.width + 200, winSize.height / 2 + 10 - CutBg->getContentSize().height / 2));
			CutIn->runAction(MoveTo::create(0.3f, Vec2(winSize.width, winSize.height / 2 + 10 - CutBg->getContentSize().height / 2)));
		}
		ougisLayer->addChild(CutIn);

		Sprite *CutLineDown = Sprite::createWithSpriteFrameName("CutLineDown.png");
		if (isKonohaGroup)
		{
			CutLineDown->setAnchorPoint(Vec2(0, 0));
			CutLineDown->setPosition(Vec2(-48, 0));
			CutLineDown->runAction(MoveTo::create(0.3f, Vec2(0, 0)));
		}
		else
		{
			CutLineDown->setFlipX(true);
			CutLineDown->setAnchorPoint(Vec2(1, 0));
			CutLineDown->setPosition(Vec2(winSize.width + 48, winSize.height / 2 - CutBg->getContentSize().height / 2));
			CutLineDown->runAction(MoveTo::create(0.3f, Vec2(winSize.width, winSize.height / 2 - CutBg->getContentSize().height / 2)));
		}

		ougisLayer->addChild(CutLineDown);

		ougisLayer->setPosition(Vec2(0, 0));
		addChild(ougisLayer, -100);

		auto delay = DelayTime::create(1.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::removeOugis, this));
		ougisLayer->runAction(newSequence(delay, call));
	}
}

void HudLayer::removeOugis()
{
	ougisLayer->removeFromParent();
	ougisLayer = nullptr;

	Ref *pObject;
	CCArray *childArray = getChildren();
	CCARRAY_FOREACH(childArray, pObject)
	{
		Node *object = (Node *)pObject;
		object->resumeSchedulerAndActions();
	}

	getGameLayer()->removeOugis();
}

void HudLayer::initSkillButtons()
{
	// TODO: For Ino ougi2 (Player can control other character's skills)
}

void HudLayer::setSkillButtons(bool isVisable)
{
	// skills
	skill1Button->setVisible(isVisable);
	skill2Button->setVisible(isVisable);
	skill3Button->setVisible(isVisable);
	skill4Button->setVisible(isVisable && !skill4Button->_isSealed);
	skill5Button->setVisible(isVisable && !skill5Button->_isSealed);
	// items
	item1Button->setVisible(isVisable);
	item2Button->setVisible(isVisable);
	item3Button->setVisible(isVisable);
	item4Button->setVisible(isVisable);
}

// Tombol berikon file tidak boleh ada di uiBatch (tekstur UI.png), jadi ditaruh langsung di HudLayer.
// Posisi sama karena uiBatch ada di (0,0).
void HudLayer::addActionButton(ActionButton *button, int zOrder)
{
	if (!button)
		return;
	if (button->_isFileIcon)
		addChild(button, zOrder);
	else
		uiBatch->addChild(button, zOrder);
}

// Buat tombol skill `index` (1..5) milik `charName`: file Img/UI/<Hero>_skill<index>.png
// (binding: Icons.bind.skill) -> kalau tidak ada, frame plist (Icons.skillFrame).
ActionButton *HudLayer::createSkillButton(const string &charName, int index)
{
	string path = skillIconPath(charName, index);
	if (!path.empty())
	{
		auto button = ActionButton::createWithFile(path);
		if (button)
			return button;
	}
	return ActionButton::create(skillFrameName(charName, index));
}

// Pasang ikon skill: file (bind > unit sendiri) -> fallback frame plist
void HudLayer::setSkillIcon(ActionButton *button, const string &charName, int index)
{
	setSkillIcon(button, charName, std::to_string(index));
}

// Ganti ikon dari nama frame "<Hero>_skill<tag>.png" (tag = "1" atau "1_1"). Dipakai Kakashi, Minato,
// Kankuro, dll. saat ikon tombol berubah di tengah battle. Binding Icons.skill ikut berlaku.
bool HudLayer::setSkillIconByFrame(ActionButton *button, const string &frameName)
{
	if (!button)
		return false;
	const string marker = "_skill";
	size_t pos = frameName.rfind(marker);
	size_t end = frameName.rfind(".png");
	if (pos != string::npos && pos > 0 && end != string::npos && end > pos + marker.size())
	{
		string unit = frameName.substr(0, pos);
		string tag = frameName.substr(pos + marker.size(), end - pos - marker.size());
		if (!skillIconPath(unit, tag).empty() || getSpriteFrame(skillFrameName(unit, tag)) != nullptr)
		{
			setSkillIcon(button, unit, tag);
			return true;
		}
	}
	auto frame = getSpriteFrame(frameName);
	if (frame == nullptr)
		return false;
	if (button->_isFileIcon && button->getParent() == this)
	{
		int z = button->getZOrder();
		button->retain();
		button->removeFromParentAndCleanup(false);
		uiBatch->addChild(button, z);
		button->release();
	}
	button->_isFileIcon = false;
	button->setDisplayFrame(frame);
	return true;
}

void HudLayer::setSkillIcon(ActionButton *button, const string &charName, const string &index)
{
	string path = skillIconPath(charName, index);
	Texture2D *tex = path.empty() ? nullptr : TextureCache::sharedTextureCache()->addImage(path.c_str());

	if (tex)
	{
		if (button->getParent() == uiBatch)
		{
			int z = button->getZOrder();
			button->retain();
			button->removeFromParentAndCleanup(false);
			addChild(button, z);
			button->release();
		}
		button->_isFileIcon = true;
		auto size = tex->getContentSize();
		button->setTexture(tex);
		button->setTextureRect(CCRect(0, 0, size.width, size.height));
		return;
	}

	auto frame = getSpriteFrame(skillFrameName(charName, index));
	if (frame == nullptr)
		return;

	if (button->_isFileIcon && button->getParent() == this)
	{
		int z = button->getZOrder();
		button->retain();
		button->removeFromParentAndCleanup(false);
		uiBatch->addChild(button, z);
		button->release();
	}
	button->_isFileIcon = false;
	button->setDisplayFrame(frame);
}

void HudLayer::updateSkillButtons()
{
	auto player = getGameLayer()->currentPlayer;
	if (!player)
		return;
	auto charName = player->getName();
	if (charName.length() == 0)
		return;

	// update avator
	auto avator = createIconFileSprite(IconRegistry::Avator, charName);
	if (avator && gearMenuSprite)
	{
		gearMenuSprite->setNormalImage(avator);
		applyIconAnchor(avator, IconRegistry::Avator, charName);
	}

#define updateButtonInfo(index)                                    \
	if (skill##index##Button)                                      \
	{                                                              \
		setSkillIcon(skill##index##Button, charName, index);       \
		skill##index##Button->setCD(player->_sAttackCD##index * 1000); \
		skill##index##Button->_isColdChanged = true;               \
	}

#define updateOugiButtonInfo(index)                                \
	if (skill##index##Button)                                      \
	{                                                              \
		setSkillIcon(skill##index##Button, charName, index);       \
		skill##index##Button->_isColdChanged = true;               \
	}

	updateButtonInfo(1);
	updateButtonInfo(2);
	updateButtonInfo(3);
	updateOugiButtonInfo(4);
	updateOugiButtonInfo(5);
	applySkillLock(charName);
	updateSpecialSkillButtons();
}

// Hanya mengunci (tidak pernah membuka): daftar kunci ada di lua/Hook/SkillLock.lua.
void HudLayer::applySkillLock(const string &charName)
{
	if (skill4Button && SkillLockRegistry::isLocked(charName, 4))
		skill4Button->setSealed(true);
	if (skill5Button && SkillLockRegistry::isLocked(charName, 5))
		skill5Button->setSealed(true);
}

void HudLayer::updateSpecialSkillButtons()
{
	auto currentPlayer = getGameLayer()->currentPlayer;
	if (currentPlayer == nullptr)
	{
		CCLOGERROR("Current player is null.");
		return;
	}

	skill1Button->setDoubleSkill(currentPlayer->_sAttack1isDouble);
	skill2Button->setDoubleSkill(currentPlayer->_sAttack2isDouble);
	skill3Button->setDoubleSkill(currentPlayer->_sAttack3isDouble);
	skill1Button->setCD(currentPlayer->_sAttackCD1 * 1000);
	skill2Button->setCD(currentPlayer->_sAttackCD2 * 1000);
	skill3Button->setCD(currentPlayer->_sAttackCD3 * 1000);
	skill1Button->_isColdChanged = true;
	skill2Button->_isColdChanged = true;
	skill3Button->_isColdChanged = true;
	if (skill1Button->_isLock)
		skill1Button->unLock();
	if (skill2Button->_isLock)
		skill2Button->unLock();
	if (skill3Button->_isLock)
		skill3Button->unLock();
}

void HudLayer::resetSkillButtons()
{
	skill1Button->reset();
	skill2Button->reset();
	skill3Button->reset();
	skill4Button->reset();
	skill5Button->reset();
}


// ===================== Mode Menu =====================

void HudLayer::onModeMenuClick(Ref *sender)
{
	if (_modeMenuLayer)
	{
		closeModeMenu();
		return;
	}
	_modeMenuLayer = ModeMenuLayer::create(this);
	if (_modeMenuLayer)
		addChild(_modeMenuLayer, 20000);
}

void HudLayer::closeModeMenu()
{
	if (!_modeMenuLayer)
		return;
	auto layer = _modeMenuLayer;
	_modeMenuLayer = nullptr;
	// dilepas di frame berikutnya supaya aman dipanggil dari dalam callback sentuhnya sendiri
	layer->runAction(CallFunc::create([layer]() { layer->removeFromParent(); }));
}

void HudLayer::onScoreBoardClick()
{
	if (_scoreBoardLayer)
	{
		closeScoreBoard();
		return;
	}
	_scoreBoardLayer = ScoreBoardLayer::create(this);
	if (_scoreBoardLayer)
		addChild(_scoreBoardLayer, 20000);
}

void HudLayer::closeScoreBoard()
{
	if (!_scoreBoardLayer)
		return;
	auto layer = _scoreBoardLayer;
	_scoreBoardLayer = nullptr;
	// dilepas di frame berikutnya supaya aman dipanggil dari dalam callback sentuhnya sendiri
	layer->runAction(CallFunc::create([layer]() { layer->removeFromParent(); }));
}

bool HudLayer::swapPlayer(Hero *target)
{
	auto gameLayer = getGameLayer();
	// tidak boleh saat ougis / sedang mengendalikan tubuh lain (Shintenshin)
	if (!gameLayer || !_isInitPlayerHud || ougisLayer || gameLayer->ougisChar || gameLayer->controlChar)
		return false;

	Hero *old = nullptr;
	bool found = false;
	for (auto hero : gameLayer->_CharacterArray)
	{
		if (hero == gameLayer->currentPlayer)
			old = hero;
		if (hero == target)
			found = true;
	}
	if (!old || !found || target == old || !target->isCom() || target->isGuardian() ||
		target->getGroup() != old->getGroup() || old->_isControlled || target->_isControlled)
		return false;

	// Slot AI Mode (Team1-4 / Enemy1-5): hero lama mewarisi slot milik hero yang diambil
	for (auto hero : gameLayer->_CharacterArray)
		hero->isAIPaused(); // hitung semua slot sebelum pemain berganti
	const int slot = target->_aiSlot;

	const bool god = s_hpPreset != 0;
	if (god)
		applyGodMode(false);

	attackButtonRelease();
	_autoAIOn = false;
	_idleTime = 0;
	_joyHeld = false;
	_atkHeld = false;

	old->unschedule(schedule_selector(CharacterBase::setAI));
	target->unschedule(schedule_selector(CharacterBase::setAI));
	old->setRole(Role::Com);
	target->setRole(Role::Player);
	old->_aiSlot = slot;
	target->_aiSlot = 0;
	gameLayer->currentPlayer = target;

	target->_isAI = false;
	if (target->getState() == State::WALK)
		target->idle();

	// hero lama jadi AI (kalau sedang mati, Hero::reborn yang memanggil doAI)
	old->_isAI = false;
	old->_isCanOugis1 = old->getLV() >= 2 && old->getCKR() >= 15000;
	old->_isCanOugis2 = old->getLV() >= 4 && old->getCKR2() >= 25000;
	if (old->getState() != State::DEAD)
	{
		if (old->getState() == State::WALK)
			old->idle();
		old->doAI();
	}

	// warna HP bar (player = hp_bar, COM = hp_bar_b)
	for (auto hero : {old, target})
	{
		if (!hero->_hpBar)
			continue;
		const bool visible = hero->_hpBar->isVisible();
		hero->_hpBar->removeFromParent();
		hero->_hpBar = nullptr;
		hero->setHPbar();
		hero->_hpBar->loseHP(hero->getHpPercent());
		hero->_hpBar->setVisible(visible);
		hero->updateHpBarPosition(0);
	}

	// ikon di minimap
	CCObject *child = nullptr;
	CCARRAY_FOREACH(miniLayer->getChildren(), child)
	{
		auto mi = dynamic_cast<MiniIcon *>(child);
		if (!mi || std::find(_towerIconArray.begin(), _towerIconArray.end(), mi) != _towerIconArray.end())
			continue;
		if (mi->getCharId() == target->getCharId())
			mi->setDisplayFrame(getSpriteFrame("player_icon.png"));
		else if (mi->getCharId() == old->getCharId())
			mi->setDisplayFrame(getSpriteFrame("com_icon.png"));
	}

	// ----- tombol -----
	_isAllButtonLocked = false;
	gameLayer->setSkillFinish(true);

	const float scale = skill1Button->getScale();
	skill4Button->resetOugisMark(scale);
	skill5Button->resetOugisMark(scale);
	updateSkillButtons();
	resetSkillButtons();

	item1Button->reset();
	bool fastHeal = false;
	for (auto gear : target->getGearArray())
		if (gear == GearType::Gear07)
			fastHeal = true;
	item1Button->setCD(!fastHeal && gameLayer->_isHardCoreGame ? 5000 : 3000);
	item1Button->_isColdChanged = true;

	for (auto item : {getItem2Button(), getItem3Button(), getItem4Button()})
	{
		item->_isLock = false;
		item->reset();
		item->_gearType = GearType::None;
		item->_isLock = true;
		item->setVisible(false);
	}
	for (auto gearButton : {gear1Button, gear2Button, gear3Button})
	{
		gearButton->reset();
		gearButton->clearGearType();
	}
	updateGears();

	// cooldown hero yang diambil tetap berlaku (ganti hero bukan cara mengisi ulang skill)
	if (!target->_isCanSkill1)
		skill1Button->beganAnimation();
	if (!target->_isCanSkill2)
		skill2Button->beganAnimation();
	if (!target->_isCanSkill3)
		skill3Button->beganAnimation();
	if (!target->_isCanItem1)
		item1Button->beganAnimation();
	if (!target->_isCanGear06 && getItem2Button()->_gearType == GearType::Gear06)
		getItem2Button()->beganAnimation();
	if (!target->_isCanGear00 && getItem3Button()->_gearType == GearType::Gear00)
		getItem3Button()->beganAnimation();
	if (!target->_isCanGear03 && getItem4Button()->_gearType == GearType::Gear03)
		getItem4Button()->beganAnimation();

	if (target->getLV() >= 2)
	{
		setCKRLose(false);
		gameLayer->removeOugisMark(1);
	}
	if (target->getLV() >= 4)
	{
		setCKRLose(true);
		gameLayer->removeOugisMark(2);
	}
	for (int i = 0; i < 9; ++i)
		if (s_noCD[i])
			applyNoCD(i, true);

	// ----- status -----
	const bool dead = target->getState() == State::DEAD;
	setHPLose(dead ? 0.0f : target->getHpPercent());
	if (dead)
		hpLabel->setString("0");
	if (status_hpbar)
		status_hpbar->setOpacity(dead ? 0 : 255);
	setEXPLose();
	coinLabel->setString(to_cstr((int)target->getCoin()));
	killLabel->setString(to_cstr((int)target->getKillNum()));
	deadLabel->setString(to_cstr((int)target->_deadNum));
	updateHeroName(0);

	if (god)
		applyGodMode(true);
	return true;
}

void HudLayer::addCoins(uint32_t amount)
{
	auto gameLayer = getGameLayer();
	auto player = gameLayer->currentPlayer;
	if (!player || amount == 0)
		return;

	player->addCoin(amount);
	gameLayer->getHudLayer()->coinLabel->setString(to_cstr((int)player->getCoin()));

	// Coins2: semua Team ikut ditambah
	if (s_coinAll)
	{
		for (auto hero : gameLayer->_CharacterArray)
			if (hero != player && hero->isPlayerTeam())
				hero->addCoin(amount);
	}
}

// GodMode: Ya -> HP pemain saat ini dikunci (tidak bisa berkurang); Tidak -> HP normal lagi.
// GodMode2: sama, tapi semua Team juga dikunci di HP-nya masing-masing saat dinyalakan.
void HudLayer::applyGodMode(bool on)
{
	auto gameLayer = getGameLayer();

	if (!on)
	{
		const uint32_t oldPreset = s_hpPreset;
		s_hpPreset = 0;
		if (gameLayer)
			for (auto hero : gameLayer->_CharacterArray)
			{
				const bool wasLocked = hero == gameLayer->currentPlayer ? oldPreset != 0 : hero->_godHp != 0;
				hero->_godHp = 0;
				if (wasLocked)
					hero->_isInvincible = false; // reInvincible
			}
		return;
	}

	auto player = gameLayer ? gameLayer->currentPlayer : nullptr;
	if (!player)
		return;

	if (s_hpPreset == 0) // sudah menyala: tetap pakai nilai HP saat pertama dinyalakan
		s_hpPreset = player->getHP() > 0 ? player->getHP() : 1;

	if (s_godAll)
	{
		for (auto hero : gameLayer->_CharacterArray)
			if (hero != player && hero->isPlayerTeam() && hero->_godHp == 0)
				hero->_godHp = hero->getHP() > 0 ? hero->getHP() : 1;
	}

	// SetInvincible untuk semua hero yang sedang dikunci
	for (auto hero : gameLayer->_CharacterArray)
		if (hero == player || hero->_godHp != 0)
			hero->_isInvincible = true;
}

// Tap judul GodMode <-> GodMode2: kunci HP lama dilepas semua, pilihan kembali ke "Tidak".
void HudLayer::switchGodMode(bool all)
{
	applyGodMode(false);
	s_godAll = all;
}

// Tap judul Coins <-> Coins2. Coins tidak punya status aktif, jadi cukup ganti mode.
void HudLayer::switchCoinMode(bool all)
{
	s_coinAll = all;
}

// Tap judul Cooldown <-> Cooldown2: semua tombol tanpa-cooldown dimatikan lagi.
void HudLayer::switchCdMode(bool all)
{
	for (int i = 0; i < 9; ++i)
		s_noCD[i] = false;
	s_cdAll = all;
}

void HudLayer::disableAutoAI()
{
	auto player = getGameLayer()->currentPlayer;
	_autoAIOn = false;
	if (!player || !player->_isAI)
		return;
	player->unschedule(schedule_selector(CharacterBase::setAI));
	player->_isAI = false;
	if (player->getState() == State::WALK)
		player->idle();
	_isAllButtonLocked = false;
}

void HudLayer::applyAIDelay(int delay)
{
	auto hud = getGameLayer()->getHudLayer();
	s_aiDelay = delay;
	hud->_idleTime = 0;
	if (delay < 0 && hud->_autoAIOn)
		hud->disableAutoAI();
}

// Dipanggil setiap ada input pemain (joystick / tombol).
void HudLayer::onPlayerInput()
{
	_idleTime = 0;
	if (_autoAIOn && s_aiDelay > 0)
		disableAutoAI(); // pemain main lagi -> AI berhenti, hitung mundur dari awal
}

void HudLayer::updateAutoAI(float dt)
{
	auto gameLayer = getGameLayer();
	auto player = gameLayer ? gameLayer->currentPlayer : nullptr;
	if (!player)
		return;

	if (_autoAIOn && !player->_isAI)
		_autoAIOn = false; // AI dihentikan oleh sistem lain

	if (s_aiDelay < 0 || gameLayer->_isPause || player->_isAI || player->_isControlled || player->getState() == State::DEAD)
		return;

	if (_joyHeld || _atkHeld)
	{
		_idleTime = 0;
		return;
	}

	_idleTime += dt;
	if (_idleTime >= (float)s_aiDelay)
	{
		player->unschedule(schedule_selector(CharacterBase::setAI)); // cegah jadwal ganda
		player->doAI();
		_isAllButtonLocked = false;
		_autoAIOn = true;
	}
}

// AI Mode: matikan / hidupkan AI Enemy (idx 0-4 = Enemy1-5) atau Team (idx 0-3 = Team1-4).
void HudLayer::applyHeroAI(bool isEnemy, int idx, bool off)
{
	if (idx < 0 || idx >= (isEnemy ? kAIEnemyCount : kAITeamCount))
		return;
	(isEnemy ? s_aiOffEnemy : s_aiOffTeam)[idx] = off;

	if (!off)
		return;

	// hero yang sedang berjalan langsung berhenti (AI tidak lagi mengatur geraknya)
	auto gameLayer = getGameLayer();
	if (!gameLayer)
		return;
	for (auto hero : gameLayer->_CharacterArray)
	{
		if (hero->isAIPaused() && hero->getState() == State::WALK)
			hero->idle();
	}
}

// True Damage: nyalakan / matikan bonus Attack Value untuk nAttack (0) atau Skill1-5 (1-5).
// Bonus dibaca CharacterBase::attack() setiap serangan baru, jadi tidak ada yang perlu direset di sini.
void HudLayer::applyTrueDamage(int idx, bool on)
{
	if (idx < 0 || idx >= kTrueDamageSlots)
		return;
	s_trueDmg[idx] = on;
}

void HudLayer::applyNoCD(int idx, bool on)
{
	if (idx < 0 || idx >= 9)
		return;
	s_noCD[idx] = on;
	if (!on)
		return;

	auto gameLayer = getGameLayer();
	auto player = gameLayer->currentPlayer;
	auto hud = gameLayer->getHudLayer();
	ActionButton *buttons[9] = {hud->skill1Button, hud->skill2Button, hud->skill3Button, hud->skill4Button, hud->skill5Button,
								hud->item1Button, hud->getItem2Button(), hud->getItem3Button(), hud->getItem4Button()};

	if (player)
	{
		switch (idx)
		{
		case 0:
			player->unschedule(schedule_selector(CharacterBase::enableSkill1));
			player->_isCanSkill1 = true;
			break;
		case 1:
			player->unschedule(schedule_selector(CharacterBase::enableSkill2));
			player->_isCanSkill2 = true;
			break;
		case 2:
			player->unschedule(schedule_selector(CharacterBase::enableSkill3));
			player->_isCanSkill3 = true;
			break;
		case 3:
		case 4:
			// Buka kunci ougis walaupun level belum cukup (urutan sama dengan saat naik level)
			if (buttons[idx] && buttons[idx]->lockLabel1)
			{
				hud->setCKRLose(idx == 4);
				gameLayer->removeOugisMark(idx == 3 ? 1 : 2);
			}
			if (idx == 3)
				player->_isCanOugis1 = true;
			else
				player->_isCanOugis2 = true;
			break;
		default:
			break;
		}
	}

	// buang cooldown yang sedang berjalan (skill01-03 & item)
	if (idx != 3 && idx != 4 && buttons[idx])
		buttons[idx]->reset();

	// Cooldown2: Team juga (skill01-03, ougis, dan item)
	if (s_cdAll && gameLayer)
	{
		for (auto hero : gameLayer->_CharacterArray)
		{
			if (hero == player || !hero->isPlayerTeam())
				continue;

			auto owns = [hero](GearType g) {
				for (auto owned : hero->getGearArray())
					if (owned == g)
						return true;
				return false;
			};

			switch (idx)
			{
			case 0:
				hero->unschedule(schedule_selector(CharacterBase::enableSkill1));
				hero->_isCanSkill1 = true;
				break;
			case 1:
				hero->unschedule(schedule_selector(CharacterBase::enableSkill2));
				hero->_isCanSkill2 = true;
				break;
			case 2:
				hero->unschedule(schedule_selector(CharacterBase::enableSkill3));
				hero->_isCanSkill3 = true;
				break;
			case 3:
				hero->_isCanOugis1 = true; // ougis siap walau CKR / level belum cukup
				break;
			case 4:
				hero->_isCanOugis2 = true;
				break;
			case 5:
				hero->unschedule(schedule_selector(CharacterBase::enableItem1));
				hero->_isCanItem1 = true;
				break;
			case 6: // Item2 = Gear06
				if (owns(GearType::Gear06))
				{
					hero->unschedule(schedule_selector(CharacterBase::enableGear06));
					hero->_isCanGear06 = true;
				}
				break;
			case 7: // Item3 = Gear00
				if (owns(GearType::Gear00))
				{
					hero->unschedule(schedule_selector(CharacterBase::enableGear00));
					hero->_isCanGear00 = true;
				}
				break;
			case 8: // Item4 = Gear03
				if (owns(GearType::Gear03))
				{
					hero->unschedule(schedule_selector(CharacterBase::enableGear03));
					hero->_isCanGear03 = true;
				}
				break;
			}
		}
	}
}
