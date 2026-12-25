#pragma once
#include "Core/Utils/Parser.hpp"
#include "Data/UnitData.h"
#include "Effect.h"
#include "GameLayer.h"
#include "HudLayer.h"
#include "MyUtils/KTools.h"

enum class State : uint16_t
{
	DEAD,
	IDLE,
	WALK,
	NATTACK,
	SATTACK,	// Skills
	OATTACK,	// Ougi 1
	O2ATTACK,	// Ougi 2
	HURT,
	KNOCKDOWN,
	FLOAT,
	JUMP,
	AIRHURT
};

class HPBar;
class Hero;

class ActionButton;

class CharacterBase : public Sprite
{
friend class CommandSystem;

using ActionMap = Map<ActionFlag, FiniteTimeAction *>;

public:
	CharacterBase();
	virtual ~CharacterBase();

	virtual void		setID(const string &name, Role role, Group group);
	virtual void		setHPbar();
	virtual void		changeHPbar();
	virtual void		setShadows();
	void				createShadowSprite();
	void				attachMirrorShadow();
	void				deferAttachMirror(float);
	void				onEnter() override;
	void				syncShadow();
	static bool			isMirrorShadow();
	static void			setMirrorShadow(bool on);

	PPROP(string, _name, Name);
	PPROP(Role, _role, Role);
	PPROP(Group, _group, Group);
	VPROP(int, _charId, CharId);

	VPROP(State, _state, State);

	uint32_t			_deadNum;
	uint32_t			_flogNum;
	PROP_UInt(_killNum, KillNum);
	PROP_UInt(_coin, Coin);


	CharacterBase*			_slayer;
	CharacterBase*			_sticker;
	RefPtr<CharacterBase>	_mainTarget;

	bool				isHurtingTower;

	bool				_isFlipped;
	bool				_isHitOne;
	bool				_isCatchOne;
	bool				_isHealing;
	bool				_isVisable;

	// buff
	uint32_t			_healBuffValue;
	uint32_t			_dehealBuffValue;
	uint32_t			_powerUPBuffValue;
	uint32_t			_skillUPBuffValue;
	uint32_t			_skillChangeBuffValue;

	// --- Mimosa passive (Yin Healing Focus) state, generic per-instance ---
	float				_kbIdleTimer;         // detik sejak terakhir kena damage, di-tick 0.1s
	bool				_kbYinReady;          // true kalau sudah siaga >=5 detik tanpa damage
	bool				_kbYinDmgBuffActive;  // window +12% dmg 3 detik setelah heal proc (passive)

	// SKILL1 "Chakra Scalpel Activation": selain extra magic dmg (kb_scalpel_hit, NAttack saja)
	// + self-heal + refund CKR, window 6 detik SKILL1 sekarang juga menaikkan damage SEMUA
	// serangan Mimosa (NAttack maupun skill lain: SKILL2/SKILL3/OUGIS1 puppet.../OUGIS2) sebesar
	// kKbScalpelDmgBuffPercent -- late-game scaling supaya SKILL1 tetap relevan dipakai walau
	// target sudah lolos dari damage flat 4% maxHP-nya. Di-set true di Mimosa::changeAction(),
	// di-reset false di Mimosa::resumeAction() saat window 6 detik habis.
	bool				_kbScalpelDmgBuffActive;

	// --- Mimosa OUGIS1 (Dead Soul Army) clone spawn-position override, generic ---
	// Diisi dari Mimosa::trySpawnDeadSoulArmyClone() SEBELUM finalizeClone(), dibaca+dikonsumsi
	// sekali oleh CharacterBase::finalizeClone() tepat setelah baris default
	// "clone->setPosition(±32px dari master)" supaya clone-nya muncul di titik mayat yang
	// mentrigger-nya, bukan di sebelah Mimosa. Nama generic (bukan kbClone-spesifik-di-luar-
	// Mimosa) karena field ini dibaca dari fungsi generik CharacterBase::finalizeClone(), pola
	// sama seperti _kbYinReady dkk yang juga "milik" Mimosa tapi harus tinggal di CharacterBase.
	Vec2				_kbCloneSpawnPos;
	bool				_kbCloneSpawnPosOverride;
	// Sisa dari skema baseline-clone lama (2x <e type="setClone"> unconditional di skill04, sudah
	// dihapus -- lihat Mimosa.xml/Mimosa.hpp). Dead Soul Army sekarang selalu 1 clone dengan posisi
	// di-override lewat _kbCloneSpawnPos di atas, jadi cabang di finalizeClone() yang memakai
	// toggle ini praktis tidak lagi kepakai dari alur normal -- dibiarkan untuk kompatibilitas
	// jalur fallback CharacterBase::setClone()/Mimosa::createClone().
	bool				_kbCloneSideToggle;
	float				_cloneSpawnOffsetX = 32.0f; // jarak spawn clone di depan hero (px); bisa diubah dari Lua: setCloneOffset(px)

	// --- Mimosa OUGIS1 "Dead Soul Jutsu" possession state, generic per-instance ---
	// _isMimosaPuppet == true selama unit INI (bukan clone baru -- unit Hero asli yang tadinya
	// State::DEAD) sedang dihidupkan+dikendalikan Mimosa sebagai rekan sementara. Dipakai
	// HPBar::loseHP() utk membungkam SELURUH kredit kill (baik ke Mimosa maupun ke attacker)
	// saat unit ini "mati" lagi -- baik lewat revert terjadwal (timeout/keluar jangkauan
	// Mimosa) MAUPUN lewat damage musuh -- karena secara lore ini cuma mayat yang dikendalikan,
	// bukan eliminasi sungguhan. _kbPuppetMaster nunjuk balik ke Mimosa yang mengendalikan
	// (dipakai buat manggil onPuppetReverted() hook-nya saat puppet mati lagi lewat damage,
	// pola sama seperti _master->onCloneDealloc() di Hero::dealloc()).
	bool				_isMimosaPuppet;
	CharacterBase*		_kbPuppetMaster;
	// True hanya kalau mayat yang direvive tadinya MUSUH Mimosa (jadi changeGroup() dipanggil
	// saat revive utk menjadikannya rekan sementara). Kalau mayat itu tadinya REKAN SETIM
	// Mimosa sendiri, changeGroup() TIDAK pernah dipanggil (dia dihidupkan apa adanya, tetap di
	// grup asalnya -- bug lama: dulu changeGroup() dipanggil UNCONDITIONAL, jadi rekan setim
	// yang dihidupkan malah ke-flip jadi musuh). Field ini dibaca saat revert (timeout/leash-
	// putus/dibunuh lawan) supaya changeGroup() cuma dipanggil BALIK kalau memang tadi di-swap.
	bool				_kbPuppetGroupSwapped;

	Sprite*				_heartEffect;
	Effect*				_healBuffEffect;
	Effect*				_powerBuffEffect;
	Effect*				_skillBuffEffect;
	Sprite*				_dehealBuffEffect;
	Effect*				_healItemEffect;
	Effect*				_speedItemEffect;
	// Nehan Shojo feathers (Mimosa OUGIS2 AoE): persistent stun-visual attached as a CHILD of
	// THIS (the victim), same addChild-on-target pattern as Karin's _healBuffEffect (hBuff) —
	// except Karin attaches to an ally, this attaches to whoever got hit by the feather (enemy
	// from Mimosa's POV). Lives exactly as long as the stun (CharacterBase::setDamage() kb_feather_hit
	// branch creates it, CharacterBase::mimosaFeatherReleaseStun() removes it) instead of the old
	// fixed 0.5s world-space Bullet lifetime, which is also what used to leave _controller/_slayer
	// dangling once the transient feather Bullet self-destructed mid-stun (see patch notes in
	// CharacterBase.cpp setDamage() kb_feather_hit branch).
	Effect*				_kbFeatherStunEffect;
	float				_buffStartTime;
	float				_debuffStartTime;
	VPROP(int, _knockLength, KnockLength);
	VPROP(bool, _knockDirection, KnockDirection);

	bool				_isAllAttackLocked;
	bool				_isOnlySkillLocked;
	bool				_isInvincible;
	bool				_isTaunt;
	// Armor : 霸体
	bool				_isArmored;
	bool				_isSuicide;

	bool				_isSticking;
	bool				_isPausing;

	Vec2				_markPoint;
	Vec2				_startPoint; // NOTE: Only for Minano

	bool				_isAI;
	// Slot AI Mode (Mode Menu): 0 = belum dihitung, -1 = bukan Enemy/Team, 1..5 = Enemy1-5, 11..14 = Team1-4.
	int					_aiSlot = 0;
	// GodMode2 (Mode Menu): HP minimum untuk anggota Team (bukan pemain). 0 = tidak dikunci.
	// Pemain tetap memakai HudLayer::s_hpPreset.
	uint32_t			_godHp = 0;
	// true kalau hero ini Team pemain (Com, satu grup dengan pemain). Dipakai GodMode2 / Coins2 / Cooldown2.
	bool				isPlayerTeam();
	// Cooldown2: true kalau hero ini Team pemain dan tombol idx (HudLayer::s_noCD) sedang tanpa cooldown.
	bool				teamNoCD(int idx);
	// Tanpa cooldown untuk hero ini: pemain (Cooldown) atau Team (Cooldown2).
	bool				noCDFor(int idx);
	// True Damage (Mode Menu): Attack Value + HudLayer::kTrueDamageBonus kalau slot idx
	// (0 = nAttack, 1-5 = Skill1-5) sedang aktif. Hanya berlaku untuk pemain.
	uint32_t			withTrueDamage(uint32_t value, int idx);
	// true kalau AI hero ini dimatikan lewat Mode Menu (AI Mode -> Enemy1-5 / Team1-4).
	bool				isAIPaused();
	bool				_isControlled;
	// true kalau _isControlled berasal dari possession (skill Shintenshin / aliasnya, mis. Shinteshin2).
	// Ditentukan oleh SKILL-nya, bukan nama hero pemakainya; stun-lock Mimosa TIDAK menyalakannya.
	bool				_isPossessed = false;

	PROP_Vector(vector<GearType>, _gearArray, GearArray);

	bool				enableDead	 = true;
	bool				enableReborn = true;
	int					changeCharId = -1; // NOTE: Support for random deathmatch mode

	int					rebornLabelTime;
	int					battleCondiction;
	// True is only has one tower, false otherwise
	bool				isBaseDanger;


	HPBar*				_hpBar;
	Sprite*				_shadow;
	bool				_mirrorAttached = false;
	float				_originY;
	float				_backY;
	float				_diretionY;

	int					lbAttackerId = -1;
	uint32_t			lostBloodValue;
	int					gearCKRValue;
	uint32_t			gearRecoverValue;

	// 忍び：Kakuzu ability
	uint32_t			hearts;
	// Gear02 ability
	bool				isAttackGainCKR;
	// 口寄せ：Bikyu ability
	// 忍び：Guardian & Naruto-Rikutou & Naruto-Sage ability
	bool				hasArmorBroken;
	// Gear ability
	bool				hasArmor;
	bool				isGearCD;

	bool				_isCanGear00;
	bool				_isCanGear03;
	bool				_isCanGear06;

	VPROP(int,_walkSpeed,WalkSpeed);
	int					_originSpeed;

	PROP_UInt(_hp, HP);
	PROP_UInt(_maxHP, MaxHP);
	PROP_UInt(_ckr, CKR);
	PROP_UInt(_ckr2, CKR2);
	VPROP(int, _defense, DEF);
	VPROP(float, _exp, EXP);
	VPROP(uint32_t, _level, LV);
	VPROP(int, _height, Height);
	VPROP(int, _rebornTime, RebornTime);
	VPROP(Vec2, _spawnPoint, SpawnPoint);


	VPROP(CharacterBase*, _master, Master);
	VPROP(CharacterBase*, _controller, Controller);
	VPROP(CharacterBase*, _secmaster, SecMaster);

	PROP_REF(string,_attackType,AttackType);
	uint32_t		_attackValue;
	int				_attackRangeX;
	int				_attackRangeY;

	// int totalCombatPoint;
	int				enemyCombatPoint;
	int				friendCombatPoint;

	PROP_UInt(_nAttackValue,NAttackValue);
	PROP_REF(string,_nAttackType,NAttackType);
	int				_nAttackRangeX;
	int				_nAttackRangeY;

	PROP_UInt(_sAttackValue1,SAttackValue1);
	PROP_REF(string,_sAttackType1,SAttackType1);
	int				_sAttackRangeX1;
	int				_sAttackRangeY1;
	uint32_t		_sAttackCD1;
	bool			_sAttack1isDouble;
	int				_sAttackCombatPoint1;

	PROP_UInt(_sAttackValue2,SAttackValue2);
	PROP_REF(string,_sAttackType2,SAttackType2);
	int				_sAttackRangeX2;
	int				_sAttackRangeY2;
	uint32_t		_sAttackCD2;
	bool			_sAttack2isDouble;
	int				_sAttackCombatPoint2;

	PROP_UInt(_sAttackValue3,SAttackValue3);
	PROP_REF(string,_sAttackType3,SAttackType3);
	int				_sAttackRangeX3;
	int				_sAttackRangeY3;
	uint32_t		_sAttackCD3;
	bool			_sAttack3isDouble;
	int				_sAttackCombatPoint3;

	PROP_UInt(_sAttackValue4,SAttackValue4);
	PROP_REF(string,_sAttackType4,SAttackType4);
	int				_sAttackRangeX4;
	int				_sAttackRangeY4;
	uint32_t		_sAttackCD4;
	bool			_sAttack4isDouble;
	int				_sAttackCombatPoint4;

	PROP_UInt(_sAttackValue5,SAttackValue5);
	PROP_REF(string,_sAttackType5,SAttackType5);
	int				_sAttackRangeX5;
	int				_sAttackRangeY5;
	uint32_t		_sAttackCD5;
	int				_sAttackCombatPoint5;

	PROP_UInt(_spcAttackValue1,SpcAttackValue1);
	PROP_REF(string,_spcAttackType1,SpcAttack1Type);
	int				_spcAttackRangeX1;
	int				_spcAttackRangeY1;
	uint32_t		_spcAttackCD1;

	PROP_UInt(_spcAttackValue2,SpcAttackValue2);
	PROP_REF(string,_spcAttackType2,SpcAttack2Type);
	int				_spcAttackRangeX2;
	int				_spcAttackRangeY2;
	uint32_t		_spcAttackCD2;

	PROP_UInt(_spcAttackValue3,SpcAttackValue3);
	PROP_REF(string,_spcAttackType3,SpcAttack3Type);
	int				_spcAttackRangeX3;
	int				_spcAttackRangeY3;
	uint32_t		_spcAttackCD3;

	PROP_UInt(_tempAttackValue1,TempAttackValue1);


	PROP_REF(string, _effectType, EffectType);
	bool			_hurtFromLeft;
	bool			_hurtFromRight;

	int						_damageDisplayCount = 0;
	uint32_t				damageEffectCount;
	PROP_Vector(vector<CharacterBase *>, _monsterArray, MonsterArray);

	// movement
	PROP(Vec2, _velocity, Velocity);
	PROP(Vec2, _desiredPosition, DesiredPosition);

	// actions
	PPROP_PTR(FiniteTimeAction, _idleAction, IdleAction);
	PPROP_PTR(FiniteTimeAction, _nAttackAction, NAttackAction);
	PPROP_PTR(FiniteTimeAction, _walkAction, WalkAction);
	PPROP_PTR(FiniteTimeAction, _hurtAction, HurtAction);
	PPROP_PTR(FiniteTimeAction, _knockDownAction, KnockDownAction);
	PPROP_PTR(FiniteTimeAction, _airHurtAction, AirHurtAction);
	PPROP_PTR(FiniteTimeAction, _floatAction, FloatAction);
	PPROP_PTR(FiniteTimeAction, _deadAction, DeadAction); 

	PPROP_PTR(FiniteTimeAction, _skill1Action, Skill1Action);
	PPROP_PTR(FiniteTimeAction, _skill2Action, Skill2Action);
	PPROP_PTR(FiniteTimeAction, _skill3Action, Skill3Action);
	PPROP_PTR(FiniteTimeAction, _skill4Action, Skill4Action);
	PPROP_PTR(FiniteTimeAction, _skill5Action, Skill5Action);

	PPROP_PTR(FiniteTimeAction, _moveAction, MoveAction);
	PPROP_PTR(FiniteTimeAction, _floatUPAction, FloatUPAction);
	PPROP_PTR(FiniteTimeAction, _jumpUPAction, JumpUPAction);


	void				update(float dt);
	void				updateHpBarPosition(float dt);
	void				acceptAttack(Ref* object);

	float				getHpPercent();

	bool				checkHasMovement();

	void				idle();
	void				walk(Vec2 direction);
	virtual void		attack(ABType type); // virtual: Mimosa overrides for OUGIS1 corpse-scan guard (needed since currentPlayer is CharacterBase*)
	void				sAttack(ABType type);
	void				nAttack();
	void				oAttack(ABType type);
	bool				hurt();
	bool				hardHurt(int delayTime, bool isHurtAction, bool isCatch, bool isStick, bool isStun);
	// bool				hardHurt(int delayTime, bool isHurtAction, HardHurtState state);
	void				absorb(Vec2 position, bool isImmediate);
	void				jump() {}; // No reference
	void				knockDown();
	virtual void		dead();
	void				releasePossessedVictims(); // lepas semua korban possession (Shintenshin) milik karakter ini
	void				endPossession();           // sisi korban: akhiri possession (balik tim, balik kontrol ke _controller)
	void				possessWatchTick(float dt); // watchdog possession (schedule 0.2f)
	void				floatUP(float floatHeight, bool isCancelSkill);
	void				airHurt();

	virtual void		doAI();


	void				showAISkillCooldown(ActionButton *button);
	virtual void		changeAction();
	virtual void		changeAction2();
	void				changeGroup();
private:
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, void>::type
	changeGroupBy(const vector<T *> &list);
public:
	virtual void		resumeAction(float dt);
	virtual void		setActionResume();
	virtual void		setActionResume2();
	void				reCatched(float dt);

	void				setShadow(SpriteFrame *frame);
	void				enableShadow(Sprite *charN);
	void				disableShadow(Sprite *charN);

	void				setItem(ABType type);
	void				disableEffect();
	void				disableHpBar(float dt);

	void				disableShack();
	void				disableDebuff(float dt);

	// Cooldown skill: 0 untuk player bila toggle Cooldown (menu Pause) nonaktif
	uint32_t			skillCDValue(uint32_t cd, int skillIdx); // skillIdx: 1-3 (skill01-03)
	void				enableSkill1(float dt);
	void				enableSkill2(float dt);
	void				enableSkill3(float dt);
	void				enableItem1(float dt);

	void				enableGear00(float dt);
	void				enableGear03(float dt);
	void				enableGear06(float dt);

	void				disableGear1(float dt);
	void				disableGear2(float dt);
	void				disableGear3(float dt);

	bool				setGear(GearType type);
	bool				sellGear(GearType type);
	void				useGear(GearType type);

	void				setCoinDisplay(int num);
	void				removeCoinDisplay(Sprite *coinDisplay);
	void				addCoin(uint32_t num);
	void				minusCoin(uint32_t num);

	bool				_isCanSkill1;
	bool				_isCanSkill2;
	bool				_isCanSkill3;
	bool				_isCanItem1;
	bool				_isCanOugis1;
	bool				_isCanOugis2;

	CCArray*			idleArray;
	CCArray*			walkArray;
	CCArray*			hurtArray;
	CCArray*			airHurtArray;
	CCArray*			knockDownArray;
	CCArray*			floatArray;
	CCArray*			deadArray;
	CCArray*			nattackArray;
	CCArray*			skill1Array;
	CCArray*			skill2Array;
	CCArray*			skill3Array;
	CCArray*			skill4Array;
	CCArray*			skill5Array;

	CCArray*			skillSPC1Array;
	CCArray*			skillSPC2Array;
	CCArray*			skillSPC3Array;
	CCArray*			skillSPC4Array;
	CCArray*			skillSPC5Array;
	// Frame arrays of XML actions skill01..skill20 (XML action #8..#27), index 1..20 (0 unused).
	// Filled by Hero; used by <e type="setContinue">SkillNN</e>.
	CCArray*			skillActionArrays[21];
	// <data> of XML actions skill01..skill20, applied by setContinue so the target action
	// gets its own attackType/attackValue/range (e.g. cBuff for setBuff).
	struct ContinueData
	{
		bool valid = false;
		string attackType;
		uint32_t attackValue = 0, cd = 0;
		int rangeX = 0, rangeY = 0, combatPoint = 0;
	};
	ContinueData		skillActionData[21];


	virtual void		dealloc();
	// Hook fired on a clone/kugutsu/summon's _master right before Hero::dealloc() erases
	// that clone from _CharacterArray and removeFromParent()'s it. Default no-op; override
	// this instead of caching+dereferencing a raw CharacterBase* to a clone, which can dangle
	// once the clone is actually freed (std::vector<Hero*> _CharacterArray does not retain --
	// e.g. Mimosa::_kbActiveCloneRef, fixed via this hook).
	virtual void		onCloneDealloc(CharacterBase *clone) {}
	// Hook fired on a Mimosa puppet's _kbPuppetMaster right before HPBar::loseHP()'s
	// Mimosa-puppet bypass calls puppet->dead() (i.e. puppet got finished off by enemy damage
	// while still under control, or reverted via master's own timeout/leash-range check).
	// Default no-op; lets the master (e.g. Mimosa::_kbControlledPuppet) drop its own raw
	// pointer + unschedule its timeout/range-check ticks instead of dereferencing a puppet
	// that's about to go through the normal 3s-reborn cycle as an ordinary corpse again.
	virtual void		onPuppetReverted(CharacterBase *puppet) {}
	// Base-tower defense system: default false (regular towers/every other role always
	// damageable). Tower overrides this to shield the Center tower while at least one
	// non-Center tower of its own group still stands (see Tower::isTowerInvincible()) --
	// forces attackers to clear the front towers before the base becomes vulnerable,
	// instead of rushing currentPlayer/coms straight to Center for a fast win.
	virtual bool		isTowerInvincible() { return false; }
	// Fired from CharacterBase::setDamage()'s isTower() branch on every hit that actually
	// lands on a tower (invincible-blocked hits do NOT call this). Default no-op; Tower
	// overrides to reset its no-damage idle timer, which gates the Center tower's periodic
	// self-heal (see Tower::towerRegenTick()) -- any real hit interrupts/delays regen.
	virtual void		onTowerDamaged() {}
	virtual void		reborn(float dt);


	void				resumePauseStuff(float dt);

	void				lostBlood(float dt);
	void				removeLostBlood(float dt);

	virtual void		setAI(float dt);
	virtual void		setRestore2(float dt);


	void				readData(CCArray* tmpData, string &attackType, uint32_t &attackValue, int &attackRangeX, int &attackRangeY, uint32_t &cooldown, int &combatPoint, int *displaySize = nullptr);
	FiniteTimeAction*	createAnimation(CCArray* ationArray, uint8_t fps, bool isLoop, bool isReturnToIdle);
	FiniteTimeAction*	createAnimation(CCArray* arr, const ActionConstant::AnimationInfo &info) { return createAnimation(arr, info.fps, info.isLoop, info.isReturnToIdle); }
	FiniteTimeAction*	createAnimIdle(CCArray* arr) { return createAnimation(arr, ActionConstant::Idle); }
	FiniteTimeAction*	createAnimKnockdown(CCArray* arr) { return createAnimation(arr, ActionConstant::Knockdown); }
	FiniteTimeAction*	createAnimRegular(CCArray* arr) { return createAnimation(arr, ActionConstant::Regular); }
	FiniteTimeAction*	createAnimSkill(CCArray* arr) { return createAnimation(arr, ActionConstant::Skill); }

	void				setSound(const string &file);
	void				setDSound(const string &file);
	void				setMove(int moveLength);
	// Zoom kamera dari data animasi: <e type="setZoomIn">20</e> / <e type="setZoomOut">20</e>.
	// Yang di-zoom SELURUH tampilan game (map, karakter, efek; HUD tetap) lewat GameLayer, bukan
	// skala karakternya. Angka = persen, relatif terhadap zoom sekarang: 20 -> +/-0.20x.
	// Hanya karakter yang dikontrol pemain (atau klon/summon miliknya) yang menggerakkan kamera.
	// Berubah halus, kembali normal otomatis saat karakter idle / mati.
	// Batas zoom ada di atas CharacterBase.cpp (kZoomMin/kZoomMax) dan GameLayer.cpp (kCamZoomMin/Max).
	void				setZoomIn(int percent);
	void				setZoomOut(int percent);
	void				resetZoom(bool instant = false);
	float				_zoomTarget = 1.0f;   // faktor zoom kamera yang diminta karakter ini
	void				setCharge(int moveLength);
	void				setChargeB(int moveLength);
	void				getCollider();
	void				getSticker(float dt);
	void				stopMove(float dt);
	void				stopJump(int stopTime);
	void				setCharFlip();
	// displaySize2: ubah ukuran tampilan hanya selama satu action (relatif terhadap skala saat ini).
	// 1 unit = 10%: 0 = normal, -3 = 0.7x, 2 = 1.2x. Batas minimal 0.05x.
	void				setDisplaySize2(int units);
	void				layoutHpBarX(); // netralkan skala induk pada HP bar + tengahkan
	float				_displaySize2Factor = 1.0f;
	void				setAttackBox(const string &effectType);
	inline void			setDamage(CharacterBase* attacker);
	void				setDamage(CharacterBase *attacker, const string &effectType, int attackValue, bool isFlipped);
	void				setDamgeDisplay(int value, const char* font);

	void				setSkillEffect(const string &type);
	// void				setItemEffect(const string &type);
	void				setDamgeEffect(const string &type);
	void				setMonAttack(int skillNum);
	void				setTransform();
	void				setOugis();

	virtual Hero*		createClone(int cloneTime);
	void				setClone(int cloneTime);
	// Shared finish-up step for a clone Hero* already produced by createClone(): position,
	// stat copy, HP bar, add to _CharacterArray, doAI(), and (conditionally) the lifetime timer.
	// Exposed so subclasses (Mimosa) can spawn extra clones outside the fixed <e type="setClone">
	// event count in their action XML (e.g. one clone per nearby corpse) while reusing all the
	// same setup rules setClone() already uses. cloneTime<=0 means "no forced timeout" (see body).
	Hero*				finalizeClone(Hero *clone, int cloneTime);
	void				setMon(const string &monName);
	// <e type="setSpawn">Minato,01</e>: panggil hero "assist" (Role::Summon) milik karakter ini.
	// Format "Nama,NomorSkill" (NomorSkill 01..05 = skill01..skill05 di XML Unit/Ninja/<Nama>/<Nama>.xml;
	// 04/05 = ougis). Alur: turun dari atas di depan pemanggil (frame TurnOver_01 + dash.ogg) -> jalankan
	// skill dari XML aslinya -> kalau skill itu Buff, pakai AI asli sampai Buff selesai -> naik lagi & hilang.
	void				setSpawn(const string &arg);
	void				assistTick(float dt);   // schedule 0.05s milik unit assist
	void				assistLeave();          // mulai animasi naik lalu dealloc()
	int					_assistPhase = 0;       // 0 turun, 1 skill jalan, 2 AI selama buff, 3 tunggu bebas
	int					_assistSkillNo = 1;
	float				_assistTime = 0.0f;    // waktu di phase sekarang
	bool				_assistStarted = false; // skill sudah benar-benar mulai
	float				_assistBuffLimit = 0.0f;
	Vec2				_assistLandPos;
	void				assistFinish();            // dealloc() + lepas aset assist
	void				releaseAssistAsset();      // aman dipanggil berulang
	bool				_assistAssetHeld = false;  // unit ini memegang 1 hitungan aset (LoadLayer::loadAssistIMG)
	string				_assistAssetName;
	vector<string>		_assistExtraNames;         // aset hasil transform (Naruto -> SageNaruto, dst.) yang ikut dipinjam
	// <e type="setContinue">Spc1..Spc5 | Skill01..Skill20</e>: end this animation and continue with that action.
	// Spc1..3 = XML action #17..#19 (skill10 x3), Spc4 = #16 (skill09), Spc5 = #15 (skill08).
	void				setContinue(const string &target);
	CCArray*			getSpcArray(const string &name) const;
	void				setMonPer(float dt);
	void				setBullet(const string &bulletName);
	void				setBulletGroup(float dt);
	void				setTrap(const string &trapName);

	void				removeAllClones();

	void				setBuff(int buffValue);
	void				setCommand(const string &cmd);
	void				setBuffEffect(const string &type);
	void				removeBuffEffect(const string &type);

	void				disableBuff(float dt);
	void				mimosaPassiveTick(float dt);            // schedule 0.1f, mirror pola doAI/setAI
	void				restoreWalkSpeed(float dt);             // generic: setWalkSpeed(_originSpeed), dipakai slow SKILL2
	void				mimosaReleaseStun(float dt);            // lepas CC dari OUGIS2 (finisher kb_ult_hit)
	void				mimosaFeatherReleaseStun(float dt);     // lepas stun bulu (kb_feather_hit) -> lanjut slow
	void				mimosaEndYinDmgBuffWindow(float dt);    // tutup window +12% dmg passive setelah 3 detik

	void				healBuff(float dt);
	void				dehealBuff(float dt);

protected:
	void				removeClone(float dt);
	void				removeSelf(float dt);
	void				setJump(bool jumpDirection);

	CCRect				setHalfBox();
	CCRect				setHitBox();

	void				checkActionFinish(float dt);

	void				setRestore(float dt);


	bool				findEnemy(Role role, int searchRange, bool masterRange = false);
	bool				findEnemy2(Role role);
	bool				findTargetEnemy(Role role, bool isTowerDected);
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
	findEnemyBy(const vector<T *> &list, int searchRange, bool masterRange = false);
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
	findEnemy2By(const vector<T *> &list);
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
	findTargetEnemyBy(const vector<T *> &list, bool isTowerDected);
	bool				checkBase();

	bool				stepBack();
	bool				stepBack2();
	bool				checkRetri();
	void				stepOn();
	void				changeSide(Vec2 sp);

	inline void			autoFlip(CharacterBase* attacker);

	void				removeDamageDisplay(CCNode *damageDisplay);

public:
	bool hasTempAttackValue1() { return getTempAttackValue1() > 0; }
	// UI
	void updateHpBar();
	void updateDataByLVOnly();
	void lockSkill4Button() {
		if (isPlayer())
			getGameLayer()->getHudLayer()->skill4Button->setLock();
	}
	void unlockSkill4Button() {
		if (isPlayer())
			getGameLayer()->getHudLayer()->skill4Button->unLock();
	}
	void lockSkill5Button() {
		if (isPlayer())
			getGameLayer()->getHudLayer()->skill5Button->setLock();
	}
	void unlockSkill5Button() {
		if (isPlayer())
			getGameLayer()->getHudLayer()->skill5Button->unLock();
	}
	void lockOugisButtons() {
		if (isPlayer()) {
			getGameLayer()->getHudLayer()->skill4Button->setLock();
			getGameLayer()->getHudLayer()->skill5Button->setLock();
		}
	}
	void unlockOugisButtons() {
		if (isPlayer()) {
			getGameLayer()->getHudLayer()->skill4Button->unLock();
			getGameLayer()->getHudLayer()->skill5Button->unLock();
		}
	}
	// character extensions
	// Mode Menu "Hp": selama aktif, HP pemain tidak boleh turun di bawah nilai preset (lihat CharacterBase.cpp).
	uint32_t applyHpLock(uint32_t var);
	void setHPValue(uint32_t var, bool isUpdateHpBar = true) {
		setHP(applyHpLock(var));
		if (isUpdateHpBar)
			updateHpBar();
	}
	void setMaxHPValue(uint32_t var, bool isUpdateHpBar = true) {
		setMaxHP(var);
		if (isUpdateHpBar)
			updateHpBar();
	}
	void resetDefenseValue(int def) {
		if (_defense > 0 && _defense > def)
			_defense -= def;
		else
			_defense = 0;
	}
	bool isGuardian() { return _name == GuardianEnum::Juubi; }
	bool isNotGuardian() { return !isGuardian(); }
	// role extensions
	bool isCom() { return _role == Role::Com; }
	bool isPlayer() { return _role == Role::Player; }
	bool isPlayerOrCom() { return isPlayer() || isCom(); }
	bool isFlog() { return _role == Role::Flog; }
	bool isTower() { return _role == Role::Tower; }
	bool isBullet() { return _role == Role::Bullet; }
	bool isClone() { return _role == Role::Clone; }
	bool isKugutsu() { return _role == Role::Kugutsu; }
	bool isMon() { return _role == Role::Mon; }
	bool isSummon() { return _role == Role::Summon; }
	bool isNotCom() { return _role != Role::Com; }
	bool isNotPlayer() { return _role != Role::Player; }
	bool isNotFlog() { return _role != Role::Flog; }
	bool isNotTower() { return _role != Role::Tower; }
	bool isNotBullet() { return _role != Role::Bullet; }
	bool isNotClone() { return _role != Role::Clone; }
	bool isNotKugutsu() { return _role != Role::Kugutsu; }
	bool isNotMon() { return _role != Role::Mon; }
	bool isNotSummon() { return _role != Role::Summon; }
	// group extensions
	bool isKonohaGroup() { return _group == Group::Konoha; }
	bool isAkatsukiGroup() { return _group == Group::Akatsuki; }
	// monster extensions
	bool hasMonsterArrayAny() { return !_monsterArray.empty(); }
	void removeMon(CharacterBase *mo) {
		if (hasMonsterArrayAny())
			std::erase(_monsterArray, mo);
	}
	void removeAllMonAndCleanup(const string &name) {
		if (hasMonsterArrayAny()) {
			for (auto mo : _monsterArray)
			{
				if (mo->getName() == name)
				{
					std::erase(_monsterArray, mo);
					mo->removeFromParent();
				}
			}
		}
	}
	// State extensions

	// State is IDLE, WALK or NATTACK
	bool isFreeState() {
		return _state == State::IDLE || _state == State::WALK || _state == State::NATTACK;
	}
	// Action extensions
	bool hasAction(ActionFlag action) {
		return (_actionFlag & action) != ActionFlag::None;
	}
	// Utilities
	void increaseAllCkrs(uint32_t value, bool enableLv2 = true, bool enableLv4 = true);
	void increaseHpAndUpdateUI(uint32_t value);
protected:
	// find enemy extensions
	bool findHero(int searchRange, bool masterRange = false) { return findEnemy(Role::Hero, searchRange, masterRange); }
	bool findFlog(int searchRange, bool masterRange = false) { return findEnemy(Role::Flog, searchRange, masterRange); }
	bool findTower(int searchRange, bool masterRange = false) { return findEnemy(Role::Tower, searchRange, masterRange); }
	bool notFindHero(int searchRange, bool masterRange = false) { return !findEnemy(Role::Hero, searchRange, masterRange); }
	bool notFindFlog(int searchRange, bool masterRange = false) { return !findEnemy(Role::Flog, searchRange, masterRange); }
	bool notFindTower(int searchRange, bool masterRange = false) { return !findEnemy(Role::Tower, searchRange, masterRange); }
	bool findHeroHalf() { return findEnemy2(Role::Hero); }
	bool findFlogHalf() { return findEnemy2(Role::Flog); }
	bool findTowerHalf() { return findEnemy2(Role::Tower); }
	bool notFindHeroHalf() { return !findEnemy2(Role::Hero); }
	bool notFindFlogHalf() { return !findEnemy2(Role::Flog); }
	bool notFindTowerHalf() { return !findEnemy2(Role::Tower); }
	// AI extensions
	void tryBuyGear(GearType gear1, GearType gear2, GearType gear3) {
		if (getCoin() >= 500 && getGearArray().size() < 3 && !_isControlled && getGameLayer()->_enableGear)
		{
			if (getGearArray().size() == 0)
				setGear(gear1);
			else if (getGearArray().size() == 1)
				setGear(gear2);
			else if (getGearArray().size() == 2)
				setGear(gear3);
		}
	}
	void tryUseGear6() {
		if (_isCanGear06)
		{
			if ((_state == State::FLOAT ||
				 _state == State::AIRHURT ||
				 _state == State::HURT ||
				 _state == State::KNOCKDOWN) &&
				getHpPercent() < 0.5 && !_isArmored && !_isInvincible)
			{
				useGear(GearType::Gear06);
			}
		}
	}
	bool needBackToTowerToRestoreHP(bool isNeedBack = true) {
		if (checkRetri() && isNeedBack)
		{
			if (_mainTarget)
			{
				if (stepBack2())
				{
					if (_isCanGear00 && !_isArmored)
						useGear(GearType::Gear00);
					return true;
				}
			}
			else
			{
				if (_isCanGear00)
					useGear(GearType::Gear00);

				if (stepBack())
					return true;
			}
		}
		return false;
	}
	bool needBackToDefendTower(bool isNeedBack = true) {
		if (isBaseDanger && checkBase() && !_isControlled && isNeedBack)
		{
			bool needBack = false;
			if (isAkatsukiGroup())
			{
				if (getPositionX() < 85 * 32)
					needBack = true;
			}
			else
			{
				if (getPositionX() > 11 * 32)
					needBack = true;
			}

			if (needBack)
			{
				if (_isCanGear00)
					useGear(GearType::Gear00);

				if (stepBack2())
					return true;
			}
		}
		return false;
	}
	bool checkMove(float x = 32, float y = 32) {
		auto sp = getDistanceToTarget();
		if (abs(sp.x) > x || abs(sp.y) > y)
		{
			auto moveDirection = sp.getNormalized();
			walk(moveDirection);
			return true;
		}
		return false;
	}
	void checkHealingState() {
		if (_isHealing && getHpPercent() < 1)
		{
			if (isFreeState())
				idle();
		}
		else
		{
			if (_isCanGear00 && !_isArmored)
				useGear(GearType::Gear00);

			stepOn();
		}
	}
	Vec2 getDirByMoveTo(CharacterBase *target) {
		return (target->getPosition() - getPosition()).getNormalized();
	}
	Vec2 getDistanceToTarget() {
		return _mainTarget->_originY
			? Vec2(_mainTarget->getPositionX(), _mainTarget->_originY) - getPosition()
			: _mainTarget->getPosition() - getPosition();
	}
	Vec2 getDistanceToTargetAndIgnoreOriginY() {
		return _mainTarget->getPosition() - getPosition();
	}

/**
 * Callbacks
 */
protected:
	virtual bool onAcceptAttack(CharacterBase *attacker) { return true; }
	// Returns true will call CharacterBase::setDamage(attacker), false otherwise.
	virtual bool onHit(CharacterBase *attacker) { return true; }
	// Returns true will call CharacterBase::setDamage(attacker), false otherwise.
	virtual bool onBulletHit(CharacterBase *attacker) { return true; }

	virtual void onSetTrap(const string &trapType) { }

	void clearActionData() {
		_actionFlag = ActionFlag::None;
		_actionMap.clear();
	}

private:
	ActionFlag	_actionFlag;
	ActionMap	_actionMap;

	bool _affectedByTower;
};
