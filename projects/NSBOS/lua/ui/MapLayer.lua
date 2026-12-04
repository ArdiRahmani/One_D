--
-- MapLayer
-- Layar pilih map (dibuka dari SelectLayer setelah tombol Start ditekan).
-- Panah kiri/kanan = ganti map (loop). Pilihan ditampilkan sebagai gambar PNG
-- Img/Maps/<N>.png (N = 1, 2, 3, ...). Tidak ada font / teks lagi: kalau PNG sebuah map
-- tidak ditemukan, yang tampil kosong.
-- Tombol Start = konfirmasi map lalu lanjut ke SelectLayer:onGameStart().
-- Tombol return = kembali ke layar pilih hero.
--

MapLayer = class('MapLayer', function() return display.newLayer() end)

-- Gambar pilihan map. %d = nomor map. Dicoba berurutan, yang pertama ada dipakai.
-- Tambah / ganti templat di sini kalau folder atau nama file Anda berbeda.
local MAP_IMAGES = {
    'Img/Maps/Map%d.png',
}

-- Skala gambar pilihan map (1.0 = ukuran asli PNG)
local MAP_IMAGE_SCALE = 0.60

-- Jarak panah dari tepi gambar (px), dan jarak teks "MapsN/total" di bawah gambar (px)
local ARROW_GAP = 40
local COUNT_GAP = 22
-- Jarak (px) antara tulisan "Maps" dan angka "1/10"
local COUNT_SPACE = 10

-- Teks nomor map di bawah gambar, mis. "Maps1/10"
local COUNT_FONT = 'Fonts/ReggaeOne.ttf'
local COUNT_SIZE = 21

-- Apakah file gambar ada. Semua dibungkus pcall: kalau isFileExist tidak tersedia di binding
-- Lua, dicoba lewat CCTextureCache; error di sini TIDAK boleh membuat layar map gagal terbuka.
local function imageExists(path)
    local ok, r = pcall(function()
        return CCFileUtils:sharedFileUtils():isFileExist(path)
    end)
    if ok and r ~= nil then return r == true end

    local ok2, tex = pcall(function()
        return CCTextureCache:sharedTextureCache():addImage(path)
    end)
    return ok2 and tex ~= nil
end

-- Path PNG pertama yang ada untuk map n, atau nil + daftar path yang dicoba.
local function findMapImage(n)
    local tried = {}
    for _, tpl in ipairs(MAP_IMAGES) do
        local path = string.format(tpl, n)
        if imageExists(path) then
            return path
        end
        tried[#tried + 1] = path
    end
    return nil, table.concat(tried, ', ')
end

-- Jumlah map = jumlah Maps/N.tmx berurutan dari 1 (sama dengan GameLayer::getMapCount)
local function countMaps()
    local ok, n = pcall(function()
        local fu = CCFileUtils:sharedFileUtils()
        local c = 0
        while fu:isFileExist('Maps/' .. (c + 1) .. '.tmx') do c = c + 1 end
        return c
    end)
    if ok and n and n > 0 then return n end
    return 10 -- cadangan kalau pengecekan file tidak tersedia
end

function MapLayer:ctor(selectLayer)
    self._selectLayer = selectLayer
    self._mapCount = countMaps()
    self._current = 1
    self._confirmed = false
    self._ready = false
    self:init()
end

function MapLayer:create(selectLayer) return MapLayer.new(selectLayer) end

function MapLayer:init()
    log('Initial MapLayer')
    local width, height = display.width, display.height

    local bgSprite = display.newSprite('red_bg.png', 0, 0)
    bgSprite:setAnchorPoint(0, 0)
    bgSprite:fullScreen()
    self:addChild(bgSprite, -100)

    local menu_bar_b = display.newSprite('menu_bar2.png')
    menu_bar_b:setAnchorPoint(0, 0)
    menu_bar_b:fullScreen()
    self:addChild(menu_bar_b, 2)

    local menu_bar_t = display.newSprite('menu_bar3.png')
    menu_bar_t:setAnchorPoint(0, 0)
    menu_bar_t:setPosition(0, height - menu_bar_t:getContentSize().height)
    menu_bar_t:fullScreen()
    self:addChild(menu_bar_t, 2)

    local title = display.newSprite('#startmenu_title.png')
    title:setAnchorPoint(0, 0)
    title:setPosition(2, height - title:getContentSize().height - 2)
    self:addChild(title, 3)

    -- gambar / teks pilihan map (hanya tampilan, tidak bisa ditekan); diisi oleh refresh()
    self._mapNode = nil

    -- teks "MapsN/total" di bawah gambar; posisinya diatur di refresh()
    -- dua label terpisah ("Maps" dan "1/10") supaya jaraknya bisa diatur dalam px
    self._countName = ui.newTTFLabel({
        text = 'Maps', font = COUNT_FONT, size = COUNT_SIZE})
    self._countName:setAnchorPoint(0, 0.5)
    self:addChild(self._countName, 5)
    self._countNum = ui.newTTFLabel({
        text = '1/' .. self._mapCount, font = COUNT_FONT, size = COUNT_SIZE})
    self._countNum:setAnchorPoint(0, 0.5)
    self:addChild(self._countNum, 5)

    local prevItem = ui.newImageMenuItem({
        image = 'Img/Prev.png', imageSelected = 'Img/Prev_1.png',
        listener = handler(self, MapLayer.onPrev)})
    prevItem:setScale(0.60)
    local nextItem = ui.newImageMenuItem({
        image = 'Img/Next.png', imageSelected = 'Img/Next_1.png',
        listener = handler(self, MapLayer.onNext)})
    nextItem:setScale(0.60)

    -- posisi panah diatur di refresh() mengikuti lebar gambar map
    self._prevItem = prevItem
    self._nextItem = nextItem
    self:placeArrows(150)

    local menu = ui.newMenu({prevItem, nextItem})
    menu:setPosition(0, 0)
    self:addChild(menu, 5)

    -- tombol Start (posisi sama seperti di SelectLayer): konfirmasi map -> onGameStart.
    -- Baru aktif setelah 0.5 detik supaya ketukan dari tombol Start di SelectLayer
    -- (atau ketukan ganda) tidak langsung melewati pemilihan map.
    local start_btn = ui.newImageMenuItem({
        image = '#start_btn.png',
        listener = handler(self, MapLayer.onConfirm)})
    local smenu = ui.newMenu({start_btn})
    smenu:setAnchorPoint(0, 0)
    smenu:setPosition(width - 40, 36)
    self:addChild(smenu, 5)

    self._ready = false
    self:runAction(transition.sequence({
        CCDelayTime:create(0.5),
        CCCallFunc:create(function() self._ready = true end)
    }))

    self:refresh()

    -- tombol return (sama seperti SkillLayer)
    local return_btn = ui.newImageMenuItem({
        image = display.newSprite('#return_btn.png'),
        listener = handler(self, MapLayer.onCancel)})
    local rmenu = ui.newMenu({return_btn})
    rmenu:setPosition(width - 38, 86)
    self:addChild(rmenu, 5)

    return true
end

-- Taruh panah kiri/kanan `offset` px dari tengah layar dan jalankan animasi goyangnya.
-- Animasi dimulai ulang supaya posisi baru dipakai sebagai titik awal gerak.
function MapLayer:placeArrows(offset)
    local midY = display.height / 2 + 30
    local function place(item, x, dx)
        item:stopAllActions()
        item:setPosition(x, midY)
        local mv = CCMoveBy:create(1, CCPoint(dx, 0))
        item:runAction(CCRepeatForever:create(
                           transition.sequence({mv, mv:reverse()})))
    end
    place(self._prevItem, display.width / 2 - offset, -8)
    place(self._nextItem, display.width / 2 + offset, 8)
end

-- Tampilkan pilihan map saat ini sebagai gambar PNG (tanpa font), panah di luar tepi gambar,
-- dan teks "MapsN/total" di bawah gambar.
-- Dibungkus pcall: kalau gagal, hanya gambarnya yang kosong; layar map tetap bisa dipakai.
function MapLayer:refresh()
    if self._mapNode then
        pcall(function() self._mapNode:removeFromParentAndCleanup(true) end)
        self._mapNode = nil
    end

    local halfW, halfH = 120, 0   -- tanpa gambar: panah dekat tengah, teks tepat di bawah tengah
    local midY = display.height / 2 + 30

    pcall(function()
        local path = findMapImage(self._current)
        if not path then return end

        local node = display.newSprite(path)
        node:setAnchorPoint(0.5, 0.5)
        node:setScale(MAP_IMAGE_SCALE)
        node:setPosition(display.width / 2, midY)
        self:addChild(node, 5)
        self._mapNode = node

        local size = node:getContentSize()
        halfW = size.width * MAP_IMAGE_SCALE / 2
        halfH = size.height * MAP_IMAGE_SCALE / 2
    end)

    pcall(function() self:placeArrows(halfW + ARROW_GAP) end)

    pcall(function()
        self._countNum:setString(self._current .. '/' .. self._mapCount)
        local wName = self._countName:getContentSize().width
        local wNum = self._countNum:getContentSize().width
        local total = wName + COUNT_SPACE + wNum
        local x = display.width / 2 - total / 2        -- gabungan keduanya tetap di tengah
        local y = midY - halfH - COUNT_GAP
        self._countName:setPosition(x, y)
        self._countNum:setPosition(x + wName + COUNT_SPACE, y)
    end)
end

function MapLayer:onPrev()
    audio.playSound('Audio/Menu/confirm.ogg')
    -- Maps1 -> map terakhir
    self._current = (self._current - 2 + self._mapCount) % self._mapCount + 1
    self:refresh()
end

function MapLayer:onNext()
    audio.playSound('Audio/Menu/confirm.ogg')
    -- map terakhir -> Maps1
    self._current = self._current % self._mapCount + 1
    self:refresh()
end

function MapLayer:onCancel()
    if self._confirmed then return end
    audio.playSound('Audio/Menu/cancel.ogg')
    director.popScene()
end

-- Map terpilih: simpan (dibaca C++ GameLayer::initTileMap), kembali ke
-- SelectLayer lalu teruskan ke tujuan asli (SelectLayer:onGameStart).
function MapLayer:onConfirm()
    if self._confirmed or not self._ready then return end
    self._confirmed = true

    save.integer('selectedMap', self._current)
    audio.playSound('Audio/Menu/confirm.ogg')

    local selectLayer = self._selectLayer
    director.popScene()
    if selectLayer then selectLayer:onGameStart() end
end
