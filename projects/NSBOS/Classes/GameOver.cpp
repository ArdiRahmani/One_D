#include "GameOver.h"
#include "GameLayer.h"
#include "Core/Hero.hpp"
#include "GameMode/GameModeImpl.h"

GameOver::GameOver()
{
	_isWin = false;
	finnalScore = 0;
}

GameOver::~GameOver()
{
	AnimationCache::purgeSharedAnimationCache();
	SpriteFrameCache::sharedSpriteFrameCache()->removeUnusedSpriteFrames();
	TextureCache::sharedTextureCache()->removeUnusedTextures();
}

bool GameOver::init(RenderTexture *snapshoot)
{
	RETURN_FALSE_IF(!Layer::init());

	SimpleAudioEngine::sharedEngine()->stopAllEffects();
	SimpleAudioEngine::sharedEngine()->stopBackgroundMusic(true);

	auto bgTexture = snapshoot->getSprite()->getTexture();
	auto bg = Sprite::createWithTexture(bgTexture);
	bg->setAnchorPoint(Vec2(0, 0));
	bg->setFlipY(true);
	addChild(bg, 0);

	auto blend = LayerColor::create(ccc4(0, 0, 0, 150), winSize.width, winSize.height);
	addChild(blend, 1);

	// produce the menu_bar
	auto menu_bar_b = Sprite::create("menu_bar2.png");
	menu_bar_b->setAnchorPoint(Vec2(0, 0));
	FULL_SCREEN_SPRITE(menu_bar_b);
	addChild(menu_bar_b, 2);

	auto menu_bar_t = Sprite::create("menu_bar3.png");
	menu_bar_t->setAnchorPoint(Vec2(0, 0));
	menu_bar_t->setPosition(Vec2(0, winSize.height - menu_bar_t->getContentSize().height));
	FULL_SCREEN_SPRITE(menu_bar_t);
	addChild(menu_bar_t, 2);

	auto result_title = Sprite::createWithSpriteFrameName("result_title.png");
	result_title->setAnchorPoint(Vec2(0, 0));
	result_title->setPosition(Vec2(2, winSize.height - result_title->getContentSize().height - 2));
	addChild(result_title, 3);

	// gameover_bg.png diambil dari Img/gameover_bg.png, fallback ke atlas
	result_bg = Sprite::create("Img/GameOver.png");
	if (!result_bg)
		result_bg = Sprite::createWithSpriteFrameName("gameover_bg.png");
	result_bg->setScale(0.5f);
	result_bg->setPosition(Vec2(winSize.width / 2, winSize.height / 2 - 6));
	addChild(result_bg, 4);

	auto su = ScaleTo::create(0.2f, 1.0);
	auto call = CallFunc::create(std::bind(&GameOver::listResult, this));
	auto seq = newSequence(su, call);
	result_bg->runAction(seq);

	return true;
}

void GameOver::listResult()
{
	if (getGameLayer()->_isHardCoreGame)
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/battle_over1.ogg");

	else
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/battle_over.ogg");

	auto currPlayer = getGameLayer()->currentPlayer;
	// Gambar half.png, daftar flipX, dan alias gambar diatur dari Lua (lua/Hook/GameOver.lua)
	const string unitName = currPlayer->getName();
	string halfPath = GameOverRegistry::halfPath(unitName);
	if (!FileUtils::sharedFileUtils()->isFileExist(halfPath.c_str()))
	{
		CCLOG("[GameOver] %s tidak ada, pakai gambar %s sendiri", halfPath.c_str(), unitName.c_str());
		halfPath = GameOverRegistry::ownHalfPath(unitName);
	}

	// ===== Variabel layout =====
	const Size bgSize    = result_bg->getContentSize();
	const float bgLeft   = winSize.width / 2 - bgSize.width / 2;
	const float bgRight  = winSize.width / 2 + bgSize.width / 2;
	const float bgBottom = result_bg->getPositionY() - bgSize.height / 2;

	// ukuran list_bg dibaca dari sprite
	auto probe = Sprite::createWithSpriteFrameName("list_bg.png");
	const float listW = probe->getContentSize().width;
	const float listH = probe->getContentSize().height;

	// Satu list_bg memuat 5 baris. Kalau satu tim lebih dari 5 hero (Chaos 10 VS 10), tiap tim
	// memakai DUA list_bg (Konoha + Konoha2 di kiri, Akatsuki + Akatsuki2 di kanan) dan seluruh
	// layout diperkecil lewat setScale supaya muat di dalam result_bg.
	static constexpr int kRowsPerList = 5;
	int konohaTotal = 0, akatsukiTotal = 0;
	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (hero->isClone() || hero->isSummon() || hero->isKugutsu() || hero->isGuardian())
			continue;
		if (Cheats >= kMaxCheats && hero->isNotPlayer())
			continue;
		if (hero->isKonohaGroup())
			konohaTotal++;
		else
			akatsukiTotal++;
	}
	const int listsPerTeam = std::max(konohaTotal, akatsukiTotal) > kRowsPerList ? 2 : 1;

	// ===== Half karakter, di tengah =====
	// Skala half diatur di lua/Hook/Portrait.lua; Chaos TIDAK mengubahnya lagi.
	auto half = Sprite::create(halfPath.c_str());
	const float halfScale = GameOverRegistry::halfScale(unitName);
	half->setScale(halfScale);

	if (GameOverRegistry::isFlipX(unitName))
		half->setFlipX(true);

	half->setAnchorPoint(Vec2(0, 0));
	half->setPosition(Vec2(
		winSize.width / 2 - half->getContentSize().width * halfScale / 2,
		bgBottom + 5 // naik supaya ada ruang untuk gambar Defeat di bawahnya
	));
	addChild(half, 5);

	// Chaos: list_bg ditumpuk ke BAWAH (Konoha di atas Konoha2, Akatsuki di atas Akatsuki2),
	// bukan bersebelahan. Tinggi dua list diskalakan supaya muat di antara dasar list asli
	// (bgBottom + 58) dan tepi atas result_bg.
	const float innerGap = 2.0f;
	const float listBottom = bgBottom + 58;
	float layoutScale = 1.0f;
	if (listsPerTeam > 1)
	{
		const float availH = (bgBottom + bgSize.height - 6.0f) - listBottom - innerGap * (listsPerTeam - 1);
		layoutScale = availH / (listH * listsPerTeam);
		layoutScale = std::max(0.4f, std::min(1.0f, layoutScale));
	}

	// Lebar satu grup list (satu kolom: list ditumpuk) setelah diskalakan
	const float scaledListW = listW * layoutScale;
	const float scaledListH = listH * layoutScale;
	const float groupW = scaledListW;
	const float konohaX   = bgLeft + 2;
	const float akatsukiX = bgRight - groupW - 2; // geser ke kanan

	// Buat node tiap list_bg. Isi list (avatar, angka, gear) ditambahkan ke node ini dengan
	// koordinat lokal (tanpa skala), sehingga ikut diskalakan otomatis.
	// Urutan: [0] = list atas (Konoha / Akatsuki), [1] = list bawahnya (Konoha2 / Akatsuki2).
	auto createLists = [&](float groupX) -> std::vector<Node *>
	{
		std::vector<Node *> result;
		for (int k = 0; k < listsPerTeam; k++)
		{
			// list terakhir paling bawah (dasar = listBottom), list sebelumnya di atasnya
			const float y = listBottom + (listsPerTeam - 1 - k) * (scaledListH + innerGap);
			auto listNode = Node::create();
			listNode->setPosition(Vec2(groupX, y));
			listNode->setScale(layoutScale);
			addChild(listNode, 5);

			auto bg = Sprite::createWithSpriteFrameName("list_bg.png");
			bg->setAnchorPoint(Vec2(0, 0));
			bg->setPosition(Vec2(0, 0));
			listNode->addChild(bg, 0);
			result.push_back(listNode);
		}
		return result;
	};

	// KONOHA LIST BG (Konoha, Konoha2) - KIRI
	auto konohaLists = createLists(konohaX);
	// AKATSUKI LIST BG (Akatsuki, Akatsuki2) - KANAN
	auto akatsukiLists = createLists(akatsukiX);

	int _hour = getGameLayer()->_minute / 60;
	int _minute = getGameLayer()->_minute % 60;

	// TIME - di bawah list Konoha
	auto timeBG = Sprite::createWithSpriteFrameName("time_bg.png");
	timeBG->setAnchorPoint(Vec2(0, 0));
	timeBG->setPosition(Vec2(
		konohaX + (groupW - timeBG->getContentSize().width) / 2,
		bgBottom + 5
	));
	addChild(timeBG, 6);

	auto tempTime = format(
		"{:02d}:{:02d}:{:02d}",
		_hour, _minute, getGameLayer()->_second
	);

	auto gameClock = CCLabelBMFont::create(tempTime.c_str(), Fonts::Default);
	gameClock->setAnchorPoint(Vec2(0.5f, 0));
	gameClock->setPosition(Vec2(
		timeBG->getPositionX() + timeBG->getContentSize().width / 2,
		timeBG->getPositionY() + 4
	));
	gameClock->setScale(0.48f);
	addChild(gameClock, 7);

	uint32_t _totalSecond =
		getGameLayer()->_minute * 60 + getGameLayer()->_second;

	float resultScore = 0;
	uint32_t killDead =
		currPlayer->getKillNum() - currPlayer->_deadNum;

	// Hasil SELALU ditampilkan. Kalau data tidak valid, hanya penyimpanan koin/rekor yang dilewati.
	bool recordValid = true;

	// Selisih waktu hanya dicatat ke log; tidak lagi memblokir penyimpanan koin / menang / kalah.
	if (_totalSecond != getGameLayer()->getTotalTime())
		CCLOG("[GameOver] waktu tidak sinkron (%u != %u), tetap disimpan", _totalSecond, getGameLayer()->getTotalTime());

	if (getGameLayer()->_isHardCoreGame)
	{
		if (_totalSecond > 900)
			resultScore = ((killDead / (_totalSecond / 60.0f)) / 3) * 100;
		else
			resultScore = ((killDead - ((_totalSecond / 60.0f - 15) * 3)) / 45) * 100;
	}
	else
	{
		if (_totalSecond > 600)
			resultScore = ((killDead / (_totalSecond / 60.0f)) / 4) * 100;
		else
			resultScore = ((killDead - ((_totalSecond / 60.0f - 10) * 4)) / 40) * 100;
	}

	// Menang terlalu cepat (< 65 detik): tetap tampil, tapi tidak disimpan
	// Batas minimal durasi menang agar dihitung. 0 = nonaktif. Ubah ke 65 untuk mengaktifkan lagi.
	static constexpr uint32_t kMinWinSeconds = 0;
	if (_isWin && _totalSecond < kMinWinSeconds)
	{
		CCLOG("[GameOver] record dilewati: menang terlalu cepat (%u detik < %u)", _totalSecond, kMinWinSeconds);
		recordValid = false;
	}

	int konohaIndex = 0;
	int akatsukiIndex = 0;

	uint32_t konohaKill = 0;
	uint32_t akatsukiKill = 0;

	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (hero->isClone() ||
			hero->isSummon() ||
			hero->isKugutsu() ||
			hero->isGuardian())
		{
			continue;
		}

		if (Cheats >= kMaxCheats)
		{
			if (hero->isNotPlayer())
				continue;
		}

		if (hero->_isControlled)
		{
			hero->_isControlled = false;

			if (hero->_isPossessed)
			{
				hero->_isPossessed = false;
				hero->changeGroup();
			}
		}

		// Img/Result/<Hero>_small.png (file, seperti half.png); fallback ke frame plist
		auto avator_small = createIconFileSprite(IconRegistry::Small, hero->getName());
		avator_small->setAnchorPoint(Vec2(0, 0));
		avator_small->setScale(iconScale(IconRegistry::Small, hero->getName()));

		uint32_t realKillNum = hero->getKillNum();

		auto killNum = CCLabelBMFont::create(
			to_cstr(realKillNum), Fonts::Default
		);
		killNum->setScale(0.3f);

		auto deadNum = CCLabelBMFont::create(
			to_cstr(hero->_deadNum), Fonts::Default
		);
		deadNum->setScale(0.3f);

		auto flogNum = CCLabelBMFont::create(
			to_cstr(hero->_flogNum), Fonts::Default
		);
		flogNum->setScale(0.3f);

		// Pilih list_bg (Konoha/Akatsuki, lalu list ke-1 atau ke-2) dan baris di dalamnya
		const bool isKonoha = hero->isKonohaGroup();
		auto &teamLists = isKonoha ? konohaLists : akatsukiLists;
		int &teamIndex = isKonoha ? konohaIndex : akatsukiIndex;
		if (isKonoha)
			konohaKill += realKillNum;
		else
			akatsukiKill += realKillNum;

		const int listIdx = std::min(teamIndex / kRowsPerList, (int)teamLists.size() - 1);
		const int row = teamIndex - listIdx * kRowsPerList;
		teamIndex++;
		Node *listNode = teamLists[listIdx];

		// koordinat lokal di dalam list_bg (baris pertama 104 di atas dasar list, tiap baris turun 25)
		const float posX = 0;
		const float posY = 104 - row * 25;

		avator_small->setPosition(Vec2(posX, posY));

		killNum->setPosition(Vec2(
			posX + 44,
			posY + avator_small->getContentSize().height * avator_small->getScale() / 2
		));

		deadNum->setPosition(Vec2(
			posX + 68,
			posY + avator_small->getContentSize().height * avator_small->getScale() / 2
		));

		flogNum->setPosition(Vec2(
			posX + 94,
			posY + avator_small->getContentSize().height * avator_small->getScale() / 2
		));

		if (hero->getGearArray().size() > 0)
		{
			int j = 0;

			for (auto gear : hero->getGearArray())
			{
				auto gearIcon = Sprite::createWithSpriteFrameName(
					format("gear_{:02d}.png", (int)gear).c_str()
				);

				gearIcon->setPosition(Vec2(
					flogNum->getPositionX() + 22 + j * 19,
					flogNum->getPositionY() - 1
				));

				gearIcon->setScale(0.5f);
				listNode->addChild(gearIcon, 2);
				j++;
			}
		}

		listNode->addChild(avator_small, 2);
		listNode->addChild(killNum, 2);
		listNode->addChild(deadNum, 2);
		listNode->addChild(flogNum, 2);
	}

	if (_totalSecond > 900 && getGameLayer()->_isSurrender)
	{
		if (currPlayer->getGroup() == Group::Konoha)
		{
			if (konohaKill > akatsukiKill)
				_isWin = true;
		}
		else
		{
			if (akatsukiKill > konohaKill)
				_isWin = true;
		}
	}

	if (Cheats < kMaxCheats)
	{
		// Verify that the game total kills is valid
		// Checksum kill hanya dicatat ke log. Dulu selisih kecil (kill dari summon/clone/puppet
		// yang sudah dealloc) membuat recordValid=false sehingga koin & menang tidak tersimpan.
		if ((akatsukiKill + konohaKill) != getGameLayer()->getTotalKills())
			CCLOG("[GameOver] checksum kill beda (%u != %u), tetap disimpan", akatsukiKill + konohaKill, getGameLayer()->getTotalKills());

		uint32_t realKillNum = currPlayer->getKillNum();

		string tempReward = getGameLayer()->_isHardCoreGame ? "FDDD\24" : "ONNN\24";
		KTools::decode(tempReward);

		uint32_t coins = KTools::readCoinFromSQL();
		uint32_t rewardNum;
		if (_isWin)
			rewardNum = realKillNum * 75 + to_int(tempReward.c_str());
		else
			rewardNum = realKillNum * 50;

		// COIN - di bawah list Akatsuki
		auto coinBG = Sprite::createWithSpriteFrameName("coin_bg.png");
		coinBG->setAnchorPoint(Vec2(0, 0));
		coinBG->setPosition(Vec2(
			akatsukiX + (groupW - coinBG->getContentSize().width) / 2,
			bgBottom + 5
		));
		addChild(coinBG, 6);

		auto adExtra = Sprite::createWithSpriteFrameName("adExtra.png");
		adExtra->setAnchorPoint(Vec2(0.5f, 0));
		adExtra->setPosition(Vec2(coinBG->getPositionX() + 70, coinBG->getPositionY() + 22));
		addChild(adExtra, 7);

		const char *extraCoin;
		uint32_t tempCoin;
		if (_isWin)
		{
			string tempEtra = "idd4";
			KTools::decode(tempEtra);
			tempCoin = rewardNum + coins + to_int(tempEtra.c_str());
			extraCoin = "+500";
		}
		else
		{
			tempCoin = rewardNum + coins;
			extraCoin = "+0";
		}

		if (recordValid)
			KTools::saveToSQLite("GameRecord", "coin", std::to_string(tempCoin).c_str(), false);
		else
			CCLOG("[GameOver] koin tidak disimpan (recordValid=false)");

		auto extraLabel = CCLabelBMFont::create(extraCoin, Fonts::Yellow);
		extraLabel->setScale(0.5f);
		extraLabel->setAnchorPoint(Vec2(0.5f, 0));
		extraLabel->setPosition(Vec2(coinBG->getPositionX() + 68, coinBG->getPositionY() + 3));
		addChild(extraLabel, 7);

		auto rewardCoin = to_cstr(rewardNum);
		auto rewardLabel = CCLabelBMFont::create(rewardCoin, Fonts::Yellow);
		rewardLabel->setAnchorPoint(Vec2(0.5f, 0));
		rewardLabel->setPosition(Vec2(coinBG->getPositionX() + 28, coinBG->getPositionY() + 3));
		rewardLabel->setScale(0.55f);
		addChild(rewardLabel, 7);
	}

	const char *imgSrc = nullptr;
	bool isEnableSROrBetter = getGameLayer()->_isHardCoreGame && getGameLayer()->_isRandomChar && !getGameLayer()->_enableGear;

	if (_isWin)
	{
		if (resultScore >= 140 && isEnableSROrBetter)
			imgSrc = "result_SSSR.png";
		else if (resultScore >= 120 && isEnableSROrBetter)
			imgSrc = "result_SSR.png";
		else if (resultScore >= 100 && isEnableSROrBetter)
			imgSrc = "result_SR.png";
		else if (resultScore >= 140)
			imgSrc = "result_SSS.png";
		else if (resultScore >= 120)
			imgSrc = "result_SS.png";
		else if (resultScore >= 100)
			imgSrc = "result_S.png";
		else if (resultScore >= 80)
			imgSrc = "result_A.png";
		else if (resultScore >= 60)
			imgSrc = "result_B.png";
		else
			imgSrc = "result_C.png";
	}
	else if (!_isWin)
	{
		imgSrc = "result_Defeat.png";
	}

	if (imgSrc)
	{
		// DEFEAT / RANK - di bawah half
		auto recordSprite = Sprite::createWithSpriteFrameName(imgSrc);
		recordSprite->setAnchorPoint(Vec2(0, 0));

		const float rankScale = 0.8f; // tinggi area bawah cuma +-26, jadi dikecilkan
		recordSprite->setScale(rankScale);
		recordSprite->setPosition(Vec2(
			winSize.width / 2 - recordSprite->getContentSize().width * rankScale / 2,
			bgBottom + 5
		));
		addChild(recordSprite, 7);

		if (_isWin && getGameLayer()->_isHardCoreGame)
		{
			// finnalScore = resultScore + float(currPlayer->_flogNum) / 100;
			// auto recordString = format("{0.2f}Pts", finnalScore);
			// auto recordScore = CCLabelBMFont::create(recordString.c_str(), Fonts::Default);
			// recordScore->setAnchorPoint(Vec2(1, 0.5f));
			// recordScore->setPosition(Vec2(recordSprite->getPositionX() + recordSprite->getContentSize().width, recordSprite->getPositionY() - 7));
			// recordScore->setScale(0.35f);
			// addChild(recordScore, 10);

			// upload_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("upload_btn.png"), Sprite::createWithSpriteFrameName("upload_btn.png"), nullptr, this, menu_selector(GameOver::onUPloadBtn));
			// Menu *upMenu = Menu::create(upload_btn, nullptr);
			// upload_btn->setAnchorPoint(Vec2(1.0, 0));
			// upMenu->setPosition(Vec2(winSize.width / 2 + result_bg->getContentSize().width / 2 - 14, winSize.height / 2 + result_bg->getContentSize().height / 2 - 62));
			// addChild(upMenu, 7);

			// detailRecord = format("{:02d}:{:02d},{},{},{}", _minute, getGameLayer()->_second, currPlayer->getKillNum(), currPlayer->_deadNum, currPlayer->_flogNum);
		}
		if (!(Cheats < kMaxCheats && recordValid))
			CCLOG("[GameOver] W/L tidak disimpan (Cheats=%d recordValid=%d)", Cheats, (int)recordValid);
		if (Cheats < kMaxCheats && recordValid)
		{
			// Nama catatan (mis. SageNaruto -> Naruto) diatur dari Lua: GameOver.record
			resultChar = GameOverRegistry::recordName(currPlayer->getName());

			if (_isWin)
			{
				int winNum = KTools::readWinNumFromSQL(resultChar.c_str());
				if (resultScore >= 140)
					winNum += 3;
				else if (resultScore >= 120)
					winNum += 2;
				else
					winNum += 1;

				auto realWin = std::to_string(winNum);
				KTools::saveSQLite("CharRecord", "name", resultChar.c_str(), "column1", realWin, false);
				CCLOG("[GameOver] win %s -> %s (baca ulang: %d)", resultChar.c_str(), realWin.c_str(), KTools::readWinNumFromSQL(resultChar.c_str()));

				if (getGameLayer()->_isRandomChar && resultScore >= 120)
				{
					// FIX: sama seperti guard di listResult() -- _isControlled dipakai bareng oleh
					// stun-lock Mimosa, jadi changeGroup() cuma boleh jalan kalau memang possession Ino asli.
					if (currPlayer->_isControlled)
					{
						currPlayer->_isControlled = false;
						if (currPlayer->_isPossessed)
						{
							currPlayer->_isPossessed = false;
							currPlayer->changeGroup();
						}
					}

					for (auto hero : getGameLayer()->_CharacterArray)
					{
						if (hero->isClone() ||
							hero->isPlayer() ||
							hero->isSummon() ||
							hero->isKugutsu() ||
							hero->isGuardian())
						{
							continue;
						}

						if (hero->_isControlled)
						{
							hero->_isControlled = false;
							if (hero->_isPossessed)
							{
								hero->_isPossessed = false;
								hero->changeGroup();
							}
						}

						if (hero->getGroup() == currPlayer->getGroup())
						{
							int winNum2 = KTools::readWinNumFromSQL(hero->getName().c_str());
							if (resultScore >= 140)
								winNum2 += 2;
							else
								winNum2 += 1;

							auto realWin2 = std::to_string(winNum2);
							KTools::saveSQLite("CharRecord", "name", hero->getName().c_str(), "column1", realWin2, false);
						}
					}
				}

				auto bestTime = KTools::readSQLite("CharRecord", "name", resultChar.c_str(), "column3");
				if (bestTime.empty())
				{
					KTools::saveSQLite("CharRecord", "name", resultChar.c_str(), "column3", tempTime, false);
				}
				else
				{
					int recordHour = to_int(bestTime.substr(0, 2).c_str());
					int recordMinute = to_int(bestTime.substr(3, 2).c_str());
					int recordSecond = to_int(bestTime.substr(6, 2).c_str());

					int recordTime = recordHour * 60 * 60 + recordMinute * 60 + recordSecond;
					int currentTime = getGameLayer()->_minute * 60 + getGameLayer()->_second;
					bool isNewRecord = currentTime < recordTime;

					if (isNewRecord)
					{
						KTools::saveSQLite("CharRecord", "name", resultChar.c_str(), "column3", tempTime, false);
					}
				}
			}
			else
			{
				// Kalah: tambah jumlah kalah (column2) di baris catatan yang sama
				int loseNum = KTools::readLoseNumFromSQL(resultChar.c_str()) + 1;
				KTools::saveSQLite("CharRecord", "name", resultChar.c_str(), "column2", std::to_string(loseNum), false);
				CCLOG("[GameOver] lose %s -> %d (baca ulang: %d)", resultChar.c_str(), loseNum, KTools::readLoseNumFromSQL(resultChar.c_str()));
			}
		}
	}

	// auto version = CCLabelBMFont::create(Cheats < kMaxCheats ? GAMEOVER_VER : GAMEOVER_VER, Fonts::Default);
	auto version = CCLabelBMFont::create(GAMEOVER_VER, Fonts::Default);
	version->setPosition(Vec2(bgLeft + 16, bgBottom + 6));
	version->setScale(0.3f);
	addChild(version, 5);

	MenuItem *btm_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("close_btn1.png"), Sprite::createWithSpriteFrameName("close_btn2.png"), nullptr, this, menu_selector(GameOver::onBackToMenu));
	Menu *overMenu = Menu::create(btm_btn, nullptr);
	overMenu->setPosition(Vec2(winSize.width / 2 + result_bg->getContentSize().width / 2 - 12, winSize.height / 2 + result_bg->getContentSize().height / 2 - 18));
	addChild(overMenu, 7);

	getGameLayer()->_isSurrender = false;

	getGameModeHandler()->onGameOver();
}

void GameOver::onUPloadBtn(Ref *sender)
{
	auto tip = CCTips::create("ServerMainten");
	addChild(tip, 5000);
}

void GameOver::onBackToMenu(Ref *sender)
{
	if (!exitLayer)
	{
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
		exitLayer = Layer::create();

		auto exit_bg = Sprite::createWithSpriteFrameName("confirm_bg.png");
		exit_bg->setPosition(Vec2(winSize.width / 2, winSize.height / 2));

		auto comfirm_title = Sprite::createWithSpriteFrameName("confirm_title.png");
		comfirm_title->setPosition(Vec2(winSize.width / 2, winSize.height / 2 + 38));

		auto btm_text = Sprite::createWithSpriteFrameName("btm_text.png");
		btm_text->setPosition(Vec2(winSize.width / 2, winSize.height / 2 + 8));

		MenuItem *yes_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("yes_btn1.png"), Sprite::createWithSpriteFrameName("yes_btn2.png"), this, menu_selector(GameOver::onLeft));
		MenuItem *no_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("no_btn1.png"), Sprite::createWithSpriteFrameName("no_btn2.png"), this, menu_selector(GameOver::onCancel));

		Menu *confirm_menu = Menu::create(yes_btn, no_btn, nullptr);
		confirm_menu->alignItemsHorizontallyWithPadding(24);
		confirm_menu->setPosition(Vec2(winSize.width / 2, winSize.height / 2 - 30));

		exitLayer->addChild(exit_bg, 1);
		exitLayer->addChild(confirm_menu, 2);
		exitLayer->addChild(comfirm_title, 2);
		exitLayer->addChild(btm_text, 2);
		addChild(exitLayer, 500);
	}
}

void GameOver::onLeft(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");

	getGameLayer()->_isExiting = true;
	Director::sharedDirector()->popScene();
}

void GameOver::onCancel(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
	exitLayer->removeFromParent();
	exitLayer = nullptr;
}

GameOver *GameOver::create(RenderTexture *snapshoot)
{
	GameOver *pl = new GameOver();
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
