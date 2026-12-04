--
-- AI Gaara versi Lua (port 1:1 dari Classes/Core/Shinobi/Gaara.hpp)
--
-- Dipakai oleh unit yang di-bind di lua/Hook/LuaAI.lua, mis. Madara = 'Gaara'.
-- Unit "Gaara" sendiri tetap memakai Gaara.hpp selama tidak didaftarkan di tabel itu.
--
-- Daftar API `self` / `target`: lua/AI/README.md
--
-- CATATAN PORT:
--   * Array animasi dipanggil dengan NAMA ACTION XML, bukan lagi spc1/spc2/spc3:
--         spc1 -> 'Skill10'  (idle  mode pasir)
--         spc2 -> 'Skill11'  (walk  mode pasir)
--         spc3 -> 'Skill12'  (nattack mode pasir)
--     Huruf besar/kecil bebas ('skill10' = 'Skill10'). Nama lama 'spc1'.. tetap diterima.
--     Butuh LuaHero.hpp yang sudah mengenali skill01..skill20 di setAction.
--   * Gaara.hpp meng-override setActionResume() juga, jadi ada hook `setActionResume`.
--   * `_defense += 5000` -> self.def = self.def + 5000; `resetDefenseValue(5000)` -> self:resetDefenseValue(5000).
--   * `_hpBar->setPositionY(134)` -> self:setHpBarY(134) (aman kalau HP bar belum ada).
--   * Di Lua angka 0 itu TRUTHY. `_skillChangeBuffValue == 0` ditulis `self.skillChangeBuffValue == 0`.
--
local abs = math.abs

local Gaara = {}

-- setara  void Gaara::perform()
function Gaara.perform(self)
    self:clearTarget()                    -- _mainTarget = nullptr
    self:findHeroHalf()

    self:tryUseGear6()
    self:tryBuyGear('Gear06', 'Gear02', 'Gear05')

    if self:needBackToTowerToRestoreHP() or self:needBackToDefendTower() then
        return
    end

    local target = self:target()
    if target and target.isNotFlog then
        local sx, sy = self:distance()    -- getDistanceToTarget()

        if self.isFreeState then
            if self.canOugis2 and not self.isControlled and self.isOugis2Game
                and not self.isArmored and target.def < 5000 then
                self:changeSide(sx, sy)
                self:attack('OUGIS2')
                return

            elseif self.canOugis1 and not self.isControlled
                and target.def < 5000 and not self.isArmored then
                self:changeSide(sx, sy)
                self:attack('OUGIS1')
                return

            elseif self.canSkill3 and target.def < 5000 and not self.isArmored then
                self:changeSide(sx, sy)
                self:attack('SKILL3')
                return

            elseif self.canSkill2 and target.def < 5000 and not self.isArmored then
                self:changeSide(sx, sy)
                self:attack('SKILL2')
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
                if abs(sx) > 32 or abs(sy) > 32 then
                    self:walk(sx, sy)
                    return
                end

                if self.canSkill1 and not self.isArmored then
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
            if target.isFlog and self.canSkill1 and not self.isArmored then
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

-- setara  void Gaara::changeAction()   (aktif saat Gaara masuk mode pasir / armor)
function Gaara.changeAction(self)
    self:setAction('idle',    'Skill10', 5,  true,  false)   -- skillSPC1Array
    self:setAction('walk',    'Skill11', 10, true,  false)   -- skillSPC2Array
    self:setAction('nattack', 'Skill12', 10, false, true)    -- skillSPC3Array

    self.isOnlySkillLocked = true

    self.def = self.def + 5000                               -- _defense += 5000
    self.isArmored = true

    self:lockOugisButtons()

    self:setHpBarY(134)                                      -- _hpBar->setPositionY(134)
end

-- setara  void Gaara::resumeAction(float dt)
function Gaara.resumeAction(self, dt)
    -- tanpa array = kembalikan ke animasi bawaan slot itu
    self:setAction('idle')
    self:setAction('walk')
    self:setAction('nattack')

    self.isOnlySkillLocked = false

    self:unlockOugisButtons()
    self:resetDefenseValue(5000)
    self.isArmored = false

    if self.state ~= 'DEAD' then
        self.state = 'WALK'
        self:idle()
    end

    self:setHpBarY(self.height)                              -- _hpBar->setPositionY(getHeight())
    self:baseResumeAction(dt)                                -- CharacterBase::resumeAction(dt)
end

-- setara  void Gaara::setActionResume()
function Gaara.setActionResume(self)
    if self.skillChangeBuffValue == 0 then
        return
    end

    self:cancelResumeAction()                                -- unschedule(Gaara::resumeAction)

    self:setAction('idle')
    self:setAction('walk')
    self:setAction('nattack')

    self.isOnlySkillLocked = false

    self:unlockOugisButtons()
    self:resetDefenseValue(5000)
    self.isArmored = false
    self.skillChangeBuffValue = 0

    self:setHpBarY(self.height)
end

return Gaara
