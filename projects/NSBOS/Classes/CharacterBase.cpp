#include "CharacterBase.h"
#include "Core/Provider.hpp"
#include "HudLayer.h"
#include "LoadLayer.h"
#include "GameLayer.h"
#include "GameMode/GameModeImpl.h"
#include "MyUtils/CCShake.h"
#include "Data/UnitDefines.h"
#include "Systems/CommandSystem.hpp"
#include "Systems/MirrorShadowSystem.hpp"
#include "Utils/Debug/UnitDebug.hpp"

CharacterBase::~CharacterBase()
{
	if (auto gl = getGameLayer())
		gl->removeZoomSource(this);
	releaseAssistAsset();
}

CharacterBase::CharacterBase()
{
	_state = State::WALK;

	_idleAction = nullptr;
	_nAttackAction = nullptr;
	_walkAction = nullptr;
	_hurtAction = nullptr;
	_airHurtAction = nullptr;
	_knockDownAction = nullptr;
	_floatAction = nullptr;
	_deadAction = nullptr;
	_skill1Action = nullptr;
	_skill2Action = nullptr;
	_skill3Action = nullptr;
	_skill4Action = nullptr;
	_skill5Action = nullptr;

	skillSPC1Array = nullptr;
	skillSPC2Array = nullptr;
	skillSPC3Array = nullptr;
	skillSPC4Array = nullptr;
	skillSPC5Array = nullptr;
	for (int i = 0; i < 21; ++i)
		skillActionArrays[i] = nullptr;

	gearCKRValue = 0;
	gearRecoverValue = 0;
	isAttackGainCKR = false;
	isGearCD = false;
	hasArmorBroken = false;
	hasArmor = false;
	battleCondiction = 0;
	hearts = 0;
	isHurtingTower = false;
	damageEffectCount = 0;

	_isSuicide = false;

	_charId = 0;
	_backY = 0;
	_diretionY = 0;

	_isAllAttackLocked = false;
	_isOnlySkillLocked = false;
	_sAttack1isDouble = false;
	_sAttack2isDouble = false;
	_sAttack3isDouble = false;
	_sAttack4isDouble = false;

	_moveAction = nullptr;
	_jumpUPAction = nullptr;
	_floatUPAction = nullptr;

	_hurtFromLeft = false;
	_hurtFromRight = false;
	_isFlipped = false;
	_isHitOne = false;
	_isCatchOne = false;
	_isHealing = false;
	_isVisable = true;
	_isSticking = false;
	_isControlled = false;
	_isPossessed = false;

	_isCanSkill1 = true;
	_isCanSkill2 = true;
	_isCanSkill3 = true;
	_isCanItem1 = true;
	_isCanOugis1 = false;
	_isCanOugis2 = false;

	_isCanGear00 = false;
	_isCanGear03 = false;
	_isCanGear06 = false;

	enemyCombatPoint = 0;
	// totalCombatPoint = 0;
	friendCombatPoint = 0;

	isBaseDanger = false;

	_sAttackCombatPoint1 = 0;
	_sAttackCombatPoint2 = 0;
	_sAttackCombatPoint3 = 0;
	_sAttackCombatPoint4 = 0;
	_sAttackCombatPoint5 = 0;

	_master = nullptr;
	_controller = nullptr;
	_secmaster = nullptr;
	_slayer = nullptr;
	_sticker = nullptr;

	_mainTarget = nullptr;

	_deadNum = 0;
	_flogNum = 0;

	_knockLength = 0;
	_knockDirection = false;

	_originY = 0;

	_tempAttackValue1 = nullptr;

	_healBuffEffect = nullptr;
	_powerBuffEffect = nullptr;
	_skillBuffEffect = nullptr;
	_healItemEffect = nullptr;
	_speedItemEffect = nullptr;
	_dehealBuffEffect = nullptr;

	_buffStartTime = 0;
	_debuffStartTime = 0;
	_heartEffect = nullptr;

	_shadow = nullptr;

	_healBuffValue = 0;
	_skillUPBuffValue = 0;
	_skillChangeBuffValue = 0;
	_kbIdleTimer = 0.0f;
	_kbYinReady = false;
	_kbYinDmgBuffActive = false;
	_kbScalpelDmgBuffActive = false;
	_kbCloneSpawnPosOverride = false;
	_kbCloneSideToggle = false;
	_isMimosaPuppet = false;
	_kbPuppetMaster = nullptr;
	_kbPuppetGroupSwapped = false;
	_kbFeatherStunEffect = nullptr;
	_dehealBuffValue = 0;
	_powerUPBuffValue = 0;
	_hpBar = nullptr;

	_defense = 0;
	_exp = 0;
	_level = 1;

	_isInvincible = false;
	_isTaunt = false;
	_isArmored = false;

	_rebornTime = 5;

	_markPoint = Vec2(0, 0);
	_startPoint = Vec2(0, 0);

	rebornLabelTime = 0;

	_isAI = false;

	_actionFlag = ActionFlag::None;

	_affectedByTower = false;
}

void CharacterBase::setID(const string &name, Role role, Group group)
{
}

void CharacterBase::setHPbar()
{
}

void CharacterBase::setShadows()
{
}

// ---- Shadows toggle (Pause menu: Img/shadows_on.png / Img/shadows_off.png) ----
// off : shadow.png (frame "shadows" dari Effects/Shadows.plist), semua unit
// on  : pantulan cermin (MirrorSprite, lihat Systems/MirrorShadowSystem.hpp) untuk kategori yang
//       dipilih lewat BlueBtn di PauseLayer; unit di luar kategori tetap pakai shadow.png.
static int s_mirrorShadow = -1; // cache supaya tidak baca UserDefault tiap frame

bool CharacterBase::isMirrorShadow()
{
	if (s_mirrorShadow < 0)
		s_mirrorShadow = UserDefault::sharedUserDefault()->getBoolForKey("isShadows") ? 1 : 0;
	return s_mirrorShadow == 1;
}

void CharacterBase::setMirrorShadow(bool on)
{
	s_mirrorShadow = on ? 1 : 0;
	UserDefault::sharedUserDefault()->setBoolForKey("isShadows", on);
}

void CharacterBase::createShadowSprite()
{
	_shadow = Sprite::createWithSpriteFrameName("shadows");
	_shadow->setAnchorPoint(Vec2(0.5, 0.5));
	_shadow->setPosition(getPosition());
	getGameLayer()->shadowBatch->addChild(_shadow);
}

void CharacterBase::syncShadow()
{
	if (!_shadow)
		return;

	const float groundY = _originY ? _originY : getPositionY();
	_shadow->setPosition(Vec2(getPositionX(), groundY));
	// unit yang sedang dipantulkan tidak butuh shadow.png (pakai opacity, bukan visible,
	// karena visible diatur banyak tempat lain: invisible skill, reborn, dst.)
	_shadow->setOpacity(MirrorShadow::applies(this) ? 0 : 255);
}

// Pantulan dibuat untuk SEMUA unit yang masuk GameLayer (Karakter, Mon, Bullet, Kugutsu,
// Kuchiyose, Flog); MirrorSprite sendiri yang memutuskan tampil / tidak sesuai mode.
void CharacterBase::onEnter()
{
	Sprite::onEnter();
	// Jangan addChild ke GameLayer di sini: GameLayer sedang me-loop child-nya (CCNode::onEnter),
	// menambah child saat loop bisa me-realloc array dan membuat crash. Tunda satu frame.
	if (!_mirrorAttached)
		scheduleOnce(schedule_selector(CharacterBase::deferAttachMirror), 0.0f);
}

void CharacterBase::deferAttachMirror(float)
{
	attachMirrorShadow();
}

void CharacterBase::attachMirrorShadow()
{
	if (_mirrorAttached)
		return;

	auto layer = getGameLayer();
	if (!layer || getParent() != static_cast<Node *>(layer))
		return;
	if (isTower() || isGuardian())
		return;

	if (auto mirror = MirrorSprite::create(this))
	{
		_mirrorAttached = true;
		layer->addChild(mirror, kShadowOrder);
	}
}

void CharacterBase::changeHPbar()
{
}

void CharacterBase::updateDataByLVOnly()
{
	uint32_t maxHP = getMaxHP();
	uint32_t nAtkValue = getNAttackValue();
	if (_level >= 2)
	{
		_isCanOugis1 = true;
		if (isPlayer())
		{
			getGameLayer()->setCKRLose(false);
			getGameLayer()->removeOugisMark(1);
		}
		maxHP += 500;
		nAtkValue += 9;
		_rebornTime += 1;
	}
	if (_level >= 3)
	{
		maxHP += 1000;
		nAtkValue += 18;
		_rebornTime += 2;
	}
	if (_level >= 4)
	{
		_isCanOugis2 = true;
		if (isPlayer())
		{
			getGameLayer()->setCKRLose(true);
			getGameLayer()->removeOugisMark(2);
		}
		maxHP += 2000;
		nAtkValue += 27;
		_rebornTime += 3;
	}
	if (_level >= 5)
	{
		maxHP += 2500;
		nAtkValue += 36;
		_rebornTime += 4;
	}
	if (_level >= 6)
	{
		maxHP += 3000;
		nAtkValue += 45;
		_rebornTime += 5;
	}
	setMaxHPValue(maxHP, false);
	setNAttackValue(nAtkValue);
}

void CharacterBase::readData(CCArray *tmpData, string &attackType, uint32_t &attackValue, int &attackRangeX, int &attackRangeY, uint32_t &cooldown, int &combatPoint, int *displaySize)
{
	// Dibaca berdasarkan NAMA key (<p type="...">), bukan urutan, supaya <p> opsional
	// seperti displaySize boleh diletakkan di posisi mana pun tanpa menggeser data lain.
	combatPoint = 0; // perilaku lama: combatPoint selalu 0 karena tidak ada di XML
	if (displaySize)
		*displaySize = 0; // 0 = ukuran asli (tidak ada <p type="displaySize">)

	CCDictionary *tmpDict;
	CCDictElement *ele = nullptr;

	for (uint32_t i = 0; i < tmpData->count(); ++i)
	{
		tmpDict = (CCDictionary *)(tmpData->objectAtIndex(i));
		CCDICT_FOREACH(tmpDict, ele)
		{
			const string key(ele->getStrKey());
			const CCString *value = tmpDict->valueForKey(key);
			if (key == "attackType")
				attackType = value->m_sString;
			else if (key == "attackValue")
				attackValue = value->uintValue();
			else if (key == "attackRangeX")
				attackRangeX = value->intValue();
			else if (key == "attackRangeY")
				attackRangeY = value->intValue();
			else if (key == "cd")
				cooldown = value->uintValue();
			else if (key == "combatPoint")
				combatPoint = value->intValue();
			else if (key == "displaySize" && displaySize)
				*displaySize = value->intValue();
		}
	}
}

void CharacterBase::update(float dt)
{
	if (_healBuffEffect)
	{
		_healBuffEffect->setPositionX(getContentSize().width / 2 + (_isFlipped ? 2 : -2));
	}
	if (_powerBuffEffect)
	{
		_powerBuffEffect->setPositionX(getContentSize().width / 2 + (_isFlipped ? 2 : -2));
	}
	if (_skillBuffEffect)
	{
		_skillBuffEffect->setPositionX(getContentSize().width / 2);
	}

	if (_heartEffect)
	{
		_heartEffect->setPositionX(getContentSize().width / 2 + (_isFlipped ? 22 : -22));
	}

	if (_healItemEffect)
	{
		_healItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
										  _height));
	}

	if (_speedItemEffect)
	{
		_speedItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
										   _height));
	}

	/*if(_kaguraEffect){
		_kaguraEffect->setPosition(Vec2(getPositionX(),getPositionY()+getContentSize().height/2));
	}*/

	if (_dehealBuffEffect)
	{
		_dehealBuffEffect->setPositionX(getContentSize().width / 2);
	}

	if (_shadow)
	{
		syncShadow();
	}

	if (!_isControlled && _state != State::DEAD)
	{
		if (isPlayerOrCom())
		{
			if (isNotGuardian())
			{
				if (isKonohaGroup() && getPositionX() <= 11 * 32)
				{
					_isHealing = true;
					if (getHpPercent() < 1.0f)
					{
						scheduleOnce(schedule_selector(CharacterBase::setRestore), 1.0f);
					}
				}
				else if (isAkatsukiGroup() && getPositionX() >= 85 * 32)
				{
					_isHealing = true;
					if (getHpPercent() < 1.0f)
					{
						scheduleOnce(schedule_selector(CharacterBase::setRestore), 1.0f);
					}
				}
				else
				{
					_isHealing = false;
				}
			}
		}
	}

	if (_state == State::WALK)
	{
		_desiredPosition = getPosition() + (_velocity * dt);

		if (isPlayer() && !_isAI && !_isInvincible && !_isArmored)
		{
			// save the stop Area
			for (auto tower : getGameLayer()->_TowerArray)
			{
				if (tower)
				{
					int metaWidth = 96;
					int metaHeight = 128;
					int metaX = tower->getPositionX() - metaWidth / 2;
					int metaY = tower->getPositionY() - metaHeight / 2;
					CCRect rect = CCRect(metaX, metaY + 32, metaWidth, metaHeight - 64);

					if (rect.containsPoint(_desiredPosition))
					{
						_affectedByTower = true;

						float anchorYpoint = metaY + metaHeight / 2;
						if (getPositionY() > anchorYpoint)
						{
							_velocity = Vec2(0, 1 * _walkSpeed * kSpeedBase);
						}
						else
						{
							_velocity = Vec2(0, -1 * _walkSpeed * kSpeedBase);
						}
						_desiredPosition = getPosition() + (_velocity * dt);
					}
				}
			}

			if (_affectedByTower && checkHasMovement())
			{
				_affectedByTower = false;
			}
		}

		float posX = MIN(getGameLayer()->currentMap->getMapSize().width * getGameLayer()->currentMap->getTileSize().width,
						 MAX(0, _desiredPosition.x));

		// map height		: 10
		// backgroud height	: 4.5
		// floor height		: 5.5
		float poxY = MIN(getGameLayer()->currentMap->getTileSize().height * 5.5, MAX(0, _desiredPosition.y));

		setPosition(Vec2(posX, poxY));
		getGameLayer()->reorderChild(this, -getPositionY());
		if (isPlayerOrCom())
		{
			CCNotificationCenter::sharedNotificationCenter()->postNotification("updateMap", this);
		}
	}

	layoutHpBarX();
}

// HP bar adalah child karakter, jadi ikut terskala saat setScale (displaySize / displaySize2).
// Skala bar dinetralkan (1 / skala induk) dan X-nya dihitung ulang supaya tetap di tengah
// dengan ukuran normal. Y tetap di getHeight() (di ruang lokal, mengikuti tinggi sprite yang diskala).
void CharacterBase::layoutHpBarX()
{
	if (!_hpBar)
		return;
	const float s = getScale();
	if (s <= 0.0f || _hpBar->getScale() == 0.0f) // skala 0 = sengaja disembunyikan (assist)
		return;
	_hpBar->setScale(1.0f / s);
	_hpBar->setPositionX(getContentSize().width / 2 - _hpBar->getHPBottom()->getContentSize().width / (2.0f * s));
}

void CharacterBase::updateHpBarPosition(float dt)
{
	if (_hpBar)
	{
		layoutHpBarX();
		_hpBar->setPositionY(getHeight());
	}
}

// Nama AI attacker untuk ct_hit. Sama dengan aiName di CharacterBase::setMon:
// alias Lua (CloneMon) > <p type="attackType"> di Unit/Mon/<nama>.xml > nama sendiri.
// Hanya class Monster yang punya XML AI. Bullet (trap/feather) juga ber-Role::Mon tapi
// bukan Monster, jadi jangan andalkan isMon(): pakai dynamic_cast.
static string catchAIName(CharacterBase *attacker)
{
	if (auto mon = dynamic_cast<Monster *>(attacker))
		return MonXmlAI::resolveSpawn(attacker->getName(), mon->getXmlAIType()); // salinan string
	return attacker->getName();
}

void CharacterBase::acceptAttack(Ref *object)
{
	auto attacker = (CharacterBase *)object;
	bool isCannotMiss = false;

	if (!onAcceptAttack(attacker))
		return;

	if (attacker->_state == State::O2ATTACK &&
		UnitFlagRegistry::has(attacker->getName(), UnitFlagRegistry::NeverMissOugis2))
	{
		isCannotMiss = true; // TODO: Add this as a parameter of CharacterBase::acceptAttack
	}

	if (getGroup() != attacker->getGroup() &&
		_isVisable &&
		(!_isInvincible || isCannotMiss) &&
		_state != State::DEAD)
	{
		// Tower
		if (isTower())
		{
			bool isHit = false;
			if (attacker->_attackType == "nAttack" &&
				attacker->_effectType != "f_hit" &&
				attacker->_effectType != "c_hit" &&
				attacker->_effectType != "o_hit" &&
				attacker->_effectType != "b_hit" &&
				attacker->_effectType != "bc_hit")
			{
				if (setHitBox().intersectsRect(attacker->setHalfBox()))
				{
					isHit = true;
				}
			}
			else if (attacker->_effectType == "n_hit")
			{
				bool isHitX = false;
				float distanceX = (attacker->getPosition() - getPosition()).x;

				float atkRangeX = attacker->_attackRangeX + attacker->getContentSize().width / 2 + getContentSize().width / 2;

				if (!attacker->_isFlipped && distanceX < 0 && -distanceX < atkRangeX)
				{
					_hurtFromLeft = true;
					isHitX = true;
				}
				else if (attacker->_isFlipped && distanceX > 0 && distanceX < atkRangeX)
				{
					_hurtFromRight = true;
					isHitX = true;
				}

				if (isHitX)
				{
					if (abs(getPositionY() - attacker->getPositionY()) <= attacker->_attackRangeY)
					{
						isHit = true;
					}
				}
			}

			if (isHit)
			{
				setDamage(attacker);

				if (!_isHitOne)
				{
					_isHitOne = true;
					auto call = CallFunc::create(std::bind(&CharacterBase::disableShack, this));
					auto delay = DelayTime::create(0.5f);
					auto seq = newSequence(CCShake::createWithStrength(0.1f, 2, 0), delay, call);
					runAction(seq);
				}
			}

			return;
		}
		// Bullet
		else if (attacker->isBullet())
		{
			if (setHitBox().intersectsRect(attacker->setHitBox()))
			{
				if (!onBulletHit(attacker))
					return;
				setDamage(attacker);

				const auto *kunaiDef = KunaiRegistry::defOf(attacker->getName());
				if (attacker->getName() == ProjectileEnum::HiraishinKunai ||
					(kunaiDef && kunaiDef->hitDealloc) ||
					SkillRegistry::is(attacker->getName(), ProjectileEnum::Shintenshin))
				{
					if (isPlayerOrCom() && isNotGuardian() && _state != State::DEAD)
					{
						attacker->stopAllActions();
						attacker->dealloc();

						if (SkillRegistry::is(attacker->getName(), ProjectileEnum::Shintenshin) && !attacker->_isCatchOne)
						{
							attacker->_isCatchOne = true;
							// FIX: jangan possess kalau pemakai skill sudah mati. Kalau Ino mati saat peluru masih
							// terbang, Ino::dead()/setActionResume sudah lewat dan timer resumeAction-nya tidak akan
							// pernah jalan, jadi korban terjebak di tim Ino selamanya (changeGroup tidak pernah dibalik).
							if (attacker->_master && attacker->_master->_state != State::DEAD)
							{
								_isControlled = true;
								_isPossessed = true;
								_controller = attacker->_master;
								// Watchdog: kalau pemakai skill mati/hilang tapi pelepasan normal terlewat, lepas korban.
								schedule(schedule_selector(CharacterBase::possessWatchTick), 0.2f);

								if (attacker->_master->_state == State::O2ATTACK)
								{
									attacker->_master->stopAllActions();
									attacker->_master->runAction(createAnimation(attacker->_master->skillSPC1Array, 10, false, false));
									attacker->_master->_isArmored = true;
									attacker->_master->_isInvincible = attacker->_master->isGodLocked();
								}
								// FIX: timer pelepasan possession SELALU dipasang (sebelumnya hanya kalau master sedang O2ATTACK,
								// sehingga korban tidak pernah dilepas kalau Ino sudah keluar dari state itu).
								attacker->_master->unschedule(schedule_selector(CharacterBase::resumeAction));
								attacker->_master->scheduleOnce(schedule_selector(CharacterBase::resumeAction), 15);

								if (_controller->isPlayer())
								{
									unschedule(schedule_selector(CharacterBase::setAI));
									_isAI = false;
									// Set controlled character to player
									getGameLayer()->controlChar = this;
									getGameLayer()->currentPlayer = this;
									getGameLayer()->getHudLayer()->updateSkillButtons();
									idle();
								}

								if (isPlayer())
								{
									doAI();
									getGameLayer()->getHudLayer()->_isAllButtonLocked = true;
								}
								changeGroup();
							}
						}
					}
				}
			}

			return;
		}
		else
		{
			bool isHitX = false;

			float distanceX = (attacker->getPosition() - getPosition()).x;

			float atkRangeX = attacker->_attackRangeX + attacker->getContentSize().width / 2 + getContentSize().width / 2;

			if (attacker->_attackType == "aAttack")
			{
				if (abs(distanceX) <= atkRangeX)
				{
					isHitX = true;
				}
			}
			else
			{
				if (!attacker->_isFlipped && distanceX < 0 && -distanceX < atkRangeX)
				{
					_hurtFromLeft = true;
					isHitX = true;
				}
				else if (attacker->_isFlipped && distanceX > 0 && distanceX < atkRangeX)
				{
					_hurtFromRight = true;
					isHitX = true;
				}
			}

			if (isHitX)
			{
				float attackerPosY;
				float currentPosY;
				if (attacker->_state == State::JUMP)
					attackerPosY = attacker->_originY;
				else
					attackerPosY = attacker->getPositionY();

				if (_state == State::FLOAT || _state == State::JUMP || _state == State::AIRHURT)
					currentPosY = _originY;
				else
					currentPosY = getPositionY();

				if (abs(currentPosY - attackerPosY) <= attacker->_attackRangeY)
				{
					auto hitType = attacker->_effectType;

					// hit or not !
					attacker->_isHitOne = true;

					// record the slayer
					_slayer = attacker;

					// flog hurt
					if (isFlog())
					{
						if (hitType == "o_hit")
						{
							setKnockLength(48);
							setKnockDirection(attacker->_isFlipped);
							hurt();
						}
						else if (hitType == "ac_hit")
						{
							airHurt();
						}
						else if (hitType == "f_hit" || hitType == "bf_hit")
						{
							autoFlip(attacker);
							floatUP(64, true);
						}
						else if (hitType == "f2_hit")
						{
							autoFlip(attacker);
							floatUP(128, true);
						}
						else if (hitType == "b_hit")
						{
							autoFlip(attacker);
							floatUP(16, false);
						}
						else if (hitType == "ab_hit")
						{
							absorb(attacker->getPosition(), true);
						}
						else if (hitType == "s_hit")
						{
							absorb(attacker->getPosition(), false);
						}
					}
					// hero hurt
					else if (isPlayerOrCom() || isClone())
					{
						if (hitType == "l_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(32);
							}
							hurt();
						}
						else if (hitType == "c_hit" ||
								 hitType == "bc_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}

							if (attacker->getName() == HeroEnum::Kakuzu && _sticker)
							{
								CharacterBase *stHero = _sticker;
								if (stHero->getName() == HeroEnum::Kakuzu && stHero->hearts <= 4)
								{
									attacker->hearts += 1;

									if (attacker->_heartEffect)
									{
										auto frame = getSpriteFrame("Heart_Effect_{:02d}", attacker->hearts);
										attacker->_heartEffect->setDisplayFrame(frame);
									}
								}

								if (attacker->isPlayer() && attacker->hearts > 0)
								{
									int monCount = 0;
									for (auto mo : attacker->getMonsterArray())
									{
										if (mo->getName() != "Traps")
										{
											monCount++;
										}
									}

									if (monCount < 3 && attacker->getLV() >= 2)
									{
										getGameLayer()->getHudLayer()->skill4Button->unLock();
									}
								}
							}
							else if (attacker->getName() == HeroEnum::Nagato && _sticker)
							{
								CharacterBase *stHero = _sticker;
								if (stHero->getName() == HeroEnum::Nagato && stHero->hearts <= 2)
									attacker->hearts += 1;
							}

							hurt();
						}
						else if (hitType == "ts_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							if (hurt() &&
								(!attacker->_isCatchOne || attacker->getName() == SkillEnum::FakeMinato))
							{
								attacker->_isCatchOne = true;
								if (attacker->_master)
								{
									if (attacker->getName() == SkillEnum::FakeMinato)
									{
										setPosition(Vec2(attacker->_master->_isFlipped ? attacker->_master->getPositionX() - 64 : attacker->_master->getPositionX() + 64,
														 attacker->_master->getPositionY() + 2));
									}
									else
									{
										setPosition(Vec2(attacker->_master->_isFlipped ? attacker->_master->getPositionX() - 48 : attacker->_master->getPositionX() + 48,
														 attacker->_master->getPositionY()));
									}

									CCNotificationCenter::sharedNotificationCenter()->postNotification("updateMap", this);
									getGameLayer()->reorderChild(this, -getPositionY());
								}
							}
						}
						else if (hitType == "sl_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							hurt();
							if (getWalkSpeed() == 224)
							{
								setWalkSpeed(112);
								schedule(schedule_selector(CharacterBase::disableDebuff), 3);
							}
						}
						else if (hitType == "ac_hit")
						{
							if (_state == State::FLOAT || _state == State::AIRHURT)
							{
								airHurt();
							}
							else
							{
								if (!_isArmored)
								{
									setKnockLength(1);
								}
								hurt();
							}
						}
						else if (hitType == "o_hit")
						{
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								if (!_isArmored)
								{
									setKnockLength(48);
								}
								setKnockDirection(attacker->_isFlipped);
								hardHurt(500, true, false, false, false);
							}
						}
						else if (hitType == "o2_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							setKnockDirection(attacker->_isFlipped);
							hardHurt(1000, true, false, false, true);
						}
						else if (hitType == "ob_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							setKnockDirection(attacker->_isFlipped);
							hardHurt(2000, true, false, false, true);

							if (_dehealBuffEffect)
							{
								_dehealBuffValue += 1000;
							}
							else
							{
								_dehealBuffValue = 1000;
								setBuffEffect("dhBuff");
								schedule(schedule_selector(CharacterBase::dehealBuff), 1);
							}
							scheduleOnce(schedule_selector(CharacterBase::disableBuff), 5);
						}
						else if (hitType == "ct_hit")
						{
							// Nama AI attacker: Lua CloneMon > XML attackType > nama sendiri (sama dgn setMon).
							const string atkName = catchAIName(attacker);
							// Mon (lua/Hook/Monster.lua): ct_hit = { delay, hurtAction, isCatch, isStick, isStun, recatch = detik }
							const auto *atkDef = MonDefRegistry::find(attacker->getName(), atkName);
							const bool defCatch = atkDef && atkDef->hasCatch;
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								if (attacker->_isCatchOne == false ||
									(defCatch && atkDef->catchHit.always))
								{
									if (attacker->_master)
									{
										if (defCatch)
										{
											const auto &c = atkDef->catchHit;
											if (hardHurt(c.delay, c.hurtAction, c.isCatch, c.isStick, c.isStun))
											{
												attacker->_isCatchOne = true;
												if (c.hasPos)
												{
													setPosition(Vec2(attacker->getPositionX() + (attacker->_isFlipped ? -c.posX : c.posX),
																	 attacker->getPositionY() + c.posY));
													getGameLayer()->reorderChild(this, -getPositionY());
												}
												if (c.face)
													setFlipX(!attacker->_isFlipped);
												if (c.recatch > 0.0f)
													scheduleOnce(schedule_selector(CharacterBase::reCatched), c.recatch);
											}
										}
										else if (atkName == SkillEnum::Senbon)
{
    bool underAttack = false;
    underAttack = hardHurt(3000, false, false, true, false);

    if (underAttack)
    {
        attacker->_isCatchOne = true;
        setPosition(Vec2(attacker->getPositionX(), attacker->getPositionY() + 1));
        getGameLayer()->reorderChild(this, -getPositionY());
    }
}
										else if (atkName == SkillEnum::SandBall)
										{
											if (hardHurt(1000, false, true, false, false))
											{
												attacker->_isCatchOne = true;
												scheduleOnce(schedule_selector(CharacterBase::reCatched), 0.9f);
											}
										}
										else if (
    // KageBom (dan aliasnya, mis. KageBom2) berbasis SKILL: hero mana pun yang memakainya kena cabang ini,
    // tanpa perlu terdaftar sebagai owner / alias Shikamaru.
    SkillRegistry::is(atkName, SkillEnum::KageBom) ||
    OwnerRegistry::is(attacker->_master->getName(), HeroEnum::Shikamaru, {SkillEnum::Kage, SkillEnum::KageHand, SkillEnum::KageHands, SkillEnum::KageBom, SkillEnum::QuanRen}) ||
    CatchRegistry::map().resolve(attacker->_master->getName()) == HeroEnum::Shikamaru
)
										{
											bool underAttack = false;
											if (SkillRegistry::is(atkName, SkillEnum::KageHand))
											{
												underAttack = hardHurt(6000, false, false, true, false);
												if (underAttack)
												{
													attacker->stopAllActions();
													attacker->schedule(schedule_selector(CharacterBase::getSticker), 0.1f);
													lbAttackerId = attacker->_master->getCharId();
													schedule(schedule_selector(CharacterBase::lostBlood), 1.0f);
													lostBloodValue = 400;
													scheduleOnce(schedule_selector(CharacterBase::removeLostBlood), 6.0f);
												}
											}
											else if (SkillRegistry::is(atkName, SkillEnum::QuanRen) ||
													 SkillRegistry::is(atkName, SkillEnum::KageBom))
											{
												underAttack = hardHurt(3000, false, false, true, false);
											}

											if (underAttack)
											{
												attacker->_isCatchOne = true;
												setPosition(Vec2(attacker->getPositionX(), attacker->getPositionY() + 1));
												getGameLayer()->reorderChild(this, -getPositionY());
											}
										}
										else if (CatchRegistry::map().resolve(attacker->_master->getName()) == HeroEnum::Itachi ||
												 CatchRegistry::map().resolve(attacker->_master->getName()) == HeroEnum::Chiyo)
										{
											bool underAttack = false;

											// CloneCatch (lua/Hook/Catch.lua): master alias (mis. Guy -> Itachi)
											// diperlakukan seperti master aslinya di cabang ini.
											if (CatchRegistry::map().resolve(attacker->_master->getName()) == HeroEnum::Chiyo)
											{
												underAttack = hardHurt(2000, false, false, true, false);
											}
											else
											{
												underAttack = hardHurt(3000, false, false, true, false);
											}
											if (underAttack)
											{
												attacker->_isCatchOne = true;
												setPosition(Vec2(attacker->getPositionX() + 2, attacker->getPositionY() - 2));
												getGameLayer()->reorderChild(this, -getPositionY());
											}
										}
										else if (attacker->_master->getName() == HeroEnum::Nagato)
										{
											bool underAttack = false;

											if (atkName == HeroEnum::NarakaPath)
												underAttack = hardHurt(2000, false, false, true, false);

											if (underAttack)
											{
												attacker->_isCatchOne = true;
												setPosition(Vec2(getPositionX() + (_isFlipped ? -30 : 30), getPositionY() - 10));
												getGameLayer()->reorderChild(this, -getPositionY());
											}
										}
									}
									else
									{
										if (CatchRegistry::map().resolve(atkName) == HeroEnum::Lee ||
											atkName == HeroEnum::RockLee)
										{
											if (hardHurt(1000, false, true, false, false))
											{
												attacker->_isCatchOne = true;
												scheduleOnce(schedule_selector(CharacterBase::reCatched), 1.1f);
											}
										}
										else if (CatchRegistry::map().resolve(atkName) == HeroEnum::Kakuzu)
										{
											bool underAttack = false;

											if (!_isArmored)
											{
												setKnockLength(1);
											}
											underAttack = hardHurt(1500, false, false, true, true);

											if (underAttack)
											{
												attacker->_isCatchOne = true;
												setPosition(Vec2(attacker->getPositionX() + (attacker->_isFlipped ? -28 : 28), attacker->getPositionY() - 1));
												setFlipX(attacker->_isFlipped ? false : true);
												getGameLayer()->reorderChild(this, -getPositionY());
											}
										}
										else if (atkName == HeroEnum::Tobi)
										{
											if (!_isArmored)
											{
												setKnockLength(1);
											}
											hardHurt(1000, true, false, false, false);
										}
									}
								}
							}
						}
						else if (hitType == "f_hit" || hitType == "bf_hit")
						{
							autoFlip(attacker);
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								floatUP(64, true);
							}
						}
						else if (hitType == "f2_hit")
						{
							autoFlip(attacker);
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								floatUP(128, true);
							}
						}
						else if (hitType == "b_hit")
						{
							autoFlip(attacker);

							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								floatUP(16, false);
							}
						}
						else if (hitType == "ab_hit")
						{
							absorb(attacker->getPosition(), true);
						}
						else if (hitType == "s_hit")
						{
							absorb(attacker->getPosition(), false);
						}
					}

					if (onHit(attacker))
						setDamage(attacker);
				}
			}
		}
	}
}

FiniteTimeAction *CharacterBase::createAnimation(CCArray *ationArray, uint8_t fps, bool isLoop, bool isReturnToIdle)
{
	if (ationArray == nullptr || ationArray->count() == 0)
		return nullptr;

	Vector<SpriteFrame *> spriteFrames;
	Vector<FiniteTimeAction *> list;
	Animation *tempAnimation;
	FiniteTimeAction *tempAction;
	FiniteTimeAction *seq;
	Ref *tObject;
	bool isContinued = false; // set by <e type="setContinue">, everything after it is ignored

	// displaySize2 berlaku per action: kalau action ini tidak punya <p type="displaySize2">
	// (event "setDisplaySize2" di elemen pertama), kembalikan ukuran ke normal di awal action.
	// Tanpa ini, ukuran dari action sebelumnya (mis. skill) akan terbawa ke idle/walk.
	{
		auto first = dynamic_cast<CCDictionary *>(ationArray->objectAtIndex(0));
		if (!first || !first->objectForKey("setDisplaySize2"))
			list.pushBack(CallFunc::create(std::bind(&CharacterBase::setDisplaySize2, this, 0)));
	}
	const ssize_t preludeCount = list.size();

	CCARRAY_FOREACH(ationArray, tObject)
	{
		if (isContinued)
			break;

		auto dic = (CCDictionary *)tObject;
		CCDictElement *ele = nullptr;

		CCDICT_FOREACH(dic, ele)
		{
			const string key(ele->getStrKey());
			const string keyValue(dic->valueForKey(key)->m_sString);
			if (key == "f")
			{
				auto frame = getSpriteFrame(keyValue);
				if (frame) // frame tidak ada di cache (plist belum dimuat) -> lewati, jangan crash
					spriteFrames.pushBack(frame);
				else
					CCLOG("createAnimation: frame '%s' tidak ditemukan", keyValue.c_str());
			}
			else
			{
				tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 1.0f / fps);
				tempAction = Animate::create(tempAnimation);

				list.pushBack(tempAction);
				if (key == "setAttackBox")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setAttackBox, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setSound")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setSound, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setDSound")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setDSound, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setDelay")
				{
					float delayTime = dic->valueForKey(key)->intValue();
					auto delay = DelayTime::create(delayTime / 100.0f);
					list.pushBack(delay);
				}
				else if (key == "setZoomIn")
				{
					int percent = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setZoomIn, this, percent));
					list.pushBack(call);
				}
				else if (key == "setZoomOut")
				{
					int percent = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setZoomOut, this, percent));
					list.pushBack(call);
				}
				else if (key == "setMove")
				{
					int moveLength = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setMove, this, moveLength));
					list.pushBack(call);
				}
				else if (key == "setSkillEffect")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setSkillEffect, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setJump")
				{
					bool jumpDirection = dic->valueForKey(key)->boolValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setJump, this, jumpDirection));
					list.pushBack(call);
				}
				else if (key == "setCharge")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::getCollider, this));
					list.pushBack(call);
					int moveLength = dic->valueForKey(key)->intValue();
					call = CallFunc::create(std::bind(&CharacterBase::setCharge, this, moveLength));
					list.pushBack(call);
				}
				else if (key == "setChargeB")
				{
					int moveLength = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setChargeB, this, moveLength));
					list.pushBack(call);
				}
				else if (key == "setClone")
				{
					int cloneTime = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setClone, this, cloneTime));
					list.pushBack(call);
				}
				else if (key == "setMon")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setMon, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setSpawn")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setSpawn, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setFont")
				{
					// const char *split = ",";
					// char *p;
					// char str[] = char[strlen(keyValue)];
					// strcpy(str, keyValue);
					// p = strtok(str, split);
					// vector<string> valueVector;
					// while (p != nullptr)
					// {
					// 	valueVector.push_back(p);
					// 	p = strtok(nullptr, split);
					// }

					// auto call = CallFunc::create(std::bind(&CharacterBase::setFontEffect, this, valueVector));
					// list.pushBack(call);
				}
				else if (key == "setBuff")
				{
					int buffValue = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setBuff, this, buffValue));
					list.pushBack(call);
				}
				else if (key == "setCommand")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setCommand, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setDetonation")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::dealloc, this));
					list.pushBack(call);
				}
				else if (key == "setBullet")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setBullet, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setMonAttack")
				{
					int skillNum = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setMonAttack, this, skillNum));
					list.pushBack(call);
				}
				else if (key == "setTrap")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setTrap, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setActionResume")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setActionResume, this));
					list.pushBack(call);
				}
				else if (key == "setActionResume2")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setActionResume2, this));
					list.pushBack(call);
				}
				else if (key == "setShadow")
				{
					auto frame = spriteFrames.at(spriteFrames.size() - 1);
					auto call = CallFunc::create(std::bind(&CharacterBase::setShadow, this, frame));
					list.pushBack(call);
				}
				else if (key == "setTransform")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setTransform, this));
					list.pushBack(call);
				}
				else if (key == "setOugis")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setOugis, this));
					list.pushBack(call);
				}
				else if (key == "stopJump")
				{
					int stopTime = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::stopJump, this, stopTime));
					list.pushBack(call);
				}
				else if (key == "setFlipped")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setCharFlip, this));
					list.pushBack(call);
				}
				else if (key == "setDisplaySize2" || key == "displaySize3")
				{
					// setDisplaySize2 = dari <p type="displaySize2"> di data action (diselipkan parser di awal frame).
					// displaySize3    = <p type="displaySize3"> langsung di antara <f>: berlaku mulai frame itu.
					int units = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setDisplaySize2, this, units));
					list.pushBack(call);
				}
				else if (key == "setContinue")
				{
					// Jump to another action (Spc1..Spc5). The sequence ends right here:
					// no more events/frames and no automatic idle(), the target action does its own.
					auto call = CallFunc::create(std::bind(&CharacterBase::setContinue, this, keyValue));
					list.pushBack(call);
					isContinued = true;
					spriteFrames.clear();
					break;
				}

				spriteFrames.clear();
			}
		}
	}
	if (!spriteFrames.empty())
	{
		tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 1.0f / fps);
		tempAction = Animate::create(tempAnimation);
		list.pushBack(tempAction);
	}

	if (list.size() == preludeCount)
		return nullptr; // tidak ada frame yang valid (mis. plist belum dimuat): jangan buat Sequence kosong

	if (isContinued)
	{
		// never loop / never idle: control is handed to the target action
		return Sequence::create(list);
	}

	if (isLoop)
	{
		seq = RepeatForever::create(Sequence::create(list));
	}
	else
	{
		if (isReturnToIdle)
		{
			auto call = CallFunc::create(std::bind(&CharacterBase::idle, this));
			list.pushBack(call);
		}

		seq = Sequence::create(list);
	}

	return seq;
}

void CharacterBase::setDisplaySize2(int units)
{
	float factor = 1.0f + units / 10.0f;
	if (factor < 0.05f)
		factor = 0.05f;
	if (factor == _displaySize2Factor)
		return;

	// Relatif terhadap skala sekarang, jadi tidak menimpa skala dasar
	// (displaySize di Idle untuk Mon, atau setScale dari luar seperti bullet 0.8f).
	setScale(getScale() / _displaySize2Factor * factor);
	_displaySize2Factor = factor;
	layoutHpBarX(); // jaga HP bar tetap ukuran normal
}

void CharacterBase::setCharFlip()
{
	if (_isFlipped)
	{
		setFlipX(false);
		_isFlipped = false; // TODO: Upgrade to V4 then use Sprite::_isFlippedX instead
	}
	else
	{
		setFlipX(true);
		_isFlipped = true;
	}
}

void CharacterBase::setShadow(SpriteFrame *frame)
{
	auto charN = Sprite::createWithSpriteFrame(frame);
	charN->setVisible(false);
	if (isKonohaGroup())
	{
		charN->setColor(ccGREEN);
	}
	else
	{
		charN->setColor(ccRED);
	}

	charN->setOpacity(180);
	charN->setAnchorPoint(Vec2(0.5, 0));
	charN->setFlipX(_isFlipped);
	charN->setPosition(getPosition());
	auto delay = DelayTime::create(0.1f);
	auto call = CallFunc::create(std::bind(&CharacterBase::enableShadow, this, charN));
	auto seq = newSequence(delay, call);
	charN->runAction(seq);
	getGameLayer()->addChild(charN, -getPositionY() - 1);
}

void CharacterBase::enableShadow(Sprite *charN)
{
	charN->setVisible(true);
	auto delay = DelayTime::create(0.1f);
	auto call = CallFunc::create(std::bind(&CharacterBase::disableShadow, this, charN));
	auto seq = newSequence(delay, call);
	charN->runAction(seq);
}

void CharacterBase::disableShadow(Sprite *charN)
{
	charN->stopAllActions();
	charN->removeFromParent();
}

CCArray *CharacterBase::getSpcArray(const string &name) const
{
	// accepts "Spc1".."Spc5", "Spc01".."Spc05" and "Skill01".."Skill20" (case-insensitive)
	string s;
	for (char c : name)
	{
		if (c != ' ' && c != '\t')
			s += (char)tolower((unsigned char)c);
	}
	// Also accepts the XML action name directly: "Skill01".."Skill20" (XML action #8..#27).
	// Empty actions (e.g. <frame></frame>) are treated as missing.
	if (s.size() >= 6 && s.compare(0, 5, "skill") == 0)
	{
		int n = atoi(s.c_str() + 5);
		if (n < 1 || n > 20)
			return nullptr;
		CCArray *arr = skillActionArrays[n];
		return (arr && arr->count() > 0) ? arr : nullptr;
	}

	if (s.size() < 4 || s.compare(0, 3, "spc") != 0)
		return nullptr;

	switch (atoi(s.c_str() + 3))
	{
	case 1:
		return skillSPC1Array;
	case 2:
		return skillSPC2Array;
	case 3:
		return skillSPC3Array;
	case 4:
		return skillSPC4Array;
	case 5:
		return skillSPC5Array;
	default:
		return nullptr;
	}
}

void CharacterBase::setContinue(const string &target)
{
	FiniteTimeAction *action = nullptr;
	auto arr = getSpcArray(target);
	if (arr)
		action = createAnimation(arr, 10, false, true);

	if (!action)
	{
		// target missing in this unit's XML: don't leave the unit stuck in the old state
		CCLOG("setContinue: action '%s' not found for %s", target.c_str(), getName().c_str());
		idle();
		return;
	}

	// Apply the target action's own <data> (attackType etc.) so setBuff & co. see it.
	{
		string s;
		for (char c : target)
			if (c != ' ' && c != '\t')
				s += (char)tolower((unsigned char)c);
		if (s.size() >= 6 && s.compare(0, 5, "skill") == 0)
		{
			int n = atoi(s.c_str() + 5);
			if (n >= 1 && n <= 20 && skillActionData[n].valid)
			{
				auto &d = skillActionData[n];
				_attackType = d.attackType;
				_attackValue = d.attackValue;
				_attackRangeX = d.rangeX;
				_attackRangeY = d.rangeY; // setBuff uses this as buff duration
			}
		}
	}

	runAction(action);
}

void CharacterBase::setOugis()
{
	getGameLayer()->setOugis(this);
}

CCRect CharacterBase::setHalfBox()
{
	CCRect halfbox = CCRect(_isFlipped ? getPositionX() - getContentSize().width / 2 : getPositionX(),
						getPositionY() + getContentSize().height / 2,
						getContentSize().width / 2,
						getContentSize().height / 2);
	return halfbox;
}

CCRect CharacterBase::setHitBox()
{
	CCRect hitbox = boundingBox();
	return hitbox;
}

void CharacterBase::disableHpBar(float dt)
{
	if (_hpBar)
		_hpBar->setVisible(false);
}

void CharacterBase::setDamage(CharacterBase *attacker)
{
	setDamage(attacker, attacker->_effectType, attacker->_attackValue, _isFlipped);
}

void CharacterBase::setDamage(CharacterBase *attacker, const string &effectType, int attackValue, bool isFlipped)
{
	if (isTower())
	{
		// Base-tower defense: while a sibling front tower of this tower's group still
		// stands, block the hit entirely (still flash the HP bar so the attack reads as
		// "no effect" rather than silently doing nothing) -- see isTowerInvincible().
		if (isTowerInvincible())
		{
			if (_hpBar)
			{
				_hpBar->setVisible(true);
				unschedule(schedule_selector(CharacterBase::disableHpBar));
				scheduleOnce(schedule_selector(CharacterBase::disableHpBar), 2.0f);
			}
			return;
		}

		if (_hpBar)
			_hpBar->setVisible(true);

		unschedule(schedule_selector(CharacterBase::disableHpBar));
		scheduleOnce(schedule_selector(CharacterBase::disableHpBar), 2.0f);

		onTowerDamaged();
	}

	if (attacker->getName() == HeroEnum::Mimosa && attacker->_kbYinDmgBuffActive)
	{
		// Late-game buff: pasif Yin Healing Focus dinaikkan dari +8% -> +12% dmg selama window
		// 3 detiknya supaya proc pasif ini tetap terasa berdampak walau target ber-DEF tinggi.
		attackValue = attackValue * 112 / 100;
	}

	if (attacker->getName() == HeroEnum::Mimosa && attacker->_kbScalpelDmgBuffActive)
	{
		// Late-game buff: SKILL1 (Chakra Scalpel Activation) sekarang juga menaikkan damage
		// SEMUA serangan Mimosa (bukan cuma NAttack ber-tag kb_scalpel_hit) sebesar +12% selama
		// window 6 detiknya, supaya SKILL1 layak dipakai sebagai damage-amp sebelum trade/skill
		// combo di late game, bukan cuma sumber sustain/refund CKR semata. Stack additive dengan
		// buff Yin di atas kalau kebetulan keduanya aktif bersamaan.
		attackValue = attackValue * 112 / 100;
	}

	int criticalValue;
	uint32_t realValue;

	if (getName() == HeroEnum::Mimosa && _kbYinReady && _state != State::DEAD)
	{
		_kbYinReady = false;
		_kbIdleTimer = 0.0f;

		uint32_t healValue = getMaxHP() * 25 / 100;
		increaseHpAndUpdateUI(healValue);

		// FIX (bug laporan #5 tambahan): passive Yin Healing Focus sebelumnya proc TANPA
		// feedback visual/suara sama sekali (beda dari semua skill aktif Mimosa lain yang
		// selalu punya setSkillEffect/setSound), jadi player tidak pernah bisa lihat/dengar
		// kapan pasif ini aktif walau HP-nya sebenarnya sudah bertambah. "hp_restore" adalah
		// effect heal generic yang sudah terdaftar di Effect.cpp (dipakai skill heal lain).
		setSkillEffect("hp_restore");

		_kbYinDmgBuffActive = true;
		unschedule(schedule_selector(CharacterBase::mimosaEndYinDmgBuffWindow));
		scheduleOnce(schedule_selector(CharacterBase::mimosaEndYinDmgBuffWindow), 3.0f);
	}

	CharacterBase *currentAttacker;
	if (attacker->_master)
		currentAttacker = attacker->_master;
	else
		currentAttacker = attacker;

	// FIX (bug: hasil pertandingan ter-skip / langsung balik ke menu): _slayer dulu diisi
	// `attacker` mentah -- untuk serangan berbasis proyektil (mis. MimosaFeather, ~0.5 detik
	// lifetime) itu objek Bullet transient, BUKAN karakter pembunuh sebenarnya. Kalau korban
	// mati setelah proyektilnya di-dealloc, HPBar::_delegate->_slayer jadi dangling -> kill
	// credit (setKillNum) tidak nyampe ke karakter yang benar di _CharacterArray, sedangkan
	// getGameLayer()->getTotalKills() (counter global) tetap naik terus. Selisih itu yang
	// bikin (akatsukiKill + konohaKill) != getTotalKills() di GameOver::listResult() ->
	// _isExiting = true -> skip result, langsung ke menu. Disamakan dengan pola
	// currentAttacker/_controller (selalu karakter persisten, attacker->_master kalau ada).
	_slayer = currentAttacker;

	if (attacker->isGearCD || (attacker->_master && attacker->_master->isGearCD))
		criticalValue = rand() % 60 + 10;
	else
		criticalValue = rand() % 50;

	if (attacker->getName() == HeroEnum::Hidan && attacker->_skillChangeBuffValue)
	{
		realValue = attackValue + criticalValue;
	}
	else if (attacker->getName() == HeroEnum::Mimosa && attacker->_attackType == "kb_ult_hit")
	{
		// Nehan Shojo: Final Slash (OUGIS2) — true damage, abaikan DEF & semua decreaseRating
		realValue = attackValue + criticalValue;
	}
	else
	{
		bool isCannotMiss = false; // is this attack has 100 percent accuracy
		if (attacker->_state == State::O2ATTACK &&
			UnitFlagRegistry::has(attacker->getName(), UnitFlagRegistry::NeverMissOugis2))
		{
			isCannotMiss = true;
		}

		if (isCannotMiss)
		{
			realValue = attackValue + criticalValue;
		}
		else if ((attacker->_master ||
				  attacker->_state == State::NATTACK) &&
				 attacker->hasArmorBroken)
		{
			realValue = attackValue + criticalValue;
		}
		else
		{
			if (attackValue <= _defense)
			{
				realValue = criticalValue;
			}
			else
			{
				realValue = attackValue - _defense + criticalValue;
				float decreaseRating = 0;
				if (hasArmor)
					decreaseRating += 0.25f;

				if (getName() == HeroEnum::Kakuzu && _skillChangeBuffValue)
					decreaseRating += 0.25f;

				if (getName() == HeroEnum::Chiyo)
				{
					for (auto mo : _monsterArray)
					{
						if (mo->getName() == KugutsuEnum::Parents && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK)
						{
							Vec2 sp = mo->getPosition() - getPosition();
							if (sp.x <= 48)
								decreaseRating += 0.25f;
						}
					}
				}

				if (realValue < realValue * decreaseRating)
					realValue = 0;
				else
					realValue -= realValue * decreaseRating;
			}
		}
	}

#if COCOS2D_DEBUG
	Debug::PrintDamgeInfo(this, attacker, currentAttacker, attackValue, realValue, effectType);
#endif
	setHPValue(getHP() <= realValue ? 0 : getHP() - realValue);

	// --- SKILL1 (Chakra Scalpel) lifesteal + extra magic dmg ke korban ---
	if (attacker->getName() == HeroEnum::Mimosa && attacker->_attackType == "kb_scalpel_hit")
	{
		uint32_t bonusMagic = getMaxHP() * 4 / 100;           // 4% Max HP korban, magic dmg tambahan
		setHPValue(getHP() <= bonusMagic ? 0 : getHP() - bonusMagic);

		uint32_t selfHeal = attacker->getMaxHP() * 15 / 1000; // 1.5% Max HP attacker
		attacker->increaseHpAndUpdateUI(selfHeal);
	}

	// --- SKILL2 (Nerve Strike Dash): slow korban 30% selama 1.5 detik ---
	if (attacker->getName() == HeroEnum::Mimosa && attacker->_attackType == "ns_hit")
	{
		setWalkSpeed(_originSpeed * 70 / 100);
		unschedule(schedule_selector(CharacterBase::restoreWalkSpeed));
		scheduleOnce(schedule_selector(CharacterBase::restoreWalkSpeed), 1.5f);
	}

	// --- OUGIS2 (Nehan Shojo): paralyze/stun 4 detik ---
	if (attacker->getName() == HeroEnum::Mimosa && attacker->_attackType == "kb_ult_hit")
	{
		_isControlled = true;
		_controller = attacker;
		setWalkSpeed(0);
		unschedule(schedule_selector(CharacterBase::mimosaReleaseStun));
		scheduleOnce(schedule_selector(CharacterBase::mimosaReleaseStun), 4.0f);

		// Sama seperti kb_feather_hit di bawah: kb_ult_hit juga tidak pernah lewat cabang
		// hitType di onHit() yang biasa memicu hurt()/hardHurt(), jadi animasi korban tetap
		// jalan terus menembus stun-nya sendiri kalau tidak dipaksa di sini.
		hardHurt(1000, true, false, false, true);
	}

	// --- OUGIS2 bulu Nehan Shojo (AoE splash per musuh, lihat Mimosa::spawnNehanShoujoFeathers):
	//     stun penuh 1.5 detik dulu, LALU otomatis lanjut slow 60% speed 2 detik setelah stun
	//     lepas (chain di mimosaFeatherReleaseStun(), §3) -- beda flag scheduling dari finisher
	//     kb_ult_hit di atas (mimosaReleaseStun) supaya kalau _mainTarget kena KEDUANYA (bulu +
	//     slash finisher) durasi CC-nya tidak saling menimpa aneh, cuma yang terakhir jalan
	//     yang menang (pola unschedule-lalu-scheduleOnce standar codebase ini). ---
	if (attacker->getName() == HeroEnum::Mimosa && attacker->_attackType == "kb_feather_hit")
	{
		_isControlled = true;
		// FIX (force close saat mau nampilin hasil pertandingan): dulu `_controller = attacker;`
		// nunjuk ke objek Bullet (MimosaFeather) yang cuma hidup ~0.5 detik lalu di-
		// removeFromParent()-in, padahal stun-nya sendiri jalan 1.5 detik -- jadi ada window
		// ~1 detik di mana _controller adalah dangling pointer ke Bullet yang sudah dealloc.
		// Kalau korban mati di window itu, CharacterBase::dead() baca `_controller->getName()`
		// (use-after-free) -> UB yang paling sering nongol pas ada lonjakan alokasi besar
		// (snapshot render + push scene GameOver), persis gejala yang dilaporkan. Semua
		// _controller lain di codebase ini (lihat cabang Shintenshin di atas, ~line 497)
		// selalu nunjuk ke karakter PERSISTEN (attacker->_master), bukan proyektil transient --
		// disamakan di sini.
		_controller = attacker->_master ? attacker->_master : attacker;
		setWalkSpeed(0);
		unschedule(schedule_selector(CharacterBase::mimosaReleaseStun));
		unschedule(schedule_selector(CharacterBase::mimosaFeatherReleaseStun));
		scheduleOnce(schedule_selector(CharacterBase::mimosaFeatherReleaseStun), 1.5f);

		// Persistent stun visual: attach as a CHILD of the victim (this), same addChild-on-target
		// pattern as Karin's heal buff (_healBuffEffect / "hBuff" in Effect::init()), except here
		// it's on whoever got hit rather than an ally -- so it moves with the victim and stays
		// visible for the WHOLE stun window instead of vanishing after the old 0.5s Bullet
		// lifetime (bug laporan: "efek dari feathers tetap tidak muncul... yang harusnya selama
		// durasi stun itu tetap ada"). Removed in mimosaFeatherReleaseStun() below.
		if (_kbFeatherStunEffect)
		{
			_kbFeatherStunEffect->removeFromParent();
			_kbFeatherStunEffect = nullptr;
		}
		_kbFeatherStunEffect = Effect::create("kbFeather", this);
		if (_kbFeatherStunEffect)
			addChild(_kbFeatherStunEffect, 999);

		// Force the Hurt reaction immediately: Bullet hits (see onHit()'s attacker->isBullet()
		// branch) never call hurt()/hardHurt() by default, which is why the victim's current
		// animation kept playing straight through the stun instead of being interrupted (bug
		// laporan: "animasi ketika lawan terkena stun justru tetap berjalan").
		hardHurt(1000, true, false, false, true);
	}

	if (isClone() && _master && !_master->_isControlled)
	{
		uint32_t boundValue = 0;
		if (getName() == HeroEnum::Naruto)
			boundValue = realValue * 15 / 100;
		else if (getName() == HeroEnum::SageNaruto)
			boundValue = realValue * 25 / 100;
		else if (getName() == HeroEnum::RikudoNaruto)
			boundValue = realValue * 35 / 100;

		// 4v4
		if (Cheats >= kMaxCheats)
			boundValue = boundValue / 2;

		if (currentAttacker->isAttackGainCKR)
		{
			if (boundValue > boundValue * 25 / 100)
				boundValue -= boundValue * 25 / 100;
			else
				boundValue = 0;
		}

		_master->increaseAllCkrs(boundValue);
	}
	else if (!_isControlled)
	{
		uint32_t boundValue;

		if (_level == 5)
			boundValue = realValue + realValue * 5 / 100;
		else if (_level == 6)
			boundValue = realValue + realValue * 10 / 100;
		else
			boundValue = realValue;

		boundValue += realValue * gearCKRValue / 100;

		// 4v4
		if (Cheats >= kMaxCheats)
			boundValue = boundValue / 2;

		if (currentAttacker->isAttackGainCKR)
		{
			if (boundValue > boundValue * 25 / 100)
				boundValue -= boundValue * 25 / 100;
			else
				boundValue = 0;
		}

		bool isGainable = true;
		if (getName() == HeroEnum::Tsunade && _skillChangeBuffValue)
			isGainable = false;
		if (attacker->_skillUPBuffValue &&
			(attacker->getName() == HeroEnum::Hinata ||
			 UnitFlagRegistry::has(attacker->getName(), UnitFlagRegistry::NoCkrOnSkillUp)))
			isGainable = false;

		if (isGainable)
			increaseAllCkrs(boundValue);
	}

	if (isPlayerOrCom() && !currentAttacker->_isControlled)
	{
		uint32_t gainValue = 0;

		if (attacker->_skillChangeBuffValue &&
			UnitFlagRegistry::has(attacker->getName(), UnitFlagRegistry::CkrAbsorb))
		{
			if (currentAttacker->isAttackGainCKR)
				gainValue = realValue * 80 / 100;
			else
				gainValue = realValue * 65 / 100;
		}
		else if (currentAttacker->isAttackGainCKR)
		{
			gainValue = realValue * 15 / 100;
		}

		if (gainValue != 0)
			currentAttacker->increaseAllCkrs(gainValue);
	}

	if (isPlayer() || (isNotTower() &&
					   abs((getPosition() - getGameLayer()->cameraChar()->getPosition()).x) < winSize.width / 2))
	{
		// create damage value display
		bool _isDisplay = false;

		if (attacker->isPlayer() || isPlayer())
		{
			_isDisplay = true;
		}
		if (attacker->_master)
		{
			if (attacker->_master->isPlayer())
				_isDisplay = true;
		}

		if (_isDisplay)
		{
			if (criticalValue <= 20)
				setDamgeDisplay(realValue, Fonts::White);
			else if (criticalValue <= 40)
				setDamgeDisplay(realValue, Fonts::Yellow);
			else
				setDamgeDisplay(realValue, Fonts::Red);
		}

		// create damage effect
		if (isFlog() && attacker->isNotFlog())
		{
			if (effectType == "a_hit")
			{
				setDamgeEffect("a_hit");
			}
		}
		else if (attacker->isNotFlog())
		{
			setDamgeEffect(effectType);
		}
	}
}

void CharacterBase::setCoinDisplay(int num)
{
	Sprite *coinDisplay = Sprite::create();

	Sprite *coinSprite = Sprite::createWithSpriteFrameName("coin");
	coinSprite->setPosition(Vec2(14, 0));
	coinDisplay->addChild(coinSprite);

	auto rewardLabel = CCLabelBMFont::create(format("+{}", num).c_str(), Fonts::Yellow);
	rewardLabel->setPosition(Vec2(0, 0));
	rewardLabel->setScale(0.3f);
	coinDisplay->addChild(rewardLabel);

	coinDisplay->setPosition(Vec2(getPositionX(), getPositionY() + getContentSize().height / 2));
	getGameLayer()->addChild(coinDisplay, 5000);

	auto mv = MoveBy::create(0.5f, Vec2(0, 12));
	auto fadeOut = FadeOut::create(0.8f);
	auto call = CallFunc::create(std::bind(&CharacterBase::removeCoinDisplay, this, coinDisplay));
	auto sp = Spawn::create(fadeOut, mv, nullptr);
	auto seq = newSequence(sp, call);
	coinDisplay->runAction(seq);
}

void CharacterBase::removeCoinDisplay(Sprite *coinDisplay)
{
	coinDisplay->removeFromParent();
}

void CharacterBase::setDamgeDisplay(int value, const char *font)
{
	if (_damageDisplayCount < 6)
	{
		auto damageFont = CCLabelBMFont::create(to_cstr(value), font);
		damageFont->setAnchorPoint(Vec2(0.5, 0.5));

		if (isFlog())
		{
			damageFont->setScale(0.6f);
			damageFont->setPosition(Vec2(getPositionX() + rand() % 16, getPositionY() + getHeight() + rand() % 4));
		}
		else
		{
			damageFont->setScale(0.8f);
			damageFont->setPosition(Vec2(getPositionX() + rand() % 16, getPositionY() + getHeight() + rand() % 16));
		}

		getGameLayer()->addChild(damageFont, kNumberOrder);
		_damageDisplayCount++;

		auto sd = ScaleBy::create(0.2f, 0.5f);
		auto call = CCCallFuncN::create(this, callfuncN_selector(CharacterBase::removeDamageDisplay));
		auto mv = MoveBy::create(0.4f, Vec2(0, 12));
		auto fadeOut = FadeOut::create(0.4f);
		auto sp = Spawn::create(fadeOut, mv, nullptr);
		auto seq = newSequence(sd, sp, call);
		damageFont->runAction(seq);
	}
}

void CharacterBase::removeDamageDisplay(CCNode *damageDisplay)
{
	if (damageDisplay)
	{
		damageDisplay->removeFromParent();
	}

	if (_damageDisplayCount > 0)
	{
		_damageDisplayCount--;
	}
}

void CharacterBase::setDamgeEffect(const string &type)
{
	if (isPlayer() || abs((getPosition() - getGameLayer()->cameraChar()->getPosition()).x) < winSize.width / 2)
	{
		if (damageEffectCount < 2)
		{
			Effect *ef = Effect::create(type, this);
			if (ef)
			{
				if (isNotFlog())
					getGameLayer()->damageEffectBatch->addChild(ef, 5000);
				else
					getGameLayer()->damageEffectBatch->addChild(ef);

				damageEffectCount++;
			}
			else
			{
				CCLOG("[setDamgeEffect] Unknown effectType \"%s\", skipping visual (no crash).", type.c_str());
			}
		}
	}
}

void CharacterBase::setSkillEffect(const string &type)
{
	if (isPlayer() ||
		abs((getPosition() - getGameLayer()->cameraChar()->getPosition()).x) < winSize.width / 2)
	{
		Effect *ef = Effect::create(type, this);
		if (type == "Bagua" ||
			type == "Kujiyose")
		{
			getGameLayer()->addChild(ef, -500);
		}
		else if (type == "DarkFlame")
		{
			getGameLayer()->addChild(ef, -ef->getPositionY());
		}
		else
		{
			getGameLayer()->skillEffectBatch->addChild(ef);
		}
	}
}

void CharacterBase::setItem(ABType type)
{
	if (_isControlled)
		return;

	if (getName() == HeroEnum::Kankuro ||
		getName() == HeroEnum::Chiyo ||
		getName() == HeroEnum::Kiba ||
		getName() == HeroEnum::Kakuzu ||
		UnitFlagRegistry::has(getName(), UnitFlagRegistry::ShareItem))
	{
		if (hasMonsterArrayAny())
		{
			for (auto mo : _monsterArray)
			{
				if (mo->getName() != "Traps")
				{
					mo->setItem(Item1);
				}
			}
		}
	}
	_isCanItem1 = false;
	if (isPlayer())
	{
		if (_isAI)
		{
			getGameLayer()->getHudLayer()->offCoin(to_cstr(50));
		}
	}
	else
	{
		minusCoin(50);
	}
	scheduleOnce(schedule_selector(Hero::enableItem1), teamNoCD(5) ? 0.0f : 5.0f);

	if (_hpBar)
	{
		uint32_t hpRestore = 3000 + gearRecoverValue;
		increaseHpAndUpdateUI(hpRestore);

		if (!_isHealing && !_healItemEffect)
		{
			_healItemEffect = Effect::create("hp_restore", this);
			_healItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
											  _height));
			addChild(_healItemEffect);
			//_isHealing=true;
		}
	}
}

bool CharacterBase::setGear(GearType type)
{
	uint32_t gearCost;
	// The cost of [ 00 03 06 ] is 500
	if (static_cast<uint32_t>(type) % 3 == 0)
		gearCost = 500;
	else
		gearCost = 1000;

	if (getGearArray().size() <= 2 && getCoin() >= gearCost)
	{
		getGearArray().push_back(type);

		if (isPlayer())
			getGameLayer()->getHudLayer()->offCoin(to_cstr(gearCost));
		else
			minusCoin(gearCost);

		switch (type)
		{
		case GearType::Gear00:
			_isCanGear00 = true;
			break;
		case GearType::Gear01:
			gearCKRValue = 25;
			break;
		case GearType::Gear02:
			isAttackGainCKR = true;
			break;
		case GearType::Gear03:
			_isCanGear03 = true;
			break;
		case GearType::Gear04:
			if (hasTempAttackValue1())
			{
				setTempAttackValue1(getTempAttackValue1() + 160);
			}
			setNAttackValue(getNAttackValue() + 160);
			hasArmorBroken = true;
			break;
		case GearType::Gear05:
			isGearCD = true;
			_sAttackCD1 -= 5;
			_sAttackCD2 -= 5;
			_sAttackCD3 -= 5;

			if (isPlayer())
			{
				getGameLayer()->getHudLayer()->skill1Button->setCD(_sAttackCD1 * 1000);
				getGameLayer()->getHudLayer()->skill2Button->setCD(_sAttackCD2 * 1000);
				getGameLayer()->getHudLayer()->skill3Button->setCD(_sAttackCD3 * 1000);

				getGameLayer()->getHudLayer()->skill1Button->_isColdChanged = true;
				getGameLayer()->getHudLayer()->skill2Button->_isColdChanged = true;
				getGameLayer()->getHudLayer()->skill3Button->_isColdChanged = true;
			}
			break;
		case GearType::Gear06:
			_isCanGear06 = true;
			break;
		case GearType::Gear07:
			gearRecoverValue = 3000;
			getGameLayer()->getHudLayer()->item1Button->setCD(3000);
			getGameLayer()->getHudLayer()->item1Button->_isColdChanged = true;
			break;
		case GearType::Gear08:
			setMaxHPValue(getMaxHP() + 6000);
			hasArmor = true;
			break;
		}

		return true;
	}
	else
	{
		return false;
	}
}

// Jual gear: koin kembali 90% dari harga beli, efek gear dicabut
bool CharacterBase::sellGear(GearType type)
{
	auto &gears = getGearArray();
	auto it = std::find(gears.begin(), gears.end(), type);
	if (it == gears.end())
		return false;
	gears.erase(it);

	uint32_t gearCost = static_cast<uint32_t>(type) % 3 == 0 ? 500 : 1000;
	uint32_t sellPrice = gearCost * 90 / 100;
	addCoin(sellPrice);
	if (isPlayer())
		getGameLayer()->getHudLayer()->setCoin(to_cstr(sellPrice));

	switch (type)
	{
	case GearType::Gear00:
		_isCanGear00 = false;
		unschedule(schedule_selector(CharacterBase::enableGear00));
		unschedule(schedule_selector(CharacterBase::disableGear1));
		if (getWalkSpeed() == 320)
		{
			setWalkSpeed(224);
			if (!_isVisable)
				disableGear2(0);
		}
		break;
	case GearType::Gear01:
		gearCKRValue = 0;
		break;
	case GearType::Gear02:
		isAttackGainCKR = false;
		break;
	case GearType::Gear03:
		_isCanGear03 = false;
		unschedule(schedule_selector(CharacterBase::enableGear03));
		break;
	case GearType::Gear04:
		if (hasTempAttackValue1())
		{
			setTempAttackValue1(getTempAttackValue1() - 160);
		}
		setNAttackValue(getNAttackValue() - 160);
		hasArmorBroken = false;
		break;
	case GearType::Gear05:
		isGearCD = false;
		_sAttackCD1 += 5;
		_sAttackCD2 += 5;
		_sAttackCD3 += 5;

		if (isPlayer())
		{
			auto hud = getGameLayer()->getHudLayer();
			hud->skill1Button->setCD(_sAttackCD1 * 1000);
			hud->skill2Button->setCD(_sAttackCD2 * 1000);
			hud->skill3Button->setCD(_sAttackCD3 * 1000);
			hud->skill1Button->_isColdChanged = true;
			hud->skill2Button->_isColdChanged = true;
			hud->skill3Button->_isColdChanged = true;
		}
		break;
	case GearType::Gear06:
		_isCanGear06 = false;
		unschedule(schedule_selector(CharacterBase::enableGear06));
		break;
	case GearType::Gear07:
		gearRecoverValue = 0;
		if (isPlayer())
		{
			auto item1 = getGameLayer()->getHudLayer()->item1Button;
			item1->setCD(getGameLayer()->_isHardCoreGame ? 5000 : 3000);
			item1->_isColdChanged = true;
		}
		break;
	case GearType::Gear08:
		setMaxHPValue(getMaxHP() - 6000, false);
		if (getHP() > getMaxHP())
			setHPValue(getMaxHP());
		else
			setMaxHPValue(getMaxHP()); // segarkan HP bar
		hasArmor = false;
		break;
	default:
		break;
	}

	return true;
}

// AI beli gear sesuai daftarnya. Kalau yang dikendalikan AI adalah Player,
// gear di luar daftar dijual dulu lalu diganti.
void CharacterBase::tryBuyGear(GearType gear1, GearType gear2, GearType gear3)
{
	if (_isControlled || !getGameLayer()->_enableGear)
		return;

	const GearType wanted[] = {gear1, gear2, gear3};
	auto &gears = getGearArray();

	GearType missing = GearType::None;
	for (auto w : wanted)
	{
		if (std::find(gears.begin(), gears.end(), w) == gears.end())
		{
			missing = w;
			break;
		}
	}
	if (missing == GearType::None)
		return;

	auto costOf = [](GearType g) -> uint32_t { return static_cast<uint32_t>(g) % 3 == 0 ? 500 : 1000; };

	if (isPlayer() && _isAI)
	{
		for (auto owned : gears)
		{
			if (std::find(std::begin(wanted), std::end(wanted), owned) != std::end(wanted))
				continue;

			// jual hanya kalau koin + hasil jual cukup untuk penggantinya
			if (getCoin() + costOf(owned) * 90 / 100 < costOf(missing))
				return;

			GearType sold = owned; // salin dulu, sellGear menghapus isi array
			sellGear(sold);
			getGameLayer()->getHudLayer()->removeGear(sold);
			break;
		}
	}

	if (setGear(missing) && isPlayer())
		getGameLayer()->getHudLayer()->updateGears();
}

void CharacterBase::useGear(GearType type)
{
	if (_isControlled)
		return;

	if (type == GearType::Gear00)
	{
		if (_state == State::NATTACK ||
			_state == State::WALK ||
			_state == State::IDLE)
		{
			if (getWalkSpeed() == 224)
			{
				setWalkSpeed(320);

				_isCanGear00 = false;

				_speedItemEffect = Effect::create("speedUp", this);
				addChild(_speedItemEffect);

				scheduleOnce(schedule_selector(CharacterBase::enableGear00), teamNoCD(7) ? 0.0f : 15.0f);
				if (isPlayer() || getGroup() == getGameLayer()->currentPlayer->getGroup())
					setOpacity(150);
				else
					setVisible(false);

				if (_hpBar)
					_hpBar->setVisible(false);
				if (_shadow)
					_shadow->setVisible(false);

				_isVisable = false;

				setSound("Audio/Effect/suzou_effect.ogg");
				schedule(schedule_selector(CharacterBase::disableGear1), 3.0f);
			}
		}
	}
	else if (type == GearType::Gear03)
	{
		_isCanGear03 = false;
		setMon("Traps");
		scheduleOnce(schedule_selector(CharacterBase::enableGear03), teamNoCD(8) ? 0.0f : 15.0f);
	}
	else if (type == GearType::Gear06)
	{
		_isCanGear06 = false;
		scheduleOnce(schedule_selector(CharacterBase::enableGear06), teamNoCD(6) ? 0.0f : 15.0f);

		if (!_isInvincible && !_isArmored)
		{
			if (_state == State::IDLE ||
				_state == State::WALK ||
				_state == State::FLOAT ||
				_state == State::AIRHURT ||
				_state == State::HURT ||
				_state == State::KNOCKDOWN)
			{
				if (_isSticking)
				{
					_isSticking = false;
				}
				if (_state == State::FLOAT ||
					_state == State::AIRHURT)
				{
					setPositionY(_originY);
					_originY = 0;
					getGameLayer()->reorderChild(this, -getPositionY());
				}

				idle();

				setSkillEffect("tishen");
				scheduleOnce(schedule_selector(CharacterBase::disableGear2), 1.0f);
				setSound("Audio/Effect/poof2.ogg");

				if (isPlayer() || getGroup() == getGameLayer()->currentPlayer->getGroup())
					setOpacity(150);
				else
					setVisible(false);

				if (_hpBar)
					_hpBar->setVisible(false);
				if (_shadow)
					_shadow->setVisible(false);

				_isVisable = false;
			}
		}
	}
}

void CharacterBase::disableGear1(float dt)
{
	if (!_isVisable && _state != State::HURT)
	{
		setOpacity(255);
		setVisible(true);
		_isVisable = true;

		if (_hpBar)
			_hpBar->setVisible(true);
		if (_shadow)
			_shadow->setVisible(true);
	}
	else
	{
		unschedule(schedule_selector(CharacterBase::disableGear1));
		if (getWalkSpeed() == 320)
		{
			setWalkSpeed(224);
		}
	}
}

void CharacterBase::disableGear2(float dt)
{
	setOpacity(255);
	setVisible(true);
	_isVisable = true;

	if (_hpBar)
		_hpBar->setVisible(true);
	if (_shadow)
		_shadow->setVisible(true);
}

void CharacterBase::disableGear3(float dt)
{
}

void CharacterBase::enableGear00(float dt)
{
	_isCanGear00 = true;
}

void CharacterBase::enableGear03(float dt)
{
	_isCanGear03 = true;
}

void CharacterBase::enableGear06(float dt)
{
	_isCanGear06 = true;
}

void CharacterBase::addCoin(uint32_t num)
{
	setCoin(getCoin() + num);
}

void CharacterBase::minusCoin(uint32_t num)
{
	if (getCoin() > num)
		setCoin(getCoin() - num);
	else
		setCoin(0);
}

void CharacterBase::setRestore(float dt)
{
	if (_hpBar)
	{
		increaseHpAndUpdateUI(800);

		_healItemEffect = Effect::create("hp_restore", this);
		_healItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
										  _height));
		addChild(_healItemEffect);
	}
}

void CharacterBase::setRestore2(float dt)
{
	if (_hpBar)
	{
		bool isZone = false;
		if (isAkatsukiGroup() && getPositionX() <= getGameLayer()->currentMap->getTileSize().width * 2)
			isZone = true;
		else if (isKonohaGroup() && getPositionX() >= (getGameLayer()->currentMap->getMapSize().width - 2) * getGameLayer()->currentMap->getTileSize().width)
			isZone = true;

		if (isZone)
			setHPValue(getHP() > 1000 ? getHP() - 1000 : 100);

		if (_state == State::IDLE && getHpPercent() < 1)
		{
			increaseHpAndUpdateUI(300);
		}
	}
}

void CharacterBase::disableEffect()
{
	if (_healItemEffect)
	{
		_healItemEffect->removeFromParent();
		_healItemEffect = nullptr;
	}

	if (_speedItemEffect)
	{
		_speedItemEffect->removeFromParent();
		_speedItemEffect = nullptr;
	}
}

void CharacterBase::setSound(const string &file)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		bool _isPlayable = false;
		if (isPlayer() ||
			abs((getPosition() - getGameLayer()->cameraChar()->getPosition()).x) < winSize.width / 2)
		{
			_isPlayable = true;
		}
		if (getGameLayer()->controlChar)
		{
			if (abs((getPosition() - getGameLayer()->controlChar->getPosition()).x) < winSize.width / 2)
			{
				_isPlayable = true;
			}
		}

		if (_isPlayable)
		{
			SimpleAudioEngine::sharedEngine()->preloadEffect(file.c_str());
			SimpleAudioEngine::sharedEngine()->playEffect(file.c_str());
		}
	}
}

void CharacterBase::setDSound(const string &file)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		bool _isPlayable = false;
		if (isPlayer() ||
			abs((getPosition() - getGameLayer()->cameraChar()->getPosition()).x) < winSize.width / 2)
		{
			_isPlayable = true;
		}
		if (getGameLayer()->controlChar)
		{
			if (abs((getPosition() - getGameLayer()->controlChar->getPosition()).x) < winSize.width / 2)
			{
				_isPlayable = true;
			}
		}

		if (_isPlayable && _isHitOne)
		{
			SimpleAudioEngine::sharedEngine()->preloadEffect(file.c_str());
			SimpleAudioEngine::sharedEngine()->playEffect(file.c_str());
		}
	}
}

void CharacterBase::setAttackBox(const string &effectType)
{
	_effectType = effectType;

	if (_state == State::HURT)
	{
		if (getName() == HeroEnum::Sasuke ||
			getName() == HeroEnum::ImmortalSasuke ||
			getName() == HeroEnum::NarakaPath)
		{
			increaseHpAndUpdateUI(260);

			if (isPlayer())
			{
				getGameLayer()->setHPLose(getHpPercent());
			}

			_attackType = _spcAttackType1;
			_attackValue = getSpcAttackValue1();
			_attackRangeX = _spcAttackRangeX1;
			_attackRangeY = _spcAttackRangeY1;
		}
		// else if (getName() == HeroEnum::Nagato)
		// {
		// 	uint realValue;

		// 	CharacterBase *attacker = _slayer;
		// 	CharacterBase *currentAttacker = attacker->_master ? attacker->_master : attacker;
		// 	float gainValue = 0;

		// 	if (attacker->getName() == HeroEnum::Nagato)
		// 	{
		// 		if (currentAttacker->isAttackGainCKR)
		// 			gainValue = realValue * 80 / 100;
		// 		else
		// 			gainValue = realValue * 65 / 100;
		// 	}
		// 	else if (currentAttacker->isAttackGainCKR)
		// 	{
		// 		gainValue = realValue * 15 / 100;
		// 	}
		// }
	}

	CCNotificationCenter::sharedNotificationCenter()->postNotification("acceptAttack", this);

	if (isPlayer())
	{
		if ((_state == State::OATTACK || _state == State::O2ATTACK) && _isHitOne == true && !getGameLayer()->_isShacking)
		{
			getGameLayer()->_isShacking = true;
			Scene *f = Director::sharedDirector()->getRunningScene();
			auto call = CallFunc::create(std::bind(&CharacterBase::disableShack, this));
			f->runAction(newSequence(CCShake::create(0.05f, 12), call));
		}
		if (getGameLayer()->_isAttackButtonRelease && _state == State::NATTACK && !_isOnlySkillLocked && !_isAI)
		{
			idle();
			return;
		}
	}
}

void CharacterBase::getSticker(float dt)
{
	for (auto hero : getGameLayer()->_CharacterArray)
	{
		CharacterBase *tempSticker = nullptr;
		if (hero->_sticker)
		{
			tempSticker = hero->_sticker;
		}
		if (tempSticker && tempSticker->getName() == getName() && hero->_isSticking)
		{
			return;
		}
	}

	unschedule(schedule_selector(CharacterBase::getSticker));
	dealloc();
}

void CharacterBase::disableShack()
{
	getGameLayer()->_isShacking = false;
	if (isTower())
	{
		_isHitOne = false;
	}
}

// Batas zoom kamera (faktor terhadap tampilan normal). Di bawah 1.0 = zoom out, di atas 1.0 = zoom in.
// Kamera sendiri digerakkan di GameLayer (BattleRuntimeSystem::updateViewPoint); di sini cuma
// "permintaan" zoom milik karakter ini (_zoomTarget) yang dicatat.
static const float kZoomMin = 0.3f;
static const float kZoomMax = 4.0f;

static void addZoomTarget(CharacterBase *c, float delta)
{
	float t = c->_zoomTarget + delta;
	t = t < kZoomMin ? kZoomMin : (t > kZoomMax ? kZoomMax : t);
	if (fabsf(t - 1.0f) < 0.001f)
		t = 1.0f; // ZoomOut 10 lalu ZoomIn 10 -> tepat 1.0
	c->_zoomTarget = t;
	if (auto gl = getGameLayer())
		gl->addZoomSource(c); // Mon tidak ada di _CharacterArray, jadi didaftarkan supaya zoom-nya terbaca kamera
}

void CharacterBase::setZoomIn(int percent)
{
	if (percent <= 0)
		return;
	addZoomTarget(this, percent / 50.0f);
}

void CharacterBase::setZoomOut(int percent)
{
	if (percent <= 0)
		return;
	addZoomTarget(this, -percent / 50.0f);
}

void CharacterBase::resetZoom(bool /*instant*/)
{
	// Kamera di GameLayer yang kembali ke 1.0 dengan halus.
	_zoomTarget = 1.0f;
}

void CharacterBase::setMove(int moveLength)
{
	if (getKnockLength())
	{
		if (getKnockLength() == 1)
			return;

		moveLength = getKnockLength();
	}

	if (getPositionX() > getGameLayer()->currentMap->getTileSize().width &&
		getPositionX() < (getGameLayer()->currentMap->getMapSize().width - 1) * getGameLayer()->currentMap->getTileSize().width)
	{
		ActionInterval *mv;
		if (_state == State::HURT)
		{
			if (!_knockDirection)
				mv = MoveBy::create(0.1f, Vec2(_hurtFromRight ? -moveLength : moveLength, 0));
			else
				mv = MoveBy::create(0.1f, Vec2(_knockDirection ? -moveLength : moveLength, 0));
			runAction(mv);
		}
		else
		{
			mv = MoveBy::create(0.1f, Vec2(_isFlipped ? -moveLength : moveLength, 0));
			runAction(mv);
		}
	}
}

void CharacterBase::setJump(bool jumpDirection)
{
	if (_state != State::FLOAT &&
		_state != State::AIRHURT &&
		_state != State::HURT &&
		_state != State::DEAD)
	{
		_state = State::JUMP;

		float posX = getPositionX();
		float posY = getPositionY();
		_originY = posY;

		if (jumpDirection) // Jump forward
		{
			_jumpUPAction = JumpTo::create(0.8f, Vec2(posX + (_isFlipped ? -64 : 64), posY), 64, 1);
		}
		else // Jump back
		{
			_jumpUPAction = JumpTo::create(0.8f, Vec2(posX + (_isFlipped ? 64 : -64), posY), 64, 1);
		}

		runAction(_jumpUPAction);
	}
}

void CharacterBase::setCharge(int moveLength)
{
	if ((getPositionX() < getGameLayer()->currentMap->getTileSize().width && _isFlipped) ||
		(getPositionX() > (getGameLayer()->currentMap->getMapSize().width - 1) * getGameLayer()->currentMap->getTileSize().width && !_isFlipped))
	{
		return;
	}
	else
	{
		_moveAction = MoveBy::create(0.1f, Vec2(_isFlipped ? -moveLength * kSpeedBase : moveLength * kSpeedBase, 0));
		runAction(_moveAction);
	}
}

// without getCollider
void CharacterBase::setChargeB(int moveLength)
{
	if ((getPositionX() < getGameLayer()->currentMap->getTileSize().width && _isFlipped) ||
		(getPositionX() > (getGameLayer()->currentMap->getMapSize().width - 1) * getGameLayer()->currentMap->getTileSize().width && !_isFlipped))
	{
		return;
	}
	else
	{
		float delay = (_state == State::OATTACK || _state == State::O2ATTACK)
						  ? 0.4f
						  : 0.1f;
		_moveAction = MoveBy::create(delay, Vec2(_isFlipped ? -moveLength * kSpeedBase : moveLength * kSpeedBase, 0));
		runAction(_moveAction);
	}
}

void CharacterBase::setCommand(const string &cmd)
{
	CommandSystem::invoke(cmd, this);
}

void CharacterBase::setBuff(int buffValue)
{
	float buffStayTime = _attackRangeY;
	// alias tipe buff dari Lua (Buffs.set('h2Buff','hBuff')) -> tipe bawaan
	const string buffType = BuffRegistry::resolve(_attackType);
	// buff baru buatan Lua (Buffs.define), bukan alias
	const BuffRegistry::BuffDef *custom = BuffRegistry::defOf(_attackType);

	if (buffType == "hBuff")
	{
		_healBuffValue = buffValue;
		schedule(schedule_selector(CharacterBase::healBuff), 1);
		setBuffEffect(_attackType);
	}
	else if (buffType == "sBuff" ||
			 buffType == "rsBuff" ||
			 buffType == "hsBuff" ||
			 buffType == "CopyBuff" ||
			 buffType == "dcBuff" ||
			 (custom && custom->skillUp))
	{
		_skillUPBuffValue = buffValue;
		scheduleOnce(schedule_selector(CharacterBase::disableBuff), buffStayTime);
		setBuffEffect(_attackType);

		setSAttackValue1(getSAttackValue1() + _skillUPBuffValue);
		setSAttackValue2(getSAttackValue2() + _skillUPBuffValue);
		setSAttackValue3(getSAttackValue3() + _skillUPBuffValue);

		if (buffType == "hsBuff" || buffType == "CopyBuff" || (custom && custom->reveal))
		{
			for (auto hero : getGameLayer()->_CharacterArray)
			{
				if (getGroup() != hero->getGroup() && hero->isPlayerOrCom() && hero->_state != State::HURT && hero->_state != State::DEAD)
				{
					float distanceX = (hero->getPosition() - getPosition()).x;
					if (distanceX < kAttackRange)
					{
						if (!hero->_isVisable)
						{
							if (hero->getName() == HeroEnum::Konan ||
								hero->getName() == HeroEnum::Deidara)
							{
								hero->unschedule(schedule_selector(CharacterBase::disableBuff));
							}

							hero->setOpacity(255);
							hero->setVisible(true);
							hero->_isVisable = true;

							if (hero->_hpBar)
								hero->_hpBar->setVisible(true);
							if (hero->_shadow)
								hero->_shadow->setVisible(true);
						}
					}
				}
			}
			if (getName() == HeroEnum::Neji && (!custom || custom->armorNeji))
			{
				_isArmored = true;
			}
		}
	}
	else if (buffType == "cBuff")
	{
		_skillChangeBuffValue = buffValue;

		if (getName() == HeroEnum::Shino ||
			getName() == HeroEnum::Sai ||
			getName() == HeroEnum::Deidara)
		{
			if (_skillChangeBuffValue == 17)
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
			}
			else if (_skillChangeBuffValue == 18)
			{
				unschedule(schedule_selector(CharacterBase::resumeAction));
				setNAttackAction(createAnimation(nattackArray, 10, false, true));
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
			}
		}
		else if (getName() == HeroEnum::Kiba)
		{
			if (_skillChangeBuffValue == 18)
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
			}
		}
		else if ((getName() == HeroEnum::ImmortalSasuke ||
				  getName() == HeroEnum::Sasuke) &&
				 _skillChangeBuffValue == 18)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			unschedule(schedule_selector(CharacterBase::disableBuff));

			_isTaunt = false;
			setHurtAction(createAnimation(hurtArray, 10, false, true));
			disableBuff(0);

			scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
		}
		else if (getName() == HeroEnum::Minato)
		{
			if (_skillChangeBuffValue == 18)
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
			}
		}
		else
		{
			if (isNotGuardian() &&
				getName() != HeroEnum::Kankuro &&
				getName() != HeroEnum::Chiyo &&
				getName() != HeroEnum::Hashirama &&
				getName() != KugutsuEnum::Parents &&
				getName() != HeroEnum::Lee &&
				getName() != HeroEnum::RockLee &&
				getName() != HeroEnum::Nagato &&
				!UnitFlagRegistry::has(getName(), UnitFlagRegistry::HoldBuff))
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
			}
		}

		changeAction();
	}
	else if (buffType == "tBuff" ||
			 buffType == "t2Buff")
	{
		_skillChangeBuffValue = buffValue;
		scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
		scheduleOnce(schedule_selector(CharacterBase::disableBuff), buffStayTime);
		setBuffEffect(_attackType);

		changeAction();
	}
	else if (buffType == "gBuff")
	{
		_skillChangeBuffValue = buffValue;
		if (getName() == HeroEnum::Nagato)
		{
			if (_skillChangeBuffValue == 18 && hearts == 1)
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeAction), buffStayTime);
			}
		}
		changeAction2();
	}
	else if (buffType == "stBuff")
	{
		if (isPlayer() || getGroup() == getGameLayer()->currentPlayer->getGroup())
			setOpacity(150);
		else
			setVisible(false);

		if (_hpBar)
			_hpBar->setVisible(false);

		if (_shadow)
			_shadow->setVisible(false);

		_isVisable = false;
		scheduleOnce(schedule_selector(CharacterBase::disableBuff), buffStayTime);
	}
	else if (buffType == "GroupHeal" ||
			 buffType == "GroupBuff")
	{
		if (_healBuffValue)
			_healBuffValue += buffValue;
		else
			_healBuffValue = buffValue;

		schedule(schedule_selector(CharacterBase::healBuff), 1);
	}

	if (isPlayer())
		getGameLayer()->getHudLayer()->setBuffDisplay(buffType.c_str(), buffStayTime);
}

void CharacterBase::setBuffEffect(const string &typeIn)
{
	const string type = BuffRegistry::resolve(typeIn);
	// efek buatan Lua (Buffs.effect) dipakai kalau ada; kalau tidak, efek tipe bawaan
	const string effectName = BuffRegistry::effectOf(typeIn) ? typeIn : type;
	if (_skillBuffEffect)
	{
		_skillBuffEffect->removeFromParent();
		_skillBuffEffect = nullptr;
	}

	if (_healBuffEffect)
	{
		_healBuffEffect->removeFromParent();
		_healBuffEffect = nullptr;
	}

	if (const auto *custom = BuffRegistry::defOf(typeIn))
	{
		// buff baru buatan Lua: efeknya dari Buffs.effect dengan nama yang sama
		_skillBuffEffect = Effect::create(effectName, this);
		if (_skillBuffEffect)
		{
			_skillBuffEffect->setPositionY(_skillBuffEffect->getPositionY() + custom->effectY);
			addChild(_skillBuffEffect);
		}
	}
	else if (type == "hBuff")
	{
		_healBuffEffect = Effect::create(effectName, this);
		addChild(_healBuffEffect);
	}
	else if (type == "hsBuff" || type == "CopyBuff" )
	{
		_skillBuffEffect = Effect::create(effectName, this);
		_skillBuffEffect->setPositionY(14);
		addChild(_skillBuffEffect);
	}
	else if (type == "tBuff" ||
			 type == "t2Buff" ||
			 type == "dcBuff" ||
			 type == "jdBuff" ||
			 type == "bmBuff")
	{
		_skillBuffEffect = Effect::create(effectName, this);
		addChild(_skillBuffEffect);
	}
	else if (type == "dhBuff")
	{
		_dehealBuffEffect = Effect::create(effectName, this);
		addChild(_dehealBuffEffect);
	}
	else if (type == "sBuff")
	{
		_skillBuffEffect = Effect::create(effectName, this);
		addChild(_skillBuffEffect);
	}
}

void CharacterBase::removeBuffEffect(const string &typeIn)
{
	const string type = BuffRegistry::resolve(typeIn);
	if (type == "hBuff" && _healBuffEffect)
	{
		_healBuffEffect->removeFromParent();
		_healBuffEffect = nullptr;
	}
	else if (type == "sBuff" && _skillBuffEffect)
	{
		_skillBuffEffect->removeFromParent();
		_skillBuffEffect = nullptr;
	}
	else if (type == "dhBuff" && _dehealBuffEffect)
	{
		_dehealBuffEffect->removeFromParent();
		_dehealBuffEffect = nullptr;
	}

	else if (type == "all")
	{
		if (_healBuffEffect)
		{
			_healBuffEffect->removeFromParent();
			_healBuffEffect = nullptr;
			_healBuffValue = 0;
			_buffStartTime = 0;
		}
		if (_powerBuffEffect)
		{
			_powerBuffEffect->removeFromParent();
			_powerBuffEffect = nullptr;
		}
		if (_skillBuffEffect)
		{
			_skillBuffEffect->removeFromParent();
			_skillBuffEffect = nullptr;
		}
		if (_dehealBuffEffect)
		{
			_dehealBuffEffect->removeFromParent();
			_dehealBuffValue = 0;
			_dehealBuffEffect = nullptr;
			_debuffStartTime = 0;
		}
	}
}

void CharacterBase::disableBuff(float dt)
{
	if (_skillUPBuffValue)
	{
		setSAttackValue1(getSAttackValue1() - _skillUPBuffValue);
		setSAttackValue2(getSAttackValue2() - _skillUPBuffValue);
		setSAttackValue3(getSAttackValue3() - _skillUPBuffValue);
		_skillUPBuffValue = 0;

		if (getName() == HeroEnum::Neji)
		{
			_isArmored = false;
		}
		removeBuffEffect("sBuff");
	}
	else if (_skillBuffEffect)
	{
		removeBuffEffect("sBuff");
	}
	else if (!_isVisable && _state != State::HURT)
	{
		setOpacity(255);
		setVisible(true);
		_isVisable = true;

		if (_hpBar)
			_hpBar->setVisible(true);
		if (_shadow)
			_shadow->setVisible(true);
	}
	else if (_skillChangeBuffValue && getName() == HeroEnum::Tobi)
	{
		setOpacity(255);
	}
}

void CharacterBase::disableDebuff(float dt)
{
	if ((getName() == HeroEnum::ImmortalSasuke || OwnerRegistry::is(getName(), HeroEnum::Itachi, {SkillEnum::ItachiSusano})) && _isArmored)
	{
		return;
	}

	if (getWalkSpeed() == 112)
		setWalkSpeed(224);
}

void CharacterBase::restoreWalkSpeed(float dt)
{
	setWalkSpeed(_originSpeed);
}

void CharacterBase::mimosaReleaseStun(float dt)
{
	_isControlled = false;
	_controller = nullptr;
	setWalkSpeed(_originSpeed);
}

void CharacterBase::mimosaFeatherReleaseStun(float dt)
{
	_isControlled = false;
	_controller = nullptr;
	setWalkSpeed(_originSpeed * 60 / 100); // lepas stun bulu, lanjut slow 60% speed
	unschedule(schedule_selector(CharacterBase::restoreWalkSpeed));
	scheduleOnce(schedule_selector(CharacterBase::restoreWalkSpeed), 2.0f);

	if (_kbFeatherStunEffect)
	{
		_kbFeatherStunEffect->removeFromParent();
		_kbFeatherStunEffect = nullptr;
	}
}

void CharacterBase::mimosaPassiveTick(float dt)
{
	if (getName() != HeroEnum::Mimosa || _state == State::DEAD)
		return;

	_kbIdleTimer += dt;
	if (_kbIdleTimer >= 5.0f)
	{
		_kbYinReady = true;
		_kbIdleTimer = 5.0f; // cap, jangan overflow terus kalau idle lama tanpa kena hit
	}
}

void CharacterBase::mimosaEndYinDmgBuffWindow(float dt)
{
	_kbYinDmgBuffActive = false;
}

void CharacterBase::healBuff(float dt)
{
	cc_timeval timeVal;
	CCTime::gettimeofdayCocos2d(&timeVal, 0);
	float curTime = timeVal.tv_sec * 1000 + timeVal.tv_usec / 1000;

	if (!_buffStartTime)
	{
		_buffStartTime = curTime;
	}
	int limitTime = 10000;

	if (getName() == HeroEnum::Tsunade)
	{
		limitTime = 15000;
	}

	if (_buffStartTime && curTime - _buffStartTime >= limitTime)
	{
		unschedule(schedule_selector(CharacterBase::healBuff));
		removeBuffEffect("hBuff");
		_healBuffValue = 0;
		_buffStartTime = 0;
		return;
	}

	const unsigned healFlags = UnitFlagRegistry::get(getName());

	if (getName() == HeroEnum::Karin || (healFlags & UnitFlagRegistry::HealGroup))
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() && hero->isPlayerOrCom() && hero->_state != State::DEAD)
			{
				float distanceX = (hero->getPosition() - getPosition()).x;
				float atkRangeX = 128 + getContentSize().width / 2;
				if (abs(distanceX) <= atkRangeX &&
					abs(hero->getPositionY() - getPositionY()) <= 128)
				{
					hero->increaseHpAndUpdateUI(_healBuffValue);

					if (hero->isPlayer())
						getGameLayer()->setHPLose(hero->getHpPercent());

					if (hero->_isVisable)
					{
						Effect *tmpEffect = Effect::create("Kagura", hero);
						if (hero->isPlayer())
						{
							tmpEffect->setOpacity(150);
						}
						tmpEffect->setPosition(Vec2(hero->getContentSize().width / 2, hero->getContentSize().height / 2));
						hero->addChild(tmpEffect);
					}
				}
			}
		}
	}
	else if (getName() == HeroEnum::Chiyo || (healFlags & UnitFlagRegistry::HealChakra))
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				hero->isPlayerOrCom() &&
				hero != this &&
				hero->getName() != HeroEnum::Chiyo)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					hero->increaseAllCkrs(_healBuffValue);

					if (hero->_isVisable)
					{
						Effect *tmpEffect = Effect::create("Hupo", hero);
						if (hero->isPlayer())
						{
							tmpEffect->setOpacity(150);
						}
						tmpEffect->setPosition(Vec2(hero->getContentSize().width / 2, hero->getContentSize().height / 2 + 6));
						hero->addChild(tmpEffect);
					}
				}
			}
		}
	}
	else if (getName() == SummonEnum::Slug || (healFlags & UnitFlagRegistry::HealFlog))
	{
		auto list = isAkatsukiGroup()
						? getGameLayer()->_AkatsukiFlogArray
						: getGameLayer()->_KonohaFlogArray;
		for (auto flog : list)
		{
			if (getGroup() == flog->getGroup() && flog->_state != State::DEAD)
			{
				float distanceX = (flog->getPosition() - getPosition()).x;
				float atkRangeX = 128 + getContentSize().width / 2;
				if (abs(distanceX) <= atkRangeX &&
					abs(flog->getPositionY() - getPositionY()) <= 128)
				{
					flog->increaseHpAndUpdateUI(_healBuffValue);
				}
			}
		}
	}
	else if (getName() == HeroEnum::Sakura ||
			 getName() == HeroEnum::Tsunade ||
			 (healFlags & UnitFlagRegistry::HealSelf))
	{
		increaseHpAndUpdateUI(_healBuffValue);
	}
}

void CharacterBase::dehealBuff(float dt)
{
	cc_timeval timeVal;
	CCTime::gettimeofdayCocos2d(&timeVal, 0);
	float curTime = timeVal.tv_sec * 1000 + timeVal.tv_usec / 1000;

	if (!_debuffStartTime)
		_debuffStartTime = curTime;

	if (_debuffStartTime && abs(_debuffStartTime - curTime) > 10000)
	{
		unschedule(schedule_selector(CharacterBase::dehealBuff));
		setWalkSpeed(_originSpeed);
		removeBuffEffect("dhBuff");
		_dehealBuffValue = 0;
		_debuffStartTime = 0;
		return;
	}

	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (hero->getName() == HeroEnum::Asuma)
			_slayer = hero;
	}

	if (getHP() <= _dehealBuffValue)
		setDamage(_slayer, "c_hit", _dehealBuffValue, false);
	else
		setDamage(_slayer, "c_hit", _dehealBuffValue, false);

	if (isPlayer())
		getGameLayer()->setHPLose(getHpPercent());
}

// FIXME: Only for Shikamaru's KageHand
void CharacterBase::lostBlood(float dt)
{
	if (lbAttackerId == -1)
		return;

	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (hero->getCharId() == lbAttackerId && OwnerRegistry::is(hero->getName(), HeroEnum::Shikamaru, {SkillEnum::Kage, SkillEnum::KageHand, SkillEnum::KageHands, SkillEnum::KageBom, SkillEnum::QuanRen}))
		{
			_slayer = hero;
			lbAttackerId = -1;
		}
	}

	CCAssert(lbAttackerId == -1, "Not found Shikamaru");
	if (lbAttackerId != -1)
		return;

	setDamage(_slayer, "c_hit", lostBloodValue, false);

	if (isPlayer())
		getGameLayer()->setHPLose(getHpPercent());
}

void CharacterBase::removeLostBlood(float dt)
{
	lostBloodValue = 0;
	lbAttackerId = -1;
	unschedule(schedule_selector(CharacterBase::lostBlood));
}

void CharacterBase::changeAction()
{
}

void CharacterBase::changeAction2()
{
	if (getName() == HeroEnum::Minato)
	{
		_attackValue = getSpcAttackValue2();
		setAttackType(getSpcAttack2Type());
		_attackRangeX = _spcAttackRangeX2;
		_attackRangeY = _spcAttackRangeY2;

		setSkill2Action(createAnimation(skillSPC2Array, 10, false, true));
	}
	else if (getName() == HeroEnum::Nagato)
	{
		if (_skillChangeBuffValue == 18)
		{
			setHurtAction(createAnimation(skillSPC4Array, 10, false, true));
		}
	}
}

// Release catched characters
void CharacterBase::reCatched(float dt)
{
	setVisible(true);
	_isVisable = true;

	if (_shadow)
		_shadow->setVisible(true);
}

void CharacterBase::resumeAction(float dt)
{
	_skillChangeBuffValue = 0;
}

void CharacterBase::setActionResume()
{
}

void CharacterBase::setActionResume2()
{
	if (getName() == HeroEnum::Minato)
	{
		setSkill2Action(createAnimation(skill2Array, 10, false, true));
	}
	else if (getName() == HeroEnum::Nagato)
	{
		if (_skillChangeBuffValue == 18)
		{
			hearts -= 1;
			setHurtAction(createAnimation(hurtArray, 10, false, true));
		}
		_skillChangeBuffValue = 0;
	}
}

void CharacterBase::getCollider()
{
	schedule(schedule_selector(CharacterBase::stopMove), 0.0f);
}

void CharacterBase::stopMove(float dt)
{
	if (getPositionX() <= getGameLayer()->currentMap->getTileSize().width ||
		getPositionX() >= (getGameLayer()->currentMap->getMapSize().width - 1) * getGameLayer()->currentMap->getTileSize().width)
	{
		unschedule(schedule_selector(CharacterBase::stopMove));
		getActionManager()->removeAction(_moveAction);
		return;
	}

	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (getGroup() != hero->getGroup() && hero->_isVisable && hero->_state != State::DEAD && hero->_state != State::JUMP && !hero->_isInvincible)
		{
			float distanceX = (hero->getPosition() - getPosition()).x;
			float atkRangeX = _attackRangeX + getContentSize().width / 2;
			if (abs(distanceX) <= atkRangeX &&
				abs(hero->getPositionY() - getPositionY()) <= _attackRangeY)
			{
				unschedule(schedule_selector(CharacterBase::stopMove));
				getActionManager()->removeAction(_moveAction);
				return;
			}
		}
	}
}

void CharacterBase::stopJump(int stopTime)
{
	if (_state == State::JUMP)
	{
		getActionManager()->pauseTarget(this);
		scheduleOnce(schedule_selector(CharacterBase::resumePauseStuff), stopTime / 100.0f);
	}
}

// Nama cabang peluru yang dikenal setBullet. Dipakai untuk mencocokkan target
// CloneBullet tanpa peduli huruf besar/kecil (mis. 'TentenSrk' -> "TentenSRK").
static string canonicalBulletBranch(const string &name)
{
	static const char *kBranches[] = {
		"PaperSrk",
		"PaperSpear",
		"HugeSRK",
		"FlyKnife",
		"TentenSRK",
		ProjectileEnum::HiraishinKunai,
		ProjectileEnum::Shintenshin,
	};

	for (const char *branch : kBranches)
	{
		const string candidate = branch;
		if (candidate.size() == name.size() &&
			std::equal(name.begin(), name.end(), candidate.begin(),
					   [](char a, char b)
					   { return std::tolower((unsigned char)a) == std::tolower((unsigned char)b); }))
		{
			return candidate;
		}
	}
	return name;
}

void CharacterBase::setBullet(const string &bulletName)
{
	auto bullet = Bullet::create();
	bullet->setID(bulletName, Role::Bullet, _group);
	bullet->idle();
	bullet->_master = _master ? _master : this;

	if (_isFlipped)
	{
		bullet->setFlipX(true);
		bullet->_isFlipped = true;
	}

	getGameLayer()->addChild(bullet, -getPositionY());

	// CloneBullet (lua/Hook/Bullet.lua): nama/resource tetap `bulletName`,
	// tapi cabang spawn di bawah mengikuti nama alias (mis. Sanpu -> TentenSRK).
	const string branch = canonicalBulletBranch(BulletRegistry::map().resolve(bulletName));

	if (branch == "PaperSrk")
	{
		bullet->setScale(0.8f);
		bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32),
								 getPositionY() + 52));
		bullet->attack(NAttack);
		bullet->setMove(192, 2.0f, false);
	}
	else if (branch == "PaperSpear")
	{
		bullet->setScale(0.8f);
		bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -68 : 68),
								 getPositionY() + 42));
		bullet->attack(NAttack);
		bullet->setMove(192, 2.0f, false);
	}
	else if (branch == "HugeSRK")
	{
		bullet->setScale(0.8f);
		bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -76 : 76),
								 getPositionY() + getHeight() / 2));
		if (_skillUPBuffValue)
			bullet->setNAttackValue(bullet->getNAttackValue() + _skillUPBuffValue);

		bullet->scheduleOnce(schedule_selector(Bullet::setAttack), 0.5f);
		scheduleOnce(schedule_selector(CharacterBase::setBulletGroup), 0.2f);
		bullet->setEaseIn(224, 5.0f);
	}
	else if (branch == "FlyKnife" ||
			 branch == "TentenSRK")
	{
		bullet->setScale(0.8f);
		bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32),
								 getPositionY() + getHeight() / 2));

		bullet->setEaseIn(224, 2.0f);
		bullet->attack(NAttack);
	}
	else if (branch == ProjectileEnum::HiraishinKunai ||
			 KunaiRegistry::has(branch) || // kunai baru dari Lua (Kunais.define), mis. HiraishinKunai2
			 branch == ProjectileEnum::Shintenshin)
	{
		if (branch == ProjectileEnum::HiraishinKunai || KunaiRegistry::has(branch))
		{
			bullet->setScale(0.8f);
			bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -42 : 42),
									 getPositionY() + getHeight() / 2));
		}
		else
		{
			bullet->setAnchorPoint(Vec2(0.5f, 0));
			bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -42 : 42),
									 getPositionY()));
		}

		bullet->_originY = getPositionY();
		bullet->setEaseIn(196, 2.0f);
		bullet->attack(NAttack);
		_monsterArray.push_back(bullet);
	}
	else
	{
		bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32),
								 getPositionY() + getContentSize().height / 2));

		bullet->attack(NAttack);
		bullet->setMove(192, 2.0f, false);
	}
}

void CharacterBase::setBulletGroup(float dt)
{
	for (int i = 0; i < 2; i++)
	{
		auto bullet = Bullet::create();
		float rangeX = 0;

		bullet->setID("HugeSRK", Role::Bullet, _group);
		rangeX = 76;

		bullet->_master = this;
		bullet->setScale(0.8f);

		if (_isFlipped)
		{
			bullet->setFlipX(true);
			bullet->_isFlipped = true;
		}
		if (i == 0)
		{
			Vec2 location = Vec2(getPositionX() + (_isFlipped ? -rangeX : rangeX), getPositionY() + (getHeight() / 2 + 23));
			bullet->setPosition(location);
		}
		else
		{
			Vec2 location = Vec2(getPositionX() + (_isFlipped ? -rangeX : rangeX), getPositionY() + (getHeight() / 2 - 23));
			bullet->setPosition(location);
		}
		getGameLayer()->addChild(bullet, kSkillEffectOrder);
		bullet->idle();
		if (_skillUPBuffValue)
		{
			bullet->setNAttackValue(bullet->getNAttackValue() + _skillUPBuffValue);
		}

		bullet->scheduleOnce(schedule_selector(Bullet::setAttack), 0.5f);
		bullet->setEaseIn(352, 5.0f);
	}
}

Hero *CharacterBase::createClone(int cloneTime)
{
	return nullptr;
}

void CharacterBase::setClone(int cloneTime)
{
	Hero *clone = createClone(cloneTime);
	if (clone == nullptr)
	{
		CCLOG("Current character %s can not create clone", getName().c_str());
		return;
	}

	finalizeClone(clone, cloneTime);
}

Hero *CharacterBase::finalizeClone(Hero *clone, int cloneTime)
{
	if (_master)
	{
		clone->setMaster(this);
		clone->setSecMaster(_master);
	}
	else
	{
		clone->setMaster(this);
	}

	if (getName() == HeroEnum::Mimosa && _kbCloneSpawnPosOverride)
	{
		// Dead Soul Army: posisi tepat di titik mayat yang mentrigger-nya, lihat
		// Mimosa::trySpawnDeadSoulArmyClone().
		clone->setPosition(_kbCloneSpawnPos);
		_kbCloneSpawnPosOverride = false;
	}
	else if (getName() == HeroEnum::Mimosa)
	{
		// Fallback path (kompatibilitas): hanya kepakai kalau ada jalur lain yang manggil
		// CharacterBase::setClone()/Mimosa::createClone() di luar
		// Mimosa::trySpawnDeadSoulArmyClone() (yang SELALU set _kbCloneSpawnPosOverride di
		// atas). Alur normal Dead Soul Army sekarang tidak pernah lewat sini lagi.
		float side = _kbCloneSideToggle ? -32.0f : 32.0f;
		clone->setPosition(Vec2(getPositionX() + (_isFlipped ? -side : side), getPositionY() - 1));
		_kbCloneSideToggle = !_kbCloneSideToggle;
	}
	else
	{
		clone->setPosition(Vec2(getPositionX() + (_isFlipped ? -_cloneSpawnOffsetX : _cloneSpawnOffsetX), getPositionY() - 1));
	}

	if (getName() == HeroEnum::Mimosa)
	{
		// NERF (bug laporan #4): clone dulu overpower karena finalizeClone() selalu menimpa
		// balik HP/ATK/DEF clone ke 100% stat Mimosa, padahal Mimosa::createClone() sudah coba
		// nerf attack duluan -- override race, hasil akhirnya clone tetap full power. Sekarang
		// HP/ATK/DEF clone Mimosa (baseline maupun corpse) dikunci 50% dari stat Mimosa ASLI
		// saat ini, sesuai spek biar gameplay seimbang.
		clone->setHPValue(getMaxHP() * 50 / 100, false);
		clone->setMaxHPValue(getMaxHP() * 50 / 100, false);
		clone->_exp = _exp;
		clone->setNAttackValue(getNAttackValue() * 50 / 100);
		clone->_defense = _defense * 50 / 100;
		clone->_level = _level;
	}
	else
	{
		if ((getName() == HeroEnum::SageNaruto || getName() == HeroEnum::Naruto) ||
			(getName() == HeroEnum::RikudoNaruto && cloneTime == 10))
		{
			clone->setHPValue(getHP(), false);
		}
		else
		{
			clone->setHPValue(getMaxHP(), false);
		}

		clone->setMaxHPValue(getMaxHP(), false);
		clone->_exp = _exp;
		clone->setNAttackValue(getNAttackValue());
		clone->_defense = _defense;
		clone->_level = _level;
	}
	clone->setHPbar();
	clone->_hpBar->getHPBAR()->setScaleX(clone->getHpPercent());

	if (getName() == HeroEnum::RikudoNaruto && cloneTime == 9)
	{
		if (clone->_hpBar)
		{
			clone->_hpBar->setPositionY(120);
		}
		clone->setNAttackValue(1060);
	}
	else if (getName() == HeroEnum::Kakashi)
	{
		clone->setNAttackValue(1060);
	}

	if (hasArmorBroken)
	{
		clone->hasArmorBroken = true;
	}

	if (hasArmor)
	{
		clone->hasArmor = true;
	}

	clone->setFlipX(_isFlipped);
	clone->_isFlipped = _isFlipped;
	clone->setSkillEffect("smk");
	clone->idle();
	getGameLayer()->_CharacterArray.push_back(clone);
	getGameLayer()->addChild(clone, -clone->getPositionY());
	clone->doAI();

	// Mimosa's "Dead Soul Army" decoys are spec'd to last until their HP bar is empty (normal
	// combat death), not vanish on an arbitrary countdown -- so skip the forced timeout for them
	// regardless of the cloneTime passed in the action XML. Every other clone-capable hero keeps
	// the original timed-despawn behavior.
	if (cloneTime > 0 && getName() != HeroEnum::Mimosa && getName() != HeroEnum::Kankuro && !clone->isKugutsu() &&
		!UnitFlagRegistry::has(getName(), UnitFlagRegistry::KeepClone))
	{
		clone->scheduleOnce(schedule_selector(Hero::removeClone), cloneTime);
	}

	return clone;
}

void CharacterBase::removeClone(float dt)
{
	dead();
}

void CharacterBase::removeAllClones()
{
	auto &unitArray = getGameLayer()->_CharacterArray;
	for (auto c : unitArray)
	{
		if (c->getMaster() == this)
		{
			std::erase(unitArray, c);
		}
	}
}

// ---------------------------------------------------------------------------------------------
// setSpawn: hero assist. Lihat komentar di CharacterBase.h.
// ---------------------------------------------------------------------------------------------
static const float kAssistDropTime = 0.3f;	 // lama turun / naik (detik)
static const float kAssistDropHeight = 180.0f; // tinggi awal di atas titik mendarat
static const float kAssistFrontOffset = 48.0f; // jarak di depan pemanggil

static const uint8_t kAssistTurnOverOpacity = 153; // transparan 40% (opacity 60%). Ubah di sini kalau mau lain.

static void setAssistTurnOverFrame(CharacterBase *c)
{
	// Tampilan saat turun / naik: <Nama>_Idle_01 setengah transparan. Kalau frame-nya tidak ada, dilewati.
	if (auto frame = getSpriteFrame(format("{}_Idle_01", c->getName())))
		c->setDisplayFrame(frame);
	c->setOpacity(kAssistTurnOverOpacity);
}

void CharacterBase::setSpawn(const string &arg)
{
	// "Minato,01" -> nama + nomor skill
	string name = arg;
	int skillNo = 1;
	const auto comma = arg.find(',');
	if (comma != string::npos)
	{
		name = arg.substr(0, comma);
		skillNo = atoi(arg.c_str() + comma + 1);
	}
	while (!name.empty() && (name.back() == ' ' || name.back() == '\t'))
		name.pop_back();
	while (!name.empty() && (name.front() == ' ' || name.front() == '\t'))
		name.erase(name.begin());

	if (name.empty() || skillNo < 1 || skillNo > 5)
	{
		CCLOG("setSpawn: format salah '%s' (contoh: Minato,01; nomor skill 01..05)", arg.c_str());
		return;
	}

	// Plist hero assist belum tentu termuat (hanya peserta match yang dimuat saat loading).
	if (!LoadLayer::loadAssistIMG(name))
	{
		CCLOG("setSpawn: aset '%s' gagal dimuat", name.c_str());
		return;
	}

	Hero *assist = Provider::create(name, Role::Summon, _group);
	if (!assist || assist->getName().empty())
	{
		CCLOG("setSpawn: karakter '%s' tidak ditemukan", name.c_str());
		LoadLayer::releaseAssistIMG(name);
		return;
	}
	if (!assist->skillActionArrays[skillNo] || assist->skillActionArrays[skillNo]->count() == 0)
	{
		CCLOG("setSpawn: %s tidak punya skill%02d di XML-nya", name.c_str(), skillNo);
		LoadLayer::releaseAssistIMG(name);
		return; // assist belum ditambahkan ke scene, autorelease yang membuangnya
	}

	// Master: sama seperti finalizeClone()
	if (_master)
	{
		assist->setMaster(this);
		assist->setSecMaster(_master);
	}
	else
	{
		assist->setMaster(this);
	}

	const float dir = _isFlipped ? -1.0f : 1.0f;
	const float groundY = _originY ? _originY : getPositionY();
	assist->_assistLandPos = Vec2(getPositionX() + dir * kAssistFrontOffset, groundY);
	assist->_assistSkillNo = skillNo;
	assist->_assistPhase = 0;
	assist->_assistTime = 0.0f;
	assist->_assistStarted = false;

	assist->setFlipX(_isFlipped);
	assist->_isFlipped = _isFlipped;
	assist->setPosition(assist->_assistLandPos + Vec2(0, kAssistDropHeight));
	assist->_isInvincible = true; // kebal selama turun / naik
	assist->_assistAssetHeld = true; // dilepas di assistFinish() / destruktor
	assist->_assistAssetName = name;
	// Tanpa HP bar: objeknya tetap dibuat (banyak kode lain mengaksesnya) tapi skalanya 0, jadi tidak
	// pernah terlihat walau ada kode yang memanggil setVisible(true).
	assist->setHPbar();
	if (assist->_hpBar)
		assist->_hpBar->setScale(0.0f);
	assist->setShadows();
	setAssistTurnOverFrame(assist);

	auto gl = getGameLayer();
	gl->_CharacterArray.push_back(assist);
	gl->addChild(assist, -assist->_assistLandPos.y);
	_monsterArray.push_back(assist); // ikut hilang kalau pemanggil mati (lihat Hero::dealloc)

	assist->setSound("Audio/Effect/dash.ogg");
	assist->runAction(MoveTo::create(kAssistDropTime, assist->_assistLandPos));
	assist->schedule(schedule_selector(CharacterBase::assistTick), 0.05f);
}

void CharacterBase::assistTick(float dt)
{
	if (_state == State::DEAD)
	{
		unschedule(schedule_selector(CharacterBase::assistTick));
		return;
	}

	_assistTime += dt;

	switch (_assistPhase)
	{
	case 0: // turun
	{
		if (_assistTime < kAssistDropTime)
			return;

		stopAllActions();
		setPosition(_assistLandPos);
		getGameLayer()->reorderChild(this, -getPositionY());
		_isInvincible = isGodLocked();
		setOpacity(255);
		_state = State::WALK; // supaya idle() di bawah benar-benar menjalankan animasi idle
		idle();

		switch (_assistSkillNo)
		{
		case 1: attack(SKILL1); break;
		case 2: attack(SKILL2); break;
		case 3: attack(SKILL3); break;
		case 4: attack(OUGIS1); break;
		default: attack(OUGIS2); break;
		}
		// durasi buff dari data XML skill ini (attackRangeY), dipakai sebagai batas tunggu
		_assistBuffLimit = _attackRangeY > 0 ? _attackRangeY + 1.5f : 6.0f;
		if (_assistBuffLimit > 30.0f)
			_assistBuffLimit = 30.0f;

		_assistPhase = 1;
		_assistTime = 0.0f;
		_assistStarted = false;
		break;
	}
	case 1: // skill berjalan
	{
		if (_state == State::SATTACK || _state == State::OATTACK || _state == State::O2ATTACK)
		{
			_assistStarted = true;
			if (_assistTime > 20.0f) // pengaman: skill tidak pernah selesai
				assistLeave();
			return;
		}
		if (!_assistStarted)
		{
			if (_assistTime > 1.0f) // skill tidak mau mulai (terkunci / state salah)
				assistLeave();
			return;
		}

		// skill selesai. Buff? -> pakai AI asli sampai Buff habis
		if (_skillChangeBuffValue || _skillUPBuffValue)
		{
			_assistPhase = 2;
			_assistTime = 0.0f;
			doAI();
		}
		else
		{
			assistLeave();
		}
		break;
	}
	case 2: // AI asli selama Buff
	{
		const bool buffActive = _skillChangeBuffValue || _skillUPBuffValue;
		if (buffActive && _assistTime < _assistBuffLimit)
			return;

		unschedule(schedule_selector(CharacterBase::setAI));
		_isAI = false;
		_assistPhase = 3;
		_assistTime = 0.0f;
		break;
	}
	default: // 3: tunggu aksi AI terakhir selesai, lalu pergi
	{
		if (_state == State::IDLE || _state == State::WALK || _assistTime > 3.0f)
			assistLeave();
		break;
	}
	}
}

void CharacterBase::assistFinish()
{
	releaseAssistAsset(); // aset hero assist dilepas begitu spawn selesai
	dealloc();            // terakhir: dealloc() bisa membebaskan objek ini
}

void CharacterBase::releaseAssistAsset()
{
	if (!_assistAssetHeld)
		return;
	_assistAssetHeld = false;
	// extra dulu (hasil transform), baru aset utama; aset utama yang melepas plist ekstra bawaannya
	for (const auto &extra : _assistExtraNames)
		LoadLayer::releaseAssistIMG(extra);
	_assistExtraNames.clear();
	LoadLayer::releaseAssistIMG(_assistAssetName);
}

void CharacterBase::assistLeave()
{
	unschedule(schedule_selector(CharacterBase::assistTick));
	unschedule(schedule_selector(CharacterBase::setAI));
	_isAI = false;
	_isInvincible = true;
	stopAllActions();
	setAssistTurnOverFrame(this);

	auto rise = MoveBy::create(kAssistDropTime, Vec2(0, kAssistDropHeight));
	auto call = CallFunc::create(std::bind(&CharacterBase::assistFinish, this));
	runAction(newSequence(rise, call));
}

void CharacterBase::setMon(const string &monName)
{
	// CloneMon: nama AI/perilaku spawn yang dipakai. Default = monName, bisa dialihkan dari Lua
	// (CloneMon.set("Chibaku", "JibakuEX")). `monName` tetap dipakai untuk setID/resource,
	// sedangkan seluruh percabangan posisi/attack/doAI di bawah memakai `aiName`.
	// Selain Lua, AI juga bisa dari XML: <p type="attackType">Jibaku</p> di Unit/Mon/<monName>.xml
	// (lihat MonXmlAI di Data/UnitDefines.h). Urutan: Lua > XML > default (alias Lua menang, XML hanya dipakai kalau tidak ada alias Lua). Diputuskan SETELAH setID()
	// karena attackType baru terbaca saat XML dimuat.
	float monsterStayTime = _attackRangeY;

	auto monster = Monster::create();
	monster->setID(monName, Role::Mon, _group);
	const string aiName = MonXmlAI::resolveSpawn(monName, monster->getXmlAIType());

	if (_master)
	{
		if (getSecMaster())
		{
			monster->setMaster(this);
			monster->setSecMaster(getSecMaster());
		}
		else
		{
			monster->setMaster(_master);
			monster->setSecMaster(this);
		}
	}
	else
	{
		monster->setMaster(this);
	}

	monster->idle();
	monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32), _originY ? _originY : getPositionY()));
	monster->setFlipX(_isFlipped);
	monster->_isFlipped = _isFlipped;

	// Mon (lua/Hook/Monster.lua): definisi monster dari Lua. Dicari dengan nama monster dulu, lalu nama AI
	// hasil CloneMon / XML (supaya clone skill dari Skills.lua tetap ikut definisi acuannya).
	// Hanya dipakai kalau definisinya punya bagian spawn; kalau tidak, jatuh ke cabang bawaan di bawah.
	const auto *monDef = MonDefRegistry::find(monName, aiName);
	if (monDef && monDef->hasSpawn)
	{
		const float baseY = (monDef->originY && _originY) ? _originY : getPositionY();
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -monDef->x : monDef->x), baseY + monDef->y));
		if (monDef->hasAnchor)
			monster->setAnchorPoint(Vec2(monDef->anchorX, monDef->anchorY));
		if (!monDef->effect.empty())
			monster->setSkillEffect(monDef->effect);
		if (monDef->push)
			_monsterArray.push_back(monster);
		if (monDef->attack)
			monster->attack(NAttack);
		if (monDef->doAI)
			monster->doAI();
		if (monDef->hasEaseIn)
			monster->setEaseIn(monDef->easeInLength, monDef->easeInDelay);
	}
	else if (aiName == "FakeDeidara" ||
		aiName == "FakeKisame" ||
		aiName == "DeidaraBom" ||
		aiName == "ChuiDi" ||
		aiName == "SakuraBom" ||
		aiName == "Shoryu" ||
		aiName == "Stream" ||
		aiName == "FakeMinato")
	{
		monster->setPosition(Vec2(getPositionX(), _originY ? _originY : getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "LeeBom")
	{
		// monster->setAnchorPoint(Vec2(0.5,0.5f));
		monster->setPosition(Vec2(getPositionX(), getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "FakeItachi")
	{
		monster->setPosition(Vec2(getPositionX(), _originY ? _originY : getPositionY() - 4));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Tenmu")
	{
		monster->setPosition(Vec2(getPositionX(), _originY));
		monster->setAnchorPoint(Vec2(0.5, -0.1f));
		monster->attack(NAttack);
	}
	else if (aiName == "Kaiten")
	{
		monster->setPosition(Vec2(getPositionX(), getPositionY()));
		monster->setAnchorPoint(Vec2(0.5, 0.25f));
		monster->attack(NAttack);
	}
	else if (aiName == "Crash" ||
			 aiName == "Crash2")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32), _originY ? _originY : getPositionY()));
		monster->setAnchorPoint(Vec2(0.5, 0.25f));
		monster->attack(NAttack);
	}
	else if (aiName == "SansyoRed")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 240 : getPositionX() + 240, getPositionY() - 32));
		monster->attack(NAttack);
	}
	else if (aiName == "SansyoGreen")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 144 : getPositionX() + 144, getPositionY() - 32 + 1));
		monster->attack(NAttack);
	}
	else if (aiName == "SansyoBlue")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 48 : getPositionX() + 48, getPositionY() - 32 + 2));
		monster->attack(NAttack);
	}
	else if (aiName == SummonEnum::SmallSlug)
	{
		if (_monsterArray.size() < 3)
		{
			monster->setSkillEffect("smk");
			_monsterArray.push_back(monster);
			monster->doAI();
		}
		else
		{
			monster = nullptr;
			return;
		}
	}
	else if (aiName == "PaperRain" ||
			 aiName == "Steam")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 16 : getPositionX() + 16, _originY));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "FireRain")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 75 : getPositionX() + 75, _originY - 1));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Tuji" ||
			 aiName == "Tuji2" ||
			 aiName == "Suiji")
	{
		monster->setPositionY(getPositionY() - 24);
		monster->setPositionX(getPositionX() + (_isFlipped ? -64 : 64));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "ThunderWave")
	{
		monster->setPosition(Vec2(getPositionX(), getPositionY() - 1));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Jibaku" ||
			 aiName == "JibakuEX")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -96 : 96), getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Bikyu")
	{
		monster->setFlipX(_isFlipped);
		monster->hasArmorBroken = true;
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -(16 + getContentSize().width) : (16 + getContentSize().width)), getPositionY() - 32));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Qilin")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -4 : 4), getPositionY() - 6));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Laser")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -100 : 100), getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "MagicDragon")
	{
		monster->hasArmorBroken = true;
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
		monster->setDirectMove(156, 2.0f, false);
	}
	else if (aiName == "Chameleon" ||
			 aiName == "Naraka" ||
			 aiName == "Roar" ||
			 aiName == "Smoke" ||
			 aiName == "BannShou" ||
			 aiName == "Bull" ||
			 aiName == "Raintiger")
	{
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "SuiRyuDan" ||
			 aiName == "DotonPillar" ||
			 aiName == "Yataikuzu" ||
			 aiName == "Yominuma" ||
			 aiName == "Dogs" ||
			 aiName == "SandHand" ||
			 aiName == "KageFeng" ||
			 aiName == "Sanbao" ||
			 aiName == "SandBall" ||
			 aiName == "SandWave" ||
			 aiName == "Tsukuyomi" ||
			 aiName == "Senbon" ||
			 aiName == "Shark")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -48 : 48), getPositionY() - 4));
		monster->attack(NAttack);
	}
	else if (aiName == "Suijin" ||
			 aiName == "BugPillar")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -64 : 64), getPositionY() + 1));
		monster->attack(NAttack);
	}
	else if (aiName == "Mine")
	{
		monster->setSkillEffect("smk");
		_monsterArray.push_back(monster);
		monster->doAI();
		if (getGroup() != getGameLayer()->currentPlayer->getGroup())
		{
			monster->setVisible(false);
		}
	}
	else if (aiName == "Kage")
	{
		_isCatchOne = true;
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -getContentSize().width / 2 + 4 : getContentSize().width / 2 - 4), getPositionY()));
		if (_isFlipped)
		{
			monster->setAnchorPoint(Vec2(1, 0));
		}
		else
		{
			monster->setAnchorPoint(Vec2(0, 0));
		}

		stopAllActions();
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
		monster->doAI();
	}
	else if (aiName == "KageHand")
	{
		Vec2 dir = Vec2(_isFlipped ? getPositionX() - getContentSize().width : getPositionX() + getContentSize().width, getPositionY());
		monster->setPosition(dir);
		stopAllActions();

		if (_master)
			_master->_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "KageHands")
	{
		if (_master)
			_master->_monsterArray.push_back(monster);
		monster->setPosition(Vec2(getPositionX(), getPositionY()));
		monster->setAnchorPoint(Vec2(0.5f, 0.15f));
		monster->attack(NAttack);
	}
	else if (aiName == "QuanRen")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 64 : getPositionX() + 64, _originY));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "ItachiSusano" ||
			 aiName == "SasukeSusano")
	{
		_monsterArray.push_back(monster);
	}
	else if (aiName == SkillEnum::HiraishinMark)
	{
		_monsterArray.push_back(monster);
		_isCanSkill1 = true;
	}
	else if (const auto *markDef = MarkRegistry::defOf(monName)) // mark baru dari Lua (Marks.define)
	{
		_monsterArray.push_back(monster);
		if (markDef->unlockSkill1)
			_isCanSkill1 = true;
	}
	else if (aiName == "CircleMark")
	{
		monster->setPosition(Vec2(getPositionX(), getPositionY()));
		monster->setAnchorPoint(Vec2(0.5f, 0.5f));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);

		if (isPlayer())
		{
			getGameLayer()->getHudLayer()->skill1Button->setLock();
		}
	}
	else if (aiName == "InkDragon")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 128 : getPositionX() + 128, getPositionY()));
		monster->attack(NAttack);
		monster->setDirectMove(156, 2.0f, false);
	}
	else if (aiName == "BugTomado")
	{
		monster->attack(NAttack);
		monster->setDirectMove(128, 2.0f, false);
	}
	else if (aiName == "FutonSRK2" ||
			 aiName == "FutonSRK")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -48 : 48), getPositionY()));

		monster->attack(NAttack);
		bool isFollow = false;
		Vec2 moveDirection;
		if (_mainTarget)
		{
			if (_mainTarget->getPositionX() > getPositionX() && !_isFlipped)
			{
				isFollow = true;
			}
			else if (_mainTarget->getPositionX() <= getPositionX() && _isFlipped)
			{
				isFollow = true;
			}
		}

		if (isFollow)
		{
			monster->_mainTarget = _mainTarget;
			monster->doAI();
		}
		else
		{
			if (_isFlipped)
				moveDirection = Vec2(-1, 0).getNormalized();
			else
				moveDirection = Vec2(1, 0).getNormalized();
			monster->setState(State::WALK);
			monster->walk(moveDirection);
		}
	}
	else if (aiName == "Kubi")
	{
		monster->attack(NAttack);
		monster->setDirectMove(128, 0.8f, true);
	}
	else if (aiName == "Shark2")
	{
		monster->attack(NAttack);
		monster->setEaseIn(224, 3.0f);
	}
	else if (aiName == "WaterBullet" ||
			 aiName == "BoneBullet" ||
			 aiName == "WaterBom")
	{
		monster->attack(NAttack);
		monster->setEaseIn(224, 1.0f);
	}
	else if (aiName == "Hasan")
	{
		monster->attack(NAttack);
		monster->setAnchorPoint(Vec2(0.5f, 0.28f));
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -24 : 24), getPositionY()));
		monster->setEaseIn(224, 1.0f);
	}
	else if (aiName == "Wave")
	{
		monster->attack(NAttack);
		monster->setAnchorPoint(Vec2(0.5f, 0.1f));
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -24 : 24), getPositionY()));
		monster->setEaseIn(224, 1.0f);
	}
	else if (aiName == "InkBird" ||
			 aiName == "FakeTobirama" ||
			 aiName == "TamaBomb")
	{
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else
	{
		_monsterArray.push_back(monster);
		monster->doAI();
	}

	if (aiName == "ItachiSusano")
	{
		monster->setFlipX(_isFlipped);
		monster->setAnchorPoint(Vec2(0.5f, 0));
		monster->setPosition(Vec2(146 / 2 - 10, -40));
		addChild(monster, -1000);
	}
	else if (aiName == "SasukeSusano")
	{
		monster->setFlipX(_isFlipped);
		monster->setAnchorPoint(Vec2(0.5f, 0));
		monster->setPosition(Vec2(141 / 2, -6));
		addChild(monster, -1000);
	}
	else if (aiName == "CircleMark" ||
			 aiName == "Yominuma")
	{
		getGameLayer()->addChild(monster, -5000);
	}
	else
	{
		getGameLayer()->addChild(monster, -monster->getPositionY());
	}
}

void CharacterBase::setMonPer(float dt)
{
	auto monster = Monster::create();

	if (getName() == HeroEnum::Deidara)
	{
		monster->setID("Spider", Role::Mon, _group);
	}
	else if (getName() == HeroEnum::Sai)
	{
		monster->setID("Mouse", Role::Mon, _group);
		setSound("Audio/Sai/ink_mouse.ogg");
	}

	monster->setMaster(this);

	monster->idle();
	monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32), _originY ? _originY : getPositionY()));
	monster->setFlipX(_isFlipped);
	monster->_isFlipped = _isFlipped;

	_monsterArray.push_back(monster);
	monster->doAI();

	getGameLayer()->addChild(monster, -monster->getPositionY());
}

void CharacterBase::setTrap(const string &trapName)
{
	if (trapName == "Amaterasu")
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() != hero->getGroup() && hero->isPlayerOrCom() && hero->_state != State::HURT && hero->_state != State::DEAD)
			{
				float distanceX = (hero->getPosition() - getPosition()).x;
				if (distanceX < kAttackRange)
				{
					if (!hero->_isVisable)
					{
						if (hero->getName() == HeroEnum::Konan ||
							hero->getName() == HeroEnum::Deidara)
						{
							hero->unschedule(schedule_selector(CharacterBase::disableBuff));
						}

						hero->setOpacity(255);
						hero->setVisible(true);
						hero->_isVisable = true;

						if (hero->_hpBar)
							hero->_hpBar->setVisible(true);
						if (hero->_shadow)
							hero->_shadow->setVisible(true);
					}
				}
			}
		}

		if (getName() == HeroEnum::ImmortalSasuke)
		{
			Vec2 targetPoint = _mainTarget ? _mainTarget->getPosition() : getPosition();

			for (int z = 0; z < 3; z++)
			{
				if (z == 0)
				{
					auto trap = Bullet::create();
					trap->_master = this;
					trap->setID(trapName, Role::Mon, _group);
					trap->setAnchorPoint(Vec2(0.5, 0));
					trap->setPosition(Vec2(targetPoint.x, targetPoint.y + 32));
					trap->idle();
					trap->attack(NAttack);
					trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 4.0f);
					getGameLayer()->addChild(trap, -trap->getPositionY());
				}
				else if (z == 1)
				{
					for (int i = 0; i < 3; i++)
					{
						auto trap = Bullet::create();
						trap->_master = this;
						trap->setID(trapName, Role::Mon, _group);
						trap->setAnchorPoint(Vec2(0.5, 0));
						trap->setPosition(Vec2(targetPoint.x + (i - 1) * 60, targetPoint.y));
						trap->idle();
						trap->attack(NAttack);
						trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 4.0f);
						getGameLayer()->addChild(trap, -trap->getPositionY());
					}
				}
				else if (z == 2)
				{
					auto trap = Bullet::create();
					trap->_master = this;
					trap->setID(trapName, Role::Mon, _group);
					trap->setAnchorPoint(Vec2(0.5, 0));
					trap->setPosition(Vec2(targetPoint.x, targetPoint.y - 32));
					trap->idle();
					trap->attack(NAttack);
					trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 4.0f);
					getGameLayer()->addChild(trap, -trap->getPositionY());
				}
			}
		}
		else
		{
			for (int z = 0; z < 3; z++)
			{
				if (z == 0)
				{
					for (int i = 0; i < 3; i++)
					{
						auto trap = Bullet::create();
						trap->_master = this;
						trap->setID(trapName, Role::Mon, _group);
						trap->setPosition(Vec2(getPositionX() + (_isFlipped ? -112 : 112), getPositionY() + (48 - i * 24)));
						trap->idle();
						trap->attack(NAttack);
						trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 2.5f);
						getGameLayer()->addChild(trap, -trap->getPositionY());
					}
				}
				else if (z == 1)
				{
					for (int i = 0; i < 2; i++)
					{
						auto trap = Bullet::create();
						trap->_master = this;
						trap->setID(trapName, Role::Mon, _group);
						trap->setPosition(Vec2(getPositionX() + (_isFlipped ? -80 : 80), getPositionY() + (32 - i * 24)));
						trap->idle();
						trap->attack(NAttack);
						trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 2.5f);
						getGameLayer()->addChild(trap, -trap->getPositionY());
					}
				}
				else
				{
					auto trap = Bullet::create();
					trap->_master = this;
					trap->setID(trapName, Role::Mon, _group);
					trap->setPosition(Vec2(getPositionX() + (_isFlipped ? -48 : 48), getPositionY() + 22));
					trap->idle();
					trap->attack(NAttack);
					trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 2.5f);
					getGameLayer()->addChild(trap, -trap->getPositionY());
				}
			}
		}
	}
	else
	{
		onSetTrap(trapName);
	}
}

void CharacterBase::removeSelf(float dt)
{
	dealloc();
}

void CharacterBase::setMonAttack(int skillNum)
{
	for (auto mo : _monsterArray)
	{
		if (mo->getName() != "Traps")
		{
			// Aturan dari Lua (lua/Hook/Monster.lua -> MonAttack) menggantikan cabang hard-coded di bawah.
			if (const auto *rules = MonAttackRegistry::get(getName()))
			{
				for (const auto &r : *rules)
				{
					if ((r.mon == "*" || r.mon == mo->getName()) &&
						(r.slot == 0 || r.slot == skillNum) &&
						!(r.notBuffed && mo->_skillChangeBuffValue))
					{
						mo->attack(r.type);
					}
				}
				continue;
			}

			if (getName() == HeroEnum::Kiba)
			{
				mo->attack(SKILL1);
			}
			else if (getName() == HeroEnum::Kankuro)
			{
				if (mo->getName() == KugutsuEnum::Karasu)
				{
					if (skillNum == 1)
					{
						 mo->attack(SKILL1);
					}
					else if (skillNum == 2)
					{
						mo->attack(SKILL2);
					}
				}
			}
			else if (getName() == HeroEnum::Chiyo)
			{
				if (mo->getName() == KugutsuEnum::Parents)
				{
					if (skillNum == 1 && !mo->_skillChangeBuffValue)
					{
						mo->attack(SKILL1);
					}
					else if (skillNum == 2)
					{
						mo->attack(SKILL2);
					}
				}
			}
			else if (OwnerRegistry::is(getName(), HeroEnum::Itachi, {SkillEnum::ItachiSusano}) ||
					 getName() == HeroEnum::ImmortalSasuke)
			{
				if (_state == State::NATTACK)
				{
					mo->attack(NAttack);
				}
			}
		}
	}
}

// Nama hero hasil transform (sama dengan percabangan di setTransform), "" kalau tidak ada.
static string transformTargetOf(const string &name)
{
	if (TransformRegistry::has(name))
		return TransformRegistry::resolve(name);
	if (name == HeroEnum::Naruto)
		return HeroEnum::SageNaruto;
	if (name == HeroEnum::SageNaruto)
		return HeroEnum::RikudoNaruto;
	if (name == HeroEnum::Jiraiya)
		return HeroEnum::SageJiraiya;
	if (name == HeroEnum::Sasuke)
		return HeroEnum::ImmortalSasuke;
	if (name == HeroEnum::Lee)
		return HeroEnum::RockLee;
	if (name == HeroEnum::RockLee)
		return HeroEnum::Lee;
	if (name == HeroEnum::Pain)
		return HeroEnum::Nagato;
	return "";
}

void CharacterBase::setTransform()
{
	// Hero assist: aset hero tujuan transform belum tentu termuat, jadi dipinjam dulu (dilepas bersama assist).
	if (_assistAssetHeld)
	{
		const string target = transformTargetOf(getName());
		if (!target.empty() && LoadLayer::loadAssistIMG(target))
			_assistExtraNames.push_back(target);
	}

	CCNotificationCenter::sharedNotificationCenter()->removeObserver(this, "acceptAttack");
	unschedule(schedule_selector(CharacterBase::dehealBuff));

	if (getName() == HeroEnum::Lee ||
		getName() == HeroEnum::RockLee)
	{
		removeBuffEffect("dhBuff");
	}
	else
	{
		if (_skillUPBuffValue)
		{
			unschedule(schedule_selector(CharacterBase::disableBuff));
			disableBuff(0.1f);
		}

		removeBuffEffect("all");
	}

	auto oldNAttackValue = getNAttackValue();
	auto oldMaxHP = getMaxHP();
	auto oldHP = getHP();

	// NOTE: Update HudLayer logic was moved to Hero::setID
	// Transform dari Lua (Transform.set("Guy", "Guy8Gates")) dicek lebih dulu;
	// kalau tidak ada, jatuh ke percabangan bawaan di bawah.
	if (TransformRegistry::has(getName()))
		setID(TransformRegistry::resolve(getName()), _role, _group);
	else if (getName() == HeroEnum::Naruto)
		setID(HeroEnum::SageNaruto, _role, _group);
	else if (getName() == HeroEnum::SageNaruto)
		setID(HeroEnum::RikudoNaruto, _role, _group);
	else if (getName() == HeroEnum::Jiraiya)
		setID(HeroEnum::SageJiraiya, _role, _group);
	else if (getName() == HeroEnum::Sasuke)
		setID(HeroEnum::ImmortalSasuke, _role, _group);
	else if (getName() == HeroEnum::Lee)
		setID(HeroEnum::RockLee, _role, _group);
	else if (getName() == HeroEnum::RockLee)
		setID(HeroEnum::Lee, _role, _group);
	else if (getName() == HeroEnum::Pain)
		setID(HeroEnum::Nagato, _role, _group);

	setNAttackValue(oldNAttackValue);
	setMaxHPValue(oldMaxHP, false);
	setHPValue(oldHP);

	if (_hpBar)
	{
		_hpBar->setPositionY(getHeight());
	}

	if (isGearCD)
	{
		_sAttackCD1 -= 5;
		_sAttackCD2 -= 5;
		_sAttackCD3 -= 5;
	}

	if (isPlayer())
		getGameLayer()->setHPLose(getHpPercent());
}

float CharacterBase::getHpPercent()
{
	float percent = 1.0f * getHP() / getMaxHP();
	return percent;
}

void CharacterBase::attack(ABType type)
{
	if (isPlayer() && type == NAttack)
	{
		if (!getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
			return;
	}

	switch (type)
	{
	case NAttack:
		_attackValue = withTrueDamage(getNAttackValue(), 0);
		_attackType = _nAttackType;
		_attackRangeX = _nAttackRangeX;
		_attackRangeY = _nAttackRangeY;
		nAttack();
		break;
	case SKILL1:
		if (isPlayer())
		{
			if (_isControlled)
				getGameLayer()->getHudLayer()->skill1Button->click();
		}

		_attackValue = withTrueDamage(getSAttackValue1(), 1);
		_attackType = _sAttackType1;
		_attackRangeX = _sAttackRangeX1;
		_attackRangeY = _sAttackRangeY1;
		sAttack(SKILL1);
		break;
	case SKILL2:
		if (isPlayer())
		{
			if (_isControlled)
				getGameLayer()->getHudLayer()->skill2Button->click();
		}

		_attackValue = withTrueDamage(getSAttackValue2(), 2);
		_attackType = _sAttackType2;
		_attackRangeX = _sAttackRangeX2;
		_attackRangeY = _sAttackRangeY2;
		sAttack(SKILL2);
		break;
	case SKILL3:
		if (isPlayer())
		{
			if (_isControlled)
				getGameLayer()->getHudLayer()->skill3Button->click();
		}

		_attackValue = withTrueDamage(getSAttackValue3(), 3);
		_attackType = _sAttackType3;
		_attackRangeX = _sAttackRangeX3;
		_attackRangeY = _sAttackRangeY3;
		sAttack(SKILL3);
		break;
	case OUGIS1:
		if ((isNotPlayer() || _isAI) && !noCDFor(3)) // Cooldown / Cooldown2: ougis tidak memotong CKR
		{
			uint32_t ckr = getCKR();
			if (ckr >= 15000)
			{
				ckr -= 15000;
				setCKR(ckr);
			}
			else
			{
				setCKR(0);
			}
			if (ckr < 15000)
			{
				_isCanOugis1 = false;
			}
		}

		_attackValue = withTrueDamage(getSAttackValue4(), 4);
		_attackType = _sAttackType4;
		_attackRangeX = _sAttackRangeX4;
		_attackRangeY = _sAttackRangeY4;
		oAttack(OUGIS1);
		break;
	case OUGIS2:
		if ((isNotPlayer() || _isAI) && !noCDFor(4))
		{
			uint32_t ckr2 = getCKR2();
			if (ckr2 >= 25000)
			{
				ckr2 -= 25000;
				setCKR2(ckr2);
			}
			else
			{
				setCKR2(0);
			}
			if (ckr2 < 25000)
			{
				_isCanOugis2 = false;
			}
		}

		_attackValue = withTrueDamage(getSAttackValue5(), 5);
		_attackType = _sAttackType5;
		_attackRangeX = _sAttackRangeX5;
		_attackRangeY = _sAttackRangeY5;
		oAttack(OUGIS2);
		break;
	default:
		return;
	}
}

void CharacterBase::nAttack()
{
	if (_state == State::IDLE || _state == State::WALK)
	{
		if (!_isAllAttackLocked || _isOnlySkillLocked)
		{
			if (isPlayer())
			{
				getGameLayer()->setSkillFinish(false);
			}
			if (isNotBullet())
			{
				stopAllActions();
			}
			_state = State::NATTACK;
			runAction(_nAttackAction);
		}
	}
}

void CharacterBase::sAttack(ABType type)
{
	if (_state == State::IDLE || _state == State::WALK || _state == State::NATTACK)
	{
		if (!_isVisable)
		{
			if (getName() == HeroEnum::Konan ||
				getName() == HeroEnum::Deidara)
			{
				unschedule(schedule_selector(CharacterBase::disableBuff));
			}

			setOpacity(255);
			setVisible(true);
			_isVisable = true;

			if (_hpBar)
				_hpBar->setVisible(true);
			if (_shadow)
				_shadow->setVisible(true);
		}

		stopAllActions();

		switch (type)
		{
		case SKILL1:
			if (_isCanSkill1)
			{
				_state = State::SATTACK;
				if (isPlayer())
				{
					getGameLayer()->setSkillFinish(false);
					showAISkillCooldown(getGameLayer()->getHudLayer()->skill1Button);
				}
				runAction(_skill1Action);
			}
			_isCanSkill1 = false;

			scheduleOnce(schedule_selector(CharacterBase::enableSkill1), skillCDValue(_sAttackCD1, 1));
			break;
		case SKILL2:
			if (_isCanSkill2)
			{
				_state = State::SATTACK;
				if (isPlayer())
				{
					getGameLayer()->setSkillFinish(false);
					showAISkillCooldown(getGameLayer()->getHudLayer()->skill2Button);
				}
				runAction(_skill2Action);
			}

			_isCanSkill2 = false;

			scheduleOnce(schedule_selector(CharacterBase::enableSkill2), skillCDValue(_sAttackCD2, 2));

			break;
		case SKILL3:
			if (_isCanSkill3)
			{
				_state = State::SATTACK;
				if (isPlayer())
				{
					getGameLayer()->setSkillFinish(false);
					showAISkillCooldown(getGameLayer()->getHudLayer()->skill3Button);
				}
				runAction(_skill3Action);
			}
			_isCanSkill3 = false;

			scheduleOnce(schedule_selector(CharacterBase::enableSkill3), skillCDValue(_sAttackCD3, 3));
			break;
		default:
			break;
		}
	}
}

// Player yang digerakkan AI memanggil attack() langsung (tombol HUD tidak diklik), jadi overlay + angka
// cooldown di tombol tidak jalan dan tidak kelihatan skill apa yang dipakai. Di sini overlay dijalankan
// manual. Dilewati untuk kontrol manual (tombol sudah memulainya sendiri), possession (_isControlled, tombol
// di-click di attack()) dan tombol "double" (Minato/Kakashi/Kankuro tahap 1; cooldown-nya diatur skripnya).
void CharacterBase::showAISkillCooldown(ActionButton *button)
{
	if (!_isAI || _isControlled || !button || button->getDoubleSkill())
		return;
	button->beganAnimation();
}

void CharacterBase::oAttack(ABType type)
{
	if (_state == State::IDLE || _state == State::WALK || _state == State::NATTACK)
	{
		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}
		if (!_isVisable)
		{
			if (getName() == HeroEnum::Konan ||
				getName() == HeroEnum::Deidara)
			{
				unschedule(schedule_selector(CharacterBase::disableBuff));
			}

			setOpacity(255);
			setVisible(true);
			_isVisable = true;

			if (_hpBar)
				_hpBar->setVisible(true);
			if (_shadow)
				_shadow->setVisible(true);
		}

		stopAllActions();
		switch (type)
		{
		case OUGIS1:
			_state = State::OATTACK;
			runAction(_skill4Action);
			break;
		case OUGIS2:
			_state = State::O2ATTACK;
			runAction(_skill5Action);
			break;
		default:
			break;
		}
	}
}

bool CharacterBase::checkHasMovement()
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID || CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
	// DRIVEND BY JOYSTICK
	return false;
#else
	return getGameLayer()->checkHasAnyMovement();
#endif
}

void CharacterBase::idle()
{
	if (_state != State::IDLE && _state != State::DEAD)
	{
		_state = State::IDLE;
		resetZoom(); // zoom dari setZoomIn/Out dilepas saat aksi selesai/terputus
		stopAllActions();
		_backY = 0;
		_hurtFromLeft = false;
		_hurtFromRight = false;
		_isHitOne = false;
		_isCatchOne = false;
		_isSticking = false;
		_knockLength = 0;
		_originY = 0;
		_sticker = nullptr;
		_knockDirection = false;

		unschedule(schedule_selector(CharacterBase::stopMove));

		bool _isPlayer = isPlayer();

		if (_isPlayer)
		{
			if (!_isAllAttackLocked && !_isOnlySkillLocked)
			{
				getGameLayer()->setSkillFinish(true);
			}
		}

		if (!getGameLayer()->_isAttackButtonRelease &&
			_isPlayer &&
			!_attackType.empty() &&
			!_isAllAttackLocked)
		{
			getGameLayer()->setSkillFinish(true);
			attack(NAttack);
		}
		else
		{
			if (_isPlayer && checkHasMovement())
				return;

			runAction(_idleAction);
		}
	}
}

void CharacterBase::walk(Vec2 direction)
{
	if (_state == State::IDLE || _state == State::WALK || (_state == State::NATTACK && isNotPlayer()))
	{
		isHurtingTower = false;

		if (_state == State::NATTACK &&
			_isOnlySkillLocked &&
			(getName() == HeroEnum::Hashirama ||
			 UnitFlagRegistry::has(getName(), UnitFlagRegistry::LockWalk)))
		{
			if (isNotPlayer())
			{
				return;
			}
		}
		else if (_state == State::IDLE || _state == State::NATTACK)
		{
			stopAllActions();
			runAction(_walkAction);
		}

		_state = State::WALK;

		// NOTE: FIXED when direction.x is zero but still set to flipped
		if (direction.x != 0)
		{
			_isFlipped = direction.x > 0 ? false : true;
			setFlipX(_isFlipped);
			if (_healBuffEffect)
			{
				_healBuffEffect->setFlipX(_isFlipped);
			}
		}

		if (OwnerRegistry::is(getName(), HeroEnum::Itachi, {SkillEnum::ItachiSusano}) ||
			getName() == HeroEnum::ImmortalSasuke ||
			getName() == HeroEnum::Chiyo)
		{
			for (auto mo : _monsterArray)
			{
				if (SkillRegistry::is(mo->getName(), "ItachiSusano") ||
					mo->getName() == "SasukeSusano")
				{
					mo->setFlipX(_isFlipped);
				}
				else if (mo->getName() == KugutsuEnum::Parents)
				{
					if (mo->_state == State::IDLE)
					{
						mo->setFlipX(_isFlipped);
						mo->_isFlipped = _isFlipped;
					}
				}
			}
		}

		_velocity = Vec2(direction.x * _walkSpeed * kSpeedBase, direction.y * _walkSpeed * kSpeedBase);
	}
}

bool CharacterBase::hurt()
{
	if (_state != State::SATTACK &&
		_state != State::JUMP &&
		_state != State::OATTACK &&
		_state != State::O2ATTACK &&
		_state != State::FLOAT &&
		_state != State::DEAD &&
		_state != State::KNOCKDOWN &&
		_state != State::AIRHURT &&
		!_isSticking &&
		!_isCatchOne &&
		!_isArmored)
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				hero->getName() == HeroEnum::Chiyo &&
				hero->_state != State::DEAD &&
				hero->_buffStartTime)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					return false;
				}
			}
		}
		if (getName() == HeroEnum::Chiyo)
		{
			for (auto mo : _monsterArray)
			{
				if (mo->getName() == KugutsuEnum::Parents && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK && mo->_state != State::DEAD)
				{
					Vec2 sp = mo->getPosition() - getPosition();
					if (sp.x <= 48)
					{
						return false;
					}
				}
			}
		}

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}

		_state = State::HURT;
		stopAllActions();
		if (_hurtAction)
		{
			auto call = CallFunc::create(std::bind(&CharacterBase::idle, this));
			auto seq = newSequence(_hurtAction, call);
			runAction(seq);
		}
		return true;
	}
	return false;
}

bool CharacterBase::hardHurt(int delayTime, bool isHurtAction, bool isCatch, bool isStick, bool isStun)
{
	if ((_state != State::JUMP || isStick) &&
		_state != State::O2ATTACK &&
		(_state != State::FLOAT || isStick) &&
		_state != State::DEAD &&
		(_state != State::KNOCKDOWN || isStick) &&
		_state != State::AIRHURT &&
		!_isSticking &&
		!_isCatchOne &&
		!_isArmored)
	{
		if (_state == State::FLOAT ||
			_state == State::AIRHURT ||
			_state == State::JUMP)
		{
			setPositionY(_originY);
			_originY = 0;
			getGameLayer()->reorderChild(this, -getPositionY());
		}

		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				hero->getName() == HeroEnum::Chiyo &&
				hero->_state != State::DEAD &&
				hero->_buffStartTime)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					return false;
				}
			}
		}

		if (getName() == HeroEnum::Chiyo)
		{
			for (auto mo : _monsterArray)
			{
				if (mo->getName() == KugutsuEnum::Parents && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK && mo->_state != State::DEAD)
				{
					Vec2 sp = mo->getPosition() - getPosition();
					if (sp.x <= 48)
					{
						if (mo->_isCanSkill3)
						{
							mo->attack(SKILL3);
						}
						return false;
					}
				}
			}
		}

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}
		if (isStick)
		{
			_sticker = _slayer;
		}

		if (isCatch)
		{
			setVisible(false);
			_isVisable = false;

			if (_shadow)
			{
				_shadow->setVisible(false);
			}
		}

		_state = State::HURT;
		stopAllActions();

		Vector<FiniteTimeAction *> list;
		if (isHurtAction)
		{
			list.pushBack(_hurtAction);
		}
		else
		{
			_isSticking = true;
			string path = getName();
			if (isStick && isStun) // TODO: Use HardHurtState::CatchAir instead
				path += "_AirHurt_02";
			else
				path += "_Hurt_02";

			auto frame = getSpriteFrame(path);
			if (frame == nullptr)
			{ // Try use xxx_AirHurt_01 instead of xxx_AirHurt_02
				path = getName() + "_AirHurt_01";
				frame = getSpriteFrame(path);

				if (frame == nullptr)
					CCMessageBox(path.c_str(), "Not found hard hurt frame");
			}

			Vector<SpriteFrame *> spriteFrames;
			spriteFrames.pushBack(frame);
			auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
			auto tempAction = Animate::create(tempAnimation);
			list.pushBack(tempAction);
		}

		if (isStun)
		{
			auto call = CallFunc::create(std::bind(&CharacterBase::setSkillEffect, this, "stun"));
			list.pushBack(call);
		}

		auto delay = DelayTime::create(delayTime / 1000.0f);
		list.pushBack(delay);

		auto call = CallFunc::create(std::bind(&CharacterBase::idle, this));
		list.pushBack(call);

		auto seq = Sequence::create(list);
		runAction(seq);

		return true;
	}

	return false;
}

void CharacterBase::airHurt()
{
	if (_state == State::FLOAT || _state == State::AIRHURT)
	{
		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}

		if (_state == State::AIRHURT)
		{
			getActionManager()->removeAction(_airHurtAction);
			unschedule(schedule_selector(CharacterBase::resumePauseStuff));
		}
		_state = State::AIRHURT;
		runAction(_airHurtAction);
		getActionManager()->pauseTarget(this);
		scheduleOnce(schedule_selector(CharacterBase::resumePauseStuff), 0.2f);
	}
}

void CharacterBase::resumePauseStuff(float dt)
{
	getActionManager()->resumeTarget(this);
}

void CharacterBase::absorb(Vec2 position, bool isImmediate)
{
	if (_state == State::IDLE ||
		_state == State::WALK ||
		_state == State::NATTACK)
	{
		if (_isArmored || _isSticking)
			return;

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}
		_state = State::HURT;

		Vector<FiniteTimeAction *> list;
		if (isImmediate)
		{
			stopAllActions();
			auto mv = MoveTo::create(0.2f, position);
			list.pushBack(_hurtAction);
			runAction(mv);
		}
		else
		{
			Vec2 direction = getPosition() - position;
			position.x = direction.x > 0 ? getPositionX() - 16 : getPositionX() + 16;
			position.y = direction.y > 0 ? getPositionY() - 8 : getPositionY() + 8;
			auto mv = MoveTo::create(0.2f, position);
			list.pushBack(mv);
		}

		auto call = CallFunc::create(std::bind(&CharacterBase::idle, this));
		list.pushBack(call);
		auto seq = Sequence::create(list);
		runAction(seq);
	}
}

void CharacterBase::floatUP(float floatHeight, bool isCancelSkill)
{
	if (_state == State::SATTACK && !isCancelSkill)
	{
		return;
	}

	if (_state != State::JUMP &&
		_state != State::FLOAT &&
		_state != State::O2ATTACK &&
		_state != State::OATTACK &&
		_state != State::AIRHURT &&
		_state != State::DEAD &&
		!_isSticking &&
		!_isCatchOne &&
		!_isArmored)
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				hero->getName() == HeroEnum::Chiyo &&
				hero->_state != State::DEAD &&
				hero->_buffStartTime)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					return;
				}
			}
		}

		if (getName() == HeroEnum::Chiyo)
		{
			for (auto mo : _monsterArray)
			{
				if (mo->getName() == KugutsuEnum::Parents && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK && mo->_state != State::DEAD)
				{
					Vec2 sp = mo->getPosition() - getPosition();
					if (sp.x <= 48)
					{
						if (mo->_isCanSkill3)
						{
							mo->attack(SKILL3);
						}
						return;
					}
				}
			}
		}

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}
		_state = State::FLOAT;
		stopAllActions();

		float posX = getPositionX();
		float posY = getPositionY();
		_originY = posY;
		ActionInterval *_floatAwayAction;

		if (floatHeight == 64)
			_floatAwayAction = JumpTo::create(0.8f, Vec2(posX + (_isFlipped ? 64 : -64), posY), 64, 1);
		else if (floatHeight == 128)
			_floatAwayAction = JumpTo::create(1.0f, Vec2(posX + (_isFlipped ? 128 : -128), posY), 64, 1);
		else
			_floatAwayAction = JumpTo::create(0.3f, Vec2(posX + (_isFlipped ? 8 : -8), posY), 16, 1);

		auto call = CallFunc::create(std::bind(&CharacterBase::knockDown, this));
		_floatUPAction = newSequence(_floatAwayAction, call);

		runAction(_floatUPAction);
		runAction(_floatAction);
	}
}

void CharacterBase::knockDown()
{
	if (_state != State::KNOCKDOWN && _state != State::DEAD)
	{
		_state = State::KNOCKDOWN;
		stopAllActions();

		runAction(_knockDownAction);
	}
}

// Watchdog possession (dijadwalkan tiap 0.2s dari cabang Shintenshin di acceptAttack).
// Pakai SEL_SCHEDULE biasa karena cocos2dx versi ini tidak punya schedule(lambda, interval, key).
// Kalau pemakai skill mati/hilang tapi pelepasan normal terlewat, lepas korban.
void CharacterBase::possessWatchTick(float)
{
	if (!_isPossessed || !_isControlled)
	{
		unschedule(schedule_selector(CharacterBase::possessWatchTick));
		return;
	}
	if (_controller == nullptr || _controller->_state == State::DEAD)
		endPossession();
}

// Sisi korban: akhiri possession. Urutan sama dengan jalur kematian korban di dead().
void CharacterBase::endPossession()
{
	unschedule(schedule_selector(CharacterBase::possessWatchTick));
	if (!_isControlled || !_isPossessed)
		return;

	auto controller = _controller;
	_isControlled = false;
	_isPossessed = false;

	if (controller && controller->isPlayer())
	{
		_isAI = true;
		doAI();
		getGameLayer()->currentPlayer = controller;
		getGameLayer()->controlChar = nullptr;
		getGameLayer()->getHudLayer()->updateSkillButtons();
	}

	changeGroup();

	if (isPlayer())
	{
		_isAI = false;
		unschedule(schedule_selector(CharacterBase::setAI));
		getGameLayer()->getHudLayer()->_isAllButtonLocked = false;
	}

	if (controller && controller->_state != State::DEAD)
	{
		controller->unschedule(schedule_selector(CharacterBase::resumeAction));
		controller->idle();
		controller->_isArmored = false;
	}

	_controller = nullptr;
}

// Lepas semua korban possession milik karakter ini. Dipanggil dari dead() sehingga tidak bergantung pada
// override setActionResume milik subclass (Ino / LuaHero / alias skill). Idempotent.
void CharacterBase::releasePossessedVictims()
{
	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (hero == this || !hero->_isControlled || !hero->_isPossessed)
			continue;

		auto c = hero->getController();
		// cocok bila pemakai skill = karakter ini (atau master-nya), atau pemakainya sudah mati/hilang
		if (c == this || (_master && c == _master) || c == nullptr || c->_state == State::DEAD)
			hero->endPossession();
	}
	unschedule(schedule_selector(CharacterBase::resumeAction));
	_isArmored = false;
}

void CharacterBase::dead()
{
	getGameModeHandler()->onCharacterDead(this);
	CCNotificationCenter::sharedNotificationCenter()->removeObserver(this, "acceptAttack");

	// FIX: karakter pemakai Shintenshin mati -> semua korbannya harus langsung dilepas (balik tim + kontrol).
	releasePossessedVictims();

	_isHitOne = false;
	_isCatchOne = false;
	_isSticking = false;
	_isInvincible = isGodLocked();
	_startPoint = Vec2(0, 0);
	_markPoint = Vec2(0, 0);

	_sticker = nullptr;

	setWalkSpeed(224);
	_originSpeed = 224;

	unscheduleUpdate();

	if (_isControlled)
	{
		_isControlled = false;
		const bool wasPossessed = _isPossessed;
		_isPossessed = false;

		// FIX: Shintenshin-only mind-control cleanup (group swap + Ino body restore) harus
		// cuma jalan kalau _controller memang Ino (possession asli). Sebelumnya block ini
		// (termasuk changeGroup()) jalan untuk SIAPA SAJA yang meninggalkan _isControlled==true,
		// termasuk korban stun Mimosa (kb_ult_hit/kb_feather_hit di CharacterBase::setDamage()
		// pakai _isControlled/_controller yang SAMA cuma buat freeze/lock, bukan possession) --
		// akibatnya musuh yang mati/eliminated saat masih under Mimosa-stun ikut di-changeGroup()
		// jadi rekan Mimosa secara permanen (bug laporan #1). Selain itu, `_controller->_state`
		// di bawah dereference _controller TANPA null-check -- kalau _controller itu Mimosa yang
		// objectnya sudah di-dealloc duluan (mis. saat match berakhir/cleanup), ini use-after-free
		// -> force close saat kembali ke menu (bug laporan #5). Guard by Ino menghilangkan kedua
		// bug ini sekaligus tanpa mengubah perilaku Shintenshin asli.
		if (_controller && wasPossessed)
		{
			if (_controller->isPlayer())
			{
				_isAI = true;
				doAI();

				getGameLayer()->currentPlayer = _controller;
				getGameLayer()->getHudLayer()->updateSkillButtons();
				getGameLayer()->controlChar = nullptr;
			}

			changeGroup();

			if (isPlayer())
			{
				_isAI = false;
				getGameLayer()->getHudLayer()->_isAllButtonLocked = false;
			}

			if (_controller->_state != State::DEAD)
			{
				_controller->unschedule(schedule_selector(CharacterBase::resumeAction));
				_controller->idle();
				_controller->_isArmored = false;
			}
		}

		_controller = nullptr;
	}

	if (getName() == HeroEnum::Minato || getName() == HeroEnum::Nagato)
	{
		setActionResume2();
	}
	else
	{
		setActionResume();
		setActionResume2(); // no-op kecuali hero Lua punya hook setActionResume2 (mis. AdultSarada)
	}

	removeLostBlood(0.1f);
	unschedule(schedule_selector(CharacterBase::stopMove));
	unschedule(schedule_selector(CharacterBase::setAI));
	unschedule(schedule_selector(CharacterBase::disableHpBar));

	if (isPlayer())
	{
		getGameLayer()->setSkillFinish(false);
		getGameLayer()->getHudLayer()->hpLabel->setString("0");
		if (auto hb = getGameLayer()->getHudLayer()->status_hpbar)
			hb->setOpacity(0);
	}

	// kill all buffEffect
	if (isPlayerOrCom())
	{
		unschedule(schedule_selector(CharacterBase::healBuff));
		_buffStartTime = 0;
		unschedule(schedule_selector(CharacterBase::dehealBuff));

		if (getName() != HeroEnum::RockLee &&
			getName() != HeroEnum::Lee)
		{
			removeBuffEffect("all");
		}
		else
		{
			removeBuffEffect("dhBuff");
		}

		if (_isSuicide)
		{
			_isSuicide = false;
			rebornLabelTime = 3;
		}
		else
		{
			rebornLabelTime = 0;
			_deadNum++;

			if (isPlayer())
			{
				auto deadStr = getGameLayer()->getHudLayer()->deadLabel->getString();
				int deads = to_int(deadStr) + 1;
				getGameLayer()->getHudLayer()->deadLabel->setString(to_cstr(deads));
			}
		}

		if (!_isVisable)
		{
			setOpacity(255);
			setVisible(true);
			_isVisable = true;

			if (_hpBar)
				_hpBar->setVisible(true);
			if (_shadow)
				_shadow->setVisible(true);
		}
	}

	if (_hpBar)
	{
		_hpBar->removeFromParent();
		_hpBar = nullptr;
	}

	// Clear out before the death sequence removes this node's children out from under us --
	// otherwise the still-scheduled CharacterBase::mimosaFeatherReleaseStun() would later call
	// ->removeFromParent() on an already-gone child (same dangling-pointer class of bug as the
	// _controller fix above, just for the feather's persistent visual instead of the projectile).
	if (_kbFeatherStunEffect)
	{
		_kbFeatherStunEffect->removeFromParent();
		_kbFeatherStunEffect = nullptr;
	}

	if (hearts < 1)
	{
		hearts += 1;
	}

	if (_state == State::FLOAT || _state == State::AIRHURT)
	{
		_state = State::DEAD;
		unschedule(schedule_selector(CharacterBase::removeClone));
		schedule(schedule_selector(CharacterBase::checkActionFinish), 0.0f);
		return;
	}
	else if (_state == State::JUMP)
	{
		setPositionY(_originY);
		_originY = 0;
		getGameLayer()->reorderChild(this, -getPositionY());
	}

	stopAllActions();
	_state = State::DEAD;

	if (isPlayerOrCom())
	{
		CCNotificationCenter::sharedNotificationCenter()->postNotification("updateMap", this);
	}

	if (isNotClone() && isNotSummon())
	{
		auto call = CallFunc::create(std::bind(&CharacterBase::dealloc, this));

		if (isFlog())
		{
			auto fadeOut = FadeOut::create(0.5f);
			auto seq = newSequence(_deadAction, fadeOut, call);
			runAction(seq);
		}
		else
		{
			auto seq = newSequence(_deadAction, call);
			runAction(seq);
		}
	}
	else
	{
		unschedule(schedule_selector(CharacterBase::removeClone));
		setSkillEffect("smk");
		dealloc();
	}
}

void CharacterBase::checkActionFinish(float dt)
{
	if (getActionManager()->numberOfRunningActionsInTarget(this) == 0)
	{
		unschedule(schedule_selector(CharacterBase::checkActionFinish));
		stopAllActions();

		Vector<FiniteTimeAction *> list;
		auto fadeOut = FadeOut::create(0.5f);
		auto call = CallFunc::create(std::bind(&CharacterBase::dealloc, this));
		if (_deadAction)
		{
			list.pushBack(_deadAction);
		}
		if (isFlog())
		{
			list.pushBack(fadeOut);
		}
		list.pushBack(call);
		auto seq = Sequence::create(list);
		runAction(seq);
	}
}

void CharacterBase::dealloc()
{
}

void CharacterBase::reborn(float dt)
{
	getGameModeHandler()->onCharacterReborn(this);
}

void CharacterBase::setAI(float dt)
{
}

void CharacterBase::doAI()
{
	_isAI = true;
	schedule(schedule_selector(CharacterBase::setAI), 0.1f);
}

// AI Mode (Mode Menu): AI Enemy1-5 / Team1-4 bisa dimatikan satu per satu. Default semuanya hidup.
// Slot dihitung sekali (urutan hero Com di _CharacterArray relatif ke grup pemain) lalu disimpan,
// jadi tetap sama walaupun grup berubah sementara (mis. Shintenshin).
bool CharacterBase::isAIPaused()
{
	if (!isCom())
		return false;

	if (_aiSlot == 0)
	{
		_aiSlot = -1;
		auto gameLayer = getGameLayer();
		auto player = gameLayer ? gameLayer->currentPlayer : nullptr;
		if (!player)
		{
			_aiSlot = 0; // belum bisa ditentukan, coba lagi nanti
			return false;
		}
		int enemyNo = 0, teamNo = 0;
		for (auto hero : gameLayer->_CharacterArray)
		{
			if (!hero->isCom())
				continue;
			const bool same = hero->getGroup() == player->getGroup();
			const int no = same ? ++teamNo : ++enemyNo;
			if (hero == this)
			{
				if (same && no <= HudLayer::kAITeamCount)
					_aiSlot = 10 + no;
				else if (!same && no <= HudLayer::kAIEnemyCount)
					_aiSlot = no;
				break;
			}
		}
	}

	if (_aiSlot >= 11)
		return HudLayer::s_aiOffTeam[_aiSlot - 11];
	if (_aiSlot >= 1)
		return HudLayer::s_aiOffEnemy[_aiSlot - 1];
	return false;
}

bool CharacterBase::findEnemy(Role role, int searchRange, bool masterRange)
{
	if (role == Role::Hero)
	{
		return findEnemyBy(getGameLayer()->_CharacterArray, searchRange, masterRange);
	}
	else if (role == Role::Flog)
	{
		if (isAkatsukiGroup())
			return findEnemyBy(getGameLayer()->_KonohaFlogArray, searchRange, masterRange);
		else
			return findEnemyBy(getGameLayer()->_AkatsukiFlogArray, searchRange, masterRange);
	}
	else if (role == Role::Tower)
	{
		return findEnemyBy(getGameLayer()->_TowerArray, searchRange, masterRange);
	}

	return false;
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
// template find ememy
CharacterBase::findEnemyBy(const vector<T *> &list, int searchRange, bool masterRange)
{
	float distance;
	float curDistance = 0;
	Vec2 sp;
	bool findSome = false;

	for (auto target : list)
	{
		if (target->_state == State::DEAD ||
			target->_isVisable == false ||
			target->_isInvincible ||
			target->isKugutsu())
		{
			continue;
		}

		if ((_state == State::OATTACK || _state == State::O2ATTACK) ||
			(_master && (_master->_state == State::OATTACK || _state == State::O2ATTACK)))
		{
			if (target->isClone() ||
				target->isSummon() ||
				target->isMon())
			{
				continue;
			}
		}

		if (_group != target->_group)
		{
			if (masterRange && _master)
			{
				sp = target->getPosition() - _master->getPosition();
				distance = sp.getLength();
			}
			else
			{
				sp = target->getPosition() - getPosition();
				distance = sp.getLength();
			}

			if (abs(sp.x) < (searchRange ? searchRange : kAttackRange))
			{
				if (target->_isTaunt)
				{
					_mainTarget = target;
					return true;
				}
				if (curDistance && abs(curDistance) > abs(distance))
				{
					_mainTarget = target;
					curDistance = distance;
				}
				else if (!curDistance)
				{
					findSome = true;
					curDistance = distance;
					_mainTarget = target;
				}
			}
		}
	}

	return findSome;
}

// NOTE: Use half the window width as the search range
bool CharacterBase::findEnemy2(Role role)
{
	if (role == Role::Hero)
	{
		return findEnemy2By(getGameLayer()->_CharacterArray);
	}
	else if (role == Role::Flog)
	{
		if (isAkatsukiGroup())
			return findEnemy2By(getGameLayer()->_KonohaFlogArray);
		else
			return findEnemy2By(getGameLayer()->_AkatsukiFlogArray);
	}
	else if (role == Role::Tower)
	{
		return findEnemy2By(getGameLayer()->_TowerArray);
	}

	return false;
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
// template find ememy 2
CharacterBase::findEnemy2By(const vector<T *> &list)
{
	float distance;
	float curDistance = 0;
	Vec2 sp;
	bool findSome = false;

	enemyCombatPoint = 0;
	friendCombatPoint = 0;

	for (auto target : list)
	{
		if (target->_state == State::DEAD ||
			target->_isVisable == false ||
			target->isKugutsu())
		{
			continue;
		}

		sp = target->getPosition() - getPosition();
		distance = sp.getLength();
		if (abs(sp.x) < kAttackRange)
		{
			if (target->isNotClone() && target->isNotSummon())
			{
				int baseSkillCombatPoint = 0;

				if (target->_isCanSkill1)
					baseSkillCombatPoint += _sAttackCombatPoint1;
				if (target->_isCanSkill2)
					baseSkillCombatPoint += _sAttackCombatPoint2;
				if (target->_isCanSkill2)
					baseSkillCombatPoint += _sAttackCombatPoint3;

				if (_group == target->_group)
				{
					if (abs(sp.x) < getGameLayer()->currentMap->getTileSize().width * 3)
					{
						if (target->isNotGuardian())
						{
							friendCombatPoint += baseSkillCombatPoint + target->getHP() +
												 (target->getCKR() / 15000) * target->_sAttackCombatPoint4 +
												 (target->getCKR2() / 25000) * target->_sAttackCombatPoint5;
						}
					}
				}
				else
				{
					if (target->isNotGuardian())
					{
						enemyCombatPoint += baseSkillCombatPoint + target->getHP() +
											(target->getCKR() / 15000) * target->_sAttackCombatPoint4 +
											(target->getCKR2() / 25000) * target->_sAttackCombatPoint5;
					}

					if (!target->_isInvincible && (target->getPositionX() >= getGameLayer()->currentMap->getTileSize().width * 3 && target->getPositionX() <= (getGameLayer()->currentMap->getMapSize().width - 3) * getGameLayer()->currentMap->getTileSize().width))
					{
						if (curDistance && curDistance > distance)
						{
							_mainTarget = target;
							curDistance = distance;
						}
						else if (!curDistance)
						{
							findSome = true;
							curDistance = distance;
							_mainTarget = target;
						}
					}
				}
			}
		}
	}

	return findSome;
}

bool CharacterBase::findTargetEnemy(Role role, bool isTowerDected)
{
	if (role == Role::Hero)
	{
		return findTargetEnemyBy(getGameLayer()->_CharacterArray, isTowerDected);
	}
	else if (role == Role::Flog)
	{
		if (isAkatsukiGroup())
			return findTargetEnemyBy(getGameLayer()->_KonohaFlogArray, isTowerDected);
		else
			return findTargetEnemyBy(getGameLayer()->_AkatsukiFlogArray, isTowerDected);
	}

	return false;
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
CharacterBase::findTargetEnemyBy(const vector<T *> &list, bool isTowerDected)
{
	float curDistance = 0;
	Vec2 sp;
	bool findSome = false;

	for (auto target : list)
	{
		if (getGroup() != target->getGroup() &&
			target->isNotKugutsu() &&
			target->_state != State::DEAD &&
			target->_isVisable && !target->_isInvincible)
		{
			// float gardZone
			bool found = getGameLayer()->playerGroup == Group::Konoha
							 ? target->getPositionX() >= 81 * 32
							 : target->getPositionX() <= 14 * 32;
			if (found)
			{
				findSome = true;
				if (target->isHurtingTower)
				{
					if (target->getName() == HeroEnum::Choji ||
						target->getName() == HeroEnum::Sakura)
					{
						_mainTarget = target;
						return true;
					}
					_mainTarget = target;
				}

				if (!isTowerDected)
				{
					_mainTarget = target;
				}
			}
		}
	}

	if (!isTowerDected)
		return findSome;
	else
		return false;
}

bool CharacterBase::checkBase()
{
	for (auto target : getGameLayer()->_CharacterArray)
	{
		if (target->_state == State::DEAD)
			continue;

		if (_group != target->_group)
		{
			if (isKonohaGroup())
			{
				if (target->getPositionX() <= 11 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
			else
			{
				if (target->getPositionX() >= 85 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
		}
	}

	auto &flogArray = isAkatsukiGroup()
						  ? getGameLayer()->_KonohaFlogArray
						  : getGameLayer()->_AkatsukiFlogArray;
	for (auto target : flogArray)
	{
		if (target->_state == State::DEAD)
			continue;

		if (_group != target->_group)
		{
			if (isKonohaGroup())
			{
				if (target->getPositionX() <= 11 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
			else
			{
				if (target->getPositionX() >= 85 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
		}
	}

	return false;
}

// [For AI] 血量充足后，使AI前进
void CharacterBase::stepOn()
{
	Vec2 moveDirection;

	if (isKonohaGroup())
		moveDirection = Vec2(1, 0).getNormalized();
	else
		moveDirection = Vec2(-1, 0).getNormalized();

	walk(moveDirection);
}

// [For AI] 使AI撤退，只有横向移动方向
bool CharacterBase::stepBack()
{
	if (_isControlled)
		return false;
	Vec2 moveDirection;

	if (isKonohaGroup())
		moveDirection = Vec2(-1, 0).getNormalized();
	else
		moveDirection = Vec2(1, 0).getNormalized();

	if (getPositionX() >= getGameLayer()->currentMap->getTileSize().width * 2 &&
		getPositionX() <= (getGameLayer()->currentMap->getMapSize().width - 2) * getGameLayer()->currentMap->getTileSize().width)
	{
		walk(moveDirection);
		return true;
	}
	else
	{
		return false;
	}
}

// [For AI] 使AI撤退
bool CharacterBase::stepBack2()
{
	if (_isControlled)
		return false;

	Vec2 moveDirection;
	setRand();
	int randomDirection = random(10);

	if (!_backY)
	{
		if (randomDirection > 5)
		{
			if (getPositionY() + 96 < getGameLayer()->currentMap->getTileSize().height * 5.5)
			{
				_diretionY = 1;
				_backY = getPositionY() + 96;
			}
			else
			{
				_diretionY = -1;
				_backY = getPositionY() - 96;
			}
		}
		else
		{
			if (getPositionY() - 96 > 16)
			{
				_diretionY = -1;
				_backY = getPositionY() - 96;
			}
			else
			{
				_diretionY = 1;
				_backY = getPositionY() + 96;
			}
		}
	}
	else
	{
		if (randomDirection > 5)
		{
			if (_diretionY == 1 && (getPositionY() >= _backY || getPositionY() > getGameLayer()->currentMap->getTileSize().height * 5))
			{
				_diretionY = -1;
				_backY = getPositionY() - 96;
			}
			else if (_diretionY == -1 && (getPositionY() <= _backY || getPositionY() < 16))
			{
				_diretionY = 1;
				_backY = getPositionY() + 96;
			}
		}
		else
		{
			if (_diretionY == 1 && getPositionY() <= getGameLayer()->currentMap->getTileSize().height * 5)
			{
				_diretionY = 1;
				_backY = getGameLayer()->currentMap->getTileSize().height * 5;
			}
			else if (getPositionY() > 16)
			{
				_diretionY = -1;
				_backY = 16;
			}
		}
	}

	if (isKonohaGroup() && getPositionX() >= getGameLayer()->currentMap->getTileSize().width * 2)
	{
		moveDirection = Vec2(-1, _diretionY);
		walk(moveDirection);
		return true;
	}
	else if (isAkatsukiGroup() && getPositionX() <= (getGameLayer()->currentMap->getMapSize().width - 2) * getGameLayer()->currentMap->getTileSize().width)
	{
		moveDirection = Vec2(1, _diretionY);
		walk(moveDirection);
		return true;
	}
	else
	{
		return false;
	}
}

// [For AI] 检查角色是否需要使用【拉面】回血，若血量低于界限，则返回true
bool CharacterBase::checkRetri()
{
	if (_isCanItem1 && getCoin() >= 50)
	{
		if (getGameLayer()->_isHardCoreGame)
		{
			if (battleCondiction >= 0)
			{
				if (!_isHealing)
				{
					if (getMaxHP() - getHP() >= 3000 + gearRecoverValue && getGearArray().size() > 1)
						setItem(Item1);
					else if (getHP() < 5000 && getGearArray().size() > 0)
						setItem(Item1);
					else if (getHP() < 1500)
						setItem(Item1);
				}
			}
			else
			{
				if (getMaxHP() - getHP() >= 3000 + gearRecoverValue && !_isHealing && getGearArray().size() > 0)
					setItem(Item1);
				else if (getHP() < 3000)
					setItem(Item1);
			}
		}
		else
		{
			if (getHP() < 1500 && isKonohaGroup())
				setItem(Item1);
			if (getHP() < 500 && isAkatsukiGroup())
				setItem(Item1);
		}
	}

	if (battleCondiction >= 0)
	{
		if (isKonohaGroup())
		{
			if (getPositionX() >= getGameLayer()->currentMap->getTileSize().width * 60)
				return false;
		}
		else
		{
			if (getPositionX() <= getGameLayer()->currentMap->getTileSize().width * 36)
				return false;
		}
	}

	if (getHP() < 1500 && !_isControlled)
		return true;
	return false;
}

void CharacterBase::changeSide(Vec2 sp)
{
	if (sp.x > 0)
	{
		setFlipX(false);
		_isFlipped = false;
	}
	else
	{
		setFlipX(true);
		_isFlipped = true;
	}

	if (OwnerRegistry::is(getName(), HeroEnum::Itachi, {SkillEnum::ItachiSusano}) || getName() == HeroEnum::ImmortalSasuke)
	{
		for (auto mo : _monsterArray)
		{
			if (SkillRegistry::is(mo->getName(), "ItachiSusano") || getName() == "SasukeSusano")
				mo->_isFlipped = _isFlipped;
			mo->setFlipX(_isFlipped);
		}
	}
}

void CharacterBase::changeGroup()
{
	if (isKonohaGroup())
		setGroup(Group::Akatsuki);
	else
		setGroup(Group::Konoha);

	if (_hpBar && isNotPlayer())
	{
		if (getGroup() != getGameLayer()->currentPlayer->getGroup())
		{
			_hpBar->changeBar("hp_bar_r.png");
		}
		else if (isCom())
		{
			_hpBar->changeBar("hp_bar_b.png");
		}
	}

	if (isPlayer())
	{
		changeGroupBy(getGameLayer()->_CharacterArray);
		changeGroupBy(getGameLayer()->_TowerArray);
		changeGroupBy(getGameLayer()->_AkatsukiFlogArray);
		changeGroupBy(getGameLayer()->_KonohaFlogArray);
	}
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, void>::type
CharacterBase::changeGroupBy(const vector<T *> &list)
{
	for (auto target : list)
	{
		if (target->_hpBar == nullptr)
			continue;
		if (_group != target->_group)
		{
			if (target->isFlog())
				target->_hpBar->changeBar("flog_bar_r.png");
			else
				target->_hpBar->changeBar("hp_bar_r.png");
		}
		else
		{
			if (target->isFlog())
				target->_hpBar->changeBar("flog_bar.png");
			else if (target->isTower())
				target->_hpBar->changeBar("hp_bar.png");
			else if (target->isNotPlayer())
				target->_hpBar->changeBar("hp_bar_b.png");
		}
	}
}

void CharacterBase::autoFlip(CharacterBase *attacker)
{
	if (_isFlipped == attacker->_isFlipped)
	{
		if (_isFlipped)
		{
			setFlipX(false);
			_isFlipped = false;
		}
		else
		{
			setFlipX(true);
			_isFlipped = true;
		}
	}
}

void CharacterBase::enableItem1(float dt)
{
	_isCanItem1 = true;
}

// idx = indeks HudLayer::s_noCD: 0-4 = skill01-05, 5-8 = item1-4 (item2 = Gear06, item3 = Gear00, item4 = Gear03).
bool CharacterBase::teamNoCD(int idx)
{
	return idx >= 0 && idx < 9 && HudLayer::s_cdAll && HudLayer::s_noCD[idx] && isPlayerTeam();
}

bool CharacterBase::noCDFor(int idx)
{
	if (idx < 0 || idx >= 9 || !HudLayer::s_noCD[idx])
		return false;
	return isPlayer() || teamNoCD(idx);
}

uint32_t CharacterBase::withTrueDamage(uint32_t value, int idx)
{
	if (idx < 0 || idx >= HudLayer::kTrueDamageSlots || !HudLayer::s_trueDmg[idx] || !isPlayer())
		return value;
	return value + HudLayer::kTrueDamageBonus;
}

uint32_t CharacterBase::skillCDValue(uint32_t cd, int skillIdx)
{
	// Cooldown: pemain saja. Cooldown2: pemain + semua Team.
	return noCDFor(skillIdx - 1) ? 0 : cd;
}

bool CharacterBase::isPlayerTeam()
{
	if (!isCom())
		return false;
	auto gameLayer = getGameLayer();
	auto player = gameLayer ? gameLayer->currentPlayer : nullptr;
	return player && getGroup() == player->getGroup();
}

void CharacterBase::enableSkill1(float dt)
{
	_isCanSkill1 = true;
}

void CharacterBase::enableSkill2(float dt)
{
	_isCanSkill2 = true;
}

void CharacterBase::enableSkill3(float dt)
{
	_isCanSkill3 = true;
}

/**
 * Utilities
 */

void CharacterBase::increaseAllCkrs(uint32_t value, bool enableLv2, bool enableLv4)
{
	if (_level >= 2 && enableLv2)
	{
		uint32_t ckr = MIN(getCKR() + value, 45000);
		setCKR(ckr);

		if (ckr >= 15000)
			_isCanOugis1 = true;

		if (isPlayer())
			getGameLayer()->setCKRLose(false);
	}

	if (_level >= 4 && enableLv4)
	{
		uint32_t ckr2 = MIN(getCKR2() + value, 50000);
		setCKR2(ckr2);

		if (ckr2 >= 25000)
			_isCanOugis2 = true;

		if (isPlayer())
			getGameLayer()->setCKRLose(true);
	}
}

void CharacterBase::increaseHpAndUpdateUI(uint32_t value)
{
	setHPValue(MIN(getHP() + value, getMaxHP()));
}

bool CharacterBase::isGodLocked()
{
	return (isPlayer() ? HudLayer::s_hpPreset : _godHp) != 0;
}

uint32_t CharacterBase::applyHpLock(uint32_t var)
{
	// GodMode: hanya pemain (s_hpPreset). GodMode2: Team juga (_godHp, diisi saat GodMode2 dinyalakan).
	const uint32_t locked = isPlayer() ? HudLayer::s_hpPreset : _godHp;
	if (locked != 0 && var < locked)
		return locked;
	return var;
}

void CharacterBase::updateHpBar()
{
	if (_hpBar)
		_hpBar->loseHP(getHpPercent());
}
