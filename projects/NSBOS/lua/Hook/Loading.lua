--
-- LoadingWalk: jumlah frame animasi jalan avatar hero di layar loading
--
-- Format:  [nama_hero] = jumlah_frame
--
-- jumlah_frame = banyaknya frame jalan yang ADA di plist: <Hero>_Walk_01 .. <Hero>_Walk_NN.
--   1     -> avatar diam (hanya Walk_01), tidak dianimasikan   (seperti Konan)
--   2..N  -> Walk_01 .. Walk_N dianimasikan
--
-- Contoh:
--   Onoki  = 1,     -- hanya 1 frame jalan -> diam
--   Kaguya = 2,     -- 2 frame jalan -> Walk_01, Walk_02
--
-- Hero yang tidak terdaftar memakai LoadingWalk.setDefault (bawaan 7 frame).
-- Konan (1) dan Kabuto (4) tetap punya fallback di C++ kalau tabel ini tidak termuat.
-- Catatan: kode lama memakai konstanta 1/4/7 dengan loop `i < n` (frame terakhir terlewat);
-- sekarang semua frame 1..N dipakai. Kalau ada hero yang frame-nya kurang dari 7, frame yang
-- tidak ada dilewati (log "[LoadingWalk] ..."), tidak crash; set angka yang benar di tabel ini.
--
-- Aturan:
--   * Nama hero peka huruf besar/kecil dan harus sama dengan nama frame di plist.
--   * Kalau frame Walk_NN tidak ada, frame itu dilewati (log "[LoadingWalk] ...") dan tidak crash.
--   * Nilai di bawah 1 ditolak.
--
-- Bisa juga dipanggil dari modul Lua lain sebelum loading:
--   LoadingWalk.set('Onoki', 1)
--   LoadingWalk.set('Onoki', nil)     -- hapus
--   LoadingWalk.setDefault(7)
--
local LoadingHook = {}

local list = {
    Konan  = 1,
    Muu  = 1,
    KonanRvp  = 1,
    Kabuto = 4,
  --  Onoki  = 1,
   -- Kaguya = 2,
}

if not LoadingWalk then
    log('[LoadingWalk] tabel native LoadingWalk tidak ditemukan, jumlah frame loading tidak terkirim ke C++')
else
    -- LoadingWalk.setDefault(7)
    LoadingWalk.setAll(list)
end

return LoadingHook
