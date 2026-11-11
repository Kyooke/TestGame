#pragma once

#include "Engine/GameObject.h"
#include "Engine/Model.h"

class Floor;
class Player;
class Wall;

enum class Direction
{
    UP,
    DOWN,
	RIGHT,
    LEFT
};
class Enemy : public GameObject
{
public:
    Enemy(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    void SetFloor(Floor* floor)
    {
        pFloor_ = floor;
    }
    void SetPlayer(Player* player)
    {
        pPlayer_ = player;
	}
    void SetWall(Wall* wall)
    {
        pWall_ = wall;
    }
    Direction GetRandDir();
private:
    int hEnemy_ = -1;
    Floor* pFloor_;
	Player* pPlayer_;
    Wall* pWall_;
    int dir_;
    int Timer = 0;
	XMFLOAT3 position;
    Direction dir;
};