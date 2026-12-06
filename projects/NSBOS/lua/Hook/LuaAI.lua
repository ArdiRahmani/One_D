--
-- LuaAI: karakter memakai AI yang DITULIS DI LUA (lua/AI/<Script>.lua)
--
-- Format:  [nama_unit]   = nama_script              (satu unit)
--          [nama_script] = { unit1, unit2, ... }    (banyak unit, script sama; lihat tabel `groups`)
--
-- Contoh: Yagura = 'Tsunade' artinya saat game membuat unit "Yagura", C++ membuat LuaHero
-- yang menjalankan lua/AI/Tsunade.lua (perform / changeAction / resumeAction / createClone).
-- Unit "Tsunade" TIDAK ikut berubah: tetap memakai class C++ Tsunade (Tsunade.hpp),
-- selama 'Tsunade' tidak didaftarkan di tabel ini.
--
-- Nama unit tetap "Yagura", jadi sprite / data / HP bar tetap dibaca dari
-- Resources/Unit/Ninja/Yagura... (folder & data unit Yagura harus tersedia).
--
-- Beda dengan CloneAI (lua/Hook/CloneAI.lua):
--   * CloneAI -> memakai class C++ yang sudah ada  (Madara = 'Asuma')
--   * LuaAI   -> memakai script Lua                (Yagura = 'Tsunade'  => lua/AI/Tsunade.lua)
-- Kalau sebuah unit ada di keduanya, LuaAI menang. Kalau script gagal dimuat (file tidak ada /
-- error sintaks / tidak ada fungsi perform), game menulis log "[LuaAI] ..." lalu jatuh balik
-- ke CloneAI / class C++ biasa (atau DefaultAI kalau tidak ada).
--
-- Nama script = nama file di lua/AI (tanpa .lua), boleh dipakai banyak unit sekaligus:
--   Yagura = 'Tsunade', Mei = 'Tsunade'
--
-- Khusus CLONE sebuah hero:  ['Clone::<Hero>'] = script
--   ['Clone::Naruto'] = 'Sakura'   -> clone Naruto (NarutoClone) menjalankan lua/AI/Sakura.lua.
--   Naruto asli tidak berubah. Berlaku untuk Role::Clone saja; menang atas binding biasa.
--   Kalau ingin class C++ (bukan script Lua), taruh di lua/Hook/CloneAI.lua dengan kunci yang sama.
--
-- Aturan:
--   * Agar Yagura ikut hero acak / lawan COM, tambahkan juga 'Yagura' di lua/Hook/Heroes.lua.
--   * Aset tambahan (mis. plist Slug punya Tsunade) didaftarkan di lua/Hook/Assets.lua:
--         Yagura = { kuchiyose = 'Slug' }
--   * LuaAI hanya mengganti AI + hook lifecycle (perform, changeAction, resumeAction,
--     createClone). Logika C++ yang membandingkan NAMA unit (mis. CharacterBase::healBuff yang
--     hanya menyembuhkan kalau nama == Tsunade / Sakura) tetap berlaku per nama unit.
--
-- Bisa juga dipanggil dari modul Lua lain sebelum match mulai:
--   LuaAI.set('Yagura', 'Tsunade')
--   LuaAI.set('Yagura', nil)       -- hapus binding
--   LuaAI.get('Yagura')            -- 'Tsunade'
--   LuaAI.define('Dummy', { perform = function(self) self:idle() end })   -- tanpa file
--   LuaAI.set('Mei', 'Dummy')
--   LuaAI.reload('Tsunade')        -- muat ulang script untuk unit yang dibuat sesudahnya
--
-- Daftar API `self` ada di lua/AI/README.md.
--
local LuaAIHook = {}

-- Cara 1: banyak unit memakai script yang SAMA  ->  [nama_script] = { unit1, unit2, ... }
--   Zabuza = { 'Zabuza', 'ZabuzaET' }   setara   Zabuza = 'Zabuza', ZabuzaET = 'Zabuza'
local groups = {
    Zabuza = { 'Zabuza', 'ZabuzaET' },
    Pakura = { 'Pakura', 'Temari' },
    Kinkaku = { 'LeeRvp', 'Kinkaku' },
    Ao = { 'Chojuro', 'Ao'},
    Ibiki = { 'Ibiki' },   -- Ibiki memakai lua/AI/Shikamaru.lua (Shikamaru asli tetap C++). Tambah 'Shikamaru' di sini untuk ikut Lua.
}

-- Cara 2: satu unit satu script  ->  [nama_unit] = nama_script
local list = {
    Yagura = 'Yagura',
    Utakata = 'Utakata',
    Shizune = 'Shizune', 
    TobiMasked = 'TobiMasked',
    KonanRvp = 'KonanRvp', 
    -- Kankuro + kugutsu-nya (Karasu / Sanshouuo / Saso). Kankuro.createClone(0/1/2) membuat kugutsu lewat
    -- self:createKugutsu(nama) -> Provider::create -> binding di sini. Keempatnya harus di-bind BERSAMA:
    -- kalau cuma Kankuro, kugutsu tetap C++; kalau cuma kugutsu, Kankuro C++ tetap memanggil kelas C++.
    -- Hapus keempat baris untuk kembali ke class C++ (Kankuro.hpp / Kuchiyose/*.hpp).
    Kankuro = 'Kankuro',
    Karasu = 'Karasu',
    KabutoSC = 'KabutoSC',
    EdoTensei1 = 'Karasu',
    EdoTensei2 = 'Sanshouuo',
    EdoTensei3 = 'Saso',
    -- Gaara dari Lua (lua/AI/Gaara.lua, port Gaara.hpp). Contoh: unit lain memakai AI Gaara -> Madara = 'Gaara'.
    -- Gaara asli tetap C++ kecuali ditambah baris  Gaara = 'Gaara'.
    -- Madara = 'Gaara',
    -- AI clone Naruto dari Lua (lua/AI/NarutoClone.lua). Hapus baris ini untuk kembali ke AI C++.
   -- ['Clone::Yagura']       = 'NarutoClone',   -- dimatikan: klon Yagura kini SageNarutoClone C++ lewat Yagura.createClone
   -- ['Clone::SageNaruto']   = 'NarutoClone',
 --   ['Clone::RikudoNaruto'] = 'NarutoClone',
    -- ['Clone::Naruto'] = 'Sakura',   -- contoh: clone Naruto memakai AI lua/AI/Sakura.lua
}

-- Gabungkan groups ke list (nama yang sama di dua tempat dengan script berbeda -> peringatan, yang di `list` menang)
for script, units in pairs(groups) do
    for _, unit in ipairs(units) do
        if list[unit] and list[unit] ~= script then
            log('[LuaAI] ' .. unit .. ' ada di grup "' .. script .. '" dan di list = "' .. list[unit] .. '"; dipakai "' .. list[unit] .. '"')
        else
            list[unit] = script
        end
    end
end

if not LuaAI then
    log('[LuaAI] tabel native LuaAI tidak ditemukan, binding AI Lua tidak terkirim ke C++')
else
    LuaAI.setAll(list)
end

return LuaAIHook
