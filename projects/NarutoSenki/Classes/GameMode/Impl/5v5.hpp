#pragma once
#include "GameMode/IGameModeHandler.hpp"

class Mode5v5 : public IGameModeHandler
{
public:
	void init()
	{
		CCLOG("Enter 5 VS 5 mode.");

		Cheats = 7; // Pakai layout map & balance CKR yang sama dengan 4 vs 4
		gd.isHardCore = true;
		gd.use4v4SpawnLayout = true;
	}

	void onInitHeros()
	{
		initHeros(5, 5);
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
