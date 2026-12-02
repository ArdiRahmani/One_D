--
-- Skills: skill/summon baru yang berperilaku seperti skill lama + owner (pemilik) baru
--
-- Format:  [nama_baru] = { skill_acuan, owner, rantai }      (posisi 1, 2, 3)
--
--   skill_acuan  WAJIB   skill yang ditiru (mekanik / AI-nya dipakai)
--   owner        opsional hero pemilik baru. Berdiri sendiri: TIDAK diperlakukan sebagai hero asli
--                (Fuu bukan "Ino"), cukup jadi pemilik skill ini. Tidak perlu tahu owner asli.
--   rantai       opsional (khusus Mons pemanggil, mis. Kage -> KageHand2): monster lanjutan yang dipanggil
--
-- Ada dua bagian:
--
--   #Projectile   peluru     -> CloneSkill + CloneBullet                    (cabang spawn peluru)
--   #Mons         monster    -> CloneSkill + CloneMon + CloneMonAI (+Chain) (spawn + AI per-tick)
--
-- Contoh:
--
--   -- #Projectile: ShintenshinEX = { Shintenshin, Fuu }  -- AI seperti Shintenshin, owner Fuu
--   -- #Mons:       KageHand2     = { KageHand, Shikadai } -- mekanik KageHand, owner Shikadai
--
-- Efek tiap entri (otomatis, ke tabel native):
--   CloneSkill [nama_baru] = skill_acuan   -> logika hit / kredit kill / HP bar memakai skill_acuan
--   CloneBullet[nama_baru] = skill_acuan   -> (Projectile) cabang spawn peluru (setBullet)
--   CloneMon   [nama_baru] = skill_acuan   -> (Mons) cabang spawn monster (setMon)
--   CloneMonAI [nama_baru] = skill_acuan   -> (Mons) AI per-tick monster (Monster::setAI)
--   CloneOwner (owner, skill_acuan)        -> owner terdaftar sebagai pemilik skill_acuan (bukan alias hero)
--   CloneChain [nama_baru] = rantai        -> (Mons) monster yang dipanggil setelahnya
--
-- Penting:
--   * Resource tetap dibaca dari nama baru (Resources/Unit/... ShintenshinEX, KageHand2, dst) HARUS ada.
--   * Hero owner (Fuu, Shikadai, ...) tetap butuh class AI-nya sendiri (CloneAI / LuaAI).
--   * Nama owner PEKA huruf besar/kecil.
--   * Satu owner boleh memiliki banyak skill acuan (Fuu bisa pemilik Shintenshin dan KageHand).
--   * Tidak berantai: A -> B, B -> C berarti A tetap B.
--
-- Bisa juga dipanggil dari modul Lua lain sebelum match mulai:
--   Skills.set('ShintenshinEX', { 'Shintenshin', 'Fuu' }, 'Projectile')
--   Skills.set('KageHand2',     { 'KageHand', 'Shikadai' }, 'Mons')
--   Skills.remove('KageHand2')
--
local SkillsHook = {}

-- #Projectile ----------------------------------------------------------------
local Projectile = {
    ShintenshinEX = { 'Shintenshin', 'Fuu' },        -- AI seperti Shintenshin, owner Fuu
    Shintenshin2   = { 'Shintenshin', 'InoWar' },     -- possession Ino, pemilik InoWar
}

-- #Mons ----------------------------------------------------------------------
local Mons = {
    KageHand2   = { 'KageHand', 'Shikadai' },        -- mekanik KageHand, owner Shikadai
    Kage2       = { 'Kage', 'Shikaku', 'KageHand2' },-- Kage milik Shikaku, memanggil KageHand2
    IndraSusano = { 'ItachiSusano', 'Indra' },       -- Susano milik Indra (diperlakukan Itachi)
    KageBom2    = { 'KageBom' },                 -- tanpa owner: hero mana pun yang memakainya
    Prison    = { 'KageBom', 'Ibiki' },
    IbikiChain    = { 'KageBom', 'Ibiki' },
    }

local function ready()
    return CloneSkill and CloneOwner and CloneChain and CloneBullet and CloneMon and CloneMonAI
end

local applied = {}   -- nama_baru -> { owner = ..., kind = ... }

local function apply(name, entry, kind)
    if type(entry) == 'string' then entry = { entry } end
    local base, owner, chain = entry[1], entry[2], entry[3]
    if type(base) ~= 'string' then
        log('[Skills] ' .. tostring(name) .. ': skill_acuan (posisi 1) harus string')
        return false
    end

    CloneSkill.set(name, base)
    if kind == 'Projectile' or kind == nil then
        CloneBullet.set(name, base)
    end
    if kind == 'Mons' or kind == nil then
        CloneMon.set(name, base)
        CloneMonAI.set(name, base)
        if chain then
            CloneChain.set(name, chain)
        end
    end

    if owner then
        CloneOwner.set(owner, base)
    end

    applied[name] = { owner = owner, kind = kind }
    return true
end

-- kind: 'Projectile' | 'Mons' | nil (nil = keduanya, seperti perilaku lama)
function SkillsHook.set(name, entry, kind)
    if not ready() then return false end
    return apply(name, entry, kind)
end

function SkillsHook.remove(name)
    if not ready() then return false end
    CloneSkill.remove(name)
    CloneBullet.remove(name)
    CloneMon.remove(name)
    CloneMonAI.remove(name)
    CloneChain.remove(name)
    local a = applied[name]
    if a and a.owner then CloneOwner.remove(a.owner) end
    applied[name] = nil
    return true
end

if not ready() then
    log('[Skills] tabel native CloneSkill/CloneOwner/CloneChain tidak ditemukan, binding skill tidak terkirim ke C++')
else
    for name, entry in pairs(Projectile) do apply(name, entry, 'Projectile') end
    for name, entry in pairs(Mons)       do apply(name, entry, 'Mons') end
end

return SkillsHook
