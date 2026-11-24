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
#include <random>
#include <algorithm>

namespace
{
    const float SEARCH_INTERVAL = 0.05f;
    const float PI = 3.14f;
        
    // 乱数生成器
    std::mt19937& GetRandomEngine()
    {
        static std::mt19937 mt = []
            {
                std::random_device rd;

#ifdef _DEBUG
                // Debug時の設定
                const bool USE_FIXED_SEED = true;

                if (USE_FIXED_SEED)
                {
                    return std::mt19937(12345);
                }
                else
                {
                    return std::mt19937(rd());
                }
#else
                // Release時は強制的にランダム
                return std::mt19937(rd());
#endif
            }();

        return mt;
    }
}

Enemy::Enemy(GameObject* parent)
    : Cpu(parent, "Enemy"),
    pTarget_(nullptr),
    wasChasing_(false),
    currentFrame_(0),
    patrolGoalX_(-1),
    patrolGoalZ_(-1),
    pathIndex_(0),
    lostTimer_(0)
{
}

void Enemy::SetFloor(Floor* floor)
{
    if (floor == nullptr)
    {
        return;
    }

    Cpu::SetFloor(floor);

    int width = floor->GetMapWidth();
    int height = floor->GetMapHeight();

    lastVisitedFrame_.assign(
        height,
        std::vector<int>(width, -1)
    );

    currentFrame_ = 0;
}

void Enemy::Initialize()
{
    hEnemy_ = Model::Load("Enemy.fbx");

    transform_.position_ = { 2.0f,1.0f,2.0f };
    transform_.scale_ = { 0.5f,0.5f,0.5f };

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
    // 巡回履歴を更新
    UpdatePatrolHistory();

    // 追跡対象の移動情報を更新
    UpdateTargetInfo();

    // ビヘイビアツリーを実行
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

void Enemy::UpdatePatrolHistory()
{
    currentFrame_++;

    int x = static_cast<int>(
        std::round(transform_.position_.x)
        );

    int z = static_cast<int>(
        std::round(transform_.position_.z)
        );

    int width = pFloor_->GetMapWidth();
    int height = pFloor_->GetMapHeight();

    if (x < 0 || x >= width || z < 0 || z >= height)
    {
        return;
    }

    if (pFloor_->IsFloorAt(
        static_cast<float>(x),
        static_cast<float>(z)))
    {
        lastVisitedFrame_[z][x] = currentFrame_;
    }
}

bool Enemy::CheckSight()
{
    const float VIEW_DISTANCE = 5.0f;

    // 最も近い逃走者を探す
    GameObject* nearestTarget = nullptr;
    float nearestDistance = VIEW_DISTANCE;

    // 全ての追跡対象を確認
    for (GameObject* target : targets_)
    {
        if (target == nullptr)
        {
            continue;
        }

        XMFLOAT3 targetPos = target->GetPosition();

        float dx = targetPos.x - transform_.position_.x;
        float dz = targetPos.z - transform_.position_.z;

        float distance = sqrtf(dx * dx + dz * dz);

        // 視認距離の判定
        if (!IsInViewDistance(distance))
        {
            continue;
        }

        // 方向を正規化
        dx /= distance;
        dz /= distance;

        // 視野角の判定
        if (!IsInViewAngle(dx, dz))
        {
            continue;
        }

        // 壁の判定
        if (IsBlockedByWall(dx, dz, distance))
        {
            continue;
        }

        // 最も近い相手を記録
        if (distance < nearestDistance)
        {
            nearestDistance = distance;
            nearestTarget = target;
        }
    }

    // 見つかった場合だけ追跡対象を更新
    if (nearestTarget != nullptr)
    {
        pTarget_ = nearestTarget;
        return true;
    }

    return false;
}

bool Enemy::CanSeePlayer()
{
    // 視界内に追跡対象がいるか確認
    if (CheckSight())
    {
        lostTimer_ = 60;
        wasChasing_ = true;
        return true;
    }

    // 見失っても一定時間は追跡を続ける
    if (lostTimer_ > 0)
    {
        lostTimer_--;
        wasChasing_ = true;
        return true;
    }

    // 完全に見失った場合
    if (wasChasing_)
    {
        ResetChase();
    }

    return false;
}

// Playerを追跡する処理

NodeStatus Enemy::ChasePlayer()
{
    if (pTarget_ == nullptr || pFloor_ == nullptr || pWall_ == nullptr)
    {
        return NodeStatus::Failure;
    }

    // 追跡対象の予測位置を取得
    XMFLOAT3 playerPos = GetPredictedTargetPosition();

    // Playerとの距離
    float playerDx = playerPos.x - transform_.position_.x;
    float playerDz = playerPos.z - transform_.position_.z;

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

    // 追跡経路を更新
    UpdateChasePath(playerPos);

    // 経路が見つからなかった
    if (path_.empty())
    {
        return NodeStatus::Running;
    }

    // 経路に沿って移動
    MoveAlongPath();

    return NodeStatus::Running;
}

NodeStatus Enemy::Patrol()
{
    if (pFloor_ == nullptr || pWall_ == nullptr)
    {
        return NodeStatus::Failure;
    }

    // 巡回目的地がなければ選択
    if (path_.empty() || pathIndex_ >= static_cast<int>(path_.size()))
    {
        if (!SelectPatrolGoal())
        {
            return NodeStatus::Running;
        }
    }

    // 現在の目的地
    const Node& target = path_[pathIndex_];

    float dx = static_cast<float>(target.x) - transform_.position_.x;
    float dz = static_cast<float>(target.z) - transform_.position_.z;

    float distance = std::sqrt(dx * dx + dz * dz);

    // 目的地に到着したら次のマスへ
    if (distance < 0.1f)
    {
        pathIndex_++;

        // 経路の最後まで到着
        if (pathIndex_ >= static_cast<int>(path_.size()))
        {
            path_.clear();
            patrolGoalX_ = -1;
            patrolGoalZ_ = -1;
        }

        return NodeStatus::Running;
    }

    // 目的地の方向を計算
    float targetAngle = std::atan2(dx, dz);

    // 目的地までの方向に進める距離を確認
    float moveDistance = CheckMoveDistance(targetAngle);

    // 目的地への移動が難しい場合は経路を再探索
    if (moveDistance < 0.3f)
    {
        ResetPatrolPath();
        return NodeStatus::Running;
    }

    // 巡回経路に沿って移動
    MoveAlongPatrolPath(targetAngle);

    return NodeStatus::Running;
}

bool Enemy::SelectPatrolGoal()
{
    if (pFloor_ == nullptr || pWall_ == nullptr)
        return false;

    // 現在位置をマス座標に変換
    int currentX = static_cast<int>(
        std::round(transform_.position_.x)
        );

    int currentZ = static_cast<int>(
        std::round(transform_.position_.z)
        );

    // 巡回目的地の候補を取得
    std::vector<std::pair<int, int>> candidates =
        GetPatrolCandidates(currentX, currentZ);

    // 候補から巡回目的地を決定
    return TrySetPatrolGoal(
        candidates,
        currentX,
        currentZ
    );
}

void Enemy::UpdateTargetInfo()
{
    // 追跡対象ごとの移動速度を計算
    for (GameObject* target : targets_)
    {
        if (target == nullptr)
        {
            continue;
        }

        // 対象ごとの移動情報を取得
        TargetInfo& info = targetInfos_[target];

        XMFLOAT3 currentPosition = target->GetPosition();

        if (info.initialized)
        {
            // 前フレームからの移動量を計算
            info.velocity.x =
                currentPosition.x - info.previousPosition.x;

            info.velocity.y =
                currentPosition.y - info.previousPosition.y;

            info.velocity.z =
                currentPosition.z - info.previousPosition.z;
        }
        else
        {
            // 初回は位置だけ保存
            info.initialized = true;
            info.velocity = { 0.0f, 0.0f, 0.0f };
        }

        // 現在位置を保存
        info.previousPosition = currentPosition;
    }
}

bool Enemy::IsInViewDistance(float distance)
{
    const float VIEW_DISTANCE = 5.0f;

    return distance > 0.0f && distance <= VIEW_DISTANCE;
}

bool Enemy::IsInViewAngle(float dx, float dz)
{
    // Enemyの正面方向
    float frontX = sinf(directionAngle_);
    float frontZ = cosf(directionAngle_);

    // 内積による視野角判定
    float dot = frontX * dx + frontZ * dz;

    // 左右45度以内
    return dot >= 0.7071f;
}

bool Enemy::IsBlockedByWall(
    float dx,
    float dz,
    float distance)
{
    if (pWall_ == nullptr)
    {
        return false;
    }

    const int steps = static_cast<int>(distance / 0.1f);

    for (int i = 1; i < steps; i++)
    {
        float t = static_cast<float>(i) / steps;

        float checkX =
            transform_.position_.x + dx * distance * t;

        float checkZ =
            transform_.position_.z + dz * distance * t;

        if (pWall_->IsWallAt(checkX, checkZ))
        {
            return true;
        }
    }

    return false;
}

void Enemy::ResetChase()
{
    // 追跡経路をリセット
    path_.clear();
    pathIndex_ = 0;

    // 巡回目的地をリセット
    patrolGoalX_ = -1;
    patrolGoalZ_ = -1;

    // 追跡対象を解除
    pTarget_ = nullptr;

    // 追跡状態を解除
    wasChasing_ = false;
}

XMFLOAT3 Enemy::GetPredictedTargetPosition()
{
    XMFLOAT3 playerPos = pTarget_->GetPosition();

    // 追跡対象の移動速度を取得
    auto it = targetInfos_.find(pTarget_);

    if (it == targetInfos_.end())
    {
        return playerPos;
    }

    const float PREDICTION_FRAMES = 10.0f;
    const float MAX_PREDICTION_DISTANCE = 2.0f;

    XMFLOAT3 velocity = it->second.velocity;

    // 予測位置を計算
    XMFLOAT3 predictedPos = playerPos;

    predictedPos.x += velocity.x * PREDICTION_FRAMES;
    predictedPos.z += velocity.z * PREDICTION_FRAMES;

    // 予測距離を制限
    float predictionX = predictedPos.x - playerPos.x;
    float predictionZ = predictedPos.z - playerPos.z;

    float predictionDistance = std::sqrt(
        predictionX * predictionX +
        predictionZ * predictionZ
    );

    if (predictionDistance > MAX_PREDICTION_DISTANCE)
    {
        float scale =
            MAX_PREDICTION_DISTANCE / predictionDistance;

        predictedPos.x = playerPos.x + predictionX * scale;
        predictedPos.z = playerPos.z + predictionZ * scale;
    }

    // 予測位置をマス座標に変換
    int predictedX = static_cast<int>(
        std::round(predictedPos.x)
        );

    int predictedZ = static_cast<int>(
        std::round(predictedPos.z)
        );

    // マップ範囲を取得
    int width = pFloor_->GetMapWidth();
    int height = pFloor_->GetMapHeight();

    // マップ内か確認
    bool isInsideMap =
        predictedX >= 0 &&
        predictedX < width &&
        predictedZ >= 0 &&
        predictedZ < height;

    // 床と壁を確認
    bool isValidPosition = false;

    if (isInsideMap)
    {
        isValidPosition =
            pFloor_->IsFloorAt(
                static_cast<float>(predictedX),
                static_cast<float>(predictedZ)
            )
            &&
            !pWall_->IsWallAt(
                static_cast<float>(predictedX),
                static_cast<float>(predictedZ)
            )
            &&
            CanStandAt(
                predictedPos.x,
                predictedPos.z,
                0.02f
            );
    }

    // 安全な位置なら予測位置を採用
    if (isValidPosition)
    {
        playerPos = predictedPos;
    }

    return playerPos;
}

void Enemy::UpdateChasePath(const XMFLOAT3& targetPos)
{
    // 現在位置とゴール位置をマス座標に変換
    int startX = static_cast<int>(
        std::round(transform_.position_.x)
        );

    int startZ = static_cast<int>(
        std::round(transform_.position_.z)
        );

    int goalX = static_cast<int>(
        std::round(targetPos.x)
        );

    int goalZ = static_cast<int>(
        std::round(targetPos.z)
        );

    // 経路がない、またはゴールが変わったら再計算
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
    }
}

bool Enemy::CanMoveStraight(float targetX, float targetZ)
{
    const float margin = 0.02f;

    float dx = targetX - transform_.position_.x;
    float dz = targetZ - transform_.position_.z;

    float distance = sqrtf(dx * dx + dz * dz);

    int steps = static_cast<int>(
        std::ceil(distance / SEARCH_INTERVAL)
        );

    if (steps < 1)
    {
        steps = 1;
    }

    for (int i = 1; i <= steps; i++)
    {
        float t = static_cast<float>(i) / steps;

        float checkX = transform_.position_.x + dx * t;
        float checkZ = transform_.position_.z + dz * t;

        if (!CanStandAt(checkX, checkZ, margin))
        {
            return false;
        }
    }

    return true;
}

void Enemy::MoveAlongPath()
{
    // 現在位置に近い経路ノードを飛ばす
    while (pathIndex_ < static_cast<int>(path_.size()))
    {
        float dx =
            path_[pathIndex_].x - transform_.position_.x;

        float dz =
            path_[pathIndex_].z - transform_.position_.z;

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
        return;
    }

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

    // 選択したノードへの方向を計算
    float dx =
        path_[pathIndex_].x - transform_.position_.x;

    float dz =
        path_[pathIndex_].z - transform_.position_.z;

    float distance = sqrtf(dx * dx + dz * dz);

    if (distance > 0.001f)
    {
        // 目標角度を計算
        float targetAngle = atan2f(dx, dz);

        // 徐々に旋回
        Rotate(targetAngle);

        // 現在向いている方向へ移動
        Move(directionAngle_);
    }
}

void Enemy::ResetPatrolPath()
{
    // 経路をリセット
    path_.clear();
    pathIndex_ = 0;

    // 巡回目的地をリセット
    patrolGoalX_ = -1;
    patrolGoalZ_ = -1;

    // 障害物回避状態を解除
    isAvoiding_ = false;
}

void Enemy::MoveAlongPatrolPath(float targetAngle)
{
    if (isAvoiding_)
    {
        Rotate(avoidTargetAngle_);

        if (CheckMoveDistance(directionAngle_) >= 0.05f)
        {
            Move(directionAngle_);
        }
        else
        {
            AvoidObstacle();
        }

        float difference = avoidTargetAngle_ - directionAngle_;

        while (difference > PI)
            difference -= 2.0f * PI;

        while (difference < -PI)
            difference += 2.0f * PI;

        if (std::fabs(difference) < 0.1f && !IsObstacleAhead())
        {
            isAvoiding_ = false;
        }
    }
    else
    {
        Rotate(targetAngle);

        // 目標方向との角度差を計算
        float difference = targetAngle - directionAngle_;

        while (difference > PI)
            difference -= 2.0f * PI;

        while (difference < -PI)
            difference += 2.0f * PI;

        // ある程度目標方向を向いてから移動
        if (std::fabs(difference) < 0.3f)
        {
            Move(directionAngle_);
        }
    }
}

std::vector<std::pair<int, int>> Enemy::GetPatrolCandidates(
    int currentX,
    int currentZ
)
{
    int width = pFloor_->GetMapWidth();
    int height = pFloor_->GetMapHeight();

    std::vector<std::pair<int, int>> candidates;

    // 未訪問マスを候補にする
    for (int z = 0; z < height; z++)
    {
        for (int x = 0; x < width; x++)
        {
            if (!pFloor_->IsFloorAt((float)x, (float)z))
                continue;

            if (pWall_->IsWallAt((float)x, (float)z))
                continue;

            int distance =
                abs(x - currentX) + abs(z - currentZ);

            if (distance < 3)
                continue;

            if (lastVisitedFrame_[z][x] != -1)
                continue;

            candidates.push_back({ x, z });
        }
    }

    return candidates;
}

bool Enemy::TrySetPatrolGoal(
    const std::vector<std::pair<int, int>>& candidates,
    int currentX,
    int currentZ
)
{
    if (candidates.empty())
        return false;

    // 候補をランダムな順番にする
    std::vector<std::pair<int, int>> shuffledCandidates = candidates;

    std::shuffle(
        shuffledCandidates.begin(),
        shuffledCandidates.end(),
        GetRandomEngine()
    );

    // 経路が見つかった候補を目的地にする
    for (const auto& candidate : shuffledCandidates)
    {
        std::vector<Node> newPath = astar_.FindPath(
            pFloor_,
            pWall_,
            currentX,
            currentZ,
            candidate.first,
            candidate.second
        );

        if (!newPath.empty())
        {
            path_ = std::move(newPath);
            pathIndex_ = 0;

            patrolGoalX_ = candidate.first;
            patrolGoalZ_ = candidate.second;

            return true;
        }
    }

    return false;
}