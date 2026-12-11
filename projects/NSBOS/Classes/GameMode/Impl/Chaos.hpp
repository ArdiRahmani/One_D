#pragma once
#include "GameMode/IGameModeHandler.hpp"

// Chaos Mode: 10 VS 10.
// Pemain memilih hero sendiri; 9 rekan tim dan 10 musuh diacak (tanpa duplikat selama pool cukup).
class ModeChaos : public IGameModeHandler
{
public:
	void init()
	{
		CCLOG("Enter Chaos (10 VS 10) mode.");

		Cheats = 7; // layout map & balance CKR sama seperti 4 vs 4 / 5 vs 5
		gd.isHardCore = true;
		gd.use4v4SpawnLayout = true;
	}

	void onInitHeros()
	{
		initHeros(10, 10);
	}

	void onGameStart()
	{
	}

	void onGameOver()
	{
	}

	void onCharacterInit(CharacterBase *c)
	{
	}

	void onCharacterDead(CharacterBase *c)
	{
	}

	void onCharacterReborn(CharacterBase *c)
	{
	}
};
