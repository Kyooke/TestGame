#pragma once

#include "Engine/GameObject.h"
#include "Engine/Model.h"

class Floor;

class Player : public GameObject
{
public:
    Player(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    void SetFloor(Floor* floor)
    {
        pFloor_ = floor;
    }
    void SetPosition(XMFLOAT3 position)
    {
        position_ = position;
	}
private:
    int hPlayer_ = -1;
    Floor* pFloor_;
    XMFLOAT3 position_;
};