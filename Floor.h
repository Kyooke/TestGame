#pragma once
#include "Engine/GameObject.h"
#include <vector>

//テストシーンを管理するクラス
class Floor : public GameObject
{
public:
	//コンストラクタ
	//引数：parent  親オブジェクト（SceneManager）
	Floor(GameObject* parent);

	std::vector<std::vector<int>>GetMapData() { return mapData_; }
	//初期化
	void Initialize() override;

	//更新
	void Update() override;

	//描画
	void Draw() override;

	//開放
	void Release() override;
private:
	std::vector<std::vector<int>>mapData_;
	std::vector<std::vector<int>>mapObj_;

	int hFloor_;
	int mapWidth_;
	int mapHeight_;


};
