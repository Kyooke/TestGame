
#pragma once

#include "Engine/GameObject.h"

#include <string>

class Floor;
class Wall;

class Cpu : public GameObject
{
public:
    Cpu(GameObject* parent, const std::string& name = "Cpu");

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    // ==============================
    // 床・壁の設定
    // ==============================

    void SetFloor(Floor* floor)
    {
        pFloor_ = floor;
    }

    void SetWall(Wall* wall)
    {
        pWall_ = wall;
    }

protected:

    // ==============================
    // 共通情報
    // ==============================

    // 移動方向（ラジアン）
    float directionAngle_;

    // 床・壁の情報
    Floor* pFloor_;
    Wall* pWall_;


    // ==============================
    // 移動処理
    // ==============================

    bool Move(float angle);
    void Rotate(float targetAngle);


    // ==============================
    // 衝突判定
    // ==============================

    bool CanStandAt(float x, float z, float margin);


    // ==============================
    // 障害物回避
    // ==============================

    void AvoidObstacle();

    // 指定方向の通行可能距離を調べる
    float CheckMoveDistance(float angle);

    // 前方に障害物があるか確認
    bool IsObstacleAhead();

    // 障害物回避時の目標角度
    float avoidTargetAngle_;

    // 障害物回避中か
    bool isAvoiding_;


private:

    // ==============================
    // 移動設定
    // ==============================

    float moveSpeed_;
    float rotateSpeed_;
    float halfSize_;
};
