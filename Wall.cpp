#include "Wall.h"
#include "Engine/CsvReader.h"
#include "Engine/Model.h"

#include <cmath>

namespace
{
    // CSV上で壁を表す値
    constexpr int WALL_TILE = 1;

    // 壁モデルのY座標
    constexpr float WALL_HEIGHT = 1.0f;

    constexpr char MAP_FILE_PATH[] = "Wall4.csv";
    constexpr char MODEL_FILE_PATH[] = "Wall.fbx";
}

Wall::Wall(GameObject* parent)
    : GameObject(parent, "Wall")
{
    LoadMap();
}

void Wall::Initialize()
{
    hWall_ = Model::Load(MODEL_FILE_PATH);
}

void Wall::Update()
{
}

void Wall::Draw()
{
    // モデルの読み込みに失敗した場合は描画しない
    if (hWall_ < 0)
    {
        return;
    }

    // 読み込み時に保存したTransformを使用して描画する
    for (auto& transform : wallTransforms_)
    {
        Model::SetTransform(hWall_, transform);
        Model::Draw(hWall_);
    }
}

void Wall::Release()
{
}

// CSVから壁の配置情報を読み込む
void Wall::LoadMap()
{
    CsvReader csvData;
    csvData.Load(MAP_FILE_PATH);

    const int width = csvData.GetWidth();
    const int height = csvData.GetHeight();

    // 不正なマップサイズでのメモリ確保を防ぐ
    if (width <= 0 || height <= 0)
    {
        return;
    }

    wallWidth_ = width;
    wallHeight_ = height;

    mapData_.assign(
        wallHeight_,
        std::vector<int>(wallWidth_, 0)
    );

    wallTransforms_.clear();

    for (int z = 0; z < wallHeight_; z++)
    {
        for (int x = 0; x < wallWidth_; x++)
        {
            mapData_[z][x] = csvData.GetValue(x, z);

            if (mapData_[z][x] != WALL_TILE)
            {
                continue;
            }

            // 壁は移動しないため、読み込み時に座標を保存する
            // 毎フレームのマップ走査とTransform生成を省略する
            Transform transform;

            transform.position_ =
            {
                static_cast<float>(x),
                WALL_HEIGHT,
                static_cast<float>(z)
            };

            wallTransforms_.push_back(transform);
        }
    }
}

// ワールド座標から対応するマスを取得し、壁の存在を判定する
bool Wall::IsWallAt(float x, float z) const
{
    const int mapX = static_cast<int>(std::round(x));
    const int mapZ = static_cast<int>(std::round(z));

    // マップ範囲外へのアクセスを防ぐ
    // 範囲外を壁としない既存の仕様を維持する
    if (mapX < 0 || mapX >= wallWidth_ ||
        mapZ < 0 || mapZ >= wallHeight_)
    {
        return false;
    }

    return mapData_[mapZ][mapX] == WALL_TILE;
}