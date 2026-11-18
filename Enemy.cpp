#include "Enemy.h"
#include "Player.h"
#include "Floor.h"
#include"Wall.h"

#include "BehaviorTree.h"
#include "SelectorNode.h"
#include "SequenceNode.h"
#include "ConditionNode.h"
#include "ActionNode.h"

#include "Engine/Model.h"
#include "Engine/Input.h"

#include <cmath>
#include <ctime>
#include <cstdlib>

namespace
{
    const float MOVE_SPEED = 0.05f;
    const float CHASE_SPEED = 0.1f;
    const float DIR_TIME = 3.0f;
    const int DIR_MAX = 4;
}

Enemy::Enemy(GameObject* parent)
    : GameObject(parent, "Enemy"), pFloor_(nullptr),pPlayer_(nullptr)
{
}

void Enemy::Initialize()
{
    // 現在時刻を種として設定
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    hEnemy_ = Model::Load("Enemy.fbx");

    transform_.position_ = { 2.0f,1.0f,2.0f };
    transform_.scale_ = { 0.5f,0.5f,0.5f };
     Timer = 0;

     // ルートノード
     auto root = std::make_unique<SelectorNode>();

     // 追跡用SequenceNode
     auto chase = std::make_unique<SequenceNode>();

     // Playerが視野内にいるか
     chase->AddChild(
         std::make_unique<ConditionNode>(
             [this]() { return CanSeePlayer(); }
         )
     );

     // Playerを追跡
     chase->AddChild(
         std::make_unique<ActionNode>(
             [this]() { return ChasePlayer(); }
         )
     );

     // 追跡を優先
     root->AddChild(std::move(chase));

     // 追跡できなければ巡回
     root->AddChild(
         std::make_unique<ActionNode>(
             [this]() { return Patrol(); }
         )
     );

     // ビヘイビアツリーを作成
     behaviorTree_ = std::make_unique<BehaviorTree>(
         std::move(root)
     );
}

void Enemy::Update()
{
    if (behaviorTree_ != nullptr)
    {
        behaviorTree_->Update();
    }
}

void Enemy::Draw()
{
    if (hEnemy_ >= 0)
    {
        Model::SetTransform(hEnemy_, transform_);
        Model::Draw(hEnemy_);
    }
}

void Enemy::Release()
{
}

Direction Enemy::GetRandDir()
{

    // 0から9までのランダムな整数を表示
    int r = std::rand() % DIR_MAX;

    switch (r)
    {
    case 0:
        return Direction::UP;
    case 1:
        return Direction::DOWN;
    case 2:
        return Direction::LEFT;
    case 3:
        return Direction::RIGHT;
    }
    return Direction::UP;
}

bool Enemy::CanSeePlayer()
{
    if (CheckSight())
    {
        lostTimer_ = 60;   // 見失ってから1秒間は追跡を続ける
        return true;
    }

    if (lostTimer_ > 0)
    {
        lostTimer_--;
        return true;
    }

    // 巡回に戻るので経路をリセット
    path_.clear();
    pathIndex_ = 0;
    return false;
}

bool Enemy::CheckSight()
{
    if (pPlayer_ == nullptr)
    {
        return false;
    }

    XMFLOAT3 playerPos = pPlayer_->GetPosition();

    // EnemyからPlayerへの方向
    float dx = playerPos.x - transform_.position_.x;
    float dz = playerPos.z - transform_.position_.z;

    // 距離
    float distance = sqrtf(dx * dx + dz * dz);

    // 視認距離
    const float VIEW_DISTANCE = 5.0f;

    if (distance > VIEW_DISTANCE || distance == 0.0f)
    {
        return false;
    }

    // Enemyの正面方向
    float frontX = 0.0f;
    float frontZ = 0.0f;

    switch (dir)
    {
    case Direction::RIGHT:
        frontX = 1.0f;
        break;

    case Direction::LEFT:
        frontX = -1.0f;
        break;

    case Direction::UP:
        frontZ = 1.0f;
        break;

    case Direction::DOWN:
        frontZ = -1.0f;
        break;
    }

    // 正規化
    dx /= distance;
    dz /= distance;

    // 内積による視野角判定
    float dot = frontX * dx + frontZ * dz;

    // 視野角90度(左右45度ずつ)
    if (dot < 0.7071f)
    {
        return false;
    }

    // 壁判定(正規化前の距離を使うので distance をそのまま利用)
    if (pWall_ != nullptr)
    {
        const int steps = static_cast<int>(distance / 0.1f);

        for (int i = 1; i < steps; i++)
        {
            float t = static_cast<float>(i) / steps;

            float checkX = transform_.position_.x + dx * distance * t;
            float checkZ = transform_.position_.z + dz * distance * t;

            if (pWall_->IsWallAt(checkX, checkZ))
            {
                return false;
            }
        }
    }

    return true;
}

// Playerを追跡する処理

NodeStatus Enemy::ChasePlayer()
{
    if (pPlayer_ == nullptr ||
        pFloor_ == nullptr ||
        pWall_ == nullptr)
    {
        return NodeStatus::Failure;
    }

    XMFLOAT3 playerPos = pPlayer_->GetPosition();

    // Playerとの距離
    float playerDx = playerPos.x - transform_.position_.x;
    float playerDz = playerPos.z - transform_.position_.z;

    // 追跡中はプレイヤー側を向く
    if (fabsf(playerDx) > fabsf(playerDz))
    {
        dir = (playerDx > 0) ? Direction::RIGHT : Direction::LEFT;
    }
    else
    {
        dir = (playerDz > 0) ? Direction::UP : Direction::DOWN;
    }

    float playerDistance = sqrtf(
        playerDx * playerDx + playerDz * playerDz
    );

    // Playerに到着したら停止
    if (playerDistance < 0.3f)
    {
        path_.clear();
        pathIndex_ = 0;

        return NodeStatus::Running;
    }

    // 現在位置とゴール位置をマス座標に変換
    int startX = static_cast<int>(std::round(transform_.position_.x));
    int startZ = static_cast<int>(std::round(transform_.position_.z));

    int goalX = static_cast<int>(std::round(playerPos.x));
    int goalZ = static_cast<int>(std::round(playerPos.z));

    // 経路がない、またはゴールが変わったら再計算
    pathTimer_++;

    if (path_.empty() ||
        path_.back().x != goalX ||
        path_.back().z != goalZ)
    {
        path_ = astar_.FindPath(
            pFloor_,
            pWall_,
            startX,
            startZ,
            goalX,
            goalZ
        );

        pathIndex_ = 0;
        pathTimer_ = 0;
    }

    // 経路が見つからなかった
    if (path_.empty())
    {
        return NodeStatus::Running;
    }

    // 現在位置に近い経路ノードを飛ばす
    while (pathIndex_ < static_cast<int>(path_.size()))
    {
        float dx = path_[pathIndex_].x - transform_.position_.x;
        float dz = path_[pathIndex_].z - transform_.position_.z;

        float distance = sqrtf(dx * dx + dz * dz);

        if (distance < 0.05f)
        {
            pathIndex_++;
        }
        else
        {
            break;
        }
    }

    // 経路の最後まで到着
    if (pathIndex_ >= static_cast<int>(path_.size()))
    {
        return NodeStatus::Running;
    }


    // 直線移動できるか確認する
    const float halfSize = 0.125f;
    const float margin = 0.02f;

    auto CanMoveStraight = [&](float targetX, float targetZ)
        {
            float dx = targetX - transform_.position_.x;
            float dz = targetZ - transform_.position_.z;

            float distance = sqrtf(dx * dx + dz * dz);

            // 0.05間隔で直線上を調べる
            int steps = static_cast<int>(std::ceil(distance / 0.05f));

            if (steps < 1)
            {
                steps = 1;
            }

            for (int i = 1; i <= steps; i++)
            {
                float t = static_cast<float>(i) / steps;

                float checkX = transform_.position_.x + dx * t;
                float checkZ = transform_.position_.z + dz * t;

                // キャラクターの四隅が床の上にあるか
                bool isOnFloor =
                    pFloor_->IsFloorAt(checkX - halfSize, checkZ - halfSize) &&
                    pFloor_->IsFloorAt(checkX + halfSize, checkZ - halfSize) &&
                    pFloor_->IsFloorAt(checkX - halfSize, checkZ + halfSize) &&
                    pFloor_->IsFloorAt(checkX + halfSize, checkZ + halfSize);

                // キャラクターの四隅が壁に接触していないか
                bool isWall =
                    pWall_->IsWallAt(checkX - halfSize - margin, checkZ - halfSize - margin) ||
                    pWall_->IsWallAt(checkX + halfSize + margin, checkZ - halfSize - margin) ||
                    pWall_->IsWallAt(checkX - halfSize - margin, checkZ + halfSize + margin) ||
                    pWall_->IsWallAt(checkX + halfSize + margin, checkZ + halfSize + margin);

                if (!isOnFloor || isWall)
                {
                    return false;
                }
            }

            return true;
        };

    // A*の経路上で直線移動できる最も遠いノードを探す
    int targetIndex = pathIndex_;

    for (int i = pathIndex_; i < static_cast<int>(path_.size()); i++)
    {
        if (CanMoveStraight(path_[i].x, path_[i].z))
        {
            targetIndex = i;
        }
    }

    // 飛ばしたノードを経路上で通過済みにする
    pathIndex_ = targetIndex;

    // 選択したノードへ向かう
    XMFLOAT3 nextPosition = transform_.position_;

    float dx = path_[pathIndex_].x - nextPosition.x;
    float dz = path_[pathIndex_].z - nextPosition.z;

    float distance = sqrtf(dx * dx + dz * dz);

    if (distance > 0.001f)
    {
        dx /= distance;
        dz /= distance;

        float moveDistance = (std::min)(CHASE_SPEED, distance);

        nextPosition.x += dx * moveDistance;
        nextPosition.z += dz * moveDistance;
    }

    bool isOnFloor =
        pFloor_->IsFloorAt(nextPosition.x - halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x + halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x - halfSize, nextPosition.z + halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x + halfSize, nextPosition.z + halfSize);

    bool isWall =
        pWall_->IsWallAt(nextPosition.x - halfSize - margin, nextPosition.z - halfSize - margin) ||
        pWall_->IsWallAt(nextPosition.x + halfSize + margin, nextPosition.z - halfSize - margin) ||
        pWall_->IsWallAt(nextPosition.x - halfSize - margin, nextPosition.z + halfSize + margin) ||
        pWall_->IsWallAt(nextPosition.x + halfSize + margin, nextPosition.z + halfSize + margin);

    if (isOnFloor && !isWall)
    {
        transform_.position_ = nextPosition;
    }
    else
    {
        // 移動できなくなったら次回再探索
        path_.clear();
        pathIndex_ = 0;
    }

    return NodeStatus::Running;
}



// ランダム巡回する処理
NodeStatus Enemy::Patrol()
{
    // 既存のランダム移動処理を使う
    XMFLOAT3 nextPosition = transform_.position_;

    Timer++;

    if (Timer >= DIR_TIME * 60)
    {
        dir = GetRandDir();
        Timer = 0;
    }

    switch (dir)
    {
    case Direction::RIGHT:
        nextPosition.x += MOVE_SPEED;
        break;

    case Direction::LEFT:
        nextPosition.x -= MOVE_SPEED;
        break;

    case Direction::UP:
        nextPosition.z += MOVE_SPEED;
        break;

    case Direction::DOWN:
        nextPosition.z -= MOVE_SPEED;
        break;
    }

    if (pFloor_ == nullptr || pWall_ == nullptr)
    {
        return NodeStatus::Failure;
    }

    const float halfSize = 0.125f;

    bool isOnFloor =
        pFloor_->IsFloorAt(nextPosition.x - halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x + halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x - halfSize, nextPosition.z + halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x + halfSize, nextPosition.z + halfSize);

    bool isWall =
        pWall_->IsWallAt(nextPosition.x - halfSize, nextPosition.z - halfSize) ||
        pWall_->IsWallAt(nextPosition.x + halfSize, nextPosition.z - halfSize) ||
        pWall_->IsWallAt(nextPosition.x - halfSize, nextPosition.z + halfSize) ||
        pWall_->IsWallAt(nextPosition.x + halfSize, nextPosition.z + halfSize);

    if (isOnFloor && !isWall)
    {
        transform_.position_ = nextPosition;
    }
    else
    {
        // 動けなければすぐ方向を変える
        dir = GetRandDir();
        Timer = 0;
    }

    return NodeStatus::Running;
}