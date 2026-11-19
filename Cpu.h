#pragma once

#include "Engine/GameObject.h"
#include "Engine/Model.h"
#include "BehaviorTree.h"
#include "AStar.h"

#include <memory>
#include <vector>

class Floor;
class Player;
class Wall;

class Cpu : public GameObject
{
public:
    Cpu(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    float directionAngle_;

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

private:
    Floor* pFloor_;
    Player* pPlayer_;
    Wall* pWall_;
};