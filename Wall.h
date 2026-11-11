#pragma once

#include "Engine/GameObject.h"
#include "Engine/Transform.h"

#include <vector>

class Wall : public GameObject
{
public:
    Wall(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;
    bool IsWallAt(float x, float z);

private:
    int hWall_;
    int wallWidth_, wallHeight_;
    std::vector<std::vector<int>> mapData_;
    std::vector<std::vector<int>> mapObj_;
    std::vector<Transform> floorTransforms_;
};