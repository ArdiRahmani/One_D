-- lua/AI/NarutoClone.lua : AI clone Naruto versi Lua
--
-- Port 1:1 dari  Classes/Core/Shinobi/Bunshin/{NarutoClone,SageNarutoClone,RikudoNarutoClone}.hpp
-- Satu script untuk tiga bentuk; bentuk dipilih dari self.name (nama clone = nama pemiliknya):
--   Naruto        -> NarutoClone
--   SageNaruto    -> SageNarutoClone
--   RikudoNaruto  -> RikudoNarutoClone
--
-- Pasang di lua/Hook/LuaAI.lua (binding khusus CLONE, Naruto asli tidak berubah):
--     ['Clone::Naruto']       = 'NarutoClone',
--     ['Clone::SageNaruto']   = 'NarutoClone',
--     ['Clone::RikudoNaruto'] = 'NarutoClone',
--
-- Ubah perilaku clone cukup dengan mengedit fungsi di bawah (tanpa compile ulang).
-- Catatan: seperti C++, tidak ada clearTarget() di awal; _mainTarget baru dikosongkan
-- kalau hero, flog, dan tower semuanya tidak ditemukan.
local abs = math.abs

local AI = {}

-- setara  NarutoClone::perform()
local function perform_Naruto(self)
    if self:notFindFlog(0) then
        if self:notFindHero(0) then
            if self:notFindTower(0) then
                self:clearTarget()
            end
        end
    end

    local target = self:target()
    if target then
        local sx, sy = self:distance()

        if abs(sx) > 32 or abs(sy) > 32 then
            self:walk(sx, sy)
        elseif self.isFreeState then
            self:changeSide(sx, sy)
            self:attack('NAttack')
        end
        return
    end

    self:stepOn()
end

-- setara  SageNarutoClone::perform()  (withStepBack = true)
--         RikudoNarutoClone::perform() (withStepBack = false)
local function perform_Sage(self, withStepBack)
    if self:notFindHero(0) then
        if self:notFindFlog(0) then
            if self:notFindTower(0) then
                self:clearTarget()
            end
        end
    end

    local target = self:target()
    if target then
        local sx, sy = self:distance()

        if target.isTower or target.isFlog then
            if abs(sx) > 32 or abs(sy) > 32 then
                self:walk(sx, sy)
            elseif self.isFreeState then
                self:changeSide(sx, sy)
                self:attack('NAttack')
            end
            return
        end

        if abs(sx) > 128 or abs(sy) > 16 then
            self:walk(sx, sy)
            return
        elseif (abs(sx) > 48 or abs(sy) > 8) and not self.canSkill1 then
            self:walk(sx, sy)
            return
        elseif self.isFreeState then
            if withStepBack and self.canSkill1 and abs(sx) < 32 then
                self:stepBack()
                return
            end

            if self.canSkill1 and target.def < 5000 then
                self:changeSide(sx, sy)
                self:attack('SKILL1')
            else
                self:changeSide(sx, sy)
                self:attack('NAttack')
            end
        end
        return
    end

    self:stepOn()
end

function AI.perform(self)
    local name = self.name
    if name == 'SageNaruto2' then
        perform_Sage(self, true)
    elseif name == 'RikudoNaruto2' then
        perform_Naruto(self, false)
    else
        perform_Sage(self)
    end
end

return AI
