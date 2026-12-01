--
-- AI Ibiki versi Lua (port 1:1 dari Classes/Core/Shinobi/Ibiki.hpp)
--
-- Dipakai oleh unit yang di-bind di lua/Hook/LuaAI.lua, mis. Mei = 'Ibiki'.
-- Unit "Ibiki" sendiri tetap memakai Ibiki.hpp selama tidak didaftarkan di tabel itu.
--
-- Ibiki.hpp tidak meng-override changeAction / resumeAction / createClone, jadi script ini
-- hanya berisi perform().
--
-- Daftar API `self` / `target`: lua/AI/README.md
--
-- CATATAN PORT (beda semantik C++ vs Lua):
--   * Di Lua angka 0 itu TRUTHY. `_skillUPBuffValue` (uint) di C++ bernilai true jika != 0,
--     jadi ditulis `self.skillUPBuffValue ~= 0`.
--   * Butuh binding tambahan di LuaHero.hpp: skillUPBuffValue, isSticking.
--
local abs = math.abs

local Ibiki = {}

-- jalan mendekat target; return true kalau masih harus jalan (belum dalam jangkauan)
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

-- setara  void Ibiki::perform()
function Ibiki.perform(self)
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
                if approach(self, sx, sy, 48, 32) then return end
                self:changeSide(sx, sy)
                self:attack('OUGIS2')
                return

            elseif self.canOugis1 and not self.isControlled and target.def < 5000 then
                if approach(self, sx, sy, 48, 32) then return end
                self:changeSide(sx, sy)
                self:attack('OUGIS1')
                return

            elseif self.canSkill3 then
                self:changeSide(sx, sy)
                self:attack('SKILL3')
                return
                
            elseif self.canSkill2 then
                self:changeSide(sx, sy)
                self:attack('SKILL2')
                return

            elseif (self.canSkill1) and target.def < 5000
                and self.skillUPBuffValue ~= 0 then
                if approach(self, sx, sy, 48, 32) then return end
                if self.canSkill1 then
                    self:changeSide(sx, sy)
                    self:attack('SKILL1')
                    return
                end
                -- (C++: jatuh ke bawah tanpa return -> lanjut ke pencarian flog/tower)

            elseif self.enemyCombatPoint > self.friendCombatPoint
                and abs(self.enemyCombatPoint - self.friendCombatPoint) > 3000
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
            if self.canSkill1 and target.isFlog and self.isBaseDanger then
                self:changeSide(sx, sy)
                self:attack('SKILL1')
            elseif self.canSkill2 and target.isFlog and self.isBaseDanger then
                self:changeSide(sx, sy)
                self:attack('SKILL2')
            else
                self:changeSide(sx, sy)
                self:attack('NAttack')
            end
        end
        return
    end

    self:checkHealingState()
end

-- Skill "Prison" (clone KageBom di lua/Hook/Skills.lua): sama seperti Shikamaru::onSetTrap("KageBom").
-- XML aksi:  <e type="setTrap">Prison</e>  (+ setSound / setDelay seperti KageBom Shikamaru)
-- Monster "Prison" dibuat di posisi tiap hero musuh yang terlihat, tidak sticking, dalam jangkauan.
-- Butuh binding: createTrapOnEnemies (LuaHero.hpp) dan hook onSetTrap.
-- Kalau 'Prison' sudah dialiaskan ke KageBom di Skills.lua, C++ langsung menanganinya dan hook ini tidak
-- dipanggil lagi (tidak dobel). Jangan memanggil self:setTrap(trapType) dengan nama yang sama dari dalam hook ini
-- (rekursi); pakai self:createTrapOnEnemies(...).
function Ibiki.onSetTrap(self, trapType)
    if trapType == 'Prison' then
        self:createTrapOnEnemies(trapType)
    end
end

return Ibiki
