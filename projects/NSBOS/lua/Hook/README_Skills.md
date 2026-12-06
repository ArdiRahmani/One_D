# Skills.lua — skill/summon baru + master baru

Sebelumnya beberapa skill hanya bekerja untuk hero tertentu karena nama dicek hardcode di C++
(possession `Shintenshin` hanya Ino, `KageHand`/`KageBom` hanya Shikamaru, `Susano` hanya Itachi).
Sekarang bisa di-bind dari Lua di `lua/Hook/Skills.lua`:

```lua
local Projectile = {                                    -- peluru: CloneSkill + CloneBullet
    ShintenshinEX = { 'Shintenshin', 'Fuu' },           -- AI seperti Shintenshin, owner Fuu
    Shinteshin2   = { 'Shintenshin', 'InoWar' },
}
local Mons = {                                          -- monster: CloneSkill + CloneMon + CloneMonAI (+ CloneChain)
    KageHand2   = { 'KageHand', 'Shikadai' },           -- mekanik KageHand, owner Shikadai
    Kage2       = { 'Kage', 'Shikaku', 'KageHand2' },   -- Kage milik Shikaku, memanggil KageHand2
    IndraSusano = { 'ItachiSusano', 'Indra' },
}
```

Owner cukup ditulis sebagai nama hero baru; **tidak perlu menyebut owner asli** (Ino/Shikamaru/Itachi) dan owner
**tidak menjadi alias** hero asli. `CloneOwner.set(owner, skill_acuan)` hanya mendaftarkan owner sebagai pemilik skill itu;
pengecekan C++ memakai `OwnerRegistry::is(nama, HeroAsli, {skill...})`.

Format `[nama_baru] = { skill_acuan, owner, rantai }`:

| Posisi | Arti | Wajib |
|---|---|---|
| 1 `skill_acuan` | skill yang ditiru | ya |
| 2 `owner` | hero pemilik baru (dianggap pemilik asli skill acuan, hero asli otomatis) | tidak |
| 3 `rantai` | monster lanjutan yang dipanggil (pemanggil seperti Kage) | tidak |

## Yang terjadi otomatis

| Tabel native | Isi | Dipakai untuk |
|---|---|---|
| `CloneSkill[nama_baru] = skill_acuan` | identitas skill | hit, kredit kill, HP bar, `Monster::initAction`, trap `KageBom` |
| `CloneBullet` (Projectile) / `CloneMon`, `CloneMonAI` (Mons) | `nama_baru = skill_acuan` | spawn peluru / spawn monster / AI per-tick |
| `CloneOwner.set(owner, skill_acuan)` → `OwnerRegistry` | `Fuu` pemilik `Shintenshin`, `Shikadai` pemilik `KageHand` | semua pengecekan hero pemilik (possession, ct_hit, Susano) |
| `CloneChain[nama_baru] = rantai` | `Kage2 = KageHand2` | `Monster::setAI` cabang Kage memanggil `setMon(rantai)` (default `KageHand`) |


## Titik C++ yang kini ikut alias

* **Ino / possession:** `CharacterBase::onHurt` (cabang Shintenshin), guard `_controller` di `CharacterBase` (mati/lepas),
  `HPBar` (kredit kill), `GameOver`, `Ino.hpp`, `LuaHero::releaseControlledHeroes`.
* **Shikamaru:** `onHurt` ct_hit (KageHand / QuanRen / KageBom), `lostBlood`, `Monster::setResume`,
  `Shikamaru::onSetTrap("KageBom")`, `HPBar` (pengecualian slayer KageHand/KageHands).
* **Itachi / Susano:** `disableDebuff`, flip Susano, serang bersama (`SKILL2`), loop mon `ItachiSusano`.

## Yang tetap harus kamu siapkan

1. **Resource** `Resources/Unit/...` untuk nama baru (`Shinteshin2`, `Kage2`, `KageHand2`, `KageBom2`, `IndraSusano`) —
   sprite, plist, XML.
2. **AI hero master** (`InoWar`, `Shikaku`, `Indra`, `ShikamaruWar`) lewat `CloneAI` / `LuaAI`, mis.
   `InoWar = 'Ino'`, `ShikamaruWar = 'Shikamaru'` (`lua/Hook/CloneAI.lua`).
3. **Plist aksi hero master** memanggil nama baru (`setBullet "Shinteshin2"`, `setMon "Kage2"`, trap `"KageBom2"`).

## Dari Lua lain

```lua
local Skills = require 'Hook.Skills'
Skills.set('KageHand2', { 'KageHand', 'Shikadai' }, 'Mons')   -- kind: 'Projectile' | 'Mons' | nil (keduanya)
Skills.remove('KageHand2')
```

## Batasan

* Satu tingkat (tidak berantai). Nama peka huruf besar/kecil.
* Satu owner boleh memiliki banyak skill acuan.
* Logika yang membandingkan nama skill di luar daftar di atas tidak ikut berubah.

## Possession (Shintenshin / Shinteshin2)

Possession berbasis **skill**, bukan hero: korban yang kena peluru bernama `Shintenshin` atau aliasnya
(`Shinteshin2`, `ShintenshinEX`) ditandai `_isPossessed`, dan semua logika lepas/mati/game over/kredit kill
memakai flag itu. Jadi `Shinteshin2 = { 'Shintenshin' }` sudah cukup; hero mana pun yang memakainya (mis. `InoWar`)
tidak perlu AI Ino dan tidak perlu terdaftar sebagai Ino. Stun-lock Kabuto tidak menyalakan flag ini.
Pelepasan otomatis saat durasi habis ada di `Ino::resumeAction`; hero dengan AI lain memanggil
`self:releaseControlledHeroes()` dari `LuaAI` miliknya.
