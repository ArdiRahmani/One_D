--
-- AI Konan versi Lua (port 1:1 dari Classes/Core/Shinobi/Konan.hpp)
--
-- Dipakai oleh unit yang di-bind di lua/Hook/LuaAI.lua, mis. Mei = 'Konan'.
-- Unit "Konan" sendiri tetap memakai Konan.hpp selama tidak didaftarkan di tabel itu.
--
-- Daftar API `self` / `target`: lua/AI/README.md
--
-- CATATAN PORT:
--   * `!_isVisable` (Konan sedang transparan/menghilang) -> `not self.isVisable`.
--   * changeAction mengubah serangan "umum" (_attackType/_attackValue/_attackRangeX/Y), BUKAN nAttack*.
--     Di Lua: self.attackType / attackValue / attackRangeX / attackRangeY (binding baru di LuaHero.hpp).
--   * HP bar: setHpBarY(90) saat mode Kertas, kembali ke self.height saat resume.
--   * Konan juga dipakai C++ untuk hal lain per NAMA unit (mis. CharacterBase::disableBuff untuk
--     Konan/Deidara, loading frame Walk), jadi efek itu tidak ikut untuk unit lain selain "Konan".
--   * Butuh binding: isVisable, isAllAttackLocked, attackType/Value/RangeX/RangeY, spcAttackValue2,
--     spcAttackRangeX2/Y2, setHpBarY, isSticking.
--
local abs = math.abs

local Konan = {}

-- setara  void Konan::perform()
function Konan.perform(self)
    self:clearTarget()                    -- _mainTarget = nullptr
    self:findHeroHalf()

    self:tryBuyGear('Gear03', 'Gear05', 'Gear02')

    if self:needBackToTowerToRestoreHP() or self:needBackToDefendTower() then
        return
    end

    local target = self:target()
    if target and target.isNotFlog then
        local sx, sy = self:distance()    -- getDistanceToTarget()

        if self.isFreeState then
            if self.canSkill1 and not self.isArmored then
                self:changeSide(sx, sy)
                self:attack('SKILL1')
                return

            elseif self.canOugis2 and not self.isControlled and self.isOugis2Game
                and target.def < 5000 and not target.isArmored
                and target.state ~= 'KNOCKDOWN' and not target.isSticking and not self.isArmored then
                if abs(sx) > 48 or abs(sy) > 16 then
                    self:walk(sx, sy)
                    return
                end

                self:changeSide(sx, sy)
                self:attack('OUGIS2')
                return

            elseif target.def < 5000 and not self.isVisable and not self.isArmored
                and (self.canSkill3 or self.canSkill2) and target.state ~= 'KNOCKDOWN' then
                if abs(sx) > 128 or abs(sy) > 16 then
                    self:walk(sx, sy)
                    return
                elseif abs(sx) < 96 then
                    self:stepBack()
                    return
                end

                if self.canSkill3 then
                    self:changeSide(sx, sy)
                    self:attack('SKILL3')
                elseif self.canSkill2 then
                    self:changeSide(sx, sy)
                    self:attack('SKILL2')
                end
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

            elseif abs(sx) < 128 then
                if (abs(sx) > 8 or abs(sy) > 8) and self.isArmored then
                    self:walk(sx, sy)
                    return
                elseif abs(sx) > 48 or abs(sy) > 32 then
                    self:walk(sx, sy)
                    return
                elseif abs(sx) < 32 and not self.isArmored then
                    self:stepBack()
                    return
                end

                if self.canOugis1 and not self.isControlled and target.def < 5000 and not self.isArmored then
                    self:changeSide(sx, sy)
                    self:attack('OUGIS1')
                elseif self.canSkill2 and not self.isArmored and target.def < 5000 then
                    self:changeSide(sx, sy)
                    self:attack('SKILL2')
                else
                    if self.canGear03 then
                        self:useGear('Gear03')
                    end
                    if not self.isArmored then
                        self:changeSide(sx, sy)
                        self:attack('NAttack')
                    end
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

        if (abs(sx) > 8 or abs(sy) > 8) and self.isArmored then
            self:walk(sx, sy)
            return
        elseif abs(sx) > 32 or abs(sy) > 32 then
            self:walk(sx, sy)
            return
        end

        if self.isFreeState then
            if self.canGear03 then
                self:useGear('Gear03')
            end
            if self.canOugis1 and not self.isControlled and not self.isArmored
                and target.isFlog and self.isBaseDanger then
                self:changeSide(sx, sy)
                self:attack('OUGIS1')
            elseif self.canSkill2 and not self.isArmored and target.isFlog and self.isBaseDanger then
                self:changeSide(sx, sy)
                self:attack('SKILL2')
            elseif not self.isArmored then
                self:changeSide(sx, sy)
                self:attack('NAttack')
            end
        end
        return
    end

    self:checkHealingState()
end

-- setara  void Konan::changeAction()   (mode Kertas / Paper)
function Konan.changeAction(self)
    self.isAllAttackLocked = true
    self.isArmored = true

    self.attackType = self.spcAttackType2
    self.attackValue = self.spcAttackValue2
    self.attackRangeX = self.spcAttackRangeX2
    self.attackRangeY = self.spcAttackRangeY2

    self.walkSpeed = 320
    self.originSpeed = 320

    self:setAction('idle', 'spc1', 5,  true, false)
    self:setAction('walk', 'spc2', 10, true, false)
    self:setHpBarY(90)
    self:lockOugisButtons()
end

-- setara  void Konan::resumeAction(float dt)
function Konan.resumeAction(self, dt)
    self.isAllAttackLocked = false
    self.isArmored = false
    self.walkSpeed = 224
    self.originSpeed = 224

    self:unlockOugisButtons()

    -- tanpa array = kembalikan ke animasi bawaan slot itu
    self:setAction('idle')
    self:setAction('walk')

    if self.state ~= 'DEAD' then
        self.state = 'WALK'
        self:idle()
    end

    self:setHpBarY(self.height)
    self:baseResumeAction(dt)                      -- CharacterBase::resumeAction(dt)
end

return Konan
