--
-- Skills: skill/summon baru yang berperilaku seperti skill lama + master (pemilik) baru
--
-- Format:  [nama_baru] = { skill_acuan, master, rantai }      (posisi 1, 2, 3)
--
--   skill_acuan  WAJIB   skill yang ditiru (peluru / monster / trap)
--   master       opsional hero pemilik baru; diperlakukan seperti pemilik asli skill acuan
--   rantai       opsional monster lanjutan yang dipanggil (khusus monster pemanggil, mis. Kage -> KageHand)
--   owner=       opsional paksa hero acuan master (kalau skill_acuan tidak ada di tabel OWNER bawah)
--
-- Contoh (semua sudah aktif di tabel `list` bawah; beri `--` di depan baris untuk menonaktifkan):
--
--   Shinteshin2 = { 'Shintenshin', 'InoWar' },            -- possession Ino, pemilik InoWar
--   Kage2       = { 'Kage', 'Shikaku', 'KageHand2' },     -- Kage milik Shikaku, memanggil KageHand2
--   KageHand2   = { 'KageHand', 'Shikaku' },              -- KageHand milik Shikaku
--   IndraSusano = { 'ItachiSusano', 'Indra' },            -- Susano milik Indra (diperlakukan Itachi)
--   KageBom2    = { 'KageBom', 'ShikamaruWar' },          -- KageBom milik ShikamaruWar
--   Prison      = { 'KageBom' },                          -- trap KageBom untuk hero mana pun (tanpa master)
--
-- Catatan: trap bernama 'KageBom' sendiri sudah jalan untuk hero mana pun tanpa entri di sini
-- (setTrap -> CharacterBase::createTrapOnEnemies). Entri hanya perlu untuk nama BARU.
--
-- Efek tiap entri (otomatis, ke tabel native):
--   CloneSkill [nama_baru]  = skill_acuan   -> logika hit / kredit kill / HP bar memakai skill_acuan
--   CloneBullet[nama_baru]  = skill_acuan   -> cabang spawn peluru (setBullet)
--   CloneMon   [nama_baru]  = skill_acuan   -> cabang spawn monster (setMon)
--   CloneMonAI [nama_baru]  = skill_acuan   -> AI per-tick monster (Monster::setAI)
--   CloneMaster[master]     = hero asli     -> master dianggap hero asli (tabel OWNER di bawah)
--   CloneChain [nama_baru]  = rantai        -> monster yang dipanggil setelahnya
--
-- Apa yang dikerjakan master alias (hero asli yang dituju):
--   Ino      : possession (Shintenshin) -> tukar tim, kredit kill ke Ino, lepas saat resume / game over / mati
--   Shikamaru: KageHand / KageBom / QuanRen ct_hit (hardHurt + lost blood + kredit kill)
--   Itachi   : Susano (arah flip, serang bersama, disableDebuff saat armor)
--
-- Penting:
--   * Resource tetap dibaca dari nama baru: Resources/Unit/... Shinteshin2, Kage2, KageHand2, KageBom2, IndraSusano
--     (sprite, plist, data XML) HARUS ada.
--   * Hero master (InoWar, Shikaku, Indra, ShikamaruWar) tetap butuh class AI-nya sendiri:
--     lewat CloneAI (lua/Hook/CloneAI.lua), mis.  InoWar = 'Ino', ShikamaruWar = 'Shikamaru',
--     atau LuaAI (lua/Hook/LuaAI.lua), mis.  InoWar = 'Ino'  (lua/AI/Ino.lua).
--   * Nama master di aliasnya PEKA huruf besar/kecil.
--   * Tidak berantai: A -> B, B -> C berarti A tetap B.
--
-- Bisa juga dipanggil dari modul Lua lain sebelum match mulai:
--   Skills.set('KageBom2', { 'KageBom', 'ShikamaruWar' })
--   Skills.remove('KageBom2')
--
local SkillsHook = {}

-- Hero acuan pemilik tiap skill (dipakai untuk menentukan target CloneMaster)
local OWNER = {
    Shintenshin  = 'Ino',
    Kage         = 'Shikamaru',
    KageHand     = 'Shikamaru',
    KageHands    = 'Shikamaru',
    KageBom      = 'Shikamaru',
    QuanRen      = 'Shikamaru',
    ItachiSusano = 'Itachi',
    Prison = 'Ibiki', 
}

local list = {
    Shinteshin2 = { 'Shintenshin', 'InoWar' },
    Kage2       = { 'Kage', 'Shikaku', 'KageHand2' },
    KageHand2   = { 'KageHand', 'Shikaku' },
    IndraSusano = { 'ItachiSusano', 'Indra' },
  --  Prison    = { 'KageBom', 'Ibiki' },
}

local function ready()
    return CloneSkill and CloneMaster and CloneChain and CloneBullet and CloneMon and CloneMonAI
end

local applied = {}   -- nama_baru -> { master = ... }

local function apply(name, entry)
    if type(entry) == 'string' then entry = { entry } end
    local base, master, chain = entry[1], entry[2], entry[3]
    if type(base) ~= 'string' then
        log('[Skills] ' .. tostring(name) .. ': skill_acuan (posisi 1) harus string')
        return false
    end

    CloneSkill.set(name, base)
    CloneBullet.set(name, base)
    CloneMon.set(name, base)
    CloneMonAI.set(name, base)

    if master then
        local owner = entry.owner or OWNER[base]
        if owner then
            CloneMaster.set(master, owner)
        else
            log('[Skills] ' .. name .. ': hero acuan untuk master "' .. tostring(master)
                .. '" tidak diketahui (skill_acuan "' .. base .. '" tidak ada di OWNER); isi owner = "NamaHero"')
        end
    end
    if chain then
        CloneChain.set(name, chain)
    end

    applied[name] = { master = master }
    return true
end

function SkillsHook.set(name, entry)
    if not ready() then return false end
    return apply(name, entry)
end

function SkillsHook.remove(name)
    if not ready() then return false end
    CloneSkill.remove(name)
    CloneBullet.remove(name)
    CloneMon.remove(name)
    CloneMonAI.remove(name)
    CloneChain.remove(name)
    local a = applied[name]
    if a and a.master then CloneMaster.remove(a.master) end
    applied[name] = nil
    return true
end

if not ready() then
    log('[Skills] tabel native CloneSkill/CloneMaster/CloneChain tidak ditemukan, binding skill tidak terkirim ke C++')
else
    for name, entry in pairs(list) do
        apply(name, entry)
    end
end

return SkillsHook
