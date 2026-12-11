#include <map>
#include "LoadLayer.h"
#include "GameMode/GameModeImpl.h"
#include "Data/UnitDefines.h"
#include "CrashHandler.h"
#ifdef __ANDROID__
#include <android/log.h>
#endif

LoadLayer::LoadLayer()
{
	loadNum = 0;
	_hudLayer = nullptr;
	_bgLayer = nullptr;
	_hudLayer = nullptr;
	_isHardCoreMode = true;
	_enableGear = true;
	_enableGuardian = true;
}

bool LoadLayer::init()
{
	if (!Layer::init())
		return false;

	// produce the menu_bar
	Sprite *menu_bar_b = Sprite::create("menu_bar2.png");
	menu_bar_b->setAnchorPoint(Vec2(0, 0));
	FULL_SCREEN_SPRITE(menu_bar_b);
	addChild(menu_bar_b, 2);

	Sprite *menu_bar_t = Sprite::create("menu_bar3.png");
	menu_bar_t->setAnchorPoint(Vec2(0, 0));
	menu_bar_t->setPosition(Vec2(0, winSize.height - menu_bar_t->getContentSize().height));
	FULL_SCREEN_SPRITE(menu_bar_t);
	addChild(menu_bar_t, 2);

	Sprite *loading_title = Sprite::createWithSpriteFrameName("loading_title.png");
	loading_title->setAnchorPoint(Vec2(0, 0));
	loading_title->setPosition(Vec2(2, winSize.height - loading_title->getContentSize().height - 2));
	addChild(loading_title, 3);

	// produce the cloud
	Sprite *cloud_left = Sprite::createWithSpriteFrameName("cloud.png");
	cloud_left->setPosition(Vec2(0, 15));
	cloud_left->setFlipX(true);
	cloud_left->setFlipY(true);
	cloud_left->setAnchorPoint(Vec2(0, 0));
	addChild(cloud_left, 1);

	auto cmv1 = MoveBy::create(1, Vec2(-15, 0));
	auto cseq1 = RepeatForever::create(newSequence(cmv1, cmv1->reverse()));
	cloud_left->runAction(cseq1);

	Sprite *cloud_right = Sprite::createWithSpriteFrameName("cloud.png");
	cloud_right->setPosition(Vec2(winSize.width - cloud_right->getContentSize().width,
								  winSize.height - (cloud_right->getContentSize().height + 15)));
	cloud_right->setAnchorPoint(Vec2(0, 0));
	addChild(cloud_right, 1);

	auto cmv2 = MoveBy::create(1, Vec2(15, 0));
	auto cseq2 = RepeatForever::create(newSequence(cmv2, cmv2->reverse()));
	cloud_right->runAction(cseq2);

	const auto &gd = getGameModeHandler()->getGameData();
	_enableGear = gd.enableGear;
	_enableGuardian = gd.enableGuardian;
	_isHardCoreMode = gd.isHardCore;

	return true;
}

void LoadLayer::preloadIMG()
{
	auto herosDataVector = getGameModeHandler()->getHerosArray();
	int count = herosDataVector.size();
	if (count == 2) // 1v1
		count = 0;
	else if (count == 4) // 2v2
		count = 2;
	else if (count == 6) // 3v3
		count = 3;
	else if (count == 8) // 4v4
		count = 4;
	else if (count == 10) // 5v5
		count = 5;
	else if (count == 20) // Chaos 10v10 (tetap 5 slot animasi loading)
		count = 5;

	int i = 0;
	for (const auto &data : herosDataVector)
	{
		auto name = data.name;
		if (std::find(loadVector.begin(), loadVector.end(), name) == loadVector.end())
		{
			perloadCharIMG(name.c_str());
			loadVector.push_back(name);
		}

		if (i == 0 || (i < count && _enableGear))
			setLoadingAnimation(name.c_str(), i);
		i++;
	}

	if (_isHardCoreMode && _enableGuardian)
	{
		addSprites(kGuardian_Juubi);
		KTools::prepareFileOGG(GuardianEnum::Juubi);
	}
	addSprites(kFlog_Kotetsu);
	addSprites(kFlog_FemalePain);

	addSprites(kFlog_Izumo);
	addSprites(kFlog_Kakashi);

	addSprites(kFlog_Pain);
	addSprites(kFlog_Obito);

	KTools::prepareFileOGG("Effect");
	KTools::prepareFileOGG("Ougis");

	setRand();
	int num = rand() % 3 + 1;
	Sprite *tips = Sprite::createWithSpriteFrameName(format("tip{}.png", num).c_str());
	tips->setPosition(Vec2(winSize.width / 2, winSize.height / 2));
	addChild(tips);

	Sprite *loading = Sprite::createWithSpriteFrameName("loading_font.png");
	loading->setPosition(Vec2(winSize.width - 120, 45));
	auto fade = FadeOut::create(1.0f);
	auto fadeseq = RepeatForever::create(newSequence(fade, fade->reverse()));
	addChild(loading);
	loading->runAction(fadeseq);

	scheduleOnce(schedule_selector(LoadLayer::playBGM), 1.0f);
	scheduleOnce(schedule_selector(LoadLayer::onLoadFinish), 3.0f);
}

// Aset tambahan per karakter yang didaftarkan dari Lua (lua/Hook/Assets.lua, tabel `Assets`).
// unload == false: addSprites + prepareFileOGG; unload == true: removeSprites + prepareFileOGG(.., true).
static void applyLuaCharAssets(const string &name, bool unload)
{
	const auto *entries = AssetRegistry::find(name);
	if (entries == nullptr)
		return;

	for (const auto &e : *entries)
	{
		if (e.kind == AssetRegistry::Ogg)
		{
			KTools::prepareFileOGG(e.value, unload);
			continue;
		}

		auto path = AssetRegistry::plistPath(e);
		// Plist yang tidak ada dilewati (memuat/menghapus plist kosong bisa crash di SpriteFrameCache)
		if (!FileUtils::sharedFileUtils()->isFileExist(path.c_str()))
		{
			CCLOG("[Assets] plist tidak ditemukan untuk %s: %s", name.c_str(), path.c_str());
			continue;
		}

		if (unload)
			removeSprites(path);
		else
			addSprites(path);
	}
}

// Memuat semua plist skill hero yang ada: <Nama>_Skill.plist, lalu <Nama>_Skill2.plist,
// <Nama>_Skill3.plist, ... sampai kMaxSkillPlists. File yang tidak ada dilewati (urutan boleh
// bolong, mis. hanya Skill dan Skill3). Hero baru dengan Skill4/Skill5 otomatis ikut termuat.
static void addSkillPlists(const string &name)
{
	constexpr int kMaxSkillPlists = 9;

	for (int i = 1; i <= kMaxSkillPlists; i++)
	{
		string suffix = "_Skill";
		if (i > 1)
			suffix += std::to_string(i);

		auto path = format("Unit/Ninja/{}/{}{}.plist", name, name, suffix);
		if (FileUtils::sharedFileUtils()->isFileExist(path.c_str()))
			addSprites(path);
	}
}

void LoadLayer::perloadCharIMG(const string &name)
{
	Texture2D::PVRImagesHavePremultipliedAlpha(true);

	// <Nama>_Skill.plist, <Nama>_Skill2.plist, <Nama>_Skill3.plist, ... (yang ada saja)
	addSkillPlists(name);

	KTools::prepareFileOGG(name);

	auto path = format("Unit/Ninja/{}/{}.plist", name, name);
	addSprites(path);
	// Add extra sprites
	if (name == HeroEnum::Jiraiya)
	{
		addSprites(mk_ninja_plist("SageJiraiya"));
		KTools::prepareFileOGG(HeroEnum::SageJiraiya);
	}	
	else if (name == HeroEnum::Kankuro)
	{
		addSprites(mk_kugutsu_plist("Karasu"));
		addSprites(mk_kugutsu_plist("Sanshouuo"));
		addSprites(mk_kugutsu_plist("Saso"));
	}
	else if (name == HeroEnum::Chiyo)
	{
		addSprites(mk_kugutsu_plist("Parents"));
	}
	else if (name == HeroEnum::Kakuzu)
	{
		addSprites(mk_kugutsu_plist("MaskRaiton"));
		addSprites(mk_kugutsu_plist("MaskFuton"));
		addSprites(mk_kugutsu_plist("MaskKaton"));
	}
	else if (name == HeroEnum::Naruto)
	{
		addSprites(mk_ninja_plist("RikudoNaruto"));
		addSprites(mk_ninja_plist("SageNaruto"));
		addSprites(mk_kuchiyose_plist("Kurama"));
		KTools::prepareFileOGG(HeroEnum::SageNaruto);
		KTools::prepareFileOGG(HeroEnum::RikudoNaruto);
	}
	else if (name == HeroEnum::Lee)
	{
		addSprites(mk_ninja_plist("RockLee"));
	}
	else if (name == HeroEnum::Tsunade)
	{
		addSprites(mk_kuchiyose_plist("Slug"));
	}
	else if (name == HeroEnum::Kakashi)
	{
		addSprites(mk_kuchiyose_plist("DogWall"));
	}
	else if (name == HeroEnum::Deidara)
	{
		addSprites(mk_kuchiyose_plist("Centipede"));
	}
	else if (name == HeroEnum::Pain)
	{
		addSprites(mk_ninja_plist("AnimalPath"));
		addSprites(mk_ninja_plist("AsuraPath"));
		addSprites(mk_ninja_plist("NarakaPath"));
		// addSprites(mk_ninja_plist("HumanPath"));
		// addSprites(mk_ninja_plist("PertaPath"));
		addSprites(mk_ninja_plist("Nagato"));
		KTools::prepareFileOGG(HeroEnum::Nagato);
	}
	else if (name == HeroEnum::Sasuke)
	{
		addSprites(mk_ninja_plist("ImmortalSasuke"));
		KTools::prepareFileOGG(HeroEnum::ImmortalSasuke);
	}
	else if (name == HeroEnum::Kiba)
	{
		addSprites(mk_kuchiyose_plist("Akamaru"));
	}

	// Aset tambahan dari Lua, mis. Guy -> Guy8Gates.plist + Guy8Gates_Skill.plist + suara Guy8Gates
	applyLuaCharAssets(name, false);
}

void LoadLayer::unloadCharIMG(CharacterBase *c)
{
	// Kugutsu (Karasu/Sanshouuo/Saso/Parents/Mask*) juga HARUS di-skip: plist-nya ada di
	// "Unit/Kugutsu/..." dan dilepas lewat entri master-nya (Kankuro/Chiyo/Kakuzu) di bawah.
	// Kalau tidak di-skip, path "Unit/Ninja/<Kugutsu>/<Kugutsu>.plist" tidak ada -> FC.
	if (c == nullptr || c->isClone() || c->isSummon() || c->isKugutsu() || c->isGuardian())
	{
		// Guardian (Juubi) lives under "Unit/Guardian/..." and is
		// unloaded separately via kGuardian_Juubi in
		// GameLayer::onLeft(). Building a "Unit/Ninja/..." path for them
		// here points to a nonexistent plist, which fails to load and
		// crashes (SIGSEGV null deref in CCSpriteFrameCache) when cocos2d-x
		// tries to remove sprite frames from the null dictionary.
		return;
	}

	unloadCharIMGByName(c->getName(), c->isPlayerOrCom());
}

void LoadLayer::unloadCharIMGByName(const string &name, bool unloadOgg)
{
	auto path = format("Unit/Ninja/{}/{}.plist", name, name);
	removeSprites(path);

	if (unloadOgg)
	{
		KTools::prepareFileOGG(name, true);
	}

	if (name == HeroEnum::Jiraiya)
	{
		removeSprites(mk_ninja_plist("SageJiraiya"));
		KTools::prepareFileOGG(HeroEnum::SageJiraiya, true);
	}
	else if (name == HeroEnum::Kankuro)
	{
		removeSprites(mk_kugutsu_plist("Karasu"));
		removeSprites(mk_kugutsu_plist("Sanshouuo"));
		removeSprites(mk_kugutsu_plist("Saso"));
	}
	else if (name == HeroEnum::Chiyo)
	{
		removeSprites(mk_kugutsu_plist("Parents"));
	}
	else if (name == HeroEnum::Kakuzu)
	{
		removeSprites(mk_kugutsu_plist("MaskFuton"));
		removeSprites(mk_kugutsu_plist("MaskRaiton"));
		removeSprites(mk_kugutsu_plist("MaskKaton"));
	}
	else if (name == HeroEnum::Naruto)
	{
		removeSprites(mk_ninja_plist("SageNaruto"));
		removeSprites(mk_ninja_plist("RikudoNaruto"));
		KTools::prepareFileOGG(HeroEnum::SageNaruto, true);
		KTools::prepareFileOGG(HeroEnum::RikudoNaruto, true);
	}
	else if (name == HeroEnum::RockLee)
	{
		removeSprites(mk_ninja_plist("Lee"));
	}
	else if (name == HeroEnum::Lee)
	{
		removeSprites(mk_ninja_plist("RockLee"));
	}
	else if (name == HeroEnum::Sasuke)
	{
		KTools::prepareFileOGG(HeroEnum::ImmortalSasuke, true);
		removeSprites(mk_ninja_plist("ImmortalSasuke"));
	}
	else if (name == HeroEnum::Pain)
	{
		KTools::prepareFileOGG(HeroEnum::Nagato, true);
		removeSprites(mk_ninja_plist("AnimalPath"));
		removeSprites(mk_ninja_plist("AsuraPath"));
		removeSprites(mk_ninja_plist("NarakaPath"));
		// addSprites(mk_ninja_plist("HumanPath"));
		// addSprites(mk_ninja_plist("PertaPath"));
		removeSprites(mk_ninja_plist("Nagato"));
	}
	else if (name == HeroEnum::Nagato)
	{
		removeSprites(mk_ninja_plist("AnimalPath"));
		removeSprites(mk_ninja_plist("AsuraPath"));
		removeSprites(mk_ninja_plist("NarakaPath"));
	}

	// Aset tambahan dari Lua, mis. Guy -> Guy8Gates.plist + Guy8Gates_Skill.plist + suara Guy8Gates
	applyLuaCharAssets(name, true);
}

struct AssistAsset
{
	int ref = 0;		// jumlah assist hidup yang memakai aset ini
	bool owned = false; // true = dimuat oleh assist (boleh dilepas); false = milik peserta match
};
static std::map<string, AssistAsset> s_assistAssets;

static bool isCharIMGLoaded(const string &name)
{
	return getSpriteFrame(format("{}_Walk_01", name)) != nullptr;
}

bool LoadLayer::loadAssistIMG(const string &name)
{
	auto it = s_assistAssets.find(name);
	if (it != s_assistAssets.end())
	{
		it->second.ref++;
		return true;
	}

	AssistAsset asset;
	if (!isCharIMGLoaded(name))
	{
		auto path = format("Unit/Ninja/{}/{}.plist", name, name);
		if (!FileUtils::sharedFileUtils()->isFileExist(path.c_str()))
		{
			CCLOG("[Assist] plist tidak ditemukan: %s", path.c_str());
			return false;
		}

		perloadCharIMG(name);
		if (!isCharIMGLoaded(name))
		{
			CCLOG("[Assist] frame %s_Walk_01 tidak ada setelah memuat %s", name.c_str(), path.c_str());
			return false;
		}
		asset.owned = true;
	}

	asset.ref = 1;
	s_assistAssets[name] = asset;
	return true;
}

void LoadLayer::releaseAssistIMG(const string &name)
{
	auto it = s_assistAssets.find(name);
	if (it == s_assistAssets.end())
		return;

	if (--it->second.ref > 0)
		return;

	const bool owned = it->second.owned;
	s_assistAssets.erase(it);
	if (owned && isCharIMGLoaded(name))
		unloadCharIMGByName(name, true);
}

void LoadLayer::unloadAssistIMG()
{
	for (const auto &kv : s_assistAssets)
	{
		if (kv.second.owned && isCharIMGLoaded(kv.first))
			unloadCharIMGByName(kv.first, true);
	}
	s_assistAssets.clear();
}

void LoadLayer::unloadAllCharsIMG(const vector<Hero *> &players)
{
	vector<string> unloadVector;
	unloadVector.reserve(players.size());
	for (auto player : players)
	{
		auto name = player->getName();
		if (std::find(unloadVector.begin(), unloadVector.end(), name) == unloadVector.end())
		{
			unloadCharIMG(player);
			unloadVector.push_back(name);
		}
	}
}

void LoadLayer::setLoadingAnimation(const char *player, int index)
{
	// Catat hero yang sedang diproses: kalau frame {Hero}_Walk_01 tidak ada, createWithSpriteFrameName
	// mengembalikan null dan setFlipX di bawah crash. Nama hero + frame-nya ikut tertulis di log crash
	// (baris "context:" di NSBOS/crash/native_crash.txt dan logcat tag NSBOS_CRASH).
	CrashContextScope crashScope;
	setCrashContext("LoadLayer::setLoadingAnimation hero='%s' slot=%d frame='%s_Walk_01'", player, index, player);

	auto loadingAvator = Sprite::createWithSpriteFrameName(format("{}_Walk_01", player).c_str());
	loadingAvator->setFlipX(true);
	loadingAvator->setPosition(Vec2(winSize.width - 200 + index * 24, 30));
	loadingAvator->setAnchorPoint(Vec2(0, 0));

	// Jumlah frame jalan (Walk_01..Walk_N) dari Lua (lua/Hook/Loading.lua, tabel `LoadingWalk`).
	// Fallback kalau hero tidak terdaftar: Konan 1, Mimosa 4, lainnya LoadingRegistry::defaultFrames() (7).
	// Konstanta lama (1/4/7) = jumlah frame sebenarnya, tapi loop lama `i < konstanta` melewatkan frame
	// terakhir (off-by-one). Sekarang loop sampai `i <= frameCount`; frame yang tidak ada dilewati + log.
	int fallbackFrames = is_same(player, HeroEnum::Konan) ? 1
		: is_same(player, HeroEnum::Mimosa) ? 4
		: LoadingRegistry::defaultFrames();
	const int frameCount = LoadingRegistry::get(player, fallbackFrames);

	addChild(loadingAvator);

	// 1 frame = avatar diam (hanya Walk_01), tanpa animasi
	if (frameCount <= 1)
		return;

	Vector<SpriteFrame *> animeFrames(frameCount);
	for (int i = 1; i <= frameCount; i++)
	{
		auto frame = getSpriteFrame("{}_Walk_{:02d}", player, i);
		if (frame)
			animeFrames.pushBack(frame);
		else
		{
#ifdef __ANDROID__
			__android_log_print(ANDROID_LOG_WARN, "NSBOS_LOAD", "frame '%s_Walk_%02d' tidak ada, dilewati", player, i);
#else
			CCLOG("[LoadingWalk] frame %s_Walk_%02d tidak ditemukan, dilewati", player, i);
#endif
		}
	}
	if (animeFrames.size() < 2)
		return;

	auto tempAnimation = Animation::createWithSpriteFrames(animeFrames, 1.0f / 10.0f);
	auto tempAction = Animate::create(tempAnimation);
	auto animAction = RepeatForever::create(tempAction);

	loadingAvator->runAction(animAction);
}

void LoadLayer::playBGM(float dt)
{
	SimpleAudioEngine::sharedEngine()->playBackgroundMusic(LOADING_MUSIC, false);
}

void LoadLayer::preloadAudio()
{
	auto bg_src = _enableGear ? "blue_bg.png" : "red_bg.png";
	Sprite *bgSprite = Sprite::create(bg_src);

	FULL_SCREEN_SPRITE(bgSprite);
	bgSprite->setAnchorPoint(Vec2(0, 0));
	bgSprite->setPosition(Vec2(0, 0));
	addChild(bgSprite, -5);

	preloadIMG();
}

void LoadLayer::onLoadFinish(float dt)
{
	Scene *gameScene = Scene::create();

	_hudLayer = HudLayer::create();

	_gameLayer = GameLayer::create();
	_gameLayer->setHudLayer(_hudLayer);
	_gameLayer->setTotalKills(0);
	_gameLayer->setTotalTime(0);
	_gameLayer->initHeros();

	_bgLayer = BGLayer::create();
	_bgLayer->initBg(_gameLayer->mapId);

	_hudLayer->initHeroInterface();
	_gameLayer->invokeAllCallbacks();

	gameScene->addChild(_bgLayer, kBgOrder);
	gameScene->addChild(_gameLayer, kGameLayerOrder);
	gameScene->addChild(_hudLayer, kHudLayerOrder);

	Director::sharedDirector()->replaceScene(TransitionFade::create(0.5f, gameScene));
}
