#pragma once
#include "Defines.h"

class HudLayer;

class ActionButton : public Sprite, public CCTouchDelegate
{
public:
	ActionButton();

	int _clickNum;
	float _clickTime;
	ProgressTimer *markSprite;
	Sprite *ougismarkSprite;
	Sprite *proressmarkSprite;
	Sprite *proressblinkSprite;
	Sprite *progressPointSprite;
	Sprite *proressblinkMask;
	const char *_cost;
	ClippingNode *clipper;
	bool _isLock;
	bool _isSealed; // true: tombol dikunci permanen oleh SkillLock (disembunyikan, tidak bisa diklik, tanpa ougis mark)

	bool _isColdChanged;
	bool _isFileIcon; // true: ikon dimuat dari file (Img/UI/<Hero>_skillN.png), bukan plist -> tidak boleh di batch node UI.png

	// true bila tombol ini diset "tanpa cooldown" dari Mode Menu (lihat HudLayer::s_noCD).
	bool isNoCD();

	bool init(const string &szImage);
	bool isCanClick();
	CCRect getRect();

	void click();
	void setMarkSprite(const char *mark);
	// Geser / skalakan ikon + (gearsign.png) dari titik tengah tombol gear. dx, dy dalam satuan lokal tombol
	// (sebelum skala tombol); +dx = kanan, +dy = atas. Tidak berefek kalau tidak ada gearSign.
	void adjustGearSign(float dx, float dy, float scale, bool visible);
	void setOugisMark();
	void setProgressMark();
	void updateProgressMark();
	void reset();

	Sprite *gearSign;
	CCLabelBMFont *cdLabel;

	CCLabelBMFont *lockLabel1;
	CCLabelBMFont *lockLabel2;

	bool _isMarkVisable;

	PROP(ABType, _abType, ABType);
	GearType _gearType;

	PROP_UInt(_cooldown, CD);
	PROP(bool, _isDoubleSkill, DoubleSkill);
	PROP_UInt(_timeCount, TimeCount);

	void setSealed(bool sealed);
	// Bangun ulang tombol ougis ke keadaan awal (terkunci LV2/LV4), dipakai saat pindah hero.
	void resetOugisMark(float buttonScale);
	void setLock();
	void unLock();
	void clearOugisMark();
	void setGearType(GearType type);
	void clearGearType();
	Sprite *_gearIcon = nullptr;
	bool _gearSignVisible = true;

	PROP_PTR(Action, _freezeAction, FreezeAction);
	PROP(HudLayer *, _delegate, Delegate);
	void beganAnimation(bool isLock = false);
	void updateCDLabel(float dt);

	static ActionButton *create(const string &szImage);
	static ActionButton *createWithFile(const string &path);

protected:
	void onEnter();
	void onExit();
	bool ccTouchBegan(Touch *touch, Event *event);
	void ccTouchEnded(Touch *touch, Event *event);

	void createFreezeAnimation();
	void clearClick();

	bool containsTouchLocation(Touch *touch);
};
