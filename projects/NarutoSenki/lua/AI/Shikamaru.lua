--
-- AI Shikamaru versi Lua (port 1:1 dari Classes/Core/Shinobi/Shikamaru.hpp)
--
-- Dipakai oleh unit yang di-bind di lua/Hook/LuaAI.lua, mis. Ibiki = 'Shikamaru'.
-- Unit "Shikamaru" sendiri tetap memakai Shikamaru.hpp selama tidak didaftarkan di tabel itu.
--
-- Isi:
--   * perform()     setara Shikamaru::perform
--   * onSetTrap()   setara Shikamaru::onSetTrap   (trap KageBom / clone-nya, mis. Prison milik Ibiki)
--   * onDealloc()   setara Shikamaru::dealloc     (lepas hero yang sedang sticking / lost blood)
--
-- XML aksi (sama seperti KageBom Shikamaru):
--     <e type="setTrap">KageBom</e>        -- Ibiki: <e type="setTrap">Prison</e>
--     <e type="setSound">Audio/Shikamaru/yingzi.ogg</e>
--     <e type="setDelay">300</e>
--
-- Butuh binding (LuaHero.hpp): createTrapOnEnemies, releaseStickingHeroes, hook onSetTrap & onDealloc.
--
local abs = math.abs

local Shikamaru = {}

-- nama trap yang diperlakukan sebagai KageBom (setara SkillRegistry::is(trapType, SkillEnum::KageBom)).
-- Tambah di sini kalau punya clone lain, mis. 'KageBom2'. Sinkron dengan lua/Hook/Skills.lua.
local KAGEBOM = {
    KageBom  = true,
    KageBom2 = true,
    Prison   = true,
}

-- jalan mendekat target
local function walkTo(self, sx, sy)
    self:walk(sx, sy)
end

-- setara  void Shikamaru::perform()
function Shikamaru.perform(self)
    self:clearTarget()                    -- _mainTarget = nullptr
    self:findHeroHalf()

    self:tryBuyGear('Gear00', 'Gear07', 'Gear08')

    if self:needBackToTowerToRestoreHP() or self:needBackToDefendTower() then
        return
    end

    local target = self:target()
    if target and target.isNotFlog then
        local sx, sy = self:distance()    -- getDistanceToTarget()

        if self.isFreeState then
            if self.canOugis2 and not self.isControlled and self.isOugis2Game
                and target.def < 5000 and not target.isArmored and not target.isSticking then
                self:changeSide(sx, sy)
                self:attack('OUGIS2')
                return

            elseif self.canSkill2 and target.def < 5000 then
                self:changeSide(sx, sy)
                self:attack('SKILL2')
                return

            elseif self.canOugis1 and not self.isControlled and target.def < 5000 then
                if abs(sx) > 48 or abs(sy) > 32 then
                    if self.canGear00 then
                        self:useGear('Gear00')
                    end
                    walkTo(self, sx, sy)
                    return
                end
                self:changeSide(sx, sy)
                self:attack('OUGIS1')
                return

            elseif self.enemyCombatPoint > self.friendCombatPoint
                and abs(self.enemyCombatPoint - self.friendCombatPoint) > 3000
                and not self.isHealing and not self.isControlled then
                if abs(sx) < 160 then
                    self:stepBack2()
                else
                    self:idle()
                end
                return

            elseif self.level >= 2 and self.canSkill1 then
                self:changeSide(sx, sy)
                self:attack('SKILL1')
                return

            elseif self.canSkill3 and target.def < 5000
                and not target.isArmored and not target.isSticking then
                if abs(sx) > 156 or abs(sy) > 32 then
                    if self.canGear00 then
                        self:useGear('Gear00')
                    end
                    walkTo(self, sx, sy)
                    return
                elseif abs(sx) < 32 then
                    self:stepBack()
                    return
                end
                self:changeSide(sx, sy)
                self:attack('SKILL3')
                return

            elseif abs(sx) < 128 then
                if abs(sx) > 32 or abs(sy) > 32 then
                    walkTo(self, sx, sy)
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
            walkTo(self, sx, sy)
            return
        end

        if self.isFreeState then
            if self.canSkill2 and target.isFlog and self.isBaseDanger then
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

-- setara  void Shikamaru::dealloc()   (bagian setelah Hero::dealloc)
-- Dipanggil dari C++ sebelum Hero::dealloc() supaya `self` masih valid.
function Shikamaru.onDealloc(self)
    self:releaseStickingHeroes()
end

-- setara  void Shikamaru::onSetTrap(const string &trapType)
-- CATATAN: trap 'KageBom' (dan alias CloneSkill-nya) kini ditangani langsung oleh C++ (CharacterBase::setTrap)
-- untuk hero mana pun, jadi hook ini hanya terpanggil untuk nama yang BELUM dialiaskan ke KageBom
-- (mis. 'Prison' selama entri-nya di lua/Hook/Skills.lua masih dikomentari). Tidak akan dobel.
function Shikamaru.onSetTrap(self, trapType)
    if KAGEBOM[trapType] then
        self:createTrapOnEnemies(trapType)
    end
end

return Shikamaru
