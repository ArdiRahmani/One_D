#pragma once
#include "ActionButton.h"
#include "JoyStick.h"

#define DESKTOP_UI_SCALE 0.8f
#define DESKTOP_UI_MASK_SCALE 0.8f + 0.04f

class Hero;

class MiniIcon : public Sprite
{
public:
	MiniIcon();
	~MiniIcon();

	bool init(const char *szImage, bool isNotification);

	PROP(int, _charId, CharId);

	void updateMap(Ref *sender);
	void updateState();
	void updatePosition(Vec2 location);

	static MiniIcon *create(const char *szImage, bool isNotification);

	Layer *_delegate = nullptr;
};

struct ReportData
{
	string slayer;
	string dead;
	int char1Id = 0;
	uint32_t num = 0;
	uint32_t kills = 0;

	bool isDisplay = false;
};

class HudLayer : public Layer
{
public:
	HudLayer();

	// Keempatnya diatur dari lua/Hook/HudLayer.lua dan BISA nullptr (dihapus lewat Lua): selalu cek dulu.
	Sprite *status_bar;
	Sprite *status_hpbar;
	Sprite *status_hpMark;
	ProgressTimer *status_expbar;

	ActionButton *nAttackButton;
	ActionButton *skill1Button;
	ActionButton *skill2Button;
	ActionButton *skill3Button;
	ActionButton *skill4Button;
	ActionButton *skill5Button;

	ActionButton *item1Button;
	PROP_PTR(ActionButton, item2Button, Item2Button);
	PROP_PTR(ActionButton, item3Button, Item3Button);
	PROP_PTR(ActionButton, item4Button, Item4Button);

	MenuItemSprite *gearMenuSprite;
	ActionButton *gear1Button;
	ActionButton *gear2Button;
	ActionButton *gear3Button;
	Sprite *reportSprite;
	Sprite *reportSPCSprite;

	int _buffCount = 0;

	// Nama hero di atas status_hpbar (lua/Hook/HudLayer.lua -> status_heroName). Bisa nullptr.
	Node *heroNameNode;
	void updateHeroName(float dt);

	CCLabelBMFont *hpLabel;
	CCLabelBMFont *expLabel;

	CCLabelBMFont *coinLabel;
	CCLabelBMFont *killLabel;
	CCLabelBMFont *deadLabel;

	CCLabelBMFont *KonoLabel;
	CCLabelBMFont *AkaLabel;

	CCLabelBMFont *gameClock;
	Menu *pauseNenu;
	Menu *gearMenu;

	Layer *miniLayer;
	JoyStick *_joyStick;

	Texture2D *texUI;
	SpriteBatchNode *uiBatch;

	void setHPLose(float percent);
	void setCKRLose(bool isCRK2);
	void setEXPLose();
	// Kembalikan bar HP ke penuh (rotasi 0 / skala penuh / potongan penuh). Aman kalau status_hpbar dihapus lewat Lua.
	void resetStatusBar();

	void initHeroInterface();
	void attackButtonClick(ABType type);
	void gearButtonClick(GearType type);
	void attackButtonRelease();
	void pauseButtonClick(Ref *sender);
	void gearButtonClick(Ref *sender);
	void setReport(const string &slayer, const string &dead, uint32_t killNum);
	void setReportCache();
	void setBuffDisplay(const char *buffName, float buffStayTime);
	void clearSPCReport();
	void clearBuffDisplay(Sprite *bs);

	void updateBuffDisplay(float dt);
	void updateBuffDisplay2(float dt);
	void stopSPCReport();
	void updateSPCReprot(float dt);
	void setTowerState(int charId);
	void playGameOpeningAnimation();

	CCLabelBMFont *bcdLabel1;
	CCLabelBMFont *bcdLabel2;

	void JoyStickRelease();
	void JoyStickUpdate(Vec2 direction);
	Sprite *openingSprite;

	Sprite *createReport(const string &slayer, const string &dead, float &length);
	Sprite *createSPCReport(uint32_t killNum, int num);

	bool getSkillFinish();
	bool getOugisEnable(bool isCKR2);

	Layer *ougisLayer;
	void setOugis(const string &name, Group group);
	void removeOugis();

	bool _isAllButtonLocked;

	void addMapIcon();

	void costCKR(uint32_t value, bool isCKR2);
	void setCoin(const char *value);
	// ---- Mode Menu (tombol Img/ModeMenu.png) ----
	// AI Mode: -1 = mati, selain itu = detik pemain tidak bermain sebelum AI mengambil alih (0 = langsung).
	static int s_aiDelay;
	// GodMode: 0 = Tidak (HP normal), selain itu = Ya; nilainya HP pemain saat GodMode dinyalakan,
	// dan HP pemain tidak akan turun di bawah nilai ini.
	static uint32_t s_hpPreset;
	// Cooldown: indeks 0-4 = skill01-05, 5-8 = item1-4. true = tanpa cooldown.
	static bool s_noCD[9];
	// True Damage: indeks 0 = nAttack, 1-5 = Skill1-5. true = Attack Value serangan itu +kTrueDamageBonus (pemain saja).
	static constexpr int kTrueDamageSlots = 6;
	static constexpr uint32_t kTrueDamageBonus = 10000;
	static bool s_trueDmg[6];
	// Varian "2" (tap judul di Mode Menu): false = GodMode / Coins / Cooldown (pemain saja),
	// true = GodMode2 / Coins2 / Cooldown2 (pemain + semua Team).
	static bool s_godAll;
	static bool s_coinAll;
	static bool s_cdAll;
	// AI Mode: true = AI hero itu dimatikan. Enemy1-5 / Team1-4 (Team tidak termasuk pemain). Default semua hidup.
	static constexpr int kAIEnemyCount = 5;
	static constexpr int kAITeamCount = 4;
	static bool s_aiOffEnemy[5];
	static bool s_aiOffTeam[4];
	static void applyHeroAI(bool isEnemy, int idx, bool off);

	// Coins: setiap ditekan, coin pemain DITAMBAH sebesar amount (bukan di-set / di-reset).
	static void addCoins(uint32_t amount);
	static void applyGodMode(bool on);
	// Ganti GodMode <-> GodMode2 / Coins <-> Coins2 / Cooldown <-> Cooldown2. Fitur di dalamnya direset.
	static void switchGodMode(bool all);
	static void switchCoinMode(bool all);
	static void switchCdMode(bool all);
	static void applyAIDelay(int delay);
	static void applyNoCD(int idx, bool on);
	static void applyTrueDamage(int idx, bool on);

	void onModeMenuClick(Ref *sender);
	void closeModeMenu();
	// Papan skor: tap angka total kill Konoha : Akatsuki -> list Konoha & Akatsuki beserta isinya.
	void onScoreBoardClick();
	void closeScoreBoard();
	// Pindah kendali pemain ke rekan tim (COM); hero lama diambil alih AI. false = tidak bisa sekarang.
	bool swapPlayer(Hero *target);
	void updateAutoAI(float dt);
	void onPlayerInput();
	bool offCoin(const char *value);

	bool init();

	void updateGears();
	void removeGear(GearType type);
	void initGearButton(const string &charName);

	void initSkillButtons();
	void setSkillButtons(bool isVisable);
	void updateSkillButtons();
	void applySkillLock(const string &charName);
	void addActionButton(ActionButton *button, int zOrder = 0);
	ActionButton *createSkillButton(const string &charName, int index);
	void setSkillIcon(ActionButton *button, const string &charName, int index);
	void setSkillIcon(ActionButton *button, const string &charName, const string &tag);
	// Ganti ikon tombol dari NAMA FRAME (mis. "Kakashi_skill1_1.png"): file Img/UI/<nama> (+ bind) -> frame plist.
	// Return false kalau file dan frame-nya tidak ada.
	bool setSkillIconByFrame(ActionButton *button, const string &frameName);
	void updateSpecialSkillButtons();
	void resetSkillButtons();

	CREATE_FUNC(HudLayer);

private:
	void onEnter();
	void onExit();

	bool _isInitPlayerHud = false;
	string _heroNameShown;
	string _heroNameFont = "Fonts/njNaruto.ttf";
	float _heroNameSize = 28;
	float _heroNameOutline = 1;
	// Status bar mendatar (lihat lua/Hook/HudLayer.lua)
	bool _hpHorizontal = false;
	bool _hpClip = false;
	bool _expHorizontal = false;
	float _hpScale = 1.0f;
	float _statusAnimTime = 0.2f;
	float _expAnimTime = 0.2f;
	Rect _hpFullRect;
	Layer *_modeMenuLayer = nullptr;
	Layer *_scoreBoardLayer = nullptr;
	float _idleTime = 0;
	bool _joyHeld = false;
	bool _atkHeld = false;
	bool _autoAIOn = false;
	void disableAutoAI();
	vector<ReportData> _reportListArray;
	vector<MiniIcon *> _towerIconArray;
};
