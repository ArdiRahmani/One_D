#pragma once
#include "Defines.h"

class PauseLayer : public Layer
{
public:
	bool init(RenderTexture *snapshoot);

	Menu *pauseMenu = nullptr;
	Menu *soundMenu = nullptr;
	Menu *shadowMenu = nullptr;
	Layer *exitLayer = nullptr;
	MenuItem *bgm_btn = nullptr;
	MenuItem *voice_btn = nullptr;
	MenuItem *shadow_btn = nullptr;
	Menu *mirrorMenu = nullptr;		   // BlueBtn (ganti mode Shadow Mirror)
	Node *mirrorLabel = nullptr;	   // teks mode, ReggaeOne 12 putih outline hitam

	static PauseLayer *create(RenderTexture *snapshoot);

private:
	void onResume(Ref *sender);
	void onBackToMenu(Ref *sender);
	void onLeft(Ref *sender);
	void onCancel(Ref *sender);
	void onBGM(Ref *sender);
	void onShadows(Ref *sender);
	void onMirrorMode(Ref *sender);
	void refreshMirrorUI();
	void onVoice(Ref *sender);
};
