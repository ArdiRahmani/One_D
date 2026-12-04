#pragma once
#include "HudLayer.h"
#include "GameLayer.h"
#include "CharacterBase.h"

// Area sentuh transparan di atas angka total kill "Konoha : Akatsuki" di HUD.
// Tap pada area ini -> menjalankan onTap (buka papan skor). Di luar area, sentuhan tidak diganggu.
// Header-only supaya tidak perlu mengubah file build.
class ScoreTapArea : public Node, public CCTouchDelegate
{
public:
	static ScoreTapArea *create(const CCRect &rect, const std::function<void()> &onTap)
	{
		auto n = new ScoreTapArea();
		if (n && n->Node::init())
		{
			n->_rect = rect;
			n->_onTap = onTap;
			n->autorelease();
			return n;
		}
		delete n;
		return nullptr;
	}

	void onEnter()
	{
		Node::onEnter();
		// -129: lebih dulu dari Menu biasa (-128), di bawah popup (-200).
		Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -129, true);
	}

	void onExit()
	{
		Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
		Node::onExit();
	}

	bool ccTouchBegan(Touch *touch, Event *event)
	{
		if (!getParent() || !isVisible())
			return false;
		return _rect.containsPoint(getParent()->convertTouchToNodeSpace(touch));
	}

	void ccTouchEnded(Touch *touch, Event *event)
	{
		if (!getParent())
			return;
		if (_rect.containsPoint(getParent()->convertTouchToNodeSpace(touch)) && _onTap)
			_onTap();
	}

private:
	CCRect _rect;
	std::function<void()> _onTap;
};

// Papan skor di tengah layar saat game berjalan: list_bg Konoha (kiri) dan list_bg Akatsuki (kanan),
// masing-masing berisi avatar kecil, Kills, Dead, Frogs, dan gear -- sama seperti layar Result,
// tetapi datanya diperbarui langsung selama pertandingan.
// Tap di mana saja -> menutup.
class ScoreBoardLayer : public Layer
{
public:
	static ScoreBoardLayer *create(HudLayer *hud)
	{
		auto layer = new ScoreBoardLayer();
		if (layer && layer->init(hud))
		{
			layer->autorelease();
			return layer;
		}
		delete layer;
		return nullptr;
	}

	bool init(HudLayer *hud)
	{
		if (!Layer::init())
			return false;
		_hud = hud;

		auto dim = LayerColor::create(ccc4(0, 0, 0, 140), winSize.width, winSize.height);
		addChild(dim, 0);

		auto probe = Sprite::createWithSpriteFrameName("list_bg.png");
		_listW = probe->getContentSize().width;
		_listH = probe->getContentSize().height;

		const float gap = 12.0f;
		const float totalW = _listW * 2 + gap;
		_konohaX = winSize.width / 2 - totalW / 2;
		_akatsukiX = _konohaX + _listW + gap;
		_listY = winSize.height / 2 - _listH / 2;

		for (float x : {_konohaX, _akatsukiX})
		{
			auto bg = Sprite::createWithSpriteFrameName("list_bg.png");
			bg->setAnchorPoint(Vec2(0, 0));
			bg->setPosition(Vec2(x, _listY));
			addChild(bg, 1);
		}

		_content = Node::create();
		addChild(_content, 2);
		refresh(0);
		schedule(schedule_selector(ScoreBoardLayer::refresh), 0.5f); // data hidup
		return true;
	}

	void onEnter()
	{
		Layer::onEnter();
		Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -200, true);
	}

	void onExit()
	{
		Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
		Layer::onExit();
	}

	// Popup menelan semua sentuhan; tap di mana saja menutup.
	bool ccTouchBegan(Touch *touch, Event *event) { return !_closing; }

	void ccTouchEnded(Touch *touch, Event *event)
	{
		if (_closing)
			return;
		_closing = true;
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
		_hud->closeScoreBoard();
	}

private:
	HudLayer *_hud = nullptr;
	Node *_content = nullptr;
	bool _closing = false;
	float _listW = 0, _listH = 0, _listY = 0, _konohaX = 0, _akatsukiX = 0;

	// Gambar ulang isi kedua list (urutan sama seperti layar Result).
	void refresh(float)
	{
		_content->removeAllChildren();
		auto gameLayer = getGameLayer();
		if (!gameLayer)
			return;

		int konohaIndex = 0, akatsukiIndex = 0;
		for (auto hero : gameLayer->_CharacterArray)
		{
			if (hero->isClone() || hero->isSummon() || hero->isKugutsu() || hero->isGuardian())
				continue;

			const bool konoha = hero->isKonohaGroup();
			const float posX = konoha ? _konohaX : _akatsukiX;
			// baris pertama sama seperti Result: 126 di atas dasar list, tiap baris turun 25
			const float posY = _listY + 104 - (konoha ? konohaIndex++ : akatsukiIndex++) * 25;

			auto avatar = createIconFileSprite(IconRegistry::Small, hero->getName());
			avatar->setAnchorPoint(Vec2(0, 0));
			avatar->setPosition(Vec2(posX, posY));
			_content->addChild(avatar, 1);

			const float midY = posY + avatar->getContentSize().height / 2;
			addNum(to_cstr(hero->getKillNum()), posX + 44, midY);
			addNum(to_cstr(hero->_deadNum), posX + 68, midY);
			addNum(to_cstr(hero->_flogNum), posX + 94, midY);

			int j = 0;
			for (auto gear : hero->getGearArray())
			{
				auto icon = Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", (int)gear).c_str());
				icon->setPosition(Vec2(posX + 94 + 22 + j * 19, midY - 1));
				icon->setScale(0.5f);
				_content->addChild(icon, 1);
				j++;
			}
		}
	}

	void addNum(const char *text, float x, float y)
	{
		auto label = CCLabelBMFont::create(text, Fonts::Default);
		label->setScale(0.3f);
		label->setPosition(Vec2(x, y));
		_content->addChild(label, 1);
	}
};
