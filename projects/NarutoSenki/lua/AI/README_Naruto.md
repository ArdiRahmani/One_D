# Naruto.lua — AI Naruto versi Lua

Port 1:1 dari `Classes/Core/Shinobi/Naruto.hpp`. Satu script untuk **tiga bentuk**:

| `self.name`    | perform               | changeAction / resumeAction | createClone            |
|----------------|-----------------------|-----------------------------|------------------------|
| `Naruto`       | `perform_Naruto`      | mode Kyuubi                 | `NarutoClone`          |
| `SageNaruto`   | `perform_SageNaruto`  | mode Sage                   | `SageNarutoClone`      |
| `RikudoNaruto` | `perform_RikudoNaruto`| mode Rikudo                 | `RikudoNarutoClone`, atau Kurama saat `cloneTime == 9` |

Nama lain: `perform` memakai bentuk Naruto, hook lain tidak melakukan apa-apa
(sama seperti `match_char_exp3` di C++ yang tidak cocok).

## 1. Pasang file

Letakkan di proyek (path sama dengan isi zip):

```
lua/AI/Naruto.lua
Classes/Core/LuaHero.hpp      <- binding tambahan, WAJIB diganti
Classes/Core/Provider.hpp     <- bypass LuaAI untuk klon, WAJIB diganti
```

Lalu **kompilasi ulang** proyek (ada perubahan C++).

## 2. Bind unit ke script

Edit `lua/Hook/LuaAI.lua`:

```lua
local list = {
    -- Naruto asli memakai AI Lua (ketiga bentuk harus didaftarkan semua)
    Naruto       = 'Naruto',
    SageNaruto   = 'Naruto',
    RikudoNaruto = 'Naruto',
}
```

Cukup daftarkan bentuk yang ingin dipindah ke Lua. Yang tidak didaftarkan tetap memakai `Naruto.hpp`.

### Unit lain memakai AI Naruto

```lua
Mei = 'Naruto',    -- di LuaAI.lua
```

* Hanya `perform` bentuk Naruto yang berjalan (nama `Mei` tidak cocok dengan 3 bentuk).
* Agar klonnya punya class yang benar, tambahkan juga di `lua/Hook/CloneAI.lua`:
  `Mei = 'Naruto'`.

## 3. Cara kerja klon

```lua
self:createClone(self.name, true)   -- argumen ke-2 `true` = pakai class C++ bawaan
```

`true` membuat `Provider::create` **melewati** binding LuaAI. Tanpa itu, klon bernama `Naruto`
ikut menjadi `LuaHero` yang menjalankan `Naruto.lua` (bukan `NarutoClone`).

Kurama (Rikudo, `cloneTime == 9`) dibuat dengan `self:createSummon('Kurama')`, lalu diberi
`def = 5000`, `isArmored`, `walkSpeed/originSpeed = 320`, `hasArmorBroken = true`.

## 4. Binding tambahan di LuaHero.hpp

| Baru | Fungsi |
|---|---|
| `def` (baca/tulis) | `_defense` (`self.def = self.def + 5000`) |
| `hasArmorBroken` (baca/tulis) | semua unit |
| `spcAttackRangeX3` / `spcAttackRangeY3` | baca, khusus `self` |
| `self:knockDown()` | setara `knockDown()` |
| `unit:resetDefenseValue(v)` | `def = def > v ? def - v : 0` |
| `self:setupSpcSkill1Clone(clone)` | klon memakai SKILL1 versi spc milik pemilik |
| `self:createClone(nama, native)` | `native = true` → abaikan binding LuaAI |

(Properti Kakashi/Hinata — `skillUPBuffValue`, `isSticking`, `revealEnemies`, dst — juga ada di file yang sama.)

## 5. Catatan port

* `_originNAttackType` (private C++) → `self.originNAttackType` (field per-instance Lua).
* `hasTempAttackValue1()` → `self.tempAttackValue1 > 0`.
* `perform_RikudoNaruto`: cabang `canGear03` memang tanpa `return` (sama dengan C++), jadi lanjut ke pencarian flog/tower.
* Animasi: `setAction('knockdown', 'spc4', ...)` untuk set, `setAction('knockdown')` tanpa array untuk mengembalikan ke bawaan.

## 6. Troubleshooting

* Log `[LuaAI] ...` = script gagal dimuat / error runtime; game jatuh balik ke AI C++, tidak crash.
* Error `properti 'def' read-only` / `method tidak ditemukan` → `LuaHero.hpp` versi lama masih terpakai; pastikan sudah diganti dan dikompilasi ulang.
* Klon tidak menyerang / berperilaku seperti Naruto asli → `createClone(..., true)` tidak sampai ke `Provider.hpp`; cek perubahan `bypassLuaAI`.
* Setelah edit script saat game jalan: `LuaAI.reload('Naruto')` (berlaku untuk unit yang dibuat sesudahnya).
