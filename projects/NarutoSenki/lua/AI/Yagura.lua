--
-- AI Yagura: pakai semua logika Tsunade.lua, tapi createClone-nya membuat klon "YClone".
--
--   LuaAI.set('Yagura', 'Yagura')     -- lua/Hook/LuaAI.lua
--   CloneAI.set('YClone', 'Slug')     -- lua/Hook/CloneAI.lua  (YClone memakai AI Slug.hpp)
--
-- Klon dibuat saat C++ memanggil setClone() (event <e type="setClone"> di XML aksi Yagura).
-- `cloneTime` = nomor klon ke-berapa (0, 1, 2, ...), sama seperti contoh Kankuro.
--
local Base = require 'AI.Ino'

local Yagura = {}
for k, v in pairs(Base) do Yagura[k] = v end

-- Setara Naruto::createClone_SageNaruto: klon = class C++ SageNarutoClone (bernama Yagura)
-- + SKILL1 spc milik Yagura. cloneTime diurus C++ (finalizeClone), sama seperti SageNaruto.
function Yagura.createClone(self, cloneTime)
    return self:createSageNarutoClone()
end

return Yagura
