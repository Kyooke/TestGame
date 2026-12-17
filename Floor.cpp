#include "Floor.h"
#include "Engine/Model.h"
#include "Engine/CsvReader.h"

#include <cmath>

namespace
{
    constexpr int FLOOR_TILE = 1;
    constexpr float FLOOR_HEIGHT = 0.0f;

    constexpr char MAP_FILE_PATH[] = "map4.csv";
    constexpr char MODEL_FILE_PATH[] = "Floor_3.fbx";
}

Floor::Floor(GameObject* parent)
    : GameObject(parent, "Floor")
{
    LoadMap();
}

void Floor::Initialize()
{
    hFloor_ = Model::Load(MODEL_FILE_PATH);
}

void Floor::Update()
{
}

void Floor::Draw()
{
    // モデルの読み込みに失敗している場合は描画しない
    if (hFloor_ < 0)
    {
        return;
    }

    // 事前に保存した座標情報を使用して描画する
    for (auto& transform : floorTransforms_)
    {
        Model::SetTransform(hFloor_, transform);
        Model::Draw(hFloor_);
    }
}

void Floor::Release()
{
}

// CSVから床の配置情報を読み込む
void Floor::LoadMap()
{
    CsvReader csvData;
    csvData.Load(MAP_FILE_PATH);

    const int width = csvData.GetWidth();
    const int height = csvData.GetHeight();

    // 不正なサイズでのメモリ確保を防ぐ
    if (width <= 0 || height <= 0)
    {
        return;
    }

    mapWidth_ = width;
    mapHeight_ = height;

    mapData_.assign(
        mapHeight_,
        std::vector<int>(mapWidth_, 0)
    );

    floorTransforms_.clear();

    for (int z = 0; z < mapHeight_; z++)
    {
        for (int x = 0; x < mapWidth_; x++)
        {
            mapData_[z][x] = csvData.GetValue(x, z);

            if (mapData_[z][x] != FLOOR_TILE)
            {
                continue;
            }

            // 床の位置は変化しないため事前に保存する
            // 毎フレームの座標生成とマップ走査を省略する
            Transform transform;

            transform.position_ =
            {
                static_cast<float>(x),
                FLOOR_HEIGHT,
                static_cast<float>(z)
            };

            floorTransforms_.push_back(transform);
        }
    }
}

// 指定されたワールド座標に床が存在するか判定する
bool Floor::IsFloorAt(float x, float z) const
{
    const int mapX = static_cast<int>(std::round(x));
    const int mapZ = static_cast<int>(std::round(z));

    // マップ範囲外へのアクセスを防ぐ
    if (mapX < 0 || mapX >= mapWidth_ ||
        mapZ < 0 || mapZ >= mapHeight_)
    {
        return false;
    }

    return mapData_[mapZ][mapX] == FLOOR_TILE;
}