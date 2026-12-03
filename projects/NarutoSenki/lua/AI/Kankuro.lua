--
-- AI Kankuro versi Lua (port 1:1 dari Classes/Core/Shinobi/Kankuro.hpp)
--
-- Dipakai oleh unit yang di-bind di lua/Hook/LuaAI.lua:  Kankuro = 'Kankuro'
-- Kugutsu-nya (Karasu / Sanshouuo / Saso) punya script sendiri: lua/AI/Karasu.lua, dst.
-- Kankuro.hpp TIDAK diubah; kalau binding dihapus, Kankuro kembali memakai class C++.
--
-- Hook yang dipakai (semua opsional kecuali perform):
--   perform          setara  Kankuro::perform()
--   changeAction     setara  Kankuro::changeAction()
--   setActionResume  setara  Kankuro::setActionResume()
--   createClone      setara  Kankuro::createClone(int)   0 = Karasu, 1 = Sanshouuo, 2 = Saso
--   onHUDInitialized setara  Kankuro::setID() -> onHUDInitialized(tryLockSkillButton)
--   onDealloc        setara  Kankuro::dealloc()
--
-- Daftar API `self` / `target`: lua/AI/README.md
--
local abs = math.abs
local PREFIX = 'Kankuro'

local Kankuro = {}

-- setara  void Kankuro::perform()
function Kankuro.perform(self)
    self:clearTarget()                      -- _mainTarget = nullptr
    self:findHeroHalf()

    self:tryUseGear6()
    self:tryBuyGear('Gear06', 'Gear04', 'Gear08')

    if self:needBackToTowerToRestoreHP() or self:needBackToDefendTower() then
        return
    end

    -- kugutsu apa saja yang sedang hidup (setara loop _monsterArray)
    local isFound1 = self:hasMonster('Karasu')
    local isFound2 = self:hasMonster('Sanshouuo')
    local isFound3 = self:hasMonster('Saso')

    local target = self:target()
    if target and target.isNotFlog then
        local sx, sy = self:distance()      -- getDistanceToTarget()

        if self.isFreeState then
            if self.canSkill3 then
                self:changeSide(sx, sy)
                self:attack('SKILL3')
                return

            elseif self.canSkill1 and not isFound1 and not self.isControlled then
                self:attack('SKILL1')
                return

            elseif self.canOugis1 and not self.isControlled and not isFound2 then
                self:changeSide(sx, sy)
                self:attack('OUGIS1')
                return

            elseif self.canOugis2 and not self.isControlled and self.isOugis2Game and not isFound3 then
                self:changeSide(sx, sy)
                self:attack('OUGIS2')
                return

            elseif self.enemyCombatPoint > self.friendCombatPoint
                and abs(self.enemyCombatPoint - self.friendCombatPoint) > 5000
                and not self.isHealing and not self.isControlled then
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
            if self.canOugis1 and not self.isControlled and not isFound2 then
                self:changeSide(sx, sy)
                self:attack('OUGIS1')
            elseif self.canOugis2 and not self.isControlled and self.isOugis2Game and not isFound3 then
                self:changeSide(sx, sy)
                self:attack('OUGIS2')
            elseif self.canSkill1 and not isFound1 then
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

-- setara  void Kankuro::setID() -> getGameLayer()->onHUDInitialized(BIND(tryLockSkillButton))
-- (dipanggil C++ begitu HUD siap; kalau HUD sudah siap, langsung dipanggil)
function Kankuro.onHUDInitialized(self)
    if self.isPlayer then
        self:lockSkillButton(2)             -- skill2Button->setLock()
        -- Skill1 ganda ala Minato: klik 1 TANPA cooldown, ikon langsung jadi _skill1_1, cooldown baru
        -- mulai saat mode kugutsu selesai (setActionResume). Hapus baris ini untuk perilaku lama.
        self:setSkill1Double(true)
    end
end

-- setara  void Kankuro::changeAction()
function Kankuro.changeAction(self)
    self:setAction('skill1', 'spc1', 10, false, true)

    -- klik ke-2 skill1 harus langsung bisa (belum ada cooldown)
    self:setCanSkill1(true)

    if self.isPlayer then
        self:unlockSkillButton(2)
        self:setSkillButtonFrame(1, PREFIX .. '_skill1_1.png')
        self:skill1SecondStage()            -- skill1Button->_clickNum++
    end
end
-- setara  void Kankuro::setActionResume()
function Kankuro.setActionResume(self)
    self:setAction('skill1')

    if self.isPlayer then
        self:lockSkillButton(2)
        self:setSkillButtonFrame(1, PREFIX .. '_skill1.png')
    end
    self.skillChangeBuffValue = 0

    self:finishSkill1Double()               -- cooldown skill1 baru mulai sekarang
end

-- setara  void Kankuro::dealloc()  (bagian setelah Hero::dealloc(): unlockOugisButtons)
function Kankuro.onDealloc(self)
    self:unlockOugisButtons()
end

-- setara  Hero *Kankuro::createClone(int cloneTime)
function Kankuro.createClone(self, cloneTime)
    local clone

    if cloneTime == 0 then
        clone = self:createKugutsu('Karasu')
    elseif cloneTime == 1 then
        clone = self:createKugutsu('Sanshouuo')
        if clone then self:lockSkill4Button() end
    elseif cloneTime == 2 then
        clone = self:createKugutsu('Saso')
        if clone then self:lockSkill5Button() end
    end

    if not clone then
        return nil
    end

    clone.isArmored = true
    self:addMonster(clone)                  -- _monsterArray.push_back(clone)
    return clone
end

return Kankuro
