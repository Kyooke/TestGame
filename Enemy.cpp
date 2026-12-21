#include "Enemy.h"
#include "BehaviorTree.h"
#include "Ally.h"
#include "EscapePlayer.h"
#include "Floor.h"
#include "Wall.h"
#include "Engine/Model.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <random>
#include <utility>
#include <limits>

namespace
{
    // 初期配置とモデルの設定
    const XMFLOAT3 INITIAL_POSITION = { 15.0f, 1.0f, 2.0f };
    const XMFLOAT3 MODEL_SCALE = { 0.5f, 0.5f, 0.5f };
    const char MODEL_FILE_PATH[] = "Enemy.fbx";

    // 視界の設定（正面から左右45度）
    const float VIEW_DISTANCE = 20.0f;
    const float VIEW_ANGLE_COS = 0.7071f;
    const float SIGHT_CHECK_INTERVAL = 0.1f;
    const float DIRECTION_EPSILON = 0.001f;

    // 見失った後に追跡を継続するフレーム数
    const int LOST_TARGET_FRAMES = 60;

    // 逃走者の移動先を予測するための設定
    const float PREDICTION_FRAMES = 10.0f;
    const float MAX_PREDICTION_DISTANCE = 2.0f;

    // 経路探索と移動の設定
    const float COLLISION_MARGIN = 0.02f;
    const float STRAIGHT_CHECK_INTERVAL = 0.05f;
    const float CHASE_STOP_DISTANCE = 0.3f;
    const float PATH_ARRIVAL_DISTANCE = 0.1f;
    const float MOVE_START_ANGLE = 0.3f;
    const float DIRECT_FALLBACK_DISTANCE = 2.0f;
    const std::size_t PATH_LOOK_AHEAD = 6;
    const int CHASE_RECALC_INTERVAL = 10;

    // 巡回時の経路探索の設定
    const int UNVISITED_FRAME = -1;
    const int MIN_PATROL_DISTANCE = 3;
    const int PATROL_RECALC_INTERVAL = 20;
    const int MAX_PATROL_PATH_SEARCH = 5;

#ifdef _DEBUG
    // デバッグ時は巡回順序を再現できるようにする
    const bool USE_FIXED_SEED = true;
    const unsigned int DEBUG_RANDOM_SEED = 12345;
#endif

    std::mt19937& GetRandomEngine()
    {
        static std::mt19937 engine = []()
            {
#ifdef _DEBUG
                if (USE_FIXED_SEED)
                {
                    return std::mt19937(DEBUG_RANDOM_SEED);
                }
#endif
                std::random_device rd;
                return std::mt19937(rd());
            }();

        return engine;
    }

    // 高さを除いた平面上の距離を求める
    float CalculateDistance(float dx, float dz)
    {
        return std::sqrt(dx * dx + dz * dz);
    }

    int ToMapCoordinate(float position)
    {
        return static_cast<int>(std::round(position));
    }
}

Enemy::Enemy(GameObject* parent)
    : Cpu(parent, "Enemy")
{
}

void Enemy::SetFloor(Floor* floor)
{
    Cpu::SetFloor(floor);

    lastVisitedFrame_.clear();
    ResetPatrolPath();
    patrolRecalcTimer_ = 0;
    chaseRecalcTimer_ = 0;

    if (floor == nullptr)
    {
        return;
    }

    const int width = floor->GetMapWidth();
    const int height = floor->GetMapHeight();

    if (width <= 0 || height <= 0)
    {
        return;
    }

    // 床の各マスに対応する巡回履歴を用意する
    lastVisitedFrame_.assign(
        height, std::vector<int>(width, UNVISITED_FRAME));
}

void Enemy::AddTarget(GameObject* target)
{
    // 同じ対象の重複登録と自分自身の登録を防ぐ
    if (target == nullptr || target == this)
    {
        return;
    }

    if (std::find(targets_.begin(), targets_.end(), target) == targets_.end())
    {
        targets_.push_back(target);
    }
}

void Enemy::Initialize()
{
    hEnemy_ = Model::Load(MODEL_FILE_PATH);
    transform_.position_ = INITIAL_POSITION;
    transform_.scale_ = MODEL_SCALE;

    CreateBehaviorTree();
}

void Enemy::CreateBehaviorTree()
{
    auto root = std::make_unique<SelectorNode>();
    auto chase = std::make_unique<SequenceNode>();

    // 視認中、または見失ってから一定時間内なら追跡を優先する
    chase->AddChild(std::make_unique<ConditionNode>(
        [this]() { return ShouldChase(); }));

    chase->AddChild(std::make_unique<ActionNode>(
        [this]() { return ChaseTarget(); }));

    root->AddChild(std::move(chase));

    // 追跡する対象がいない場合は巡回する
    root->AddChild(std::make_unique<ActionNode>(
        [this]() { return Patrol(); }));

    behaviorTree_ = std::make_unique<BehaviorTree>(std::move(root));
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
    if (pFloor_ == nullptr || lastVisitedFrame_.empty())
    {
        return;
    }

    const int x = ToMapCoordinate(transform_.position_.x);
    const int z = ToMapCoordinate(transform_.position_.z);

    if (x < 0 || z < 0 ||
        static_cast<std::size_t>(z) >= lastVisitedFrame_.size() ||
        static_cast<std::size_t>(x) >= lastVisitedFrame_[z].size())
    {
        return;
    }

    if (pFloor_->IsFloorAt(static_cast<float>(x), static_cast<float>(z)))
    {
        lastVisitedFrame_[z][x] = currentFrame_;
    }
}

bool Enemy::CheckSight()
{
    GameObject* nearTarget = nullptr;
    float nearestDistance = (std::numeric_limits<float>::max)();

    for (GameObject* target : targets_)
    {
        if (target == nullptr || target == this ||
            !target->IsEntered() || target->IsDead())
        {
            continue;
        }

        if (auto* ally = dynamic_cast<Ally*>(target))
        {
            if (ally->IsOni()) continue;
        }
        if (auto* player = dynamic_cast<EscapePlayer*>(target))
        {
            if (player->IsOni()) continue;
        }

        const XMFLOAT3 targetPos = target->GetPosition();
        const float dx = targetPos.x - transform_.position_.x;
        const float dz = targetPos.z - transform_.position_.z;
        const float distance = CalculateDistance(dx, dz);

        if (distance >= DIRECTION_EPSILON)
        {
            if (distance > VIEW_DISTANCE) continue;

            const float dirX = dx / distance;
            const float dirZ = dz / distance;

            if (!IsInViewAngle(dirX, dirZ)) continue;
            if (IsBlockedByWall(dirX, dirZ, distance)) continue;
        }

        if (distance < nearestDistance)
        {
            nearestDistance = distance;
            nearTarget = target;
        }
    }

    if (nearTarget == nullptr)
    {
        isTargetVisible_ = false;
        return false;
    }

    if (pTarget_ != nearTarget)
    {
        ResetPath();
        chaseRecalcTimer_ = 0;
    }

    pTarget_ = nearTarget;
    lastSeenTargetPosition_ = nearTarget->GetPosition();
    isTargetVisible_ = true;
    RecordTargetInfo(nearTarget, lastSeenTargetPosition_);
    return true;
}

bool Enemy::IsInViewAngle(float dx, float dz) const
{
    const float frontX = std::sin(directionAngle_);
    const float frontZ = std::cos(directionAngle_);

    // 正面方向と対象への単位ベクトルの内積で視野角を判定する
    const float dot = frontX * dx + frontZ * dz;
    return dot >= VIEW_ANGLE_COS;
}

bool Enemy::IsBlockedByWall(float dx, float dz, float distance) const
{
    if (pWall_ == nullptr)
    {
        return true;
    }

    // 対象までの直線上を一定間隔で調査する
    // 壁が存在する場合は、視野角内でも発見できない
    const int steps = static_cast<int>(
        std::ceil(distance / SIGHT_CHECK_INTERVAL));

    for (int i = 1; i < steps; ++i)
    {
        const float t = static_cast<float>(i) / steps;
        const float checkX = transform_.position_.x + dx * distance * t;
        const float checkZ = transform_.position_.z + dz * distance * t;

        if (pWall_->IsWallAt(checkX, checkZ))
        {
            return true;
        }
    }

    return false;
}

void Enemy::RecordTargetInfo(GameObject* target, const XMFLOAT3& position)
{
    TargetInfo& info = targetInfos_[target];

    // 連続して視認した場合のみ1フレーム当たりの移動量を計算する
    // 再発見時に、見失っていた間の移動量を速度として扱わない
    if (info.lastSeenFrame == currentFrame_ - 1 &&
        info.lastSeenFrame != UNVISITED_FRAME)
    {
        info.velocity.x = position.x - info.previousPosition.x;
        info.velocity.y = position.y - info.previousPosition.y;
        info.velocity.z = position.z - info.previousPosition.z;
    }
    else
    {
        info.velocity = { 0.0f, 0.0f, 0.0f };
    }

    info.previousPosition = position;
    info.lastSeenFrame = currentFrame_;
}

void Enemy::Update()
{
    ++currentFrame_;
    if (patrolRecalcTimer_ > 0) --patrolRecalcTimer_;
    if (chaseRecalcTimer_ > 0) --chaseRecalcTimer_;

    UpdatePatrolHistory();

    if (behaviorTree_ != nullptr)
    {
        behaviorTree_->Update();
    }
}

bool Enemy::ShouldChase()
{
    if (pTarget_ != nullptr && (!pTarget_->IsEntered() || pTarget_->IsDead()))
    {
        ResetChase();
    }

    if (CheckSight())
    {
        if (!wasChasing_)
        {
            // 巡回経路を追跡に流用しない
            ResetPatrolPath();
            chaseRecalcTimer_ = 0;
        }

        lostTimer_ = LOST_TARGET_FRAMES;
        wasChasing_ = true;
        return true;
    }

    // 視界外では最後に目撃した位置のみを使用して追跡する
    if (wasChasing_ && pTarget_ != nullptr && lostTimer_ > 0)
    {
        --lostTimer_;
        return true;
    }

    if (wasChasing_)
    {
        ResetChase();
    }

    return false;
}

XMFLOAT3 Enemy::GetPredictedTargetPosition()
{
    // 見失った後に対象の現在位置を取得しない
    if (!isTargetVisible_)
    {
        return lastSeenTargetPosition_;
    }

    const auto it = targetInfos_.find(pTarget_);

    if (it == targetInfos_.end())
    {
        return lastSeenTargetPosition_;
    }

    const XMFLOAT3& velocity = it->second.velocity;
    float predictionX = velocity.x * PREDICTION_FRAMES;
    float predictionZ = velocity.z * PREDICTION_FRAMES;

    const float distance = CalculateDistance(predictionX, predictionZ);

    // 過度な先回りを防ぐため予測距離を制限する
    if (distance > MAX_PREDICTION_DISTANCE)
    {
        const float scale = MAX_PREDICTION_DISTANCE / distance;
        predictionX *= scale;
        predictionZ *= scale;
    }

    XMFLOAT3 predictedPosition = lastSeenTargetPosition_;
    predictedPosition.x += predictionX;
    predictedPosition.z += predictionZ;

    // 予測位置が壁や床の外にある場合は実際の目撃位置を使用する
    if (CanStandAt(predictedPosition.x, predictedPosition.z, COLLISION_MARGIN))
    {
        return predictedPosition;
    }

    return lastSeenTargetPosition_;
}

NodeStatus Enemy::ChaseTarget()
{
    if (pTarget_ == nullptr || pFloor_ == nullptr || pWall_ == nullptr)
    {
        return NodeStatus::Failure;
    }

    // 視認中の対象と同じマスに入ったら鬼化を通知する
    if (isTargetVisible_)
    {
        const XMFLOAT3 targetPos = pTarget_->GetPosition();
        const XMFLOAT3 myPos = GetPosition();
        if (std::round(myPos.x) == std::round(targetPos.x) &&
            std::round(myPos.z) == std::round(targetPos.z))
        {
            if (auto* ally = dynamic_cast<Ally*>(pTarget_))
            {
                ally->BecomeOni();
                ResetChase();
                return NodeStatus::Success;
            }
            if (auto* player = dynamic_cast<EscapePlayer*>(pTarget_))
            {
                player->BecomeOni();
                ResetChase();
                return NodeStatus::Success;
            }
        }
    }

    const float observedDistance = CalculateDistance(
        lastSeenTargetPosition_.x - transform_.position_.x,
        lastSeenTargetPosition_.z - transform_.position_.z);

    // マスの境界付近では停止距離に入っても同じマスとは限らない
    if (isTargetVisible_ && observedDistance < CHASE_STOP_DISTANCE)
    {
        const float dx = lastSeenTargetPosition_.x - transform_.position_.x;
        const float dz = lastSeenTargetPosition_.z - transform_.position_.z;
        if (observedDistance > DIRECTION_EPSILON)
        {
            Rotate(std::atan2(dx, dz));
            Move(directionAngle_);
        }
        return NodeStatus::Running;
    }

    if (!isTargetVisible_ && observedDistance < CHASE_STOP_DISTANCE)
    {
        ResetPath();
        return NodeStatus::Running;
    }

    XMFLOAT3 targetPosition = GetPredictedTargetPosition();

    // 予測位置だけに到着して停止することを防ぐ
    if (CalculateDistance(
        targetPosition.x - transform_.position_.x,
        targetPosition.z - transform_.position_.z) < CHASE_STOP_DISTANCE)
    {
        targetPosition = lastSeenTargetPosition_;
    }

    UpdateChasePath(targetPosition);
    MoveAlongPath(targetPosition);

    return NodeStatus::Running;
}

void Enemy::UpdateChasePath(const XMFLOAT3& targetPos)
{
    const int goalX = ToMapCoordinate(targetPos.x);
    const int goalZ = ToMapCoordinate(targetPos.z);

    const bool goalChanged = path_.empty() ||
        path_.back().x != goalX || path_.back().z != goalZ;

    // ゴールが変化しても毎フレームA*を実行しない
    // 再計算までは既存の経路を使用する
    if (!goalChanged || chaseRecalcTimer_ > 0)
    {
        return;
    }

    const int startX = ToMapCoordinate(transform_.position_.x);
    const int startZ = ToMapCoordinate(transform_.position_.z);

    chaseRecalcTimer_ = CHASE_RECALC_INTERVAL;
    ResetPath();

    path_ = astar_.FindPath(
        pFloor_, pWall_, startX, startZ, goalX, goalZ);

    shouldSmoothPath_ = !path_.empty();
}

bool Enemy::CanMoveStraight(float targetX, float targetZ)
{
    const float dx = targetX - transform_.position_.x;
    const float dz = targetZ - transform_.position_.z;
    const float distance = CalculateDistance(dx, dz);

    int steps = static_cast<int>(std::ceil(distance / STRAIGHT_CHECK_INTERVAL));

    if (steps < 1)
    {
        steps = 1;
    }

    // キャラクターの幅を含めて、直線上の移動可能性を確認する
    for (int i = 1; i <= steps; ++i)
    {
        const float t = static_cast<float>(i) / steps;
        const float x = transform_.position_.x + dx * t;
        const float z = transform_.position_.z + dz * t;

        if (!CanStandAt(x, z, COLLISION_MARGIN))
        {
            return false;
        }
    }

    return true;
}

void Enemy::AdvanceReachedNodes(float arrivalDistance)
{
    const std::size_t previousIndex = pathIndex_;

    while (pathIndex_ < path_.size())
    {
        const Node& node = path_[pathIndex_];
        const float dx = static_cast<float>(node.x) - transform_.position_.x;
        const float dz = static_cast<float>(node.z) - transform_.position_.z;

        if (CalculateDistance(dx, dz) >= arrivalDistance)
        {
            break;
        }

        ++pathIndex_;
    }

    if (pathIndex_ != previousIndex)
    {
        shouldSmoothPath_ = true;
    }
}

void Enemy::MoveAlongPath(const XMFLOAT3& targetPos)
{
    AdvanceReachedNodes(PATH_ARRIVAL_DISTANCE);

    if (pathIndex_ >= path_.size())
    {
        // A*のゴールは整数座標なので、最後は実際の目標位置へ近づく
        // 直線移動できない場合は次の再探索に任せる
        const float distance = CalculateDistance(
            targetPos.x - transform_.position_.x,
            targetPos.z - transform_.position_.z);

        if (distance <= DIRECT_FALLBACK_DISTANCE &&
            CanMoveStraight(targetPos.x, targetPos.z))
        {
            if (!MoveToward(targetPos.x, targetPos.z))
            {
                ResetPath();
            }
        }
        else
        {
            ResetPath();
        }

        return;
    }

    // 経路生成時やノード到着時だけ、近くのノードの短縮を試みる
    // 経路全体を毎フレーム調査する処理を避ける
    if (shouldSmoothPath_)
    {
        const std::size_t remaining = path_.size() - 1 - pathIndex_;
        const std::size_t last = pathIndex_ +
            (std::min)(remaining, PATH_LOOK_AHEAD);

        for (std::size_t i = last; i > pathIndex_; --i)
        {
            if (CanMoveStraight(
                static_cast<float>(path_[i].x),
                static_cast<float>(path_[i].z)))
            {
                pathIndex_ = i;
                break;
            }
        }

        shouldSmoothPath_ = false;
    }

    const Node& node = path_[pathIndex_];

    if (!MoveToward(static_cast<float>(node.x), static_cast<float>(node.z)))
    {
        // 移動できない経路を使い続けず、再探索する
        ResetPath();
    }
}

bool Enemy::MoveToward(float targetX, float targetZ)
{
    const float dx = targetX - transform_.position_.x;
    const float dz = targetZ - transform_.position_.z;

    if (CalculateDistance(dx, dz) <= DIRECTION_EPSILON)
    {
        return true;
    }

    const float targetAngle = std::atan2(dx, dz);
    Rotate(targetAngle);

    // 大きく方向がずれている間は旋回を優先する
    // 角で意図しない方向へ移動することを防ぐ
    if (std::fabs(NormalizeAngle(targetAngle - directionAngle_)) >= MOVE_START_ANGLE)
    {
        return true;
    }

    return Move(directionAngle_);
}

NodeStatus Enemy::Patrol()
{
    if (pFloor_ == nullptr || pWall_ == nullptr || lastVisitedFrame_.empty())
    {
        return NodeStatus::Failure;
    }

    if (path_.empty() || pathIndex_ >= path_.size())
    {
        ResetPath();

        if (patrolRecalcTimer_ > 0 || !SelectPatrolGoal())
        {
            return NodeStatus::Running;
        }
    }

    AdvanceReachedNodes(PATH_ARRIVAL_DISTANCE);

    if (pathIndex_ >= path_.size())
    {
        ResetPatrolPath();
        return NodeStatus::Running;
    }

    const Node& node = path_[pathIndex_];

    if (!MoveToward(static_cast<float>(node.x), static_cast<float>(node.z)))
    {
        // 通れない経路は破棄して新しい巡回先を選ぶ
        ResetPatrolPath();
        patrolRecalcTimer_ = PATROL_RECALC_INTERVAL;
    }

    return NodeStatus::Running;
}

std::vector<std::pair<int, int>> Enemy::GetPatrolCandidates(int currentX, int currentZ)
{
    std::vector<std::pair<int, int>> candidates;

    const int width = pFloor_->GetMapWidth();
    const int height = pFloor_->GetMapHeight();

    for (int z = 0; z < height; ++z)
    {
        for (int x = 0; x < width; ++x)
        {
            if (!pFloor_->IsFloorAt(static_cast<float>(x), static_cast<float>(z)) ||
                pWall_->IsWallAt(static_cast<float>(x), static_cast<float>(z)))
            {
                continue;
            }

            const int distance = std::abs(x - currentX) + std::abs(z - currentZ);

            if (distance < MIN_PATROL_DISTANCE)
            {
                continue;
            }

            candidates.emplace_back(x, z);
        }
    }

    // 同じ訪問履歴を持つ候補の順序にランダム性を持たせる
    std::shuffle(candidates.begin(), candidates.end(), GetRandomEngine());

    // 未訪問(-1)を最優先し、次に訪問から長く経過したマスを優先する
    // stable_sortで同じ履歴の候補についてはランダムな順番を維持する
    std::stable_sort(candidates.begin(), candidates.end(),
        [this](const std::pair<int, int>& a, const std::pair<int, int>& b)
        {
            return lastVisitedFrame_[a.second][a.first] <
                lastVisitedFrame_[b.second][b.first];
        });

    return candidates;
}

bool Enemy::SelectPatrolGoal()
{
    const int currentX = ToMapCoordinate(transform_.position_.x);
    const int currentZ = ToMapCoordinate(transform_.position_.z);

    patrolRecalcTimer_ = PATROL_RECALC_INTERVAL;

    if (patrolCandidates_.empty())
    {
        patrolCandidates_ = GetPatrolCandidates(currentX, currentZ);
        patrolCandidateIndex_ = 0;
    }

    // 到達できない候補が多数あっても、一度にA*を実行しすぎない
    // 残りの候補は次回の更新周期に引き継ぐ
    for (int attempt = 0;
        attempt < MAX_PATROL_PATH_SEARCH &&
        patrolCandidateIndex_ < patrolCandidates_.size();
        ++attempt)
    {
        const auto& candidate = patrolCandidates_[patrolCandidateIndex_++];

        std::vector<Node> newPath = astar_.FindPath(
            pFloor_, pWall_, currentX, currentZ,
            candidate.first, candidate.second);

        if (!newPath.empty())
        {
            path_ = std::move(newPath);
            pathIndex_ = 0;
            ResetPatrolCandidates();
            return true;
        }
    }

    // 全候補を試しても到達できない場合は、次回候補を作り直す
    if (patrolCandidateIndex_ >= patrolCandidates_.size())
    {
        ResetPatrolCandidates();
    }

    return false;
}

void Enemy::ResetPath()
{
    path_.clear();
    pathIndex_ = 0;
    shouldSmoothPath_ = false;
}

void Enemy::ResetPatrolCandidates()
{
    patrolCandidates_.clear();
    patrolCandidateIndex_ = 0;
}

void Enemy::ResetPatrolPath()
{
    ResetPath();
    ResetPatrolCandidates();
    isAvoiding_ = false;
}

void Enemy::ResetChase()
{
    ResetPatrolPath();

    pTarget_ = nullptr;
    isTargetVisible_ = false;
    wasChasing_ = false;
    lostTimer_ = 0;
    chaseRecalcTimer_ = 0;
    patrolRecalcTimer_ = 0;
}
