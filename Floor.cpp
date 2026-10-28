#include "Floor.h"
#include "Engine/Model.h"
#include "Engine/csvReader.h"

#include <cmath>

namespace
{
	using std::vector;
	const char* MAP_FILE = "map.csv";
	const int FLOOR_TILE = 1;   // 床として描画するマスの値
	const XMFLOAT3 FLOOR_OFFSET = { 5.0f, 0.0f, 0.0f };  // ここを変えると床の高さを調整できる
}


Floor::Floor(GameObject* parent)
	: GameObject(parent, "Floor"), hFloor_(-1), mapWidth_(0), mapHeight_(0)
{
	CsvReader csvData;
	csvData.Load(MAP_FILE);   // 戻り値が bool の場合は if (!csvData.Load(...)) で判定してください

	mapWidth_ = csvData.GetWidth();
	mapHeight_ = csvData.GetHeight();

	// 読み込み失敗（サイズ不正）の場合は空のマップにして終了
	if (mapWidth_ <= 0 || mapHeight_ <= 0)
	{
		mapWidth_ = 0;
		mapHeight_ = 0;
		return;
	}

	// 配列のサイズを確保
	mapData_ = vector<vector<int>>(mapHeight_, vector<int>(mapWidth_, 0));

	// CSV からデータの読み込み（GetValue の引数順は (列x, 行y) のはず。転置されたら入れ替える）
	for (int y = 0; y < mapHeight_; y++)
	{
		for (int x = 0; x < mapWidth_; x++)
		{
			mapData_[y][x] = csvData.GetValue(x, y);
		}
	}

	// 描画用 Transform を事前計算（毎フレーム生成しない）
	floorTransforms_.clear();
	for (int y = 0; y < mapHeight_; y++)
	{
		for (int x = 0; x < mapWidth_; x++)
		{
			if (mapData_[y][x] == FLOOR_TILE)
			{
				Transform tr;
				tr.position_ = { (float)x, 0.0f, (float)y };
				floorTransforms_.push_back(tr);
			}
		}
	}
}

void Floor::Initialize()
{
	hFloor_ = Model::Load("Floor.fbx");
}

void Floor::Update()
{
}

void Floor::Draw()
{
	if (hFloor_ < 0) return;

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
	int xIndex = (int)floorf(x + 0.5f);
	int zIndex = (int)floorf(z + 0.5f);

	if (xIndex < 0 || xIndex >= mapWidth_ ||
		zIndex < 0 || zIndex >= mapHeight_)
	{
		return false;
	}

	return mapData_[zIndex][xIndex] == 1;
}