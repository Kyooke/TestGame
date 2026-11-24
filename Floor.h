#pragma once

#include "Engine/GameObject.h"
#include "Engine/Transform.h"

#include <vector>

class Floor : public GameObject
{
public:
    Floor(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;
    bool IsFloorAt(float x, float z);
    int GetMapWidth() const { return mapWidth_; }
    int GetMapHeight() const { return mapHeight_; }
private:
    int hFloor_;
    int mapWidth_, mapHeight_;
    std::vector<std::vector<int>> mapData_;
    std::vector<std::vector<int>> mapObj_;
    std::vector<Transform> floorTransforms_;
};