#include "PauseLayer.h"
#include "GameLayer.h"
#include "CharacterBase.h"
#include "HudLayer.h"

// Gaya teks "AI Mode": font njNaruto ukuran 18, outline hitam 8 arah (sama seperti tombol Gard di GameModeLayer).
// Aktif = oranye (warna teks BGM), nonaktif = abu-abu.
static const char *kAIFont = "Fonts/njNaruto.ttf";
static const float kAISize = 15.0f;
static const ccColor3B kAIOn = ccc3(255, 160, 50);
static const ccColor3B kAIOff = ccc3(128, 128, 128);

static bool isPlayerAIActive()
{
	auto player = getGameLayer()->currentPlayer;
	return player && player->_isAI;
}

bool PauseLayer::init(RenderTexture *snapshoot)
{
	if (!Layer::init())
		return false;

	SimpleAudioEngine::sharedEngine()->stopAllEffects();
	SimpleAudioEngine::sharedEngine()->pauseAllEffects();
	SimpleAudioEngine::sharedEngine()->pauseBackgroundMusic();

	Texture2D *bgTexture = snapshoot->getSprite()->getTexture();
	Sprite *bg = Sprite::createWithTexture(bgTexture);
	bg->setAnchorPoint(Vec2(0, 0));
	bg->setFlipY(true);
	addChild(bg, 0);

	Layer *blend = LayerColor::create(ccc4(0, 0, 0, 150), winSize.width, winSize.height);
	addChild(blend, 1);

	//produce the menu_bar
	Sprite *menu_bar_b = Sprite::create("menu_bar2.png");
	menu_bar_b->setAnchorPoint(Vec2(0, 0));
	FULL_SCREEN_SPRITE(menu_bar_b);
	addChild(menu_bar_b, 2);

	Sprite *menu_bar_t = Sprite::create("menu_bar3.png");
	menu_bar_t->setAnchorPoint(Vec2(0, 0));
	menu_bar_t->setPosition(Vec2(0, winSize.height - menu_bar_t->getContentSize().height));
	FULL_SCREEN_SPRITE(menu_bar_t);
	addChild(menu_bar_t, 2);

	Sprite *pause_title = Sprite::createWithSpriteFrameName("pause_title.png");
	pause_title->setAnchorPoint(Vec2(0, 0));
	pause_title->setPosition(Vec2(2, winSize.height - pause_title->getContentSize().height - 2));
	addChild(pause_title, 3);

	MenuItem *resume_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("resume.png"), nullptr, nullptr, this, menu_selector(PauseLayer::onResume));
	MenuItem *btm_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("btm.png"), nullptr, nullptr, this, menu_selector(PauseLayer::onBackToMenu));

	pauseMenu = Menu::create(resume_btn, btm_btn, nullptr);
	pauseMenu->alignItemsVerticallyWithPadding(26);
	pauseMenu->setPosition(Vec2(winSize.width / 2, winSize.height / 2 + 30));
	addChild(pauseMenu, 3);

	Sprite *surrender_text = Sprite::createWithSpriteFrameName("surrender_tips.png");
	surrender_text->setPosition(Vec2(winSize.width / 2, winSize.height / 2 - 23));
	addChild(surrender_text, 4);

	bgm_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("bgm_on.png"), Sprite::createWithSpriteFrameName("bgm_off.png"), nullptr, this, menu_selector(PauseLayer::onBGM));
	voice_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("voice_on.png"), Sprite::createWithSpriteFrameName("voice_off.png"), nullptr, this, menu_selector(PauseLayer::onVoice));
	soundMenu = Menu::create(bgm_btn, voice_btn, nullptr);
	soundMenu->alignItemsHorizontallyWithPadding(25);
	soundMenu->setPosition(Vec2(pauseMenu->getPositionX(), pauseMenu->getPositionY() - 80));
	addChild(soundMenu, 4);

	// Tombol Preload digantikan oleh toggle "GodMode" (posisi yang sama). preMenu hanya dipakai sebagai titik acuan tata letak.
	preMenu = Menu::create();
	preMenu->setPosition(Vec2(pauseMenu->getPositionX(), preMenu->getPositionY() - 84));
	addChild(preMenu, 4);
	const float godHalfW = CCLabelTTF::create(" GodMode ", kAIFont, kAISize)->getContentSize().width / 2 + 2;

	// Tombol teks bergaya "AI Mode" (njNaruto 15, outline hitam, oranye = aktif / abu-abu = nonaktif).
	// placement 0 -> di kiri Preload (AI Mode)
	// placement 1 -> di kanan Preload (Cooldown)
	// placement 2 -> di bawah GodMode (UnlimitedCoins)
	// placement 3 -> di tengah, posisi bekas Preload (GodMode)
	auto makeTextToggle = [&](const char *text, SEL_MenuHandler selector, int placement, bool active, CCLabelTTF *&outLabel) -> Menu *
	{
		auto probe = CCLabelTTF::create(text, kAIFont, kAISize);
		const Size sz(probe->getContentSize().width + 4, probe->getContentSize().height + 4);

		auto hit = Sprite::create(); // area sentuh kosong seukuran teks
		hit->setContentSize(sz);
		auto item = MenuItemSprite::create(hit, nullptr, nullptr, this, selector);
		if (placement == 0)
		{
			item->setAnchorPoint(Vec2(1, 0.5f));
			item->setPosition(Vec2(preMenu->getPositionX() - godHalfW - 20, preMenu->getPositionY()));
		}
		else if (placement == 3)
		{
			item->setAnchorPoint(Vec2(0.5f, 0.5f));
			item->setPosition(Vec2(preMenu->getPositionX(), preMenu->getPositionY()));
		}
		else if (placement == 2)
		{
			item->setAnchorPoint(Vec2(0.5f, 0.5f));
			item->setPosition(Vec2(preMenu->getPositionX(), preMenu->getPositionY() - 22));
		}
		else
		{
			item->setAnchorPoint(Vec2(0, 0.5f));
			item->setPosition(Vec2(preMenu->getPositionX() + godHalfW + 20, preMenu->getPositionY()));
		}

		static const int kOff[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
		for (auto &o : kOff)
		{
			auto stroke = CCLabelTTF::create(text, kAIFont, kAISize);
			stroke->setColor(ccc3(0, 0, 0));
			stroke->setAnchorPoint(Vec2(0.5f, 0.5f));
			stroke->setPosition(Vec2(sz.width / 2 + o[0], sz.height / 2 + o[1]));
			item->addChild(stroke);
		}
		outLabel = CCLabelTTF::create(text, kAIFont, kAISize);
		outLabel->setAnchorPoint(Vec2(0.5f, 0.5f));
		outLabel->setPosition(Vec2(sz.width / 2, sz.height / 2));
		outLabel->setColor(active ? kAIOn : kAIOff);
		item->addChild(outLabel);

		auto menu = Menu::create(item, nullptr);
		menu->setAnchorPoint(Vec2(0, 0));
		menu->setPosition(Vec2(0, 0));
		addChild(menu, 4);
		return menu;
	};

	// tombol "AI Mode" di kiri tombol Preload
	aiMenu = makeTextToggle(" AI Mode ", menu_selector(PauseLayer::onAIMode), 0, isPlayerAIActive(), aiLabel);

	// tombol "Cooldown" di kanan tombol Preload
	cdMenu = makeTextToggle(" Cooldown ", menu_selector(PauseLayer::onCooldown), 1, ActionButton::s_cooldownOn, cdLabel);

	// tombol "GodMode" di tengah (menggantikan Preload)
	godMenu = makeTextToggle(" GodMode ", menu_selector(PauseLayer::onGodMode), 3, HudLayer::s_godMode, godLabel);

	// tombol "UnlimitedCoins" di bawah GodMode
	ucMenu = makeTextToggle(" UnlimitedCoins ", menu_selector(PauseLayer::onUnlimitedCoins), 2, HudLayer::s_unlimitedCoins, ucLabel);

	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM") == false)
	{
		bgm_btn->selected();
	}
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice") == false)
	{
		voice_btn->selected();
	}

	return true;
}

void PauseLayer::onBGM(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM") == true)
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isBGM", false);
		bgm_btn->selected();
	}
	else
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isBGM", true);
		bgm_btn->unselected();
	}
}

void PauseLayer::onVoice(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice") == true)
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isVoice", false);
		voice_btn->selected();
	}
	else
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isVoice", true);
		voice_btn->unselected();
	}
}

// GodMode aktif    -> HP & MaxHP disimpan lalu diset 2.000.000 (tidak bisa mati)
// GodMode nonaktif -> HP & MaxHP dikembalikan ke nilai sebelum diaktifkan
void PauseLayer::onGodMode(Ref *sender)
{
	auto gameLayer = getGameLayer();
	auto player = gameLayer->currentPlayer;
	if (!player)
		return;

	if (!HudLayer::s_godMode)
	{
		HudLayer::s_savedHP = player->getHP();
		HudLayer::s_savedMaxHP = player->getMaxHP();
		HudLayer::s_godMode = true;
		player->setMaxHPValue(2000000, false);
		player->setHPValue(2000000, false);
	}
	else
	{
		HudLayer::s_godMode = false;
		player->setMaxHPValue(HudLayer::s_savedMaxHP, false);
		player->setHPValue(HudLayer::s_savedHP, false);
	}

	player->updateHpBar();
	gameLayer->setHPLose(player->getHpPercent());

	if (godLabel)
		godLabel->setColor(HudLayer::s_godMode ? kAIOn : kAIOff);
}

// AI Mode aktif   -> pemain dikendalikan AI (doAI)
// AI Mode nonaktif -> doAI dimatikan, pemain dikontrol manual lagi
void PauseLayer::onAIMode(Ref *sender)
{
	auto gameLayer = getGameLayer();
	auto player = gameLayer->currentPlayer;
	if (!player)
		return;

	if (player->_isAI)
	{
		player->unschedule(schedule_selector(CharacterBase::setAI));
		player->_isAI = false;
		if (player->getState() == State::WALK)
			player->idle();
		gameLayer->getHudLayer()->_isAllButtonLocked = false;
	}
	else
	{
		player->unschedule(schedule_selector(CharacterBase::setAI)); // cegah jadwal ganda
		player->doAI();
		gameLayer->getHudLayer()->_isAllButtonLocked = false;
	}

	if (aiLabel)
		aiLabel->setColor(player->_isAI ? kAIOn : kAIOff);
}

// Cooldown aktif    -> cooldown skill1-3 & item berjalan seperti biasa
// Cooldown nonaktif -> skill1-3 & item tanpa cooldown (CD = 0)
void PauseLayer::onCooldown(Ref *sender)
{
	ActionButton::s_cooldownOn = !ActionButton::s_cooldownOn;

	if (!ActionButton::s_cooldownOn)
	{
		auto gameLayer = getGameLayer();
		auto player = gameLayer->currentPlayer;
		if (player)
		{
			// buang cooldown yang sedang berjalan
			player->unschedule(schedule_selector(CharacterBase::enableSkill1));
			player->unschedule(schedule_selector(CharacterBase::enableSkill2));
			player->unschedule(schedule_selector(CharacterBase::enableSkill3));
			player->_isCanSkill1 = true;
			player->_isCanSkill2 = true;
			player->_isCanSkill3 = true;
		}

		auto hud = gameLayer->getHudLayer();
		ActionButton *buttons[] = {hud->skill1Button, hud->skill2Button, hud->skill3Button,
								   hud->item1Button, hud->getItem2Button(), hud->getItem3Button(), hud->getItem4Button()};
		for (auto btn : buttons)
		{
			if (btn)
				btn->reset();
		}

		// Buka kunci ougis (skill4 = LV2, skill5 = LV4) walaupun level belum cukup.
		// Urutannya sama dengan saat naik level (CharacterBase::updateDataByLVOnly).
		if (player)
		{
			if (hud->skill4Button && hud->skill4Button->lockLabel1)
			{
				hud->setCKRLose(false);
				gameLayer->removeOugisMark(1);
			}
			if (hud->skill5Button && hud->skill5Button->lockLabel1)
			{
				hud->setCKRLose(true);
				gameLayer->removeOugisMark(2);
			}
			player->_isCanOugis1 = true;
			player->_isCanOugis2 = true;
		}
	}

	if (cdLabel)
		cdLabel->setColor(ActionButton::s_cooldownOn ? kAIOn : kAIOff);
}

// UnlimitedCoins aktif    -> coin disimpan lalu diset 1.000.000
// UnlimitedCoins nonaktif -> coin dikembalikan ke nilai sebelum diaktifkan
void PauseLayer::onUnlimitedCoins(Ref *sender)
{
	auto gameLayer = getGameLayer();
	auto player = gameLayer->currentPlayer;
	if (!player)
		return;

	auto hud = gameLayer->getHudLayer();

	if (!HudLayer::s_unlimitedCoins)
	{
		HudLayer::s_savedCoin = player->getCoin();
		HudLayer::s_unlimitedCoins = true;
		player->setCoin(1000000);
		hud->coinLabel->setString(to_cstr(1000000));
	}
	else
	{
		HudLayer::s_unlimitedCoins = false;
		player->setCoin(HudLayer::s_savedCoin);
		hud->coinLabel->setString(to_cstr((int)HudLayer::s_savedCoin));
	}

	if (ucLabel)
		ucLabel->setColor(HudLayer::s_unlimitedCoins ? kAIOn : kAIOff);
}

void PauseLayer::onResume(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM"))
	{
		SimpleAudioEngine::sharedEngine()->resumeBackgroundMusic();
	}
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->resumeAllEffects();
	}

	Director::sharedDirector()->popScene();
	getGameLayer()->_isPause = false;
}

void PauseLayer::onBackToMenu(Ref *sender)
{
	pauseMenu->setVisible(false);
	soundMenu->setVisible(false);
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
	exitLayer = Layer::create();

	Sprite *exit_bg = Sprite::createWithSpriteFrameName("confirm_bg.png");
	exit_bg->setPosition(Vec2(winSize.width / 2, winSize.height / 2));

	Sprite *comfirm_title = Sprite::createWithSpriteFrameName("confirm_title.png");
	comfirm_title->setPosition(Vec2(winSize.width / 2, winSize.height / 2 + 38));

	Sprite *surrender_text = Sprite::createWithSpriteFrameName("surrender_text.png");
	surrender_text->setPosition(Vec2(winSize.width / 2, winSize.height / 2 + 8));

	MenuItem *yes_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("yes_btn1.png"), Sprite::createWithSpriteFrameName("yes_btn2.png"), this, menu_selector(PauseLayer::onLeft));
	MenuItem *no_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("no_btn1.png"), Sprite::createWithSpriteFrameName("no_btn2.png"), this, menu_selector(PauseLayer::onCancel));

	Menu *confirm_menu = Menu::create(yes_btn, no_btn, nullptr);
	confirm_menu->alignItemsHorizontallyWithPadding(24);
	confirm_menu->setPosition(Vec2(winSize.width / 2, winSize.height / 2 - 30));

	exitLayer->addChild(exit_bg, 1);
	exitLayer->addChild(confirm_menu, 2);
	exitLayer->addChild(comfirm_title, 2);
	exitLayer->addChild(surrender_text, 2);
	addChild(exitLayer, 500);
}

void PauseLayer::onLeft(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
	getGameLayer()->_isSurrender = true;
	Director::sharedDirector()->popScene();

	getGameLayer()->_isPause = false;
}

void PauseLayer::onCancel(Ref *sender)
{
	pauseMenu->setVisible(true);
	soundMenu->setVisible(true);
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
	exitLayer->removeFromParent();
}

PauseLayer *PauseLayer::create(RenderTexture *snapshoot)
{
	PauseLayer *pl = new PauseLayer();
	if (pl && pl->init(snapshoot))
	{
		pl->autorelease();
		return pl;
	}
	else
	{
		delete pl;
		return nullptr;
	}
}
