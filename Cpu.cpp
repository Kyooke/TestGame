
#include "Cpu.h"
#include "Floor.h"
#include "Wall.h"

#include <cmath>

namespace
{
    constexpr float PI = 3.14f;
}

Cpu::Cpu(GameObject* parent, const std::string& name)
    : GameObject(parent, name),
    directionAngle_(0.0f),
    avoidTargetAngle_(0.0f),
    isAvoiding_(false),
    pFloor_(nullptr),
    pWall_(nullptr),
    moveSpeed_(0.05f),
    rotateSpeed_(0.1f),
    halfSize_(0.125f)
{
}

void Cpu::Initialize()
{
}

void Cpu::Update()
{
}

void Cpu::Draw()
{
}

void Cpu::Release()
{
}


// ==============================
// 移動処理
// ==============================

// 指定角度に移動する
bool Cpu::Move(float angle)
{
    if (pFloor_ == nullptr || pWall_ == nullptr)
    {
        return false;
    }

    const float margin = 0.02f;

    float moveX = sinf(angle) * moveSpeed_;
    float moveZ = cosf(angle) * moveSpeed_;

    float curX = transform_.position_.x;
    float curZ = transform_.position_.z;

    bool moved = false;

    // X方向だけ試す
    if (CanStandAt(curX + moveX, curZ, margin))
    {
        curX += moveX;
        moved = true;
    }

    // Z方向だけ試す（Xを動かした後の位置から）
    if (CanStandAt(curX, curZ + moveZ, margin))
    {
        curZ += moveZ;
        moved = true;
    }

    transform_.position_.x = curX;
    transform_.position_.z = curZ;

    return moved;
}


// 指定した角度へ徐々に旋回する
void Cpu::Rotate(float targetAngle)
{
    float difference = targetAngle - directionAngle_;

    // 角度差を -PI ～ PI に収める
    while (difference > PI)
    {
        difference -= 2.0f * PI;
    }

    while (difference < -PI)
    {
        difference += 2.0f * PI;
    }

    // 旋回速度以内なら目標角度に合わせる
    if (std::fabs(difference) <= rotateSpeed_)
    {
        directionAngle_ = targetAngle;
    }
    else if (difference > 0.0f)
    {
        directionAngle_ += rotateSpeed_;
    }
    else
    {
        directionAngle_ -= rotateSpeed_;
    }

    // 角度を -PI ～ PI に正規化
    while (directionAngle_ > PI)
    {
        directionAngle_ -= 2.0f * PI;
    }

    while (directionAngle_ < -PI)
    {
        directionAngle_ += 2.0f * PI;
    }
}


// ==============================
// 衝突判定
// ==============================

// 指定位置に立てるか判定する
bool Cpu::CanStandAt(float x, float z, float margin)
{
    if (pFloor_ == nullptr || pWall_ == nullptr)
    {
        return false;
    }

    // 四隅の座標
    float left = x - halfSize_;
    float right = x + halfSize_;
    float front = z + halfSize_;
    float back = z - halfSize_;

    // 四隅すべてに床があるか
    bool isOnFloor =
        pFloor_->IsFloorAt(left, front) &&
        pFloor_->IsFloorAt(right, front) &&
        pFloor_->IsFloorAt(left, back) &&
        pFloor_->IsFloorAt(right, back);

    // 四隅の周囲に壁がないか
    bool isWall =
        pWall_->IsWallAt(left - margin, front + margin) ||
        pWall_->IsWallAt(right + margin, front + margin) ||
        pWall_->IsWallAt(left - margin, back - margin) ||
        pWall_->IsWallAt(right + margin, back - margin);

    return isOnFloor && !isWall;
}


// ==============================
// 障害物回避
// ==============================

// 指定方向の通行可能距離を調べる
float Cpu::CheckMoveDistance(float angle)
{
    const float CHECK_STEP = 0.1f;
    const float CHECK_DISTANCE = 2.0f;

    for (float distance = CHECK_STEP;
        distance <= CHECK_DISTANCE;
        distance += CHECK_STEP)
    {
        float checkX = transform_.position_.x
            + sinf(angle) * distance;

        float checkZ = transform_.position_.z
            + cosf(angle) * distance;

        if (!CanStandAt(checkX, checkZ, 0.02f))
        {
            return distance - CHECK_STEP;
        }
    }

    return CHECK_DISTANCE;
}


// 前方に障害物があるか確認
bool Cpu::IsObstacleAhead()
{
    const float CHECK_DISTANCE = 0.6f;

    // 正面を中心に左右30度まで調べる
    const float HALF_ANGLE = PI / 6.0f;

    const int CHECK_ANGLES = 5;

    for (int i = 0; i < CHECK_ANGLES; i++)
    {
        float t = static_cast<float>(i)
            / (CHECK_ANGLES - 1);

        float angle = directionAngle_
            - HALF_ANGLE + HALF_ANGLE * 2.0f * t;

        if (CheckMoveDistance(angle) < CHECK_DISTANCE)
        {
            return true;
        }
    }

    return false;
}


void Cpu::AvoidObstacle()
{
    const int ANGLE_COUNT = 24;
    const float MIN_DISTANCE = 0.1f;

    float bestAngle = directionAngle_;
    float bestDistance = -1.0f;
    float bestDeviation = 100.0f;

    for (int i = 0; i < ANGLE_COUNT; i++)
    {
        float offset = -PI + (2.0f * PI / ANGLE_COUNT) * i;

        float checkAngle = directionAngle_ + offset;

        float distance = CheckMoveDistance(checkAngle);

        if (distance < MIN_DISTANCE)
            continue;

        float deviation = std::fabs(offset);

        // より長く進める方向を優先
        // 距離が同程度なら、現在の向いている方向に近い方を優先
        if (distance > bestDistance + 0.1f ||
            (std::fabs(distance - bestDistance) <= 0.1f &&
                deviation < bestDeviation))
        {
            bestDistance = distance;
            bestAngle = checkAngle;
            bestDeviation = deviation;
        }
    }

    if (bestDistance < 0.0f)
    {
        bestAngle = directionAngle_ + PI;
    }

    while (bestAngle > PI)
        bestAngle -= 2.0f * PI;

    while (bestAngle < -PI)
        bestAngle += 2.0f * PI;

    avoidTargetAngle_ = bestAngle;
}
