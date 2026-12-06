--
-- CloneAI: karakter memakai AI/class karakter lain
--
-- Format:  [nama_unit] = nama_AI                (satu unit)
--          [nama_AI]   = { unit1, unit2, ... }  (banyak unit, AI sama; lihat tabel `groups`)
--
-- Contoh: Madara = 'Asuma' artinya saat game membuat unit "Madara", C++ memakai
-- class Asuma (skill + logika AI Asuma), setara dengan:
--     is("Asuma") ptr = new Asuma();      -- tapi untuk nama "Madara"
-- Nama unit tetap "Madara", jadi sprite / data / HP bar tetap dibaca dari
-- Resources/Unit/Madara... (folder & data unit Madara harus tersedia).
--
-- Khusus CLONE sebuah hero:  ['Clone::<Hero>'] = AI
--   ['Clone::Naruto'] = 'Sakura'   -> clone Naruto memakai class C++ Sakura (Naruto asli tidak berubah).
--   Kalau juga ada di LuaAI.lua, script Lua yang dipakai lebih dulu.
--
-- Aturan:
--   * nama_AI harus nama class native di Provider.hpp (Asuma, Kakashi, Naruto, ...).
--     Kalau tidak dikenal, game jatuh ke DefaultAI (diam di tempat) dan menulis log.
--   * Tidak berantai: Madara = 'Asuma' dan Asuma = 'Kakashi' -> Madara tetap Asuma.
--   * Agar Madara ikut hero acak / lawan COM, tambahkan juga 'Madara' di
--     lua/Hook/Heroes.lua.
--
-- Bisa juga dipanggil dari modul Lua lain sebelum match mulai:
--   CloneAI.set('Madara', 'Asuma')
--   CloneAI.set('Madara', nil)      -- hapus alias
--   CloneAI.resolve('Madara')       -- 'Asuma'
--
local CloneAIHook = {}

-- Cara 1: banyak unit memakai AI yang SAMA  ->  [nama_AI] = { unit1, unit2, ... }
--   Pakura = { 'Guy', 'Guy8Gates', 'Temari' }   setara   Guy = 'Pakura', Guy8Gates = 'Pakura', Temari = 'Pakura'
local groups = {
    Kimimaro = { 'Guy', 'Guy8Gates' },
    Ino    = { 'MinatoET', 'Haku', 'Dankato', 'InoWar', 'Muu'},
}

-- Cara 2: satu unit satu AI  ->  [nama_unit] = nama_AI
local list = {
--    ['Clone::Naruto'] = 'Sakura',
    Danzo = 'Hiruzen',
}

-- Gabungkan groups ke list (nama yang sama di dua tempat dengan AI berbeda -> peringatan, yang di `list` menang)
for ai, units in pairs(groups) do
    for _, unit in ipairs(units) do
        if list[unit] and list[unit] ~= ai then
            log('[CloneAI] ' .. unit .. ' ada di grup "' .. ai .. '" dan di list = "' .. list[unit] .. '"; dipakai "' .. list[unit] .. '"')
        else
            list[unit] = ai
        end
    end
end

if not CloneAI then
    log('[CloneAI] tabel native CloneAI tidak ditemukan, alias AI tidak terkirim ke C++')
else
    CloneAI.setAll(list)
end

return CloneAIHook
