#include "Cpu.h"
#include "Floor.h"
#include "Wall.h"

#include <cmath>
#include <limits>

namespace
{
    const float PI = 3.14f;

    // キャラクターの基本設定
    const float DEFAULT_MOVE_SPEED = 0.05f;
    const float DEFAULT_ROTATE_SPEED = 0.2f;
    const float DEFAULT_HALF_SIZE = 0.125f;

    // 壁との接触を防ぐための余白
    const float COLLISION_MARGIN = 0.02f;

    // 通行可能距離の調査設定
    const float MOVE_CHECK_STEP = 0.1f;
    const float MAX_MOVE_CHECK_DISTANCE = 2.0f;

    // 前方の障害物を確認するための設定
    const float OBSTACLE_CHECK_DISTANCE = 0.6f;
    const float OBSTACLE_CHECK_HALF_ANGLE = PI / 6.0f;
    const int OBSTACLE_CHECK_ANGLES = 5;

    // 障害物回避時の探索設定
    const int AVOID_ANGLE_COUNT = 24;
    const float MIN_AVOID_DISTANCE = 0.1f;

    // 通行可能距離が同程度か判断するための許容値
    const float DISTANCE_TOLERANCE = 0.1f;
}

Cpu::Cpu(GameObject* parent, const std::string& name)
    : GameObject(parent, name),
    directionAngle_(0.0f),
    pFloor_(nullptr),
    pWall_(nullptr),
    avoidTargetAngle_(0.0f),
    isAvoiding_(false),
    moveSpeed_(DEFAULT_MOVE_SPEED),
    rotateSpeed_(DEFAULT_ROTATE_SPEED),
    halfSize_(DEFAULT_HALF_SIZE)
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

// 指定した方向へ移動する
bool Cpu::Move(float angle)
{
    if (pFloor_ == nullptr || pWall_ == nullptr)
    {
        return false;
    }

    const float moveX = sinf(angle) * moveSpeed_;
    const float moveZ = cosf(angle) * moveSpeed_;

    const float previousX = transform_.position_.x;
    const float previousZ = transform_.position_.z;

    float curX = previousX;
    float curZ = previousZ;

    // X軸とZ軸を個別に判定する
    // 片方の方向が壁に阻まれても、もう片方へ移動できる
    if (CanStandAt(curX + moveX, curZ, COLLISION_MARGIN))
    {
        curX += moveX;
    }

    // X方向へ移動した後の位置からZ方向を判定する
    if (CanStandAt(curX, curZ + moveZ, COLLISION_MARGIN))
    {
        curZ += moveZ;
    }

    transform_.position_.x = curX;
    transform_.position_.z = curZ;

    // 実際に座標が変化した場合のみ成功を返す
    return curX != previousX || curZ != previousZ;
}

// 角度を-PIからPIの範囲に収める
float Cpu::NormalizeAngle(float angle)
{
    while (angle > PI)
    {
        angle -= 2.0f * PI;
    }

    while (angle < -PI)
    {
        angle += 2.0f * PI;
    }

    return angle;
}

// 指定した角度へ徐々に旋回する
void Cpu::Rotate(float targetAngle)
{
    // 角度差を正規化することで、
    // 目標方向までの短い旋回方向を求める
    const float difference =
        NormalizeAngle(targetAngle - directionAngle_);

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

    directionAngle_ = NormalizeAngle(directionAngle_);
}

// 指定位置にキャラクターが立てるか判定する
bool Cpu::CanStandAt(float x, float z, float margin)
{
    if (pFloor_ == nullptr || pWall_ == nullptr)
    {
        return false;
    }

    // キャラクターの衝突判定範囲の四隅を取得する
    const float left = x - halfSize_;
    const float right = x + halfSize_;
    const float front = z + halfSize_;
    const float back = z - halfSize_;

    // 四隅すべてに床が存在するか確認する
    const bool isOnFloor =
        pFloor_->IsFloorAt(left, front) &&
        pFloor_->IsFloorAt(right, front) &&
        pFloor_->IsFloorAt(left, back) &&
        pFloor_->IsFloorAt(right, back);

    // 床がない場合は壁の判定を行う必要がない
    if (!isOnFloor)
    {
        return false;
    }

    // 壁との接触を防ぐため、
    // 衝突判定範囲に余白を加えて確認する
    const bool isWall =
        pWall_->IsWallAt(left - margin, front + margin) ||
        pWall_->IsWallAt(right + margin, front + margin) ||
        pWall_->IsWallAt(left - margin, back - margin) ||
        pWall_->IsWallAt(right + margin, back - margin);

    return !isWall;
}

// 指定方向へどこまで移動できるか調べる
float Cpu::CheckMoveDistance(float angle)
{
    // 同じ方向を繰り返し調べるため、
    // 三角関数の計算結果を事前に取得する
    const float directionX = sinf(angle);
    const float directionZ = cosf(angle);

    for (float distance = MOVE_CHECK_STEP;
        distance <= MAX_MOVE_CHECK_DISTANCE;
        distance += MOVE_CHECK_STEP)
    {
        const float checkX =
            transform_.position_.x + directionX * distance;

        const float checkZ =
            transform_.position_.z + directionZ * distance;

        // 移動できない位置が見つかった場合、
        // その一つ手前の距離を返す
        if (!CanStandAt(checkX, checkZ, COLLISION_MARGIN))
        {
            return distance - MOVE_CHECK_STEP;
        }
    }

    return MAX_MOVE_CHECK_DISTANCE;
}

// 正面を中心に左右30度の範囲を調べる
bool Cpu::IsObstacleAhead()
{
    for (int i = 0; i < OBSTACLE_CHECK_ANGLES; i++)
    {
        const float t =
            static_cast<float>(i) /
            (OBSTACLE_CHECK_ANGLES - 1);

        // 左端から右端まで等間隔に調査する
        const float angle =
            directionAngle_ -
            OBSTACLE_CHECK_HALF_ANGLE +
            OBSTACLE_CHECK_HALF_ANGLE * 2.0f * t;

        if (CheckMoveDistance(angle) < OBSTACLE_CHECK_DISTANCE)
        {
            return true;
        }
    }

    return false;
}

// 周囲の通行可能距離を比較して回避方向を決定する
void Cpu::AvoidObstacle()
{
    float bestAngle = directionAngle_;

    // 有効な回避方向がまだ見つかっていない状態
    float bestDistance = -1.0f;

    float bestDeviation =
        (std::numeric_limits<float>::max)();

    // 周囲360度を24方向に分けて調査する
    for (int i = 0; i < AVOID_ANGLE_COUNT; i++)
    {
        const float offset =
            -PI + (2.0f * PI / AVOID_ANGLE_COUNT) * i;

        const float checkAngle =
            directionAngle_ + offset;

        const float distance =
            CheckMoveDistance(checkAngle);

        // 十分な移動距離がない方向は候補から除外する
        if (distance < MIN_AVOID_DISTANCE)
        {
            continue;
        }

        const float deviation = std::fabs(offset);

        // より長く進める方向を優先する
        // 距離が同程度の場合は、現在の移動方向に近い方を選ぶ
        // 不必要な方向転換を抑えることが目的
        if (distance > bestDistance + DISTANCE_TOLERANCE ||
            (std::fabs(distance - bestDistance) <=
                DISTANCE_TOLERANCE &&
                deviation < bestDeviation))
        {
            bestDistance = distance;
            bestAngle = checkAngle;
            bestDeviation = deviation;
        }
    }

    // 有効な回避方向が見つからない場合は反対方向を向く
    if (bestDistance < 0.0f)
    {
        bestAngle = directionAngle_ + PI;
    }

    avoidTargetAngle_ = NormalizeAngle(bestAngle);
}