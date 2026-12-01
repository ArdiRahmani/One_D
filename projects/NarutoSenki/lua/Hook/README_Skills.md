# Skills.lua — skill/summon baru + master baru

Sebelumnya beberapa skill hanya bekerja untuk hero tertentu karena nama dicek hardcode di C++
(possession `Shintenshin` hanya Ino, `KageHand`/`KageBom` hanya Shikamaru, `Susano` hanya Itachi).
Sekarang bisa di-bind dari Lua di `lua/Hook/Skills.lua`:

```lua
local list = {
    Shinteshin2 = { 'Shintenshin', 'InoWar' },          -- possession Ino, pemilik InoWar
    Kage2       = { 'Kage', 'Shikaku', 'KageHand2' },   -- Kage milik Shikaku, memanggil KageHand2
    KageHand2   = { 'KageHand', 'Shikaku' },            -- KageHand milik Shikaku
    IndraSusano = { 'ItachiSusano', 'Indra' },          -- Susano milik Indra
    KageBom2    = { 'KageBom', 'ShikamaruWar' },        -- KageBom milik ShikamaruWar
}
```

Format `[nama_baru] = { skill_acuan, master, rantai }`:

| Posisi | Arti | Wajib |
|---|---|---|
| 1 `skill_acuan` | skill yang ditiru | ya |
| 2 `master` | hero pemilik baru (dianggap pemilik asli skill acuan) | tidak |
| 3 `rantai` | monster lanjutan yang dipanggil (pemanggil seperti Kage) | tidak |
| `owner = 'X'` | paksa hero acuan master bila skill acuan tidak dikenal | tidak |

## Yang terjadi otomatis

| Tabel native | Isi | Dipakai untuk |
|---|---|---|
| `CloneSkill[nama_baru] = skill_acuan` | identitas skill | hit, kredit kill, HP bar, `Monster::initAction`, trap `KageBom` |
| `CloneBullet`, `CloneMon`, `CloneMonAI` | `nama_baru = skill_acuan` | spawn peluru / spawn monster / AI per-tick |
| `CloneMaster[master] = hero_asli` | `Shikaku = Shikamaru`, `InoWar = Ino`, `Indra = Itachi` | semua pengecekan nama hero pemilik |
| `CloneChain[nama_baru] = rantai` | `Kage2 = KageHand2` | `Monster::setAI` cabang Kage memanggil `setMon(rantai)` (default `KageHand`) |

Hero acuan tiap skill (tabel `OWNER` di `Skills.lua`): `Shintenshin→Ino`, `Kage/KageHand/KageHands/KageBom/QuanRen→Shikamaru`, `ItachiSusano→Itachi`.

## Titik C++ yang kini ikut alias

* **Ino / possession:** `CharacterBase::onHurt` (cabang Shintenshin), guard `_controller` di `CharacterBase` (mati/lepas),
  `HPBar` (kredit kill), `GameOver`, `Ino.hpp`, `LuaHero::releaseControlledHeroes`.
* **Shikamaru:** `onHurt` ct_hit (KageHand / QuanRen / KageBom), `lostBlood`, `Monster::setResume`,
  `Shikamaru::onSetTrap("KageBom")`, `HPBar` (pengecualian slayer KageHand/KageHands).
* **Itachi / Susano:** `disableDebuff`, flip Susano, serang bersama (`SKILL2`), loop mon `ItachiSusano`.

## KageBom untuk hero mana pun

`<e type="setTrap">KageBom</e>` (dan alias-nya, mis. `KageBom2`) sekarang ditangani `CharacterBase::setTrap` →
`CharacterBase::createTrapOnEnemies`, jadi **tidak perlu lagi class Shikamaru**. Syarat:

* Plist aksi hero itu memanggil `setTrap` dengan nama `KageBom` (atau alias) + resource trap-nya ada.
* Hero C++ biasa / CloneAI: cukup itu. Alias nama lain (mis. `Prison`) lewat entri `Skills.lua`:
  `Prison = { 'KageBom' }` (tanpa master pun tangkapannya jalan, karena cek hit memakai identitas skill).
* Hero Lua (LuaAI): bisa juga memanggil langsung dari script:
  `self:setTrap('KageBom')` atau `self:createTrapOnEnemies('KageBom'[, range])` → jumlah trap.
* Efek tangkap (`hardHurt 3000`) dan `Monster::setResume` mengikuti identitas skill KageBom, bukan nama master.

## Yang tetap harus kamu siapkan

1. **Resource** `Resources/Unit/...` untuk nama baru (`Shinteshin2`, `Kage2`, `KageHand2`, `KageBom2`, `IndraSusano`) —
   sprite, plist, XML.
2. **AI hero master** (`InoWar`, `Shikaku`, `Indra`, `ShikamaruWar`) lewat `CloneAI` / `LuaAI`, mis.
   `InoWar = 'Ino'`, `ShikamaruWar = 'Shikamaru'` (`lua/Hook/CloneAI.lua`).
3. **Plist aksi hero master** memanggil nama baru (`setBullet "Shinteshin2"`, `setMon "Kage2"`, trap `"KageBom2"`).

## Dari Lua lain

```lua
local Skills = require 'Hook.Skills'
Skills.set('KageBom2', { 'KageBom', 'ShikamaruWar' })
Skills.remove('KageBom2')
```

## Batasan

* Satu tingkat (tidak berantai). Nama peka huruf besar/kecil.
* Satu master hanya boleh menunjuk satu hero acuan (`Shikaku` tidak bisa sekaligus Shikamaru dan Itachi).
* Logika yang membandingkan nama skill di luar daftar di atas tidak ikut berubah.
