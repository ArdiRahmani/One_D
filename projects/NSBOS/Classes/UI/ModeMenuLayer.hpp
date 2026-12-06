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

// Popup "Mode Menu": ModeMenu_bg.png (scale 0.60) berisi lima fitur, masing-masing satu baris:
//
//     Judul      [<]   nilai   [>]
//
//  - Coins    : tap nilai -> coin pemain DITAMBAH sebesar nilai (teks berkedip putih sebentar, lalu kembali abu-abu).
//  - AI Mode  : 0s-15s: tap nilai -> pemain diambil alih AI setelah diam sekian detik (putih = aktif).
//               Enemy1-5 / Team1-4: tap nilai -> AI hero itu dimatikan (putih = AI hidup / default, abu-abu = AI mati).
//  - GodMode  : pilihan Ya / Tidak (tanpa toggle, cukup pakai panah). Ya -> HP saat ini dikunci dan tidak berkurang;
//               Tidak -> HP normal kembali.
//  - Cooldown : tap nilai -> tombol skill/item yang dipilih jadi tanpa cooldown (putih = aktif).
//  - True Damage : nAttack / Skill1-5. Tap nilai -> Attack Value serangan itu bertambah 10.000 (putih = aktif).
//               Hanya pemain. Tiap pilihan punya status sendiri, jadi beberapa bisa aktif sekaligus.
//  - Panah    : ganti nilai (loop). Kalau fitur sedang aktif, nilai baru langsung dipakai.
//  - Judul    : tap judul Coins / GodMode / Cooldown -> berganti jadi Coins2 / GodMode2 / Cooldown2, tap lagi -> kembali.
//               Versi biasa = hanya pemain; versi "2" = pemain + semua Team. Saat berganti, isi fitur direset.
// Header-only supaya tidak perlu mengubah file build.
class ModeMenuLayer : public Layer
{
public:
	enum Group
	{
		GCoin = 0,
		GAI,
		GHp,
		GCD,
		GTD
	};

	// Satu baris selector:  [left_btn]  teks nilai  [right_btn]
	struct Sel
	{
		Group group;
		vector<pair<string, int>> items; // coin: nilai preset, ai: detik, godmode: 0 = Tidak / 1 = Ya, cd: indeks tombol (0-8), true damage: 0 = nAttack / 1-5 = Skill1-5
		int idx = 0;
		vector<CCLabelTTF *> labels;		  // 8 bayangan hitam + 1 teks utama (yang terakhir)
		CCRect leftRect, rightRect, textRect; // area sentuh (koordinat layer)
		// Varian "2" (hanya Coins / GodMode / Cooldown): tap judul untuk berganti.
		bool hasVariant = false;
		bool variant = false;				// true = judul varian "2" sedang dipakai
		string title, title2;				// judul biasa / judul varian
		vector<CCLabelTTF *> titleLabels;	// 8 bayangan + teks judul (yang terakhir)
		CCRect titleRect;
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

		buildPanel();
		buildCloseButton();
		buildRows();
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

		if (_closeRect.containsPoint(p))
		{
			playSelectSound();
			close();
			return;
		}

		for (size_t i = 0; i < _sels.size(); ++i)
		{
			auto &sel = _sels[i];
			const int n = (int)sel.items.size();

			int step = 0;
			if (sel.rightRect.containsPoint(p))
				step = 1;
			else if (sel.leftRect.containsPoint(p))
				step = n - 1; // mundur satu, loop

			if (step)
			{
				playSelectSound();
				sel.idx = (sel.idx + step) % n;
				setSelText(sel);
				onChangeValue(sel);
				refresh();
				return;
			}

			if (sel.hasVariant && sel.titleRect.containsPoint(p))
			{
				playSelectSound();
				onSwitchVariant(sel);
				setTitleText(sel);
				setSelText(sel);
				refresh();
				return;
			}

			if (sel.textRect.containsPoint(p))
			{
				playSelectSound();
				onToggle(sel);
				refresh();
				if (sel.group == GCoin)
					flash(i); // Coins bukan toggle: tampilkan "tertekan" sebentar saja
				return;
			}
		}

		if (!_panelRect.containsPoint(p))
			close();
	}

private:
	// ---------------------------------------------------------------- tampilan ----
	// Area "kertas" pada ModeMenu_bg.png (pecahan dari ukuran panel; ubah di sini kalau gambarnya diganti).
	static constexpr float kPanelScale = 0.60f;
	static constexpr float kPaperLeft = 0.16f;	 // batas kiri isi (menghindari hiasan ombak di kiri-bawah)
	static constexpr float kPaperRight = 0.86f;	 // batas kanan isi
	// Pusat baris pertama / terakhir, dari tepi atas panel. Dipilih supaya kelima baris
	// berjarak sama dan tidak menempel ke garis emas atas/bawah kertas.
	static constexpr float kRowsTop = 0.205f;
	static constexpr float kRowsBottom = 0.773f;
	static constexpr float kHeaderSize = 13.0f;	 // font judul (Coins, AI Mode, ...)
	static constexpr float kOptionSize = 10.0f;	 // font nilai (100k, 10s, Skill1, ...)
	static constexpr float kArrowSpread = 0.20f; // jarak panah dari pusat nilai, pecahan lebar kolom kanan
	static constexpr float kColumnGap = 8.0f;	 // jarak kolom judul -> kolom selector
	static constexpr float kFlashTime = 0.25f;	 // lama teks Coins putih setelah ditekan
	static constexpr int kFlashTag = 0x4D4D;
	// Nilai pilihan AI Mode: 0-15 = detik, 100+n = AI Enemy n dimatikan, 200+n = AI Team n dimatikan.
	static constexpr int kAIEnemy = 100;
	static constexpr int kAITeam = 200;

	const char *kHeaderFont = "Fonts/BarberChop.ttf";
	const char *kOptionFont = "Fonts/ReggaeOne.ttf";
	const char *kFallbackFont = "Fonts/njNaruto.ttf";

	// oranye = judul; putih = aktif; abu-abu = nonaktif
	static ccColor3B kHeaderColor() { return ccc3(255, 160, 50); }
	static ccColor3B kOnColor() { return ccc3(255, 255, 255); }
	static ccColor3B kOffColor() { return ccc3(128, 128, 128); }

	HudLayer *_hud = nullptr;
	CCRect _panelRect;
	CCRect _closeRect;
	vector<Sel> _sels;
	bool _closing = false;

	void playSelectSound()
	{
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
	}

	void close()
	{
		_closing = true;
		_hud->closeModeMenu();
	}

	// ---------------------------------------------------------------- pembuatan UI ----
	void buildPanel()
	{
		static const char *kBgPaths[] = {"Img/ModeMenu_bg.png", "Img/ModMenu_bg.png", "ModeMenu_bg.png", "ModMenu_bg.png"};
		Sprite *bg = nullptr;
		if (auto path = modeMenuFindFile(kBgPaths, 4))
			bg = Sprite::create(path);

		Size panel;
		if (bg)
		{
			bg->setScale(kPanelScale);
			panel = Size(bg->getContentSize().width * kPanelScale, bg->getContentSize().height * kPanelScale);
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
	}

	// Tombol tutup (Img/close_btn.png) di pojok kanan atas panel.
	void buildCloseButton()
	{
		static const char *kClosePaths[] = {"Img/close_btn.png", "close_btn.png"};
		const float kCloseSize = 26.0f; // ukuran tombol tutup di layar
		const float kCloseInset = 6.0f; // jarak dari tepi kanan & atas panel
		const float kClosePad = 6.0f;	// area sentuh sedikit lebih besar dari gambarnya

		Node *closeNode = nullptr;
		if (auto path = modeMenuFindFile(kClosePaths, 2))
		{
			if (auto spr = Sprite::create(path))
			{
				spr->setScale(kCloseSize / spr->getContentSize().height);
				closeNode = spr;
			}
		}
		if (!closeNode)
		{
			CCLOGERROR("Img/close_btn.png not found, using text button");
			auto label = CCLabelTTF::create("X", kFallbackFont, 18);
			label->setColor(ccc3(255, 60, 60));
			closeNode = label;
		}

		const Vec2 cp(_panelRect.getMaxX() - kCloseInset - kCloseSize / 2, _panelRect.getMaxY() - kCloseInset - kCloseSize / 2);
		closeNode->setPosition(cp);
		addChild(closeNode, 2);
		_closeRect = CCRect(cp.x - kCloseSize / 2 - kClosePad, cp.y - kCloseSize / 2 - kClosePad, kCloseSize + kClosePad * 2, kCloseSize + kClosePad * 2);
	}

	void buildRows()
	{
		struct Row
		{
			const char *title;
			const char *title2; // judul varian "2" (nullptr = tidak ada varian)
			Group group;
			vector<pair<string, int>> items;
		};
		const vector<pair<string, int>> kCoinHp = {{" 1k ", 1000}, {" 2k ", 2000}, {" 3k ", 3000}, {" 4k ", 4000}, {" 5k ", 5000}};
		const vector<Row> rows = {
			{" Coins ", " Coins2 ", GCoin, kCoinHp},
			{" AI Mode ", nullptr, GAI, {{"0s", 0}, {"3s", 3}, {"5s", 5}, {"10s", 10}, {"15s", 15},
							{"Enemy1", kAIEnemy + 1}, {"Enemy2", kAIEnemy + 2}, {"Enemy3", kAIEnemy + 3}, {"Enemy4", kAIEnemy + 4}, {"Enemy5", kAIEnemy + 5},
							{"Team1", kAITeam + 1}, {"Team2", kAITeam + 2}, {"Team3", kAITeam + 3}, {"Team4", kAITeam + 4}}},
			{" GodMode ", " GodMode2 ", GHp, {{"Tidak", 0}, {"Ya", 1}}},
			{" Cooldown ", " Cooldown2 ", GCD, {{"Skill1", 0}, {"Skill2", 1}, {"Skill3", 2}, {"Skill4", 3}, {"Skill5", 4}, {"Item1", 5}, {"Item2", 6}, {"Item3", 7}, {"Item4", 8}}},
			{" True Damage ", nullptr, GTD, {{"nAttack", 0}, {"Skill1", 1}, {"Skill2", 2}, {"Skill3", 3}, {"Skill4", 4}, {"Skill5", 5}}},
		};

		// Font nilai: kalau file font tidak ada, pakai font cadangan.
		if (!FileUtils::sharedFileUtils()->isFileExist(kOptionFont))
			kOptionFont = kFallbackFont;

		const Size panel = _panelRect.size;
		const float left = _panelRect.getMinX() + panel.width * kPaperLeft;
		const float innerW = panel.width * (kPaperRight - kPaperLeft);

		// lebar kolom judul = judul terlebar
		float headerW = 0;
		for (auto &r : rows)
		{
			auto probe = CCLabelTTF::create(r.title, kHeaderFont, kHeaderSize);
			headerW = std::max(headerW, probe->getContentSize().width + 4);
			if (r.title2)
			{
				auto probe2 = CCLabelTTF::create(r.title2, kHeaderFont, kHeaderSize);
				headerW = std::max(headerW, probe2->getContentSize().width + 4);
			}
		}

		// kolom kiri = judul (rata kiri), kolom kanan = selector (di tengah sisa lebar)
		const float selW = innerW - headerW - kColumnGap;
		const float selMidX = left + headerW + kColumnGap + selW / 2;

		const int n = (int)rows.size();
		const float step = n > 1 ? panel.height * (kRowsBottom - kRowsTop) / (n - 1) : 0;
		const float top = _panelRect.getMaxY() - panel.height * kRowsTop;

		for (int i = 0; i < n; ++i)
		{
			const float y = top - step * i; // pusat vertikal baris

			// judul
			Sel sel;
			sel.group = rows[i].group;
			sel.items = rows[i].items;
			sel.title = rows[i].title;
			sel.title2 = rows[i].title2 ? rows[i].title2 : "";
			sel.hasVariant = rows[i].title2 != nullptr;
			sel.variant = sel.hasVariant && isVariantOn(sel.group);

			// judul (node dibuat dari teks terpanjang supaya cukup lebar untuk kedua versi)
			CCLabelTTF *unused = nullptr;
			auto title = makeText(sel.hasVariant && sel.title2.size() > sel.title.size() ? sel.title2.c_str() : sel.title.c_str(),
								  kHeaderFont, kHeaderSize, kHeaderColor(), unused, &sel.titleLabels);
			title->setPosition(Vec2(left, y - title->getContentSize().height / 2));
			addChild(title, 1);
			setTitleText(sel);
			sel.titleRect = CCRect(left - 4, y - title->getContentSize().height / 2 - 4, headerW + 8, title->getContentSize().height + 8);

			sel.idx = initialIndex(sel);

			// ukuran node nilai mengikuti teks terpanjang supaya selalu rata tengah
			size_t longest = 0;
			for (size_t k = 1; k < sel.items.size(); ++k)
				if (sel.items[k].first.size() > sel.items[longest].first.size())
					longest = k;

			CCLabelTTF *mainLabel = nullptr;
			auto node = makeText(sel.items[longest].first.c_str(), kOptionFont, kOptionSize, kOffColor(), mainLabel, &sel.labels);
			const Size sz = node->getContentSize();
			node->setPosition(Vec2(selMidX - sz.width / 2, y - sz.height / 2));
			addChild(node, 1);
			setSelText(sel);
			sel.textRect = CCRect(selMidX - sz.width / 2 - 4, y - sz.height / 2 - 4, sz.width + 8, sz.height + 8);

			// tombol kiri / kanan (Img/left_btn.png & Img/right_btn.png), tinggi = tinggi teks nilai
			const float arrowX = selW * kArrowSpread;
			sel.leftRect = addArrow("Img/left_btn.png", "<", Vec2(selMidX - arrowX, y), sz.height);
			sel.rightRect = addArrow("Img/right_btn.png", ">", Vec2(selMidX + arrowX, y), sz.height);
			_sels.push_back(sel);
		}
	}

	// Teks dengan outline hitam 8 arah. Node dikembalikan dengan contentSize = ukuran teks;
	// posisi node = pojok kiri-bawah.
	Node *makeText(const char *text, const char *font, float size, const ccColor3B &color, CCLabelTTF *&outLabel, vector<CCLabelTTF *> *all = nullptr)
	{
		auto probe = CCLabelTTF::create(text, font, size);
		const Size sz(probe->getContentSize().width + 4, probe->getContentSize().height + 4);

		auto node = Node::create();
		node->setContentSize(sz);

		static const int kOff[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
		for (auto &o : kOff)
		{
			auto stroke = CCLabelTTF::create(text, font, size);
			stroke->setColor(ccc3(0, 0, 0));
			stroke->setPosition(Vec2(sz.width / 2 + o[0], sz.height / 2 + o[1]));
			node->addChild(stroke);
			if (all)
				all->push_back(stroke);
		}
		outLabel = CCLabelTTF::create(text, font, size);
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
		float w = targetH;
		const float h = targetH;
		if (FileUtils::sharedFileUtils()->isFileExist(path))
		{
			if (auto spr = Sprite::create(path))
			{
				const float scale = targetH / spr->getContentSize().height;
				spr->setScale(scale);
				w = spr->getContentSize().width * scale;
				node = spr;
			}
		}
		if (!node)
		{
			CCLOGERROR("%s not found, using text button", path);
			auto label = CCLabelTTF::create(fallback, kFallbackFont, targetH);
			label->setColor(kHeaderColor());
			node = label;
		}
		node->setPosition(pos);
		addChild(node, 1);
		const float pad = 6.0f; // area sentuh sedikit lebih besar dari gambarnya
		return CCRect(pos.x - w / 2 - pad, pos.y - h / 2 - pad, w + pad * 2, h + pad * 2);
	}

	// ---------------------------------------------------------------- status & aksi ----
	// Apakah varian "2" (pemain + Team) sedang dipakai untuk grup ini.
	bool isVariantOn(Group g)
	{
		switch (g)
		{
		case GCoin: return HudLayer::s_coinAll;
		case GHp: return HudLayer::s_godAll;
		case GCD: return HudLayer::s_cdAll;
		default: return false;
		}
	}

	// Tulis judul sesuai varian dan ratakan kiri (teks varian lebih lebar dari node-nya).
	void setTitleText(Sel &s)
	{
		static const int kDx[8] = {1, -1, 0, 0, 1, -1, 1, -1}; // sama dengan offset outline di makeText
		const char *text = (s.variant ? s.title2 : s.title).c_str();
		for (size_t i = 0; i < s.titleLabels.size(); ++i)
		{
			auto l = s.titleLabels[i];
			l->setString(text);
			const float dx = i < 8 ? (float)kDx[i] : 0.0f;
			l->setPositionX(2 + l->getContentSize().width / 2 + dx);
		}
	}

	// Tap judul: ganti varian. Fitur di dalamnya direset (nilai pilihan kembali ke yang pertama).
	void onSwitchVariant(Sel &s)
	{
		s.variant = !s.variant;
		switch (s.group)
		{
		case GCoin: HudLayer::switchCoinMode(s.variant); break;
		case GHp: HudLayer::switchGodMode(s.variant); break;
		case GCD: HudLayer::switchCdMode(s.variant); break;
		default: break;
		}
		s.idx = 0;
	}

	// Nilai awal selector: ikut nilai fitur yang sedang aktif kalau ada.
	int initialIndex(const Sel &s)
	{
		if (s.group == GHp)
			return HudLayer::s_hpPreset != 0 ? 1 : 0; // "Ya" kalau GodMode sedang menyala
		for (size_t i = 0; i < s.items.size(); ++i)
			if (!(s.group == GAI && s.items[i].second >= kAIEnemy) && isValueActive(s.group, s.items[i].second))
				return (int)i;
		return 0;
	}

	// Apakah nilai v pada grup ini sedang aktif. Coins tidak punya status aktif (hanya menambah).
	bool isValueActive(Group g, int v)
	{
		switch (g)
		{
		case GCoin:
			return false;
		case GAI:
			if (v > kAITeam)
				return !HudLayer::s_aiOffTeam[v - kAITeam - 1]; // putih = AI Team n hidup
			if (v > kAIEnemy)
				return !HudLayer::s_aiOffEnemy[v - kAIEnemy - 1]; // putih = AI Enemy n hidup
			return HudLayer::s_aiDelay == v;
		case GHp:
			return v == 1 && HudLayer::s_hpPreset != 0; // hanya pilihan "Ya" yang putih
		case GCD:
			return HudLayer::s_noCD[v];
		case GTD:
			return HudLayer::s_trueDmg[v];
		}
		return false;
	}

	bool isActive(const Sel &s) { return isValueActive(s.group, s.value()); }

	// Apakah fitur grup ini sedang menyala (nilai apa pun).
	bool isGroupOn(const Sel &s)
	{
		switch (s.group)
		{
		case GAI:
			return s.value() < kAIEnemy && HudLayer::s_aiDelay >= 0; // Enemy/Team: panah hanya memilih
		default:
			return false; // Coins: aksi sekali tekan; Cooldown / True Damage: panah hanya memilih tombol
		}
	}

	void setSelText(Sel &s)
	{
		for (auto l : s.labels)
			l->setString(s.items[s.idx].first.c_str());
	}

	// Panah ditekan: kalau fitur sedang menyala, nilai baru langsung dipakai.
	// GodMode: pilihan Ya/Tidak langsung diterapkan begitu panah ditekan.
	void onChangeValue(const Sel &s)
	{
		if (s.group == GHp)
		{
			HudLayer::applyGodMode(s.value() == 1);
			return;
		}
		if (!isGroupOn(s))
			return;
		switch (s.group)
		{
		case GAI:
			HudLayer::applyAIDelay(s.value());
			break;
		default:
			break;
		}
	}

	// Teks nilai ditekan.
	void onToggle(const Sel &s)
	{
		const bool active = isActive(s);
		switch (s.group)
		{
		case GCoin:
			HudLayer::addCoins((uint32_t)s.value()); // tambah, bukan set
			break;
		case GAI:
			if (s.value() > kAITeam)
				HudLayer::applyHeroAI(false, s.value() - kAITeam - 1, active); // active = hidup -> tap = matikan
			else if (s.value() > kAIEnemy)
				HudLayer::applyHeroAI(true, s.value() - kAIEnemy - 1, active);
			else
				HudLayer::applyAIDelay(active ? -1 : s.value());
			break;
		case GHp:
			break; // GodMode bukan toggle: diganti lewat panah kiri/kanan saja
		case GCD:
			HudLayer::applyNoCD(s.value(), !active);
			break;
		case GTD:
			HudLayer::applyTrueDamage(s.value(), !active);
			break;
		}
	}

	void refresh()
	{
		for (auto &s : _sels)
			s.labels.back()->setColor(isActive(s) ? kOnColor() : kOffColor());
	}

	// Teks baris idx jadi putih sebentar, lalu kembali ke warna normal (dipakai Coins).
	void flash(size_t idx)
	{
		_sels[idx].labels.back()->setColor(kOnColor());
		stopActionByTag(kFlashTag);
		auto seq = Sequence::create(DelayTime::create(kFlashTime), CallFunc::create([this]() { refresh(); }), nullptr);
		seq->setTag(kFlashTag);
		runAction(seq);
	}
};
