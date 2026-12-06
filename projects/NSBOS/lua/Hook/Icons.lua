--
-- Icons: binding gambar HERO _rp.png, _rpf.png, _CutIn.png (plus _avator, _small)
--
-- Aturannya sama dengan GameOver (half.png): templat nama, nama lengkap per unit, binding
-- ke hero lain, skala umum, dan skala per unit. Bedanya, gambar TETAP diambil dari plist
-- (SpriteFrameCache), bukan dari file, jadi yang diatur adalah NAMA FRAME di plist.
-- C++ membaca data ini lewat tabel native `Icons` (lihat Classes/Systems/IconSystem.hpp).
--
-- Jenis (tidak peka huruf besar/kecil)  ->  frame bawaan:
--   rp       Img/Report/{}_rp.png  (FILE; fallback frame {}_rp.png di plist)
--                            ikon kecil laporan kill (pembunuh maupun korban); skala tetap berlaku
--   rpf      {}_rpf.png      NAMA hero di laporan kill. Sekarang digambar sebagai TEKS
--                            (font / ukuran / warna / glow / buang kata Sage-Rikudo diatur di `rpf.text` di bawah),
--                            bukan gambar lagi. Teksnya diambil dari nama frame hasil bind / file / frame
--                            tanpa ".png" dan "_rpf" (bind TobiMasked = 'Tobi' -> tampil "Tobi").
--                            Skala (defaultScale / scale) tetap berlaku untuk teks.
--   CutIn    {}_CutIn.png    potret cut-in saat ougi
--   Avator   {}_avator.png   tombol avatar di HUD            (tanpa skala)
--   small    Img/Result/{}_small.png (FILE, bukan plist; fallback frame {}_small.png)
--                            ikon kecil layar hasil akhir     (tanpa skala; `bind` tetap berlaku)
--   skill    Img/UI/{}_skill{n}.png  (FILE; fallback frame {}_skill{n}.png di plist)
--                            ikon skill 1..5 di layar pilih hero (SkillLayer) dan tombol skill HUD saat battle
--                            ("{}" = hero, "{n}" = nomor skill 1..5; tanpa skala; `bind` tetap berlaku)
--
-- Tiap jenis punya lima bagian sendiri, jadi rp, rpf, dan CutIn bisa diatur terpisah:
--
--   frame         Templat nama frame. "{}" diganti nama hero sumber (unit sendiri atau hasil `bind`).
--                 Default '{}_rpf.png'  ->  Naruto_rpf.png
--
--   file          Nama frame LENGKAP per unit (mengalahkan `frame` dan `bind`).
--                 Format: [unit] = 'NamaFrame.png'
--                 Contoh: Madara = 'MadaraEdo_rpf.png'
--
--   bind          Unit yang meminjam gambar hero lain. Arahnya SAMA dengan GameOver.half:
--                 [unit] = 'hero_sumber'
--                 Contoh: Madara = 'Obito'  ->  Madara memakai Obito_rpf.png
--                 (bukan Madara_rpf.png). Kalau frame tujuan tidak ada di plist, game
--                 memakai frame unit sendiri dan menulis log, tidak crash.
--
--   defaultScale  Skala sprite UMUM untuk semua unit yang tidak punya entri di `scale`.
--                 Default 1.0 (ukuran asli). Hanya rp, rpf, dan CutIn.
--
--   scale         Skala sprite khusus per unit (setScale); mengalahkan defaultScale.
--                 Format: [unit] = angka > 0, mis. Chiyo = 0.8
--
-- Aturan:
--   * Khusus hero. Banner kill-streak (DoubleKill, KillingSpree, Unstoppable, Godlike,
--     TripeKill, Domination, Rampage, Holyshit, MonsterKill) dan Tower ditolak: file
--     KillingSpree_rpf.png dkk tidak pernah ikut terganti.
--   * SkillLayer: kalau <n>_full.png tidak ada di plist, gambar besar hero memakai
--     Img/Half/<n>_half.png (skala di HALF_AS_FULL_SCALE pada lua/ui/SkillLayer.lua, default 1.0).
--   * Satu langkah saja (tidak berantai). Unit yang tidak terdaftar memakai namanya sendiri.
--   * CutIn: kalau frame <n>_CutIn.png tidak ada di plist, game memakai Img/Half/<n>_half.png
--     (ikut pengaturan GameOver.lua: half / file / path). Skala CutIn tetap berlaku.
--   * Skala dipakai juga untuk lebar laporan kill, jadi susunan ikon tetap rapat.
--   * Isi bawaan di bawah = perilaku asli game (tanpa binding, skala 1.0).
--
-- Bisa juga dipanggil dari modul Lua lain sebelum match mulai:
--   Icons.setBind('rpf', 'Madara', 'Obito')       -- Madara memakai Obito_rpf.png
--   Icons.setBind('rpf', 'Madara', nil)           -- hapus binding
--   Icons.setFile('rp', 'Madara', 'MadaraEdo_rp.png')
--   Icons.setBind('skill', 'Madara', 'Obito')     -- Madara memakai Img/UI/Obito_skill1..5.png
--   Icons.setFile('skill', 'Madara', 'MadaraEdo_skill{n}.png')  -- frame plist per skill ("{n}" = nomor)
--   Icons.skill('Madara', 1)                      -- 'Img/UI/Obito_skill1.png' (nil kalau file tidak ada)
--   Icons.skillFrame('Madara', 1)                 -- 'Obito_skill1.png' (frame plist, bind > unit sendiri)
--   Icons.skill('Kakashi', '1_1')                 -- ikon bentuk kedua: Img/UI/Kakashi_skill1_1.png (Kakashi, Minato, Kankuro)
--   Icons.setFrame('CutIn', '{}_CutIn.png')       -- ganti templat nama frame
--   Icons.setDefaultScale('rpf', 0.9)             -- semua rpf jadi 0.9 (kecuali yang ada di scale)
--   Icons.setScale('rpf', 'Chiyo', 0.8)           -- rpf Chiyo diskalakan 0.8
--   Icons.getScale('rpf', 'Chiyo')                -- 0.8
--   Icons.resolve('rpf', 'Madara')                -- 'Obito'
--   Icons.frame('rpf', 'Madara')                  -- 'Obito_rpf.png' (atau frame sendiri kalau tidak ada)
--
-- Teks nama rpf (bisa diubah dari modul Lua lain sebelum match):
--   Icons.setText({ font = 'Fonts/Foo.ttf', size = 24, color = {255,255,0}, glow = false })
--   Icons.setStrip({'Sage', 'Rikudo', 'Immortal'})   -- ganti daftar kata yang dibuang
--   Icons.setName('MadaraRikudo', 'Madara')          -- teks khusus satu unit (nil = hapus)
--   Icons.name('SageNaruto')                         -- 'Naruto' (teks yang tampil di laporan kill)
--
local IconsHook = {}

local config = {
    rp = {
        -- Dimuat dari FILE: Img/Report/<Hero>_rp.png (bind tetap berlaku).
        -- Kalau file tidak ada, dipakai frame plist `frame` di bawah. path = '' untuk plist saja.
        path = 'Img/Report/{}_rp.png',
        frame = '{}_rp.png',
        file = {
            -- Madara = 'MadaraEdo_rp.png',
        },
        bind = {
              ZabuzaET = 'Zabuza',
              InoWar = 'Ino',
              KonanRvp = 'Konan',
              LeeRvp = 'RockLee',
              Zetsu2 = 'Zetsu',
            -- Madara = 'Obito',
        },
        defaultScale = 0.8,
        scale = {
 --           Chiyo = 0.5,
        },
    },
    rpf = {
        frame = '{}_rpf.png',
        file = {},
        bind = {
            TobiMasked = 'Tobi',
            ZabuzaET = 'Zabuza',
            Zetsu2 = 'Zetsu',
            LeeRvp = 'RockLee',
},
        defaultScale = 0.8,
        scale = {},

        -- Gaya TEKS nama hero di laporan kill (dulu hard-coded di HudLayer.cpp)
        text = {
            font = 'Fonts/Roboto-Medium.ttf',   -- ganti font: taruh .ttf di Resources/Fonts lalu tulis path-nya
            size = 21,
            color = {255, 255, 255},            -- warna teks {r, g, b}
            glow = {                            -- glow = false untuk mematikan
                color = {138, 90, 32},
                blur = 5,
                intensity = 0.8,                -- 0..1
            },
            -- Kata yang DIBUANG dari nama (peka huruf besar/kecil):
            --   SageNaruto -> Naruto, SageJiraiya -> Jiraiya, SageKabuto -> Kabuto,
            --   ObitoRikudo -> Obito, RikudoNaruto -> Naruto
            strip = {'Sage', 'Rikudo', 'Immortal', '8Gates', '2', 'ET', 'SC', 'War', 'Rvp', },
            -- Teks khusus per unit (mengalahkan semuanya), mis. MadaraRikudo = 'Madara (Rikudo)'
            names = {
                -- Madara = 'Uchiha Madara',
            },
        },
    },
    CutIn = {
        frame = '{}_CutIn.png',
        file = {},
        bind = {},
        defaultScale = 0.8,
        scale = {
            Chiyo = 0.5,
            },
    },
    -- Avator dan small hanya mendukung frame / file / bind (tanpa skala)
    Avator = {
        frame = '{}_avator.png',
        file = {},
                bind = {
            TobiMasked = 'Tobi',
            InoWar = 'Ino',
            KonanRvp = 'Konan',
            LeeRvp = 'Lee',
            ZabuzaET = 'Zabuza',
            Zetsu2 = 'Zetsu',
},
},
    small = {
        -- Dimuat dari FILE (seperti half.png): Img/Result/<Hero>_small.png.
        -- Kalau file tidak ada, dipakai frame plist `frame` di bawah. path = '' untuk plist saja.
        path = 'Img/Result/{}_small.png',
        frame = '{}_small.png',
        file = {},
                bind = {
--            TobiMasked = 'Tobi',
            KonanRvp = 'Konan',  
            InoWar = 'Ino',
            LeeRvp = 'Lee',
            ZabuzaET = 'Zabuza',
            Zetsu2 = 'Zetsu',
    },
    defaultScale = 1.1,
},
    skill = {
        -- Dimuat dari FILE: Img/UI/<Hero>_skill<1..5>.png ("{}" = hero, "{n}" = nomor skill).
        -- Kalau file tidak ada, dipakai frame plist `frame` di bawah. path = '' untuk plist saja.
        path = 'Img/UI/{}_skill{n}.png',
        frame = '{}_skill{n}.png',
        file = {
--             Zabuza = 'TsunadeHokage_skill{1}.png',   -- templat frame plist lengkap (wajib memuat {n})
        },
        bind = {
 --           TobiMasked = 'Obito',
            InoWar = 'Ino',
            Zetsu2 = 'Zetsu',
        },
    },
}

if not Icons then
    log('[Icons] tabel native Icons tidak ditemukan, binding gambar tidak terkirim ke C++')
else
    Icons.setAll(config)
end

return IconsHook
