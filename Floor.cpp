#include "Floor.h"
#include "Engine/Model.h"
#include "Engine/csvReader.h"

#include <cmath>

namespace
{
    using std::vector;

    const char* MAP_FILE = "map.csv";
    const int FLOOR_TILE = 1;
}

Floor::Floor(GameObject* parent)
    : GameObject(parent, "Floor"),
    hFloor_(-1),
    mapWidth_(0),
    mapHeight_(0)
{
    CsvReader csvData;
    csvData.Load(MAP_FILE);

    mapWidth_ = csvData.GetWidth();
    mapHeight_ = csvData.GetHeight();

    // マップの読み込みに失敗した場合
    if (mapWidth_ <= 0 || mapHeight_ <= 0)
    {
        mapWidth_ = 0;
        mapHeight_ = 0;
        return;
    }

    // マップデータの領域を確保
    mapData_ = vector<vector<int>>(
        mapHeight_, vector<int>(mapWidth_, 0));

    // CSVからマップを読み込む
    for (int y = 0; y < mapHeight_; y++)
    {
        for (int x = 0; x < mapWidth_; x++)
        {
            mapData_[y][x] = csvData.GetValue(x, y);
        }
    }

    // 床の描画位置を作成
    floorTransforms_.clear();

    for (int y = 0; y < mapHeight_; y++)
    {
        for (int x = 0; x < mapWidth_; x++)
        {
            if (mapData_[y][x] == FLOOR_TILE)
            {
                Transform tr;
                tr.position_ = {
                    static_cast<float>(x),
                    0.0f,
                    static_cast<float>(y)
                };

                floorTransforms_.push_back(tr);
            }
        }
    }
}

void Floor::Initialize()
{
    hFloor_ = Model::Load("Floor_3.fbx");
}

void Floor::Update()
{
}

void Floor::Draw()
{
    if (hFloor_ < 0) return;

    // マップにある床をすべて描画
    for (Transform& tr : floorTransforms_)
    {
        Model::SetTransform(hFloor_, tr);
        Model::Draw(hFloor_);
    }
}

void Floor::Release()
{
}

bool Floor::IsFloorAt(float x, float z)
{
    // 座標からマスのインデックスを求める
    int xIndex = static_cast<int>(floorf(x + 0.5f));
    int zIndex = static_cast<int>(floorf(z + 0.5f));

    // マップの範囲外なら床はない
    if (xIndex < 0 || xIndex >= mapWidth_ ||
        zIndex < 0 || zIndex >= mapHeight_)
    {
        return false;
    }

    // 床のあるマスだけtrue
    return mapData_[zIndex][xIndex] == FLOOR_TILE;
}