#include "Wall.h"
#include "Engine/CsvReader.h"
#include "Engine/Model.h"
namespace
{
	using std::vector;
}
Wall::Wall(GameObject* parent)
	:hWall_(-1), wallWidth_(-1), wallHeight_(-1)
{
	CsvReader csvData;
	csvData.Load("Wall4.csv");
	wallWidth_ = csvData.GetWidth();
	wallHeight_ = csvData.GetHeight();

	// 配列のサイズを確保
	mapData_ = vector<vector<int>>(wallHeight_, vector<int>(wallWidth_, 0));
	mapObj_ = vector<vector<int>>(wallHeight_, vector<int>(wallWidth_, 0));

	// 1. CSV からデータの読み込み
	for (int y = 0; y < wallHeight_; y++)
	{
		for (int x = 0; x < wallWidth_; x++)
		{
			mapData_[y][x] = csvData.GetValue(x, y);
		}
	}
}

void Wall::Initialize()
{
	hWall_ = Model::Load("Wall.fbx");
}

void Wall::Update()
{
}

void Wall::Draw()
{
	for (int j = 0;j < wallHeight_;j++)
	{
		for (int i = 0;i < wallWidth_;i++)
		{
			if (mapData_[j][i] == 1)
			{
				Transform tr;
				tr.position_ = { i - 0.0f,1.0f,j - 0.0f };
				Model::SetTransform(hWall_, tr);
				Model::Draw(hWall_);
			}
		}
	}
}

void Wall::Release()
{
}

bool Wall::IsWallAt(float x, float z)
{
	int mapX = (int)floorf(x + 0.5f);
	int mapZ = (int)floorf(z + 0.5f);

	// マップ範囲外なら壁ではない
	if (mapX < 0 || mapX >= wallWidth_ ||
		mapZ < 0 || mapZ >= wallHeight_)
	{
		return false;
	}

	return mapData_[mapZ][mapX] == 1;
}
