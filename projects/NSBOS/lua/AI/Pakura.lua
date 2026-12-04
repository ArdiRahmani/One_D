--
-- AI Pakura versi Lua (port 1:1 dari Classes/Core/Shinobi/Pakura.hpp)
--
-- Dipakai oleh unit yang di-bind di lua/Hook/LuaAI.lua, mis. Mei = 'Pakura'.
-- Unit "Pakura" sendiri tetap memakai Pakura.hpp selama tidak didaftarkan di tabel itu.
--
-- Daftar API `self` / `target`: lua/AI/README.md
--
-- CATATAN PORT:
--   * Di Lua angka 0 itu TRUTHY. `_skillChangeBuffValue` di C++ ditulis `self.skillChangeBuffValue ~= 0`
--     (dan `!_skillChangeBuffValue` -> `== 0`).
--   * Cabang OUGIS1 di C++ TIDAK punya `return` setelah attack(OUGIS1), jadi lanjut ke pencarian
--     flog/tower di bawah (sama persis di sini).
--   * Butuh binding: canItem1, setItem, isSticking (LuaHero.hpp).
--
local abs = math.abs

local Pakura = {}

-- jalan mendekat; return true kalau masih harus jalan
local function approach(self, sx, sy, rx, ry)
    if abs(sx) > rx or abs(sy) > ry then
        if self.canGear00 then
            self:useGear('Gear00')
        end
        self:walk(sx, sy)
        return true
    end
    return false
end

-- setara  void Pakura::perform()
function Pakura.perform(self)
    self:clearTarget()                    -- _mainTarget = nullptr
    self:findHeroHalf()

    self:tryBuyGear('Gear00', 'Gear01', 'Gear02')

    if self:needBackToTowerToRestoreHP() or self:needBackToDefendTower() then
        return
    end

    local target = self:target()
    if target and target.isNotFlog then
        local sx, sy = self:distance()    -- getDistanceToTarget()

        if self.isFreeState then
            if self.canOugis2 and not self.isControlled and self.isOugis2Game
                and target.def < 5000 and not target.isArmored
                and target.state ~= 'KNOCKDOWN' and not target.isSticking then
                if approach(self, sx, sy, 64, 16) then return end
                self:changeSide(sx, sy)
                self:attack('OUGIS2')
                return

            elseif self.canOugis1 and not self.isControlled and target.def < 5000 then
                if approach(self, sx, sy, 64, 16) then return end
                self:changeSide(sx, sy)
                self:attack('OUGIS1')
                -- (C++: tanpa return -> lanjut ke pencarian flog/tower)

            elseif self.canSkill2 and target.def < 5000 then
                if approach(self, sx, sy, 64, 16) then return end
                self:changeSide(sx, sy)
                self:attack('SKILL2')
                return

            elseif self.canSkill3 and target.def < 5000 then
                if approach(self, sx, sy, 64, 16) then return end
                self:changeSide(sx, sy)
                self:attack('SKILL3')
                return

            elseif self.enemyCombatPoint > self.friendCombatPoint
                and abs(self.enemyCombatPoint - self.friendCombatPoint) > 3000
                and not self.isHealing and not self.isControlled then
                if abs(sx) < 32 then
                    self:stepBack2()
                    return
                else
                    if self.skillChangeBuffValue ~= 0 then
                        self:changeSide(sx, sy)
                        self:attack('NAttack')
                    else
                        self:idle()
                    end
                    return
                end

            elseif self.canSkill1 then
                self:changeSide(sx, sy)
                self:attack('SKILL1')
                return

            elseif abs(sx) < 64 then
                if self.maxHp - self.hp >= 3000 and self.coin >= 50
                    and not self.isHealing and self.canItem1 then
                    self:setItem('Item1')
                end
                if (abs(sx) > 32 or abs(sy) > 16) and self.skillChangeBuffValue == 0 then
                    self:walk(sx, sy)
                    return
                end

                self:changeSide(sx, sy)
                self:attack('NAttack')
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
            if self.canSkill3 and target.isFlog and self.isBaseDanger then
                self:changeSide(sx, sy)
                self:attack('SKILL3')
            elseif self.canSkill2 and target.isFlog and self.isBaseDanger then
                self:changeSide(sx, sy)
                self:attack('SKILL2')
            elseif self.canSkill1 and target.isFlog then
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

-- setara  void Pakura::changeAction()
function Pakura.changeAction(self)
    self:setAction('nattack', 'spc1', 10, false, true)
end

-- setara  void Pakura::resumeAction(float dt)
function Pakura.resumeAction(self, dt)
    self:setAction('nattack')                      -- tanpa array = animasi bawaan
    self:baseResumeAction(dt)                      -- CharacterBase::resumeAction(dt)
end

return Pakura
