#include "Floor.h"
#include "Engine/Model.h"
#include "Engine/csvReader.h"

#include <cmath>

namespace
{
	using std::vector;
}
Floor::Floor(GameObject* parent)
	:hFloor_(-1),mapWidth_(-1),mapHeight_(-1)
{
	CsvReader csvData;
	csvData.Load("map4.csv");
	mapWidth_ = csvData.GetWidth();
	mapHeight_ = csvData.GetHeight();

	// 配列のサイズを確保
	mapData_ = vector<vector<int>>(mapHeight_, vector<int>(mapWidth_, 0));
	mapObj_ = vector<vector<int>>(mapHeight_, vector<int>(mapWidth_, 0));

	// 1. CSV からデータの読み込み
	for (int y = 0; y < mapHeight_; y++)
	{
		for (int x = 0; x < mapWidth_; x++)
		{
			mapData_[y][x] = csvData.GetValue(x, y);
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
	for (int j = 0;j < mapHeight_;j++)
	{
		for (int i = 0;i < mapWidth_;i++)
		{
			if (mapData_[j][i] == 1)
			{
				Transform tr;
				tr.position_ = {i-0.0f,0.0f,j-0.0f};
				Model::SetTransform(hFloor_, tr);
				Model::Draw(hFloor_);
			}
		}
	}
}

void Floor::Release()
{
}

bool Floor::IsFloorAt(float x, float z)
{
	int mapX = static_cast<int>(std::round(x));
	int mapZ = static_cast<int>(std::round(z));

	if (mapX < 0 || mapX >= mapWidth_ ||
		mapZ < 0 || mapZ >= mapHeight_)
	{
		return false;
	}

	return mapData_[mapZ][mapX] == 1;
}
