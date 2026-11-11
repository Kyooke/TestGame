#pragma once

#include "Engine/GameObject.h"
#include <vector>

class Floor;
class Wall;

class Player : public GameObject
{
public:
	Player(GameObject* parent);

	void Initialize() override;
	void Update() override;
	void Draw() override;
	void Release() override;
	void SetFloor(Floor* floor) { pFloor_ = floor; }
	void SetWall(Wall* wall)
	{
		pWall_ = wall;
	}

private:
	int hPlayer_;                          // モデルハンドル
	Floor* pFloor_;
	Wall* pWall_;
    XMFLOAT3 position_;
};