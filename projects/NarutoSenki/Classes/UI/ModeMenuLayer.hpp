#pragma once
#include "HudLayer.h"
#include "GameLayer.h"
#include "CharacterBase.h"

// Cari file gambar Mode Menu: coba beberapa nama/lokasi (Img/ModeMenu.png, Img/ModMenu.png, dst.).
// Return nullptr kalau tidak ada satupun.
inline const char *modeMenuFindFile(const char *const *candidates, int count)
{
	for (int i = 0; i < count; ++i)
	{
		if (FileUtils::sharedFileUtils()->isFileExist(candidates[i]))
			return candidates[i];
	}
	return nullptr;
}

// Popup "Mode Menu": ModeMenu_bg.png (scale 0.60) berisi fitur Coins, AI Mode, Hp/Mp dan Cooldown.
//  - Judul (Coins / AI Mode / Hp/Mp / Cooldown): njNaruto 13, oranye (seperti AI Mode aktif), tanpa toggle.
//  - Pilihan di bawahnya: njNaruto 10, aktif = putih, nonaktif = abu-abu, bersifat toggle.
// Header-only supaya tidak perlu mengubah file build.
class ModeMenuLayer : public Layer
{
public:
	enum Group
	{
		GCoin = 0,
		GAI,
		GHp,
		GCD
	};

	struct Opt
	{
		Group group;
		int value; // coin/hp: nilai preset, ai: detik, cd: indeks tombol (0-8)
		CCLabelTTF *label;
		CCRect rect; // area sentuh (koordinat layer)
	};

	static ModeMenuLayer *create(HudLayer *hud)
	{
		auto layer = new ModeMenuLayer();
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

		static const char *kBgPaths[] = {"Img/ModeMenu_bg.png", "Img/ModMenu_bg.png", "ModeMenu_bg.png", "ModMenu_bg.png"};
		Sprite *bg = nullptr;
		if (auto path = modeMenuFindFile(kBgPaths, 4))
			bg = Sprite::create(path);

		Size panel;
		if (bg)
		{
			bg->setScale(0.60f);
			panel = Size(bg->getContentSize().width * 0.60f, bg->getContentSize().height * 0.60f);
		}
		else
		{
			// cadangan kalau gambar belum ada
			CCLOGERROR("Img/ModeMenu_bg.png not found");
			bg = Sprite::create();
			bg->setTextureRect(CCRect(0, 0, 360, 240));
			bg->setColor(ccc3(0, 0, 0));
			bg->setOpacity(200);
			panel = Size(360, 240);
		}
		const Vec2 center(winSize.width / 2, winSize.height / 2);
		bg->setPosition(center);
		addChild(bg, 0);
		_panelRect = CCRect(center.x - panel.width / 2, center.y - panel.height / 2, panel.width, panel.height);

		// ---- susunan baris ----
		struct Row
		{
			const char *header; // != nullptr -> baris judul
			Group group;
			vector<pair<string, int>> items;
		};
		vector<Row> rows;
		rows.push_back({" Coins ", GCoin, {}});
		rows.push_back({nullptr, GCoin, {{"100k", 100000}, {"200k", 200000}, {"300k", 300000}, {"400k", 400000}, {"500k", 500000}}});
		rows.push_back({" AI Mode ", GAI, {}});
		rows.push_back({nullptr, GAI, {{"0s", 0}, {"10s", 10}, {"15s", 15}, {"20s", 20}}});
		rows.push_back({" Hp ", GHp, {}});
		rows.push_back({nullptr, GHp, {{"100.000", 100000}, {"200.000", 200000}, {"300.000", 300000}}});
		rows.push_back({" Cooldown ", GCD, {}});
		rows.push_back({nullptr, GCD, {{"Skill01", 0}, {"Skill02", 1}, {"Skill03", 2}, {"Skill04", 3}, {"Skill05", 4}}});
		rows.push_back({nullptr, GCD, {{"Item1", 5}, {"Item2", 6}, {"Item3", 7}, {"Item4", 8}}});

		// Area "kertas" pada ModeMenu_bg.png (pecahan dari ukuran panel; ubah di sini kalau gambarnya diganti).
		const float kPaperLeft = 0.16f;	  // batas kiri isi (menghindari hiasan ombak di kiri-bawah)
		const float kPaperRight = 0.86f;  // batas kanan isi
		const float kRowsTop = 0.155f;	  // baris pertama, dari tepi atas panel
		const float kRowsBottom = 0.813f; // baris terakhir, dari tepi atas panel
		const float kHeaderSize = 13.0f;  // ukuran font judul (Coins, AI Mode, ...)
		const float kOptionSize = 10.0f;  // ukuran font pilihan (100k, 10s, Skill01, ...)
		const float kSectionGap = 1.4f;	  // jarak antar bagian = 1.4 x jarak judul -> pilihan

		const float left = _panelRect.getMinX() + panel.width * kPaperLeft;
		const float innerW = panel.width * (kPaperRight - kPaperLeft);
		const float midX = left + innerW / 2;

		// jarak antar baris: judul dan pilihannya rapat, antar bagian lebih lega
		float units = 0;
		for (size_t r = 1; r < rows.size(); ++r)
			units += rows[r].header ? kSectionGap : 1.0f;
		const float unit = panel.height * (kRowsBottom - kRowsTop) / units;
		const float top = _panelRect.getMaxY() - panel.height * kRowsTop;

		float y = top;
		for (size_t r = 0; r < rows.size(); ++r)
		{
			if (r > 0)
				y -= unit * (rows[r].header ? kSectionGap : 1.0f);
			if (rows[r].header)
			{
				CCLabelTTF *unused = nullptr;
				auto node = makeText(rows[r].header, kHeaderSize, kHeaderColor(), unused);
				node->setPosition(Vec2(midX - node->getContentSize().width / 2, y - node->getContentSize().height / 2));
				addChild(node, 1);
				continue;
			}

			const int n = (int)rows[r].items.size();
			for (int i = 0; i < n; ++i)
			{
				CCLabelTTF *label = nullptr;
				auto node = makeText(rows[r].items[i].first.c_str(), kOptionSize, kOffColor(), label);
				const float cx = left + innerW * (i + 0.5f) / n;
				const Size sz = node->getContentSize();
				node->setPosition(Vec2(cx - sz.width / 2, y - sz.height / 2));
				addChild(node, 1);

				Opt opt;
				opt.group = rows[r].group;
				opt.value = rows[r].items[i].second;
				opt.label = label;
				opt.rect = CCRect(cx - sz.width / 2 - 4, y - sz.height / 2 - 4, sz.width + 8, sz.height + 8);
				_opts.push_back(opt);
			}
		}

		refresh();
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

	// Popup menelan semua sentuhan selama terbuka supaya tidak tembus ke tombol game di belakangnya.
	bool ccTouchBegan(Touch *touch, Event *event)
	{
		return !_closing;
	}

	void ccTouchEnded(Touch *touch, Event *event)
	{
		if (_closing)
			return;
		const Vec2 p = convertTouchToNodeSpace(touch);

		for (auto &o : _opts)
		{
			if (o.rect.containsPoint(p))
			{
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
				onSelect(o);
				refresh();
				return;
			}
		}

		if (!_panelRect.containsPoint(p))
		{
			_closing = true;
			_hud->closeModeMenu();
		}
	}

private:
	HudLayer *_hud = nullptr;
	CCRect _panelRect;
	vector<Opt> _opts;
	bool _closing = false;

	// oranye = warna "AI Mode" aktif; putih = aktif; abu-abu = nonaktif
	static ccColor3B kHeaderColor() { return ccc3(255, 160, 50); }
	static ccColor3B kOnColor() { return ccc3(255, 255, 255); }
	static ccColor3B kOffColor() { return ccc3(128, 128, 128); }

	// Teks njNaruto dengan outline hitam 8 arah (sama seperti AI Mode). Node dikembalikan dengan
	// contentSize = ukuran teks; posisi node = pojok kiri-bawah.
	Node *makeText(const char *text, float size, const ccColor3B &color, CCLabelTTF *&outLabel)
	{
		static const char *kFont = "Fonts/njNaruto.ttf";
		auto probe = CCLabelTTF::create(text, kFont, size);
		const Size sz(probe->getContentSize().width + 4, probe->getContentSize().height + 4);

		auto node = Node::create();
		node->setContentSize(sz);

		static const int kOff[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
		for (auto &o : kOff)
		{
			auto stroke = CCLabelTTF::create(text, kFont, size);
			stroke->setColor(ccc3(0, 0, 0));
			stroke->setPosition(Vec2(sz.width / 2 + o[0], sz.height / 2 + o[1]));
			node->addChild(stroke);
		}
		outLabel = CCLabelTTF::create(text, kFont, size);
		outLabel->setPosition(Vec2(sz.width / 2, sz.height / 2));
		outLabel->setColor(color);
		node->addChild(outLabel);
		return node;
	}

	bool isActive(const Opt &o)
	{
		switch (o.group)
		{
		case GCoin:
			return HudLayer::s_coinPreset == (uint32_t)o.value;
		case GAI:
			return HudLayer::s_aiDelay == o.value;
		case GHp:
			return HudLayer::s_hpPreset == (uint32_t)o.value;
		case GCD:
			return HudLayer::s_noCD[o.value];
		}
		return false;
	}

	void onSelect(const Opt &o)
	{
		const bool active = isActive(o);
		switch (o.group)
		{
		case GCoin:
			HudLayer::applyCoins(active ? 0 : (uint32_t)o.value);
			break;
		case GAI:
			HudLayer::applyAIDelay(active ? -1 : o.value);
			break;
		case GHp:
			HudLayer::applyHpMp(active ? 0 : (uint32_t)o.value);
			break;
		case GCD:
			HudLayer::applyNoCD(o.value, !active);
			break;
		}
	}

	void refresh()
	{
		for (auto &o : _opts)
			o.label->setColor(isActive(o) ? kOnColor() : kOffColor());
	}
};
