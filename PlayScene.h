#pragma once

#include "Engine/GameObject.h"
#include <vector>

class Floor;
class Wall;
class Player;
class Enemy;
class Ally;
class EscapePlayer;
class HunterPlayer;
class TitleScene;

class PlayScene : public GameObject
{
public:
    PlayScene(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

private:
    Floor* pFloor_ = nullptr;
    Wall* pWall_ = nullptr;
    Player* pPlayer_ = nullptr;
    EscapePlayer* pEscapePlayer_ = nullptr;
    HunterPlayer* pHunterPlayer_ = nullptr;
    Enemy* pEnemy_ = nullptr;
	TitleScene* pTitleScene_ = nullptr;

    std::vector<Ally*> allies_;

    static constexpr int ALLY_MAX = 10;
    void UpdateAllyEnemies();
};