#pragma once

#include "Engine/GameObject.h"

#include <string>

class Floor;
class Wall;

// 鬼と逃走者が共通して使用する移動・衝突判定クラス
class Cpu : public GameObject
{
public:
    Cpu(GameObject* parent, const std::string& name = "Cpu");

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    // 床・壁の情報を設定する
    void SetFloor(Floor* floor)
    {
        pFloor_ = floor;
    }

    void SetWall(Wall* wall)
    {
        pWall_ = wall;
    }

protected:
    // 現在の移動方向（ラジアン）
    float directionAngle_;

    // 移動・衝突判定に使用するマップ情報
    Floor* pFloor_;
    Wall* pWall_;

    // 指定方向へ移動し、実際に移動できたかを返す
    bool Move(float angle);

    // 指定した角度へ徐々に旋回する
    void Rotate(float targetAngle);

    // 角度を-PIからPIの範囲に収める
    static float NormalizeAngle(float angle);

    // キャラクターが指定位置に立てるか判定する
    bool CanStandAt(float x, float z, float margin);

    // 周囲を調べて障害物を回避する方向を決定する
    void AvoidObstacle();

    // 指定方向の通行可能距離を調べる
    float CheckMoveDistance(float angle);

    // 前方に障害物があるか確認する
    bool IsObstacleAhead();

    // 障害物回避時の目標角度
    float avoidTargetAngle_;

    // 障害物回避中か
    bool isAvoiding_;

private:
    // 1回の更新で移動する距離
    float moveSpeed_;

    // 1回の更新で旋回する角度
    float rotateSpeed_;

    // 衝突判定に使用するキャラクターの半径相当の幅
    float halfSize_;
};