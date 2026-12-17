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

    // 指定した座標に壁が存在するか判定する
    bool IsWallAt(float x, float z) const;

private:
    // CSVから壁の配置情報を読み込む
    void LoadMap();

    // 壁のモデルハンドル
    int hWall_ = -1;

    // マップサイズ
    int wallWidth_ = 0;
    int wallHeight_ = 0;

    // 壁の存在判定に使用するマップ情報
    std::vector<std::vector<int>> mapData_;

    // 毎フレームの座標生成を省略するための描画情報
    std::vector<Transform> wallTransforms_;
};