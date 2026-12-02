--
-- UnitFlags: flag perilaku per karakter yang di C++ ditulis sebagai daftar nama (hard-coded)
--
-- Format:  [nama_unit] = 'flag'   atau   [nama_unit] = { 'flag1', 'flag2' }
--
-- Flag:
--   holdBuff  CharacterBase::setBuff tidak menjadwalkan resumeAction otomatis setelah buffStayTime.
--             Mode berakhir lewat event setActionResume di XML aksi (hook `setActionResume`
--             di lua/AI/Hashirama.lua). Setara masuk daftar
--             `getName() != Hashirama/Hiruzen/Suigetsu/Jugo/Kisame/...` di CharacterBase::setBuff.
--   lockWalk  CharacterBase::walk tidak menggerakkan AI (bukan player) yang sedang NATTACK saat
--             _isOnlySkillLocked. Setara `getName() == Hashirama/Hiruzen/Suigetsu/Jugo/Kisame`
--             di CharacterBase::walk.
--
--   healGroup   CharacterBase::healBuff (GroupBuff/GroupHeal/hBuff) bekerja seperti KARIN:
--               heal HP semua rekan hero dalam jangkauan.
--   healChakra  ... seperti CHIYO: tambah chakra semua rekan hero dalam jangkauan (kecuali dirinya).
--   healSelf    ... seperti SAKURA / TSUNADE: heal diri sendiri.
--   healFlog    ... seperti SLUG (Katsuyu): heal pasukan (flog) satu tim dalam jangkauan.
--   Contoh:  Fukai = 'healChakra'   -- Fukai (clone/pemakai) pakai GroupBuff gaya Chiyo
--
--   noCkrOnSkillUp  serangan unit ini tidak memberi CKR ke korban saat buff skill-up aktif (seperti HINATA).
--   shareItem   CharacterBase::setItem meneruskan item ke semua unit di _monsterArray, kecuali "Traps"
--               (seperti KANKURO / CHIYO / KIBA / ZETSU / KAKUZU: kugutsu/monster ikut memakai item master).
--   keepClone   clone/kugutsu dari createClone() TIDAK dihapus timer cloneTime (seperti KabutoSC / KANKURO).
--   Contoh hero baru bergaya Kankuro (kugutsu sendiri, AI lua/AI/Kankuro.lua):
--               Sasori = { 'shareItem', 'keepClone' },
--
-- Ini TAMBAHAN di atas nama yang sudah ada di C++ (Hashirama, Hiruzen, dst tidak perlu didaftarkan).
-- Gunanya untuk hero baru, mis. Madara yang memakai AI Hashirama.lua:
--     Madara = { 'holdBuff', 'lockWalk' },
--
-- Bisa juga dipanggil dari modul Lua lain sebelum match mulai:
--   UnitFlags.set('Madara', 'holdBuff', 'lockWalk')
--   UnitFlags.has('Madara', 'lockWalk')     -- true
--   UnitFlags.set('Madara', nil)            -- hapus semua flag unit
--
local UnitFlagsHook = {}

local list = {
    Utakata = { 'holdBuff', 'lockWalk' },
    ZabuzaET = { 'holdBuff', 'lockWalk' },
    -- GroupBuff = (Chiyo, Fukai)  ->
    -- Fukai = 'healChakra',
    -- GroupHeal = (Hashirama)      ->  
    Slug = 'healGroup', 
    -- Heal self = (Tsunade, X)    ->  
    Shizune = 'healSelf',
    -- Heal flog = (Slug, X)       ->  X = 'healFlog'

    -- ===== CONTOH PENGGUNAAN (hapus tanda -- di depan untuk mengaktifkan) =====
    -- Satu flag (string):
    --   Fukai = 'healChakra',                     -- GroupBuff Fukai menambah chakra rekan, gaya Chiyo
    -- Beberapa flag (tabel):
    --   Madara = { 'holdBuff', 'lockWalk' },      -- Madara memakai AI Hashirama.lua, jadi ikut perilaku Hashirama
    -- Hero bergaya Kankuro (punya kugutsu sendiri, AI lua/AI/Kankuro.lua):
       KabutoSC = { 'shareItem', 'keepClone' }, 
       Kankuro = { 'shareItem', 'keepClone' },     -- item ikut ke kugutsu + kugutsu tidak hilang oleh timer
    -- Hero bergaya Hinata:
    --   HinataET = 'noCkrOnSkillUp',              -- serangan tidak memberi chakra ke korban saat skill-up aktif
    -- Catatan: koma di akhir setiap baris wajib, nama unit harus sama dengan nama di Resources/Unit/...
}

if not UnitFlags then
    log('[UnitFlags] tabel native UnitFlags tidak ditemukan, flag tidak terkirim ke C++')
else
    UnitFlags.setAll(list)
end

return UnitFlagsHook
