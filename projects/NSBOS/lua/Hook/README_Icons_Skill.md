# Binding Ikon Skill (`Icons.skill`)

Ikon skill 1–5 dimuat dari **file** `Img/UI/<Hero>_skill<n>.png`, bukan dari plist.
Dipakai di dua tempat sekaligus:

- layar pilih hero (`lua/ui/SkillLayer.lua`)
- tombol skill HUD saat battle (`HudLayer.cpp`)

Konfigurasi ada di `lua/Hook/Icons.lua`, blok `skill`.

## Urutan pencarian ikon

1. File hasil **bind**: `Img/UI/<Sumber>_skill<n>.png`
2. File hero sendiri: `Img/UI/<Hero>_skill<n>.png`
3. Frame plist (`<Hero>_skill<n>.png`)

Kalau file tidak ada, game tidak crash dan jatuh ke langkah berikutnya.

## Placeholder

| Placeholder | Diganti dengan |
|-------------|----------------|
| `{}`        | nama hero (atau hero sumber kalau ada bind) |
| `{n}`       | nomor skill 1–5, diisi otomatis |

Satu entri berlaku untuk **skill 1–5 sekaligus**. Tidak perlu ditulis satu per satu.

## Struktur file

```
Resources/
└── Img/
    └── UI/
        ├── Naruto_skill1.png
        ├── Naruto_skill2.png
        ├── Naruto_skill3.png
        ├── Naruto_skill4.png
        ├── Naruto_skill5.png
        ├── Obito_skill1.png
        └── ...
```

## Konfigurasi dasar (`Hook/Icons.lua`)

```lua
skill = {
    path  = 'Img/UI/{}_skill{n}.png',   -- templat path FILE ('' = hanya plist)
    frame = '{}_skill{n}.png',          -- templat frame plist (fallback)
    file  = {},
    bind  = {},
},
```

## Contoh 1: Madara memakai ikon Obito (skill 1–5 sekaligus)

```lua
skill = {
    path  = 'Img/UI/{}_skill{n}.png',
    frame = '{}_skill{n}.png',
    file  = {},
    bind  = {
        Madara = 'Obito',
    },
},
```

Hasilnya Madara memakai:

```
Img/UI/Obito_skill1.png
Img/UI/Obito_skill2.png
Img/UI/Obito_skill3.png
Img/UI/Obito_skill4.png
Img/UI/Obito_skill5.png
```

`Madara_skill1..5.png` tidak perlu dibuat.

## Contoh 2: Banyak hero sekaligus

```lua
bind = {
    Madara        = 'Obito',
    SageNaruto    = 'Naruto',
    RikudoNaruto  = 'Naruto',
    ZabuzaET      = 'Zabuza',
},
```

Satu baris per hero, tanpa menulis nomor skill.

## Contoh 3: Frame plist khusus (`file`)

Kalau ikon dari plist dengan nama frame berbeda, pakai templat lengkap yang **wajib memuat `{n}`**:

```lua
file = {
    Madara = 'MadaraEdo_skill{n}.png',
},
```

`{n}` menjadi 1–5 otomatis. Jangan tulis angka langsung (mis. `MadaraEdo_skill1.png`), karena kelima skill akan memakai nama yang sama.

## Contoh 4: Pakai plist saja (matikan file)

```lua
skill = {
    path  = '',
    frame = '{}_skill{n}.png',
    file  = {},
    bind  = {},
},
```

## Contoh 5: Ganti folder atau nama file

```lua
path = 'Img/SkillIcon/{}_s{n}.png',   -- Img/SkillIcon/Naruto_s1.png ...
```

## Contoh 6: Dari modul Lua lain (sebelum match mulai)

```lua
Icons.setBind('skill', 'Madara', 'Obito')                    -- pasang bind
Icons.setBind('skill', 'Madara', nil)                        -- hapus bind
Icons.setFile('skill', 'Madara', 'MadaraEdo_skill{n}.png')   -- frame plist khusus
```

## Fungsi bantu

```lua
Icons.skill('Madara', 1)        -- 'Img/UI/Obito_skill1.png'  (nil kalau file tidak ada)
Icons.skillFrame('Madara', 1)   -- 'Obito_skill1.png'         (nama frame plist)
Icons.resolve('skill', 'Madara') -- 'Obito'                    (hero sumber)
Icons.has('skill', 'Madara')    -- true kalau ada bind / file
```

## Ikon bentuk kedua (Kakashi, Minato, Kankuro)

Ikon yang berganti di tengah battle ikut memakai file dan binding yang sama.
Namanya memakai tag `1_1` / `2_1` pada posisi `{n}`:

```
Img/UI/Kakashi_skill1_1.png   Img/UI/Kakashi_skill2_1.png
Img/UI/Minato_skill1_1.png    Img/UI/Minato_skill1.png
Img/UI/Kankuro_skill1_1.png
```

Kalau file tidak ada, dipakai frame plist seperti biasa. Binding `Kakashi = 'X'` juga
mengubahnya menjadi `Img/UI/X_skill1_1.png`.

Dipakai oleh `Kakashi.hpp`, `Minato.hpp`, `Element.cpp` (Hiraishin Mark), dan skrip Lua
(`Kakashi.lua`, `Kankuro.lua`, `KabutoSC.lua`) lewat `self:setSkillButtonFrame(slot, nama)`.
Skrip Lua tidak perlu diubah.

## Catatan

- Bind hanya satu langkah (tidak berantai). `A -> B` dan `B -> C` berarti A memakai B, bukan C.
- Nama banner kill-streak dan `Tower` ditolak sebagai unit.
- Skala tidak didukung untuk jenis `skill`. Ukuran PNG sebaiknya sama dengan ikon lama.
- Ubah bind sebelum match dimulai. Setelah itu ikon baru berubah saat `updateSkillButtons()` dipanggil lagi (mis. saat transform).
