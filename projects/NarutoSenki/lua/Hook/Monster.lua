--
-- CloneMon: monster/summon memakai perilaku (AI spawn) monster lain
--
-- Format:  [nama_monster] = nama_AI
--
-- Contoh: Chibaku = 'JibakuEX' artinya saat C++ memanggil
--     setMon("Chibaku")
-- Monster dibuat dengan nama "Chibaku" (sprite / data / resource tetap dibaca
-- dari Resources/Unit/Chibaku...), tetapi posisi spawn, mode attack / doAI,
-- dan z-order-nya memakai cabang "JibakuEX" di CharacterBase::setMon, setara dengan
--     else if (monName == "JibakuEX") { ... }   -- tapi untuk nama "Chibaku"
--
-- Aturan:
--   * nama_AI harus nama monster yang punya cabang khusus di setMon
--     (Jibaku, JibakuEX, Suiji, Kaiten, ...). Kalau tidak dikenal, monster
--     memakai perilaku bawaan (masuk _monsterArray + doAI), tidak error.
--   * Tidak berantai: Chibaku = 'JibakuEX' dan JibakuEX = 'Jibaku' -> Chibaku tetap JibakuEX.
--   * Berlaku juga untuk setMon yang dipicu dari plist aksi (key "setMon"),
--     karena semuanya lewat CharacterBase::setMon.
--
-- Bisa juga dipanggil dari modul Lua lain sebelum match mulai:
--   CloneMon.set('Chibaku', 'JibakuEX')
--   CloneMon.set('Chibaku', nil)      -- hapus alias
--   CloneMon.resolve('Chibaku')       -- 'JibakuEX'
--
--
-- MonAttack: serangan monster/kugutsu milik master saat master memakai skill (CharacterBase::setMonAttack)
--
-- Format:  [master] = { [nama_unit | '*'] = { [1] = atk, [2] = atk, any = atk } }
--   nama_unit  unit di _monsterArray master (unit "Traps" selalu dilewati); '*' = semua unit
--   [1] / [2]  atk yang dijalankan saat setMonAttack(1) / setMonAttack(2); any = untuk nomor berapa pun
--   atk        'SKILL1' 'SKILL2' 'SKILL3' 'OUGIS1' 'OUGIS2' 'NAttack'
--              atau { 'SKILL1', notBuffed = true }  -> hanya kalau _skillChangeBuffValue unit itu 0
--
-- Master yang terdaftar di sini memakai aturan Lua MENGGANTIKAN cabang hard-coded C++
-- (Kiba / Zetsu / Kankuro / Chiyo). Master yang tidak terdaftar tetap memakai C++.
-- Cabang Itachi/Susano (NAttack saat NATTACK) tidak ikut dan tetap di C++.
--
-- Contoh hero baru:  Kabuto = { ItachiET = { [1] = 'SKILL1', [2] = 'SKILL2' } }
--   -> saat Kabuto memakai skill 1/2, unit ItachiET miliknya menyerang SKILL1/SKILL2.
--
-- Bisa juga dari modul Lua lain sebelum match mulai:
--   MonAttack.set('Kabuto', { ItachiET = { [1] = 'SKILL1', [2] = 'SKILL2' } })
--   MonAttack.remove('Kabuto')
--
local MonsterHook = {}

-- Setara cabang di C++ CharacterBase::setMonAttack
local monAttack = {
    -- Kiba / Zetsu: semua unit miliknya SKILL1, nomor skill berapa pun
    Kiba = { ['*'] = { any = 'SKILL1' } },
    Zetsu = { ['*'] = { any = 'SKILL1' } },
    -- Kankuro: hanya Karasu yang ikut menyerang
    Kankuro = { Karasu = { [1] = 'SKILL1', [2] = 'SKILL2' } },
    KabutoSC = { EdoTensei1 = { [1] = 'SKILL1', [2] = 'SKILL2' } },
    -- Chiyo: Parents; SKILL1 hanya kalau Parents sedang tidak dalam mode buff
    Chiyo = { Parents = { [1] = { 'SKILL1', notBuffed = true }, [2] = 'SKILL2' } },
    -- Tambah master baru di sini, mis. Kabuto = { ItachiET = { [1] = 'SKILL1', [2] = 'SKILL2' } },
}

local list = {
    FakeSageHashirama = 'JibakuEX',
    Jinpachi = 'Jibaku',
    Cyclone = 'JibakuEX',
    Typhoon = 'Jibaku',
    Tiger8Gates = 'Chameleon',
    TigerStream = 'Shoryu',
    Trunk = 'SansyoGreen',
}

if not CloneMon then
    log('[CloneMon] tabel native CloneMon tidak ditemukan, alias AI monster tidak terkirim ke C++')
else
    CloneMon.setAll(list)
end

if not MonAttack then
    log('[MonAttack] tabel native MonAttack tidak ditemukan, aturan serangan monster tidak terkirim ke C++')
else
    MonAttack.setAll(monAttack)
end

return MonsterHook
