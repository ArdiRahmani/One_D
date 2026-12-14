#include "Core/Hero.hpp"
#include "Defines.h"
#include "HudLayer.h"
#include "LoadLayer.h"

Monster::Monster()
{
}

Monster::~Monster()
{
	CC_SAFE_RELEASE(idleArray);
	CC_SAFE_RELEASE(walkArray);
	CC_SAFE_RELEASE(deadArray);
	CC_SAFE_RELEASE(nattackArray);
}

bool Monster::init()
{
	RETURN_FALSE_IF(!Sprite::init());

	setAnchorPoint(Vec2(0.5, 0));
	scheduleUpdate();

	return true;
}

void Monster::setID(const string &name, Role role, Group group)
{
	clearActionData();
	setName(name);
	setRole(role);
	setGroup(group);

	CCArray *animationArray = CCArray::create();
	auto filePath = format("Unit/Mon/{}.xml", name);
	KTools::readXMLToArray(filePath, animationArray);

	CCArray *tmpAction = (CCArray *)(animationArray->objectAtIndex(0));
	CCArray *tmpData = (CCArray *)(tmpAction->objectAtIndex(0));
	idleArray = (CCArray *)(tmpAction->objectAtIndex(1));
	idleArray->retain();

	string unitName;
	uint32_t maxHP;
	int tmpWidth;
	int tmpHeight;
	uint32_t tmpSpeed;
	int tmpCombatPoint;

	int tmpDisplaySize = 0;
	readData(tmpData, unitName, maxHP, tmpWidth, tmpHeight, tmpSpeed, tmpCombatPoint, &tmpDisplaySize);
	// <p type="displaySize">-1</p> di action Idle: persen perubahan ukuran, sama gaya dengan setDelay.
	// 1 unit = 10% (0.1f): 0 / tidak ada = 1.0f, -1 = 0.9f, -2 = 0.8f, 1 = 1.1f. Batas minimal 0.05f.
	{
		const float kDisplaySizeUnit = 10.0f; // 1 unit = 0.1f
		float scale = 1.0f + tmpDisplaySize / kDisplaySizeUnit;
		if (scale < 0.05f)
			scale = 0.05f;
		setScale(scale);
	}
	// <Idle><data><p type="attackType">Jibaku</p> = nama AI monster (bukan yang di nAttack).
	_xmlAIType = unitName;

	setMaxHPValue(maxHP, false);
	setHPValue(maxHP, false);
	setCKR(0);
	setCKR2(0);
	setHeight(tmpHeight);
	setWalkSpeed(tmpSpeed);

	// init WalkFrame
	tmpAction = (CCArray *)(animationArray->objectAtIndex(1));
	walkArray = (CCArray *)(tmpAction->objectAtIndex(1));
	walkArray->retain();

	// init DeadFrame
	tmpAction = (CCArray *)(animationArray->objectAtIndex(6));
	deadArray = (CCArray *)(tmpAction->objectAtIndex(1));
	deadArray->retain();

	// init nAttack data & Frame Array
	tmpAction = (CCArray *)(animationArray->objectAtIndex(7));
	tmpData = (CCArray *)(tmpAction->objectAtIndex(0));

	uint32_t tmpValue;
	uint32_t tmpCD;
	readData(tmpData, _nAttackType, tmpValue, _nAttackRangeX, _nAttackRangeY, tmpCD, tmpCombatPoint);
	setNAttackValue(tmpValue);
	nattackArray = (CCArray *)(tmpAction->objectAtIndex(1));
	nattackArray->retain();

	initAction();
}

void Monster::initAction()
{
	setIdleAction(createAnimation(idleArray, 5, true, false));
	setWalkAction(createAnimation(walkArray, 10, true, false));
	setDeadAction(createAnimation(deadArray, 10, false, false));

	if (SkillRegistry::is(getName(), SkillEnum::Kage) ||
		SkillRegistry::is(getName(), SkillEnum::KageHand) ||
		getName() == SkillEnum::FutonSRK ||
		getName() == SkillEnum::FutonSRK2 ||
		getName() == SkillEnum::Kubi)
	{
		setNAttackAction(createAnimation(nattackArray, 10, false, false));
	}
	else
	{
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
}

void Monster::setHPbar()
{
	if (getGameLayer()->playerGroup != getGroup())
	{
		_hpBar = HPBar::create("hp_bar_r.png");
	}
	else
	{
		_hpBar = HPBar::create("hp_bar_b.png");
	}

	_hpBar->setPositionY(getHeight());
	_hpBar->setDelegate(this);
	addChild(_hpBar);
	changeHPbar();
}

void Monster::changeHPbar()
{
	if (_exp >= 500 && _level == 1)
	{
		_level = 2;
		setMaxHPValue(getMaxHP() + 1000);
		setNAttackValue(getNAttackValue() + 9);
	}
	else if (_exp >= 1000 && _level == 2)
	{
		_level = 3;
		setMaxHPValue(getMaxHP() + 1500);
		setNAttackValue(getNAttackValue() + 18);
	}
	else if (_exp >= 1500 && _level == 3)
	{
		_level = 4;
		setMaxHPValue(getMaxHP() + 2000);
		setNAttackValue(getNAttackValue() + 27);
	}
	else if (_exp >= 2000 && _level == 4)
	{
		_level = 5;
		setMaxHPValue(getMaxHP() + 2500);
		setNAttackValue(getNAttackValue() + 36);
	}
	else if (_exp >= 2500 && _level == 5)
	{
		_level = 6;
		setMaxHPValue(getMaxHP() + 3000);
		setNAttackValue(getNAttackValue() + 48);
	}

	if (_hpBar)
	{
		auto frame = getSpriteFrame("hp_bottom{}.png", _level);
		_hpBar->getHPBottom()->setDisplayFrame(frame);
	}
}

void Monster::setAI(float dt)
{
	// CloneMonAI: nama AI yang dipakai. Default = getName(), bisa dialihkan dari Lua
	// (CloneMonAI.set("Shakuton", "Rocket")). getName() tetap nama asli untuk sprite/resource,
	// sedangkan seluruh percabangan AI di bawah memakai `charName`.
	// Prioritas: CloneMonAI (Lua) > attackType di XML Unit/Mon/<nama>.xml > getName().
	const string &charName = MonXmlAI::resolveTick(getName(), _xmlAIType);
	if (charName == SkillEnum::Kage)
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() != hero->getGroup() &&
				hero->getState() != State::DEAD &&
				hero->getState() != State::O2ATTACK &&
				!hero->_isInvincible &&
				!hero->_isArmored &&
				hero->_isVisable)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				float distanceY = hero->_originY ? abs(getPositionY() - hero->_originY) : abs(sp.y);
				float distanceX = _isFlipped ? hero->getPositionX() - getPositionX() + getContentSize().width : hero->getPositionX() - getPositionX() - getContentSize().width;
				if (abs(distanceX) < 32 && distanceY < 48)
				{
					// if (_monsterArray.empty())
					// {
					// CloneChain (lua/Hook/Skills.lua): Kage2 -> KageHand2, default KageHand
					string nextMon = SkillEnum::KageHand;
					if (ChainRegistry::map().has(getName()))
						nextMon = ChainRegistry::map().resolve(getName());
					setMon(nextMon);
					unschedule(schedule_selector(CharacterBase::setAI));
					// }
					return; // Need to return because _monsterArray is always empty
				}
			}
		}
		return;
	}
	else if (charName == SkillEnum::Mouse)
	{
		if (notFindHero(0))
			_mainTarget = nullptr;
	}
	else if (charName == SkillEnum::Spider ||
			 charName == SkillEnum::ClayBird)
	{
		if (notFindHero(0))
		{
			if (notFindTower(0))
				_mainTarget = nullptr;
		}
	}
	else if (charName == SkillEnum::FutonSRK2 ||
			 charName == SkillEnum::FutonSRK)
	{
	}
	else
	{
		if (notFindHero(0))
		{
			if (notFindFlog(0))
				_mainTarget = nullptr;
		}
	}

	Vec2 moveDirection;

	if (_mainTarget)
	{
		Vec2 sp = Vec2(_mainTarget->getPositionX(), _mainTarget->_originY ? _mainTarget->_originY : _mainTarget->getPositionY()) -
				  Vec2(getPositionX(), _originY ? _originY : getPositionY());

		if (charName == SkillEnum::FutonSRK2 ||
			charName == SkillEnum::FutonSRK)
		{
			if (abs(sp.x) > 48 || abs(sp.y) > 32)
			{
				setState(State::WALK);
				moveDirection = sp.getNormalized();
				walk(moveDirection);
				return;
			}

			if (_mainTarget->isPlayerOrCom())
			{
				stopAllActions();
				dealloc();
			}
		}
		else if (charName == "Traps")
		{
			if (abs(sp.x) > 32 || abs(sp.y) > 32)
			{
			}
			else
			{
				attack(NAttack);
			}
		}
		else if (abs(sp.x) > 32 || abs(sp.y) > 16)
		{
			if (charName != "Dogs" &&
				charName != "Mine" &&
				charName != "Traps" &&
				charName != "Yominuma" &&
				charName != "Tsukuyomi")
			{
				moveDirection = sp.getNormalized();

				walk(moveDirection);
			}
		}
		else
		{
			if (charName == "Mine")
			{
				if (_mainTarget->isPlayerOrCom())
				{
					attack(NAttack);
					unschedule(schedule_selector(CharacterBase::setAI));
				}
			}
			else
			{
				changeSide(sp);
				attack(NAttack);

				if (charName != SummonEnum::SmallSlug)
				{
					unschedule(schedule_selector(CharacterBase::setAI));
				}
			}
		}
	}
	else
	{
		// Mon (lua/Hook/Monster.lua): stepOn = true. Dicari dengan nama sendiri dulu, lalu nama AI
		// (charName, hasil CloneMonAI / XML, mis. Hayashi -> Rocket).
		const auto *monDef = MonDefRegistry::find(getName(), charName);
		if (monDef && monDef->stepOn)
		{
			stepOn();
		}
		else
		{
			idle();
		}
	}
}

void Monster::dealloc()
{
	stopAllActions();
	unschedule(schedule_selector(CharacterBase::setAI));
	setState(State::DEAD);

	if (getName() == SkillEnum::FutonSRK || getName() == SkillEnum::FutonSRK2)
	{
		auto call = CallFunc::create(std::bind(&Monster::removeFromParent, this));
		auto seq = newSequence(getDeadAction(), call);
		runAction(seq);
		return;
	}
	const MarkRegistry::MarkDef *markDef = MarkRegistry::defOf(getName());
	if (_master && (getName() == SkillEnum::HiraishinMark || (markDef && markDef->endResume)))
	{
		_master->_isCanSkill1 = false;
		_master->setActionResume();
		_master->scheduleOnce(schedule_selector(CharacterBase::enableSkill1), _master->skillCDValue(_sAttackCD1, 1));

		if (_master->isPlayer())
		{
			auto hud = getGameLayer()->getHudLayer();
			// Minato: Minato_skill1.png. Master lain (mis. AdultSarada): <Master>_skill1.png kalau framenya ada.
			string iconName = "Minato_skill1.png";
			const string masterIcon = _master->getName() + "_skill1.png";
			auto hasFrame = [](const string &n)
			{ return SpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(n.c_str()) != nullptr; };
			if (markDef && !markDef->endIcon.empty() && hasFrame(markDef->endIcon))
				iconName = markDef->endIcon;
			else if (_master->getName() != HeroEnum::Minato && hasFrame(masterIcon))
				iconName = masterIcon;
			hud->setSkillIconByFrame(hud->skill1Button, iconName);
			getGameLayer()->getHudLayer()->skill1Button->_clickNum++;
			getGameLayer()->clearDoubleClick();
		}

		_master->removeAllMonAndCleanup(getName());   // nama sendiri (HiraishinMark / HiraishinMarkSarada)

		return;
	}

	if (getName() == SummonEnum::SmallSlug)
	{
		if (_secmaster)
			_secmaster->removeMon(this);
	}
	else
	{
		if (_master)
			_master->removeMon(this);
	}

	if (SkillRegistry::is(getName(), SkillEnum::KageHand) || SkillRegistry::is(getName(), SkillEnum::Kage))
	{
		auto call = CallFunc::create(std::bind(&Monster::setResume, this));
		auto call2 = CallFunc::create(std::bind(&Monster::removeFromParent, this));
		auto seq = newSequence(getDeadAction(), call, call2);
		runAction(seq);
	}
	else
	{
		removeFromParent();
	}
}

void Monster::setDirectMove(int length, float delay, bool isReverse)
{
	Vec2 direction = Vec2(_isFlipped ? getPosition().x - length : getPosition().x + length, getPositionY());
	Vec2 direction2 = getPosition();
	auto mv = MoveTo::create(delay, direction);
	auto call = CallFunc::create(std::bind(&Monster::dealloc, this));
	Action *moveAction;

	if (!isReverse)
	{
		moveAction = newSequence(mv, call);
	}
	else
	{
		auto mv2 = MoveTo::create(delay, direction2);
		moveAction = newSequence(mv, mv2, call);
	}

	runAction(moveAction);
}

void Monster::setEaseIn(int length, float delay)
{
	Vec2 direction = Vec2(_isFlipped ? getPosition().x - length : getPosition().x + length,
						  getPositionY());
	auto mv = MoveTo::create(1.0f, direction);
	auto eo = EaseIn::create(mv, delay);

	auto call = CallFunc::create(std::bind(&Monster::dealloc, this));
	auto seq = newSequence(eo, call);
	runAction(seq);
}

void Monster::setDirectMoveBy(int length, float delay)
{
	// Vec2 direction = Vec2(_isFlipped ? getPosition().x - length : getPosition().x + length,
	// 					  getPositionY());

	if (_mainTarget)
	{
		auto mv = MoveBy::create(0.1f, Vec2(_mainTarget->getPositionX() > getPositionX() ? 16 : -16, _mainTarget->getPositionY() > getPositionY() ? 16 : -16));

		runAction(RepeatForever::create(mv));

		_mainTarget = nullptr;
		_master->_mainTarget = nullptr;
	}
	else
	{
		auto mv = MoveBy::create(0.1f, Vec2(_isFlipped ? -16 : 16, 0));

		runAction(RepeatForever::create(mv));
	}

	auto delayTime = DelayTime::create(delay);
	auto call = CallFunc::create(std::bind(&Monster::dealloc, this));
	auto seq = newSequence(delayTime, call);
	runAction(seq);
}

void Monster::setResume()
{
	if (getSecMaster())
	{
		getSecMaster()->dealloc();
	}
	else
	{
		if (_master && OwnerRegistry::is(_master->getName(), HeroEnum::Shikamaru, {SkillEnum::Kage, SkillEnum::KageHand, SkillEnum::KageHands, SkillEnum::KageBom, SkillEnum::QuanRen}))
		{
			_master->idle();
		}
	}
}
