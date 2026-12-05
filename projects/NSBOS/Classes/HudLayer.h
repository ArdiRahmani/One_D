#pragma once
#include "ActionButton.h"
#include "JoyStick.h"

#define DESKTOP_UI_SCALE 0.8f
#define DESKTOP_UI_MASK_SCALE 0.8f + 0.04f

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

	// Coins: setiap ditekan, coin pemain DITAMBAH sebesar amount (bukan di-set / di-reset).
	static void addCoins(uint32_t amount);
	static void applyGodMode(bool on);
	static void applyAIDelay(int delay);
	// Matikan / nyalakan AI satu hero. enemy=false -> Team (tim pemain), true -> Enemy (tim lawan);
	// slot 0-4 = urutan hero di tim tersebut (Team1/Enemy1 = slot 0). Team tidak menghitung pemain sendiri (Team1-4).
	static void applyHeroAIOff(bool enemy, int slot, bool off);
	static bool isHeroAIOff(bool enemy, int slot);
	static bool s_heroAIOff[2][5]; // [0] Team, [1] Enemy
	// Cooldown2 / GodMode2: true = fitur berlaku juga untuk rekan satu tim (bukan hanya pemain).
	static bool s_cdTeam;
	static bool s_godTeam;
	static bool s_coinTeam; // Coins2: coin yang ditambah juga diberikan ke setiap rekan tim
	static void setCooldownScope(bool team);
	static void setGodScope(bool team);
	static void applyNoCD(int idx, bool on);

	void onModeMenuClick(Ref *sender);
	void closeModeMenu();
	// Papan skor: tap angka total kill Konoha : Akatsuki -> list Konoha & Akatsuki beserta isinya.
	void onScoreBoardClick();
	void closeScoreBoard();
	void updateAutoAI(float dt);
	void onPlayerInput();
	bool offCoin(const char *value);

	bool init();

	void updateGears();
	void initGearButton(const string &charName);

	void initSkillButtons();
	void setSkillButtons(bool isVisable);
	void updateSkillButtons();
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
