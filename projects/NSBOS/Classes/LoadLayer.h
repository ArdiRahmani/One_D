#pragma once
#include "BGLayer.h"
#include "GameLayer.h"
#include "HudLayer.h"

class CharacterBase;
class Hero;

class LoadLayer : public Layer
{
public:
	LoadLayer();

	bool init();

	int loadNum;

	PROP_PTR(GameLayer, _gameLayer, GameLayer);
	PROP_PTR(BGLayer, _bgLayer, BGLayer);
	PROP_PTR(HudLayer, _hudLayer, HudLayer);

	bool _isHardCoreMode;
	bool _enableGear;
	bool _enableGuardian;

	void preloadAudio();
	void preloadIMG();
	void playBGM(float dt);
	void onLoadFinish(float dt);

	CREATE_FUNC(LoadLayer);
	static void perloadCharIMG(const string &name);
	static void unloadCharIMG(CharacterBase *player);
	static void unloadCharIMGByName(const string &name, bool unloadOgg);
	// Aset hero "assist" (<e type="setSpawn">) yang bukan peserta match: dimuat saat dibutuhkan,
	// dilepas semua di GameLayer::onLeft lewat unloadAssistIMG(). Aman dipanggil berulang.
	// loadAssistIMG menambah hitungan pakai; releaseAssistIMG menguranginya dan, kalau habis serta aset
	// itu dimuat oleh assist (bukan peserta match), langsung dilepas. unloadAssistIMG = sapu bersih di akhir game.
	static bool loadAssistIMG(const string &name);
	static void releaseAssistIMG(const string &name);
	static void unloadAssistIMG();
	static void unloadAllCharsIMG(const vector<Hero *> &players);

private:
	void setLoadingAnimation(const char *player, int index);

	vector<string> loadVector;
};
