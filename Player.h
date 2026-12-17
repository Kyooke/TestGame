#pragma once

#include "Engine/GameObject.h"

class Floor;
class Wall;
class Enemy;

class Player : public GameObject
{
public:
    Player(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    // 移動判定に使用する床情報を設定する
    void SetFloor(Floor* floor)
    {
        pFloor_ = floor;
    }

    // 衝突判定に使用する壁情報を設定する
    void SetWall(Wall* wall)
    {
        pWall_ = wall;
    }

	void SetEnemy(Enemy* enemy)
    {
        if (pEnemy_ != enemy)
        {
            pEnemy_ = enemy;
        }
    }
protected:
    Enemy* GetEnemy() const { return pEnemy_; }

private:
    // プレイヤーの移動処理
    void UpdateMovement();

    // 指定した位置に立てるか判定する
    bool CanStandAt(float x, float z) const;

    // カメラの追従処理
    void UpdateCamera();

#ifdef _DEBUG

    // デバッグ用カメラの操作
    void UpdateDebugCamera();

    // プレイヤーを中心とした水平方向の回転角度
    float cameraAngle_ = 0.0f;

    // 真上からの傾き
    float cameraTilt_ = 0.0f;

#endif

    // プレイヤーのモデルハンドル
    int hPlayer_ = -1;

    // 移動・衝突判定に使用するマップ情報
    Floor* pFloor_ = nullptr;
    Wall* pWall_ = nullptr;
	Enemy* pEnemy_ = nullptr;
};