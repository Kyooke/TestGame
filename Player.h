#pragma once
#include "Engine/GameObject.h"

class Floor;
class Wall;
class Enemy;
class Ally;
class Player : public GameObject
{
public:
    Player(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    void SetFloor(Floor* floor) { pFloor_ = floor; }
    void SetWall(Wall* wall) { pWall_ = wall; }
    void SetEnemy(Enemy* enemy) { pEnemy_ = enemy; }
    void SetAlly(Ally* ally) { pAlly_ = ally; }

protected:
    Enemy* GetEnemy() const { return pEnemy_; }
    Ally* GetAlly() const { return pAlly_; }
    void SetPlayerModel(int model) { hPlayer_ = model; }

private:
    void UpdateMovement();
    bool CanStandAt(float x, float z) const;
    void UpdateCamera();

#ifdef _DEBUG
    void UpdateDebugCamera();

    float cameraAngle_ = 0.0f;
    float cameraTilt_ = 0.0f;
#endif

    int hPlayer_ = -1;

    Floor* pFloor_ = nullptr;
    Wall* pWall_ = nullptr;
    Enemy* pEnemy_ = nullptr;
	Ally* pAlly_ = nullptr;
};