#pragma once
#include "Defines.h"

class PauseLayer : public Layer
{
public:
	bool init(RenderTexture *snapshoot);

	Menu *pauseMenu = nullptr;
	Menu *soundMenu = nullptr;
	Menu *preMenu = nullptr;
	Layer *exitLayer = nullptr;
	MenuItem *bgm_btn = nullptr;
	MenuItem *voice_btn = nullptr;
	Menu *aiMenu = nullptr;
	Menu *cdMenu = nullptr;
	CCLabelTTF *cdLabel = nullptr; // label "Cooldown" (oranye = aktif, abu-abu = nonaktif)
	Menu *godMenu = nullptr;
	CCLabelTTF *godLabel = nullptr; // label "GodMode" (oranye = aktif, abu-abu = nonaktif)
	Menu *ucMenu = nullptr;
	CCLabelTTF *ucLabel = nullptr; // label "UnlimitedCoins" (oranye = aktif, abu-abu = nonaktif)
	CCLabelTTF *aiLabel = nullptr; // label depan "AI Mode" (oranye = aktif, abu-abu = nonaktif)

	static PauseLayer *create(RenderTexture *snapshoot);

private:
	void onResume(Ref *sender);
	void onBackToMenu(Ref *sender);
	void onLeft(Ref *sender);
	void onCancel(Ref *sender);
	void onBGM(Ref *sender);
	void onGodMode(Ref *sender);
	void onVoice(Ref *sender);
	void onAIMode(Ref *sender);
	void onCooldown(Ref *sender);
	void onUnlimitedCoins(Ref *sender);
};
