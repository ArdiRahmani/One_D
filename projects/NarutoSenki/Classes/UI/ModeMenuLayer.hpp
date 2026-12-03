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

// Tombol Mode Menu di HUD yang bisa digeser ke mana saja di layar.
//  - Tap singkat (tanpa geser)  -> menjalankan onTap (buka/tutup Mode Menu).
//  - Tahan lalu geser            -> tombol ikut jari, dibatasi supaya tidak keluar layar.
//  - Posisi terakhir disimpan (UserDefault) dan dipakai lagi pada pertandingan berikutnya.
// Header-only supaya tidak perlu mengubah file build.
class ModeMenuDragButton : public Node, public CCTouchDelegate
{
public:
	static ModeMenuDragButton *create(Node *content, float scale, const std::function<void()> &onTap)
	{
		auto btn = new ModeMenuDragButton();
		if (btn && btn->init(content, scale, onTap))
		{
			btn->autorelease();
			return btn;
		}
		delete btn;
		return nullptr;
	}

	bool init(Node *content, float scale, const std::function<void()> &onTap)
	{
		if (!Node::init())
			return false;
		_onTap = onTap;
		const Size sz = content->getContentSize();
		setContentSize(sz);
		setAnchorPoint(Vec2(0.5f, 0.5f));
		setScale(scale);
		content->setPosition(Vec2(sz.width / 2, sz.height / 2));
		addChild(content);
		return true;
	}

	// Pakai posisi tersimpan (kalau ada), kalau belum ada pakai posisi bawaan.
	void restoreOr(const Vec2 &defaultPos)
	{
		auto ud = UserDefault::sharedUserDefault();
		if (ud->getBoolForKey("modeBtnSaved"))
			setPosition(clampPos(Vec2(ud->getFloatForKey("modeBtnX"), ud->getFloatForKey("modeBtnY"))));
		else
			setPosition(clampPos(defaultPos));
	}

	void onEnter()
	{
		Node::onEnter();
		// -129: lebih dulu dari Menu biasa (-128), tapi di bawah popup Mode Menu (-200).
		Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -129, true);
	}

	void onExit()
	{
		Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
		Node::onExit();
	}

	bool ccTouchBegan(Touch *touch, Event *event)
	{
		if (!isVisible() || !getParent())
			return false;
		const Size sz = getContentSize();
		if (!CCRect(0, 0, sz.width, sz.height).containsPoint(convertTouchToNodeSpace(touch)))
			return false;
		_startTouch = getParent()->convertTouchToNodeSpace(touch);
		_startPos = getPosition();
		_dragging = false;
		return true;
	}

	void ccTouchMoved(Touch *touch, Event *event)
	{
		const Vec2 cur = getParent()->convertTouchToNodeSpace(touch);
		const float dx = cur.x - _startTouch.x;
		const float dy = cur.y - _startTouch.y;
		if (!_dragging)
		{
			if (sqrtf(dx * dx + dy * dy) < kDragThreshold)
				return; // masih dianggap tap
			_dragging = true;
		}
		setPosition(clampPos(Vec2(_startPos.x + dx, _startPos.y + dy)));
	}

	void ccTouchEnded(Touch *touch, Event *event)
	{
		if (_dragging)
		{
			_dragging = false;
			savePos();
			return;
		}
		if (_onTap)
			_onTap();
	}

	void ccTouchCancelled(Touch *touch, Event *event)
	{
		if (_dragging)
		{
			_dragging = false;
			savePos();
		}
	}

private:
	static constexpr float kDragThreshold = 8.0f; // geser kurang dari ini = tap biasa

	std::function<void()> _onTap;
	Vec2 _startTouch;
	Vec2 _startPos;
	bool _dragging = false;

	// Batasi posisi supaya seluruh tombol tetap berada di dalam layar.
	Vec2 clampPos(const Vec2 &p)
	{
		const Size sz = getContentSize();
		const float hw = sz.width * getScale() / 2;
		const float hh = sz.height * getScale() / 2;
		float x = p.x < hw ? hw : p.x;
		float y = p.y < hh ? hh : p.y;
		if (x > winSize.width - hw)
			x = winSize.width - hw;
		if (y > winSize.height - hh)
			y = winSize.height - hh;
		return Vec2(x, y);
	}

	void savePos()
	{
		auto ud = UserDefault::sharedUserDefault();
		ud->setFloatForKey("modeBtnX", getPositionX());
		ud->setFloatForKey("modeBtnY", getPositionY());
		ud->setBoolForKey("modeBtnSaved", true);
		ud->flush();
	}
};

// Popup "Mode Menu": ModeMenu_bg.png (scale 0.60) berisi fitur Coins, AI Mode, Hp/Mp dan Cooldown.
//  - Judul (Coins / AI Mode / Hp/Mp / Cooldown): njNaruto 13, oranye (seperti AI Mode aktif), tanpa toggle.
//  - Pilihan di bawahnya: selector [left_btn] nilai [right_btn]; tap nilai = aktif/nonaktif (putih/abu-abu).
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

	// Satu baris selector:  [left_btn]  teks nilai  [right_btn]
	//  - left/right  : ganti nilai ke sebelumnya/selanjutnya (loop).
	//  - tap teks    : aktif/nonaktifkan nilai yang sedang tampil (putih = aktif, abu-abu = nonaktif).
	struct Sel
	{
		Group group;
		vector<pair<string, int>> items; // coin/hp: nilai preset, ai: detik, cd: indeks tombol (0-8)
		int idx = 0;
		vector<CCLabelTTF *> labels; // 8 bayangan hitam + 1 teks utama (yang terakhir)
		CCRect leftRect, rightRect, textRect; // area sentuh (koordinat layer)
		int value() const { return items[idx].second; }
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

		// ---- tombol tutup (Img/close_btn.png) di pojok kanan atas ModeMenu_bg.png ----
		{
			static const char *kClosePaths[] = {"Img/close_btn.png", "close_btn.png"};
			const float kCloseSize = 26.0f;	  // ukuran tombol tutup di layar (ubah di sini)
			const float kCloseInsetX = 6.0f;  // jarak dari tepi kanan panel
			const float kCloseInsetY = 6.0f;  // jarak dari tepi atas panel
			Node *closeNode = nullptr;
			if (auto path = modeMenuFindFile(kClosePaths, 2))
			{
				auto spr = Sprite::create(path);
				if (spr)
				{
					spr->setScale(kCloseSize / spr->getContentSize().height);
					closeNode = spr;
				}
			}
			if (!closeNode)
			{
				// cadangan kalau gambar belum ada
				CCLOGERROR("Img/close_btn.png not found, using text button");
				auto label = CCLabelTTF::create("X", "Fonts/njNaruto.ttf", 18);
				label->setColor(ccc3(255, 60, 60));
				closeNode = label;
			}
			const Vec2 cp(_panelRect.getMaxX() - kCloseInsetX - kCloseSize / 2, _panelRect.getMaxY() - kCloseInsetY - kCloseSize / 2);
			closeNode->setPosition(cp);
			addChild(closeNode, 2);
			// area sentuh dibuat sedikit lebih besar dari gambarnya supaya mudah ditekan
			_closeRect = CCRect(cp.x - kCloseSize / 2 - 6, cp.y - kCloseSize / 2 - 6, kCloseSize + 12, kCloseSize + 12);
		}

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
		rows.push_back({nullptr, GAI, {{"0s", 0}, {"3s", 3}, {"5s", 5}, {"10s", 10}, {"15s", 15}, {"20s", 20}}});
		rows.push_back({" Hp ", GHp, {}});
		rows.push_back({nullptr, GHp, {{"100k", 100000}, {"200k", 200000}, {"300k", 300000}, {"400k", 400000}, {"500k", 500000}}});
		rows.push_back({" Cooldown ", GCD, {}});
		rows.push_back({nullptr, GCD, {{"Skill1", 0}, {"Skill2", 1}, {"Skill3", 2}, {"Skill4", 3}, {"Skill5", 4}, {"Item1", 5}, {"Item2", 6}, {"Item3", 7}, {"Item4", 8}}});

		// Area "kertas" pada ModeMenu_bg.png (pecahan dari ukuran panel; ubah di sini kalau gambarnya diganti).
		const float kPaperLeft = 0.16f;	  // batas kiri isi (menghindari hiasan ombak di kiri-bawah)
		const float kPaperRight = 0.86f;  // batas kanan isi
		const float kRowsTop = 0.155f;	  // baris pertama, dari tepi atas panel
		const float kRowsBottom = 0.813f; // baris terakhir, dari tepi atas panel
		const float kHeaderSize = 13.0f;  // ukuran font judul (Coins, AI Mode, ...)
		const float kOptionSize = 10.0f;  // ukuran font pilihan (100k, 10s, Skill01, ...)
		// Font pilihan (100k, 10s, Skill01, ...). Ganti nama file di sini; kalau file tidak ada, otomatis pakai njNaruto.
		const char *kOptionFont = "Fonts/ReggaeOne.ttf";
		if (!FileUtils::sharedFileUtils()->isFileExist(kOptionFont))
			kOptionFont = "Fonts/ReggaeOne.ttf";
		const float kArrowFill = 1.0f;	  // tinggi tombol kiri/kanan = 100% tinggi teks pilihan (setScale = tinggi teks / 126)
		const float kArrowSpread = 0.36f; // jarak tombol dari tengah selector, pecahan dari lebar kolom kanan
		const float kColumnGap = 8.0f;	  // jarak kolom judul -> kolom selector
		const float kSectionGap = 1.4f;	  // jarak antar bagian = 1.4 x jarak judul -> pilihan

		const float left = _panelRect.getMinX() + panel.width * kPaperLeft;
		const float innerW = panel.width * (kPaperRight - kPaperLeft);
		const float midX = left + innerW / 2;

		// Satu baris = judul di kiri + selector di kanan:  Coins   [<]  100k  [>]
		int nSel = 0;
		float headerW = 0;
		for (auto &r : rows)
		{
			if (r.header)
			{
				auto probe = CCLabelTTF::create(r.header, "Fonts/BarberChop.ttf", kHeaderSize);
				headerW = std::max(headerW, probe->getContentSize().width + 4);
			}
			else
				++nSel;
		}
		const float unit = nSel > 1 ? panel.height * (kRowsBottom - kRowsTop) / (nSel - 1) : 0;
		const float top = _panelRect.getMaxY() - panel.height * kRowsTop;

		// kolom kiri = judul (rata kiri), kolom kanan = selector (di tengah sisa lebar)
		const float selLeft = left + headerW + kColumnGap;
		const float selW = innerW - headerW - kColumnGap;
		const float selMidX = selLeft + selW / 2;

		const char *pendingHeader = nullptr;
		int rowIdx = 0;
		for (size_t r = 0; r < rows.size(); ++r)
		{
			if (rows[r].header)
			{
				pendingHeader = rows[r].header;
				continue;
			}
			const float y = top - unit * rowIdx++;

			if (pendingHeader)
			{
				CCLabelTTF *unused = nullptr;
				auto hnode = makeText(pendingHeader, "Fonts/BarberChop.ttf", kHeaderSize, kHeaderColor(), unused);
				hnode->setPosition(Vec2(left, y - hnode->getContentSize().height / 2));
				addChild(hnode, 1);
				pendingHeader = nullptr;
			}

			Sel sel;
			sel.group = rows[r].group;
			sel.items = rows[r].items;
			sel.idx = initialIndex(sel);

			// teks: ukuran node mengikuti teks terpanjang supaya selalu rata tengah
			size_t longest = 0;
			for (size_t i = 1; i < sel.items.size(); ++i)
				if (sel.items[i].first.size() > sel.items[longest].first.size())
					longest = i;
			CCLabelTTF *mainLabel = nullptr;
			auto node = makeText(sel.items[longest].first.c_str(), kOptionFont, kOptionSize, kOffColor(), mainLabel, &sel.labels);
			const Size sz = node->getContentSize();
			node->setPosition(Vec2(selMidX - sz.width / 2, y - sz.height / 2));
			addChild(node, 1);
			setSelText(sel);
			sel.textRect = CCRect(selMidX - sz.width / 2 - 4, y - sz.height / 2 - 4, sz.width + 8, sz.height + 8);

			// tombol kiri / kanan (Img/left_btn.png & Img/right_btn.png, asli 135x126, diskalakan lewat setScale)
			const float arrowH = sz.height * kArrowFill; // tinggi tombol = tinggi teks pilihan (font kOptionSize)
			const float arrowX = selW * kArrowSpread;
			sel.leftRect = addArrow("Img/left_btn.png", "<", Vec2(selMidX - arrowX, y), arrowH);
			sel.rightRect = addArrow("Img/right_btn.png", ">", Vec2(selMidX + arrowX, y), arrowH);
			_sels.push_back(sel);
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

		// tombol tutup (pojok kanan atas)
		if (_closeRect.containsPoint(p))
		{
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
			_closing = true;
			_hud->closeModeMenu();
			return;
		}

		for (auto &sel : _sels)
		{
			const int n = (int)sel.items.size();
			int step = 0;
			if (sel.rightRect.containsPoint(p))
				step = 1;
			else if (sel.leftRect.containsPoint(p))
				step = n - 1; // mundur satu, loop
			if (step)
			{
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
				sel.idx = (sel.idx + step) % n;
				setSelText(sel);
				onChangeValue(sel); // kalau fitur sedang aktif, nilai baru langsung dipakai
				refresh();
				return;
			}
			if (sel.textRect.containsPoint(p))
			{
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
				onToggle(sel);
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
	CCRect _closeRect;
	vector<Sel> _sels;
	bool _closing = false;

	// oranye = warna "AI Mode" aktif; putih = aktif; abu-abu = nonaktif
	static ccColor3B kHeaderColor() { return ccc3(255, 160, 50); }
	static ccColor3B kOnColor() { return ccc3(255, 255, 255); }
	static ccColor3B kOffColor() { return ccc3(128, 128, 128); }

	// Teks njNaruto dengan outline hitam 8 arah (sama seperti AI Mode). Node dikembalikan dengan
	// contentSize = ukuran teks; posisi node = pojok kiri-bawah.
	Node *makeText(const char *text, const char *kFont, float size, const ccColor3B &color, CCLabelTTF *&outLabel, vector<CCLabelTTF *> *all = nullptr)
	{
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
			if (all)
				all->push_back(stroke);
		}
		outLabel = CCLabelTTF::create(text, kFont, size);
		outLabel->setPosition(Vec2(sz.width / 2, sz.height / 2));
		outLabel->setColor(color);
		node->addChild(outLabel);
		if (all)
			all->push_back(outLabel);
		return node;
	}

	// Pasang tombol panah di posisi pos (pusat). Kalau gambar tidak ada, pakai teks. Return area sentuh.
	CCRect addArrow(const char *path, const char *fallback, const Vec2 &pos, float targetH)
	{
		Node *node = nullptr;
		float w = targetH, h = targetH;
		if (FileUtils::sharedFileUtils()->isFileExist(path))
		{
			auto spr = Sprite::create(path);
			if (spr)
			{
				const float scale = targetH / spr->getContentSize().height; // 126 px -> targetH
				spr->setScale(scale);
				w = spr->getContentSize().width * scale;
				node = spr;
			}
		}
		if (!node)
		{
			CCLOGERROR("%s not found, using text button", path);
			auto label = CCLabelTTF::create(fallback, "Fonts/njNaruto.ttf", targetH);
			label->setColor(ccc3(255, 160, 50));
			node = label;
		}
		node->setPosition(pos);
		addChild(node, 1);
		const float pad = 6.0f; // area sentuh sedikit lebih besar dari gambarnya
		return CCRect(pos.x - w / 2 - pad, pos.y - h / 2 - pad, w + pad * 2, h + pad * 2);
	}

	// Nilai awal selector: ikut nilai fitur yang sedang aktif kalau ada.
	int initialIndex(const Sel &s)
	{
		for (size_t i = 0; i < s.items.size(); ++i)
		{
			const int v = s.items[i].second;
			switch (s.group)
			{
			case GCoin:
				if (HudLayer::s_coinPreset == (uint32_t)v)
					return (int)i;
				break;
			case GAI:
				if (HudLayer::s_aiDelay == v)
					return (int)i;
				break;
			case GHp:
				if (HudLayer::s_hpPreset == (uint32_t)v)
					return (int)i;
				break;
			case GCD:
				break;
			}
		}
		return 0;
	}

	void setSelText(Sel &s)
	{
		for (auto l : s.labels)
			l->setString(s.items[s.idx].first.c_str());
	}

	bool isActive(const Sel &s)
	{
		const int v = s.value();
		switch (s.group)
		{
		case GCoin:
			return HudLayer::s_coinPreset == (uint32_t)v;
		case GAI:
			return HudLayer::s_aiDelay == v;
		case GHp:
			return HudLayer::s_hpPreset == (uint32_t)v;
		case GCD:
			return HudLayer::s_noCD[v];
		}
		return false;
	}

	// Apakah fitur grup ini sedang menyala (nilai apa pun).
	bool isGroupOn(const Sel &s)
	{
		switch (s.group)
		{
		case GCoin:
			return HudLayer::s_coinPreset != 0;
		case GAI:
			return HudLayer::s_aiDelay >= 0;
		case GHp:
			return HudLayer::s_hpPreset != 0;
		case GCD:
			return false; // cooldown per tombol: panah hanya memilih tombol
		}
		return false;
	}

	// Panah ditekan: kalau fitur sedang menyala, nilai baru langsung dipakai.
	void onChangeValue(const Sel &s)
	{
		if (!isGroupOn(s))
			return;
		switch (s.group)
		{
		case GCoin:
			HudLayer::applyCoins((uint32_t)s.value());
			break;
		case GAI:
			HudLayer::applyAIDelay(s.value());
			break;
		case GHp:
			HudLayer::applyHpMp((uint32_t)s.value());
			break;
		case GCD:
			break;
		}
	}

	// Teks nilai ditekan: nyalakan / matikan nilai yang sedang tampil.
	void onToggle(const Sel &s)
	{
		const bool active = isActive(s);
		switch (s.group)
		{
		case GCoin:
			HudLayer::applyCoins(active ? 0 : (uint32_t)s.value());
			break;
		case GAI:
			HudLayer::applyAIDelay(active ? -1 : s.value());
			break;
		case GHp:
			HudLayer::applyHpMp(active ? 0 : (uint32_t)s.value());
			break;
		case GCD:
			HudLayer::applyNoCD(s.value(), !active);
			break;
		}
	}

	void refresh()
	{
		for (auto &s : _sels)
			s.labels.back()->setColor(isActive(s) ? kOnColor() : kOffColor());
	}
};
