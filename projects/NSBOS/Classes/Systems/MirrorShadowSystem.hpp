#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "CharacterBase.h"

// ---------------------------------------------------------------------------
// Shadow Mirror (pantulan cermin di bawah kaki)
//
// - Toggle utama: PauseLayer (shadows_on / shadows_off) -> CharacterBase::isMirrorShadow().
// - Saat toggle aktif, muncul BlueBtn di samping kanan toggle. Tiap tap menggeser "mode"
//   (kategori unit mana saja yang dipantulkan), lihat kModeMask di bawah.
// - Pantulan adalah node MANDIRI (MirrorSprite) yang punya update() sendiri dan membaca
//   langsung frame / posisi / visibilitas unit sumbernya. Jadi tidak bergantung pada
//   CharacterBase::update() unit yang berhenti ketika unit mati / di-unschedule
//   (penyebab bug pantulan "nyangkut" di frame terakhir).
// ---------------------------------------------------------------------------
namespace MirrorShadow
{
	enum Category : uint8_t
	{
		Karakter = 1 << 0, // Player, Com, Clone
		Mon = 1 << 1,
		Bullet = 1 << 2,
		Kugutsu = 1 << 3,
		Kuchiyose = 1 << 4, // Role::Summon
		Flog = 1 << 5,
		All = Karakter | Mon | Bullet | Kugutsu | Kuchiyose | Flog
	};

	// Mode 0 = belum pernah di-tap (perilaku lama: hanya Karakter, tanpa label).
	// Mode 1..6 = jumlah tap pada BlueBtn (setelah tap ke-6 kembali ke 1).
	static constexpr int kModeCount = 6;
static constexpr uint8_t kModeMask[kModeCount + 1] = {
		Karakter,															// 0 (default, belum tap)
		Karakter,															// 1x tap
		Karakter | Mon | Bullet,											// 2x tap
		Karakter | Mon | Bullet | Kugutsu | Kuchiyose,						// 3x tap
		Karakter | Mon | Bullet | Kugutsu | Kuchiyose | Flog,				// 4x tap
		Karakter | Flog | Kugutsu | Kuchiyose,								// 5x tap
		All,																// 6x tap = All
	};

	inline int &modeRef()
	{
		static int s_mode = -1;
		if (s_mode < 0)
		{
			s_mode = UserDefault::sharedUserDefault()->getIntegerForKey("mirrorShadowMode", 0);
			if (s_mode < 0 || s_mode > kModeCount)
				s_mode = 0;
		}
		return s_mode;
	}

	inline int mode() { return modeRef(); }

	// Tap BlueBtn: 0 -> 1 -> ... -> 6 -> 1 -> ...
	inline int nextMode()
	{
		int &m = modeRef();
		m = (m >= kModeCount) ? 1 : m + 1;
		UserDefault::sharedUserDefault()->setIntegerForKey("mirrorShadowMode", m);
		return m;
	}

	// Teks label per mode, satu baris per elemen (maks. 3 kategori per baris).
	inline std::vector<std::string> modeLabelLines(int m)
	{
		if (m == kModeCount)
			return {"All"};

		static const char *kNames[] = {"Karakter", "Mon", "Bullet", "Kugutsu", "Kuchiyose", "Flog"};
		const uint8_t mask = kModeMask[m];

		std::vector<std::string> lines;
		std::string cur;
		int inLine = 0;
		for (int i = 0; i < 6; ++i)
		{
			if (!(mask & (1 << i)))
				continue;
			if (inLine == 3)
			{
				lines.push_back(cur);
				cur.clear();
				inLine = 0;
			}
			if (inLine > 0)
				cur += ", ";
			cur += kNames[i];
			++inLine;
		}
		if (!cur.empty())
			lines.push_back(cur);
		return lines;
	}

	inline uint8_t categoryOf(CharacterBase *c)
	{
		if (c->isGuardian())
			return 0;

		switch (c->getRole())
		{
		case Role::Com:
		case Role::Player:
		case Role::Hero:
		case Role::Clone:
			return Karakter;
		case Role::Mon:
			return Mon;
		case Role::Bullet:
			return Bullet;
		case Role::Kugutsu:
			return Kugutsu;
		case Role::Summon:
			return Kuchiyose;
		case Role::Flog:
			return Flog;
		default: // Tower dll. tidak dipantulkan
			return 0;
		}
	}

	// Apakah unit ini dipantulkan pada mode sekarang?
	inline bool applies(CharacterBase *c)
	{
		return CharacterBase::isMirrorShadow() && (kModeMask[mode()] & categoryOf(c)) != 0;
	}
} // namespace MirrorShadow

class MirrorSprite : public Sprite
{
public:
	static MirrorSprite *create(CharacterBase *src)
	{
		auto m = new MirrorSprite();
		if (m && m->initWith(src))
		{
			m->autorelease();
			return m;
		}
		delete m;
		return nullptr;
	}

	~MirrorSprite()
	{
		CC_SAFE_RELEASE_NULL(_src);
	}

	void update(float dt) override
	{
		// Sumber sudah dilepas dari scene (mati / dealloc) -> pantulan ikut hilang.
		if (!_src || !_src->getParent())
		{
			if (_src)
				_src->_mirrorAttached = false; // kalau unit dipasang lagi nanti, buat pantulan baru
			removeFromParentAndCleanup(true);
			return;
		}

		const bool show = MirrorShadow::applies(_src) && _src->isVisible() && _src->getOpacity() > 0;
		setVisible(show);
		if (!show)
			return;

		// Ikuti frame yang sedang tampil (idle / walk / dead / ...), apa pun state unitnya.
		if (_src->getTexture() != getTexture() || !_src->getTextureRect().equals(getTextureRect()))
		{
			setDisplayFrame(_src->displayFrame());
		}
		if (isFlipX() != _src->isFlipX())
			setFlipX(_src->isFlipX());
		if (!isFlipY())
			setFlipY(true);

		setScaleX(_src->getScaleX());
		setScaleY(_src->getScaleY());
		setRotation(-_src->getRotation());
		setColor(_src->getColor());
		setOpacity((GLubyte)(_src->getOpacity() * 110 / 255));

		// Cermin terhadap garis "tanah" = sisi bawah sprite saat berada di tanah.
		// Saat lompat/melayang (_originY terisi) garis tetap di tanah, jadi pantulan turun
		// sejauh tinggi lompatan.
		const Vec2 anchor = _src->getAnchorPoint();
		setAnchorPoint(Vec2(anchor.x, 1.0f - anchor.y));

		const float h = _src->getContentSize().height * _src->getScaleY();
		const float py = _src->getPositionY();
		const float ground = _src->_originY ? _src->_originY : py;
		const float mirrorLine = ground - anchor.y * h;
		setPosition(Vec2(_src->getPositionX(), 2.0f * mirrorLine - py));
	}

private:
	bool initWith(CharacterBase *src)
	{
		if (!Sprite::init())
			return false;

		_src = src;
		CC_SAFE_RETAIN(_src); // jaga supaya pointer tidak dangling sampai pantulan sendiri dilepas

		setVisible(false);
		scheduleUpdate();
		return true;
	}

	CharacterBase *_src = nullptr;
};
