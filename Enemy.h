#pragma once

#include "Cpu.h"
#include "Engine/Model.h"
#include "BehaviorTree.h"
#include "AStar.h"

#include <memory>
#include <vector>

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
class Enemy : public Cpu
{
public:
    Enemy(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;
    Direction GetRandDir();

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
    int hEnemy_;
    Floor* pFloor_;
	Player* pPlayer_;
    Wall* pWall_;
    int Timer;
	XMFLOAT3 position;
    Direction dir;
    std::unique_ptr<BehaviorTree> behaviorTree_;
    bool CheckSight();
    bool CanSeePlayer();
    NodeStatus ChasePlayer();
    NodeStatus Patrol();
    AStar astar_;
    std::vector<Node> path_;
    int pathIndex_ = 0;
    int pathTimer_ = 0;
    int lostTimer_ = 0;
    bool CanStandAt(float x, float z, float margin);
};