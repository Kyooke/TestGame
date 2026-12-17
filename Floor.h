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

    // 指定した座標に床が存在するか判定する
    bool IsFloorAt(float x, float z) const;

    // マップサイズを取得する
    int GetMapWidth() const { return mapWidth_; }
    int GetMapHeight() const { return mapHeight_; }

private:
    // CSVからマップ情報を読み込む
    void LoadMap();

    // モデルハンドル
    int hFloor_ = -1;

    // マップサイズ
    int mapWidth_ = 0;
    int mapHeight_ = 0;

    // 床の存在判定に使用するマップ情報
    std::vector<std::vector<int>> mapData_;

    // 描画用の座標情報
    std::vector<Transform> floorTransforms_;
};