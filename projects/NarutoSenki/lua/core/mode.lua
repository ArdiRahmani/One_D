--
-- Game Mode
--
local gameMode = {
	-- 1 VS 1
	OneVsOne = 0,
	-- 2 VS 2
	TwoVsTwo = 1,
	-- 3 VS 3
	Classic = 2,
	-- 4 VS 4
	FourVsFour = 3,
	-- 5 VS 5
	FiveVsFive = 4,
	-- 3 VS 3
	Clone = 5,
	-- 3 VS 3, hero tim pemain dan musuh boleh sama (menggantikan Deathmatch)
	Mirror = 6,
	-- 3 VS 3
	RandomDeathmatch = 7,
}

return gameMode
