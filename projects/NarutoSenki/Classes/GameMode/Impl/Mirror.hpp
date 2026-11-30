#pragma once
#include "GameMode/IGameModeHandler.hpp"

/**
 * Mirror 3 VS 3
 *
 * Tim pemain (player + 2 rekan) dan tim musuh boleh berisi hero yang SAMA.
 *   Tim pemain : Naruto, Sakura, Sasuke
 *   Tim musuh  : Naruto, Sakura, Kakashi   <- slot musuh yang dipilih sendiri
 *
 * Aturan:
 *   - Slot musuh yang dipilih di layar pilih dipakai apa adanya (boleh sama dengan hero tim sendiri).
 *   - Slot musuh yang TIDAK dipilih = cermin hero tim pemain di urutan yang sama
 *     (musuh ke-1 = player, musuh ke-2 = rekan ke-1, musuh ke-3 = rekan ke-2).
 *   - Rekan tim yang tidak dipilih diacak (tidak kembar di dalam satu tim).
 *   - Pilih tim selalu aktif di mode ini (layar pilih menampilkan slot rekan + musuh).
 */
class ModeMirror : public IGameModeHandler
{
private:
	static const int kTeamSize = 3;

public:
	void init()
	{
		CCLOG("Enter Mirror 3 VS 3 mode.");

		gd.isHardCore = true;
	}

	void onInitHeros()
	{
		clearHeroArray();

		Group myGroup;
		Group enemyGroup;
		getRandomGroups(myGroup, enemyGroup);
		setPlayerTeamByGroup(myGroup);
		this->playerGroup = myGroup;

		// ---- Tim pemain: [0] = player, [1..2] = rekan ----
		vector<string> team;

		if (selectLayer->_playerSelect)
		{
			team.push_back(selectLayer->_playerSelect);
		}
		else
		{
			// Pemain tidak memilih: acak, dan simpan supaya bagian lain game ikut membacanya
			_randomPlayerName = getRandomHero();
			selectLayer->_playerSelect = _randomPlayerName.c_str();
			gd.isRandomChar = true;
			team.push_back(_randomPlayerName);
		}

		const char *comSelects[kTeamSize - 1] = {selectLayer->_com1Select, selectLayer->_com2Select};
		for (int i = 0; i < kTeamSize - 1; i++)
		{
			if (comSelects[i])
				team.push_back(comSelects[i]);
			else
				team.push_back(getRandomHeroExceptAll(team));
		}

		// ---- Tim musuh: pilihan layar pilih, atau cermin tim pemain ----
		// takeCustomEnemy() selalu dipanggil untuk tiap slot supaya pilihan lama terhapus.
		vector<string> enemy;
		for (int i = 0; i < kTeamSize; i++)
		{
			string custom = takeCustomEnemy(i);
			enemy.push_back(custom.empty() ? team[i] : custom);
		}

		// ---- Susun urutan: player, rekan, lalu musuh (sama seperti initHeros) ----
		addHero(team[0].c_str(), Role::Player, myGroup);
		for (int i = 1; i < kTeamSize; i++)
			addHero(team[i].c_str(), Role::Com, myGroup);
		for (int i = 0; i < kTeamSize; i++)
			addHero(enemy[i].c_str(), Role::Com, enemyGroup);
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
