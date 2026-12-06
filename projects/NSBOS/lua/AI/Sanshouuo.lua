--
-- AI Sanshouuo versi Lua (port 1:1 dari Classes/Core/Kuchiyose/Sanshouuo.hpp)
--
-- Kugutsu milik Kankuro. Dibuat lewat Kankuro.createClone(1) -> self:createKugutsu('Sanshouuo').
-- Binding: lua/Hook/LuaAI.lua  ->  Sanshouuo = 'Sanshouuo'
--
-- Hook: perform (setara Sanshouuo::perform), onDealloc (setara Sanshouuo::dealloc).
--
local abs = math.abs

-- kAttackRange = kTileSize(32) * 9   (Classes/Data/UnitDefines.h)
local kAttackRange = 32 * 9

local ACTIVE = {
    IDLE = true, WALK = true, NATTACK = true,
    SATTACK = true, OATTACK = true, O2ATTACK = true,
}
-- tanpa IDLE (cabang "sudah dekat tapi skill1 belum siap")
local ACTIVE_NO_IDLE = {
    WALK = true, NATTACK = true, SATTACK = true, OATTACK = true, O2ATTACK = true,
}
local FOLLOW_STOP = { WALK = true, NATTACK = true, SATTACK = true, OATTACK = true }

-- Vec2(target.x, target._originY ? target._originY : target.y) - Vec2(x, _originY ? _originY : y)
local function spToTarget(self, target)
    local ty = (target.originY ~= 0) and target.originY or target.y
    local sy = (self.originY ~= 0) and self.originY or self.y
    return target.x - self.x, ty - sy
end

local Sanshouuo = {}

-- setara  void Sanshouuo::perform()
function Sanshouuo.perform(self)
    local master = self:master()
    if not master or not master:isValid() then
        return
    end

    if self:notFindHero(kAttackRange - 32, true) then
        if self:notFindFlog(kAttackRange - 32, true) then
            self:clearTarget()
        end
    end

    local mx, my = self:distanceTo(master)

    local target = self:target()
    if target then
        if abs(mx) > kAttackRange - 64 then
            if self.isFreeState then
                self:walk(mx, my)
                return
            end
        end

        local sx, sy = spToTarget(self, target)

        if target.isFlog then
            if abs(sx) > 32 or abs(sy) > 32 then
                if ACTIVE[master.state] then
                    self:walk(sx, sy)
                end
            else
                if self.isFreeState then
                    self:changeSide(sx, sy)
                    self:attack('NAttack')
                end
            end
            return
        else
            if abs(sx) > 96 or abs(sy) > 32 then
                if ACTIVE[master.state] then
                    self:walk(sx, sy)
                    return
                end
            elseif (abs(sx) > 32 or abs(sy) > 32) and not self.canSkill1 then
                if ACTIVE_NO_IDLE[master.state] then
                    self:walk(sx, sy)
                    return
                end
            elseif self.isFreeState then
                if self.canSkill1 and target.def < 5000 then
                    self:changeSide(sx, sy)
                    self:attack('SKILL1')
                    self:scheduleEnableSkill1()     -- scheduleOnce(enableSkill1, _sAttackCD1)
                else
                    self:changeSide(sx, sy)
                    self:attack('NAttack')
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

-- setara  void Sanshouuo::dealloc()  ->  _master->unlockSkill4Button(); Hero::dealloc();
function Sanshouuo.onDealloc(self)
    self:masterUnlockSkillButton(4)
end

return Sanshouuo
