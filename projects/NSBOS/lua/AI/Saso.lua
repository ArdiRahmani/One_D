--
-- AI Saso versi Lua (port 1:1 dari Classes/Core/Kuchiyose/Saso.hpp)
--
-- Kugutsu milik Kankuro. Dibuat lewat Kankuro.createClone(2) -> self:createKugutsu('Saso').
-- Binding: lua/Hook/LuaAI.lua  ->  Saso = 'Saso'
--
-- Hook: perform (setara Saso::perform), onDealloc (setara Saso::dealloc).
--
local abs = math.abs

-- kAttackRange = kTileSize(32) * 9   (Classes/Data/UnitDefines.h)
local kAttackRange = 32 * 9

local ACTIVE = {
    IDLE = true, WALK = true, NATTACK = true,
    SATTACK = true, OATTACK = true, O2ATTACK = true,
}

-- Vec2(target.x, target._originY ? target._originY : target.y) - Vec2(x, _originY ? _originY : y)
local function spToTarget(self, target)
    local ty = (target.originY ~= 0) and target.originY or target.y
    local sy = (self.originY ~= 0) and self.originY or self.y
    return target.x - self.x, ty - sy
end

local Saso = {}

-- setara  void Saso::perform()
function Saso.perform(self)
    local master = self:master()
    if not master or not master:isValid() then
        return
    end

    if self:notFindHero(kAttackRange - 32, true) then
        if self:notFindFlog(kAttackRange - 32, true) then
            self:clearTarget()
        end
    end

    -- Saso selalu menempel pada master (jarak 64), sebelum urusan target
    local mx, my = self:distanceTo(master)
    if abs(mx) > 64 then
        if self.isFreeState then
            self:walk(mx, my)
            return
        end
    end

    local target = self:target()
    if target then
        local sx, sy = spToTarget(self, target)

        if target.isFlog then
            if abs(sx) > 48 or abs(sy) > 16 then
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
            if abs(sx) > 48 or abs(sy) > 16 then
                if ACTIVE[master.state] then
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
        local st = self.state
        if st == 'WALK' or st == 'NATTACK' then
            self:idle()
        end
    end
end

-- setara  void Saso::dealloc()  ->  _master->unlockSkill5Button(); Hero::dealloc();
function Saso.onDealloc(self)
    self:masterUnlockSkillButton(5)
end

return Saso
