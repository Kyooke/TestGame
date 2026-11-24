#pragma once
#include "Engine\\GameObject.h"

class Floor;
class Player;
class Enemy;
class Wall;
class Ally;

class PlayScene :
    public GameObject
{
public:
    PlayScene(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

private:
	Floor* pFloor_;
	Player* pPlayer_;
    Enemy* pEnemy_;
    Wall* pWall_;
	Ally* pAlly_;
};

