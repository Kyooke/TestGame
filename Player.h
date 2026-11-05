#pragma once

#include "Engine/GameObject.h"
#include <vector>

class Floor;

class Player : public GameObject
{
public:
	Player(GameObject* parent);

	void Initialize() override;
	void Update() override;
	void Draw() override;
	void Release() override;
	void SetFloor(Floor* floor) { pFloor_ = floor; }
private:
	int hPlayer_;                          // モデルハンドル
	Floor* pFloor_;
    XMFLOAT3 position_;
};