--
-- AI Karasu versi Lua (port 1:1 dari Classes/Core/Kuchiyose/Karasu.hpp)
--
-- Kugutsu milik Kankuro. Dibuat lewat Kankuro.createClone(0) -> self:createKugutsu('Karasu').
-- Binding: lua/Hook/LuaAI.lua  ->  Karasu = 'Karasu'
--
-- Hook: perform (setara Karasu::perform), onDealloc (setara Karasu::dealloc).
-- `self:master()` = _master (Kankuro pemilik).
--
local abs = math.abs

-- kAttackRange = kTileSize(32) * 9   (Classes/Data/UnitDefines.h)
local kAttackRange = 32 * 9

-- state master yang dianggap "aktif" (IDLE/WALK/serangan); sama dengan daftar di Karasu.hpp
local ACTIVE = {
    IDLE = true, WALK = true, NATTACK = true,
    SATTACK = true, OATTACK = true, O2ATTACK = true,
}
local FOLLOW_STOP = { WALK = true, NATTACK = true, SATTACK = true, OATTACK = true }

local Karasu = {}

-- setara  void Karasu::perform()
function Karasu.perform(self)
    local master = self:master()
    if not master or not master:isValid() then
        return
    end

    if self:notFindHero(kAttackRange - 32, true) then
        if self:notFindFlog(kAttackRange - 32, true) then
            self:clearTarget()
        end
    end

    local mx, my = self:distanceTo(master)      -- _master->getPosition() - getPosition()

    local target = self:target()
    if target then
        if abs(mx) > kAttackRange - 48 then
            if self.isFreeState then
                self:walk(mx, my)               -- getDirByMoveTo(_master)
                return
            end
        end

        local sx, sy = self:distance()          -- getDistanceToTarget()

        if target.isFlog then
            if abs(sx) > 32 or abs(sy) > 32 then
                if ACTIVE[master.state] then
                    self:walk(sx, sy)
                    return
                end
            else
                if self.isFreeState then
                    self:changeSide(sx, sy)
                    self:attack('NAttack')
                end
            end
            return
        else
            if abs(sx) > 32 or abs(sy) > 16 then
                if ACTIVE[master.state] then
                    self:walk(sx, sy)
                    return
                end
            elseif self.isFreeState then
                if master.isFreeState then
                    if master.canSkill2 and target.def < 5000
                        and (master.isControlled or master.isAI) then
                        self:changeSide(sx, sy)
                        self:masterAttack('SKILL2')     -- _master->attack(SKILL2)   
                    elseif master.canSkill1 and target.def < 5000
                        and (master.isControlled or master.isAI) then
                        self:changeSide(sx, sy)
                        self:masterAttack('SKILL1')
                    else
                        self:changeSide(sx, sy)
                        self:attack('NAttack')
                    end
                end
            end
            return
        end
    end

    if abs(mx) > kAttackRange - 64 then
        self:walk(mx, my)
        return
    else
        if FOLLOW_STOP[master.state] then
            self:stepOn()
        else
            local st = self.state
            if st == 'WALK' or st == 'NATTACK' then
                self:idle()
            end
        end
    end
end

-- setara  void Karasu::dealloc()  ->  _master->setActionResume(); Hero::dealloc();
function Karasu.onDealloc(self)
    self:masterSetActionResume()
end

return Karasu
