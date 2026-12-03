--
-- AI KonanRvp versi Lua (port 1:1 dari Classes/Core/Shinobi/KonanRvp.hpp)
--
-- Dipakai oleh unit yang di-bind di lua/Hook/LuaAI.lua, mis. Yagura = 'KonanRvp'.
-- Unit "KonanRvp" sendiri tetap memakai KonanRvp.hpp.
--
-- Daftar API `self` / `target`: lua/AI/README.md
--
local abs = math.abs

local KonanRvp = {}

-- setara  void KonanRvp::perform()
function KonanRvp.perform(self)
    self:clearTarget()                    -- _mainTarget = nullptr
    self:findHeroHalf()

    self:tryBuyGear('Gear03', 'Gear02', 'Gear04')

    if self:needBackToTowerToRestoreHP() or self:needBackToDefendTower() then
        return
    end

    local target = self:target()
    if target and target.isNotFlog then
        local sx, sy = self:distance()    -- getDistanceToTarget()

        if self.isFreeState then
            if self.canOugis2 and not self.isControlled and self.isOugis2Game
                and target.def < 5000 and not self.isArmored then
                if abs(sx) > 64 or abs(sy) > 16 then
                    self:walk(sx, sy)
                    return
                else
                    self:changeSide(sx, sy)
                    self:attack('OUGIS2')
                end
                return
            elseif self.canSkill3 and not self.isControlled and self.isOugis2Game
                and target.def < 5000 and not self.isArmored then
                if abs(sx) > 128 or abs(sy) > 16 then
                    self:walk(sx, sy)
                    return
                else
                    self:changeSide(sx, sy)
                    self:attack('SKILL3')
                end
                return
                
            elseif self.enemyCombatPoint > self.friendCombatPoint
                and abs(self.enemyCombatPoint - self.friendCombatPoint) > 3000
                and not self.isHealing and not self.isControlled and not self.isArmored then
                if abs(sx) < 160 then
                    self:stepBack2()
                else
                    self:idle()
                end
                return

            elseif abs(sx) < 128 then
                if abs(sx) > 64 or abs(sy) > 32 then
                    self:walk(sx, sy)
                    return
                elseif abs(sx) > 32
                    or (abs(sy) > 32 and not self.canSkill2 and not self.isArmored and not self.canOugis1) then
                    self:walk(sx, sy)
                    return
                end

                if self.canGear03 then
                    self:useGear('Gear03')
                end

                if self.canOugis1 and not self.isControlled and target.def < 5000 and not self.isArmored then
                    self:changeSide(sx, sy)
                    self:attack('OUGIS1')
                elseif self.canSkill2 and not self.isArmored then
                    self:changeSide(sx, sy)
                    self:attack('SKILL2')
                    return
                elseif self.canSkill1 and not self.isArmored then
                    self:changeSide(sx, sy)
                    self:attack('SKILL1')
                else
                    self:changeSide(sx, sy)
                    self:attack('NAttack')
                end
                return
            end
        end
    end

    self:clearTarget()
    if self:notFindFlogHalf() then
        self:findTowerHalf()
    end

    target = self:target()
    if target then
        local sx, sy = self:distance()

        if abs(sx) > 32 or abs(sy) > 32 then
            self:walk(sx, sy)
            return
        end

        if self.isFreeState then
            if self.canGear03 then
                self:useGear('Gear03')
            end
            if target.isFlog and self.canSkill1 and not self.isArmored and self.isBaseDanger then
                self:changeSide(sx, sy)
                self:attack('SKILL1')
            else
                self:changeSide(sx, sy)
                self:attack('NAttack')
            end
        end
        return
    end

    self:checkHealingState()
end

-- setara  void KonanRvp::changeAction()   (aktif saat KonanRvp masuk mode Byakugou / Seal)
function KonanRvp.changeAction(self)
    self.nAttackValue = self.nAttackValue + 250
    self.isOnlySkillLocked = true
    self.nAttackRangeX = 32
    self.nAttackRangeY = 48
    self.originNAttackType = self.nAttackType      -- setara  string _originNAttackType (private C++)
    self.nAttackType = self.spcAttackType3

    self.isArmored = true
    self:setHpBarY(120)                                      -- _healBuffValue = 3000; schedule(healBuff, 1)

    self:setAction('idle',    'Skill10', 5,  true,  false)   -- skillSPC1Array
    self:setAction('walk',    'Skill11', 10, true,  false)   -- skillSPC2Array
    self:setAction('nattack', 'Skill12', 10, false, true)    -- skillSPC3Array


    self:lockOugisButtons()
end

-- setara  void KonanRvp::resumeAction(float dt)
function KonanRvp.resumeAction(self, dt)
    self.nAttackValue = self.nAttackValue - 250
    self.nAttackRangeX = 16
    self.nAttackRangeY = 48
    self.nAttackType = self.originNAttackType or self.nAttackType

    self.isOnlySkillLocked = false

    self:unlockOugisButtons()
    self.isArmored = false
    self:setHpBarY(self.height)

    -- tanpa array = kembalikan ke animasi bawaan slot itu
    self:setAction('nattack')
    self:setAction('idle')
    self:setAction('walk')

    if self.state ~= 'DEAD' then
        self.state = 'WALK'
        self:idle()
    end
    self:baseResumeAction(dt)                      -- CharacterBase::resumeAction(dt)
end


return KonanRvp
