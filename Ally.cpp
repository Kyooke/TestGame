#include "Ally.h"
#include "BehaviorTree.h"
#include "Engine/Model.h"
#include "Enemy.h"
#include "EscapePlayer.h"
#include "Wall.h"
#include "Floor.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstddef>
#include <limits>
#include <utility>

namespace
{
    // 今回は既存の角度・距離・評価の設定を維持する
    constexpr float kAllyPi = 3.14f;
    constexpr float COLLISION_MARGIN = 0.02f;
    constexpr float MIN_MOVE_DISTANCE = 0.3f;
    constexpr float DIRECTION_EPSILON = 0.001f;
    constexpr float PATH_ARRIVAL_DISTANCE = 0.15f;

    // 視界と接近検知の設定
    constexpr float NEAR_DETECT_DISTANCE = 5.0f;
    constexpr float APPROACH_DETECT_DISTANCE = 8.0f;
    constexpr float APPROACH_SPEED_THRESHOLD = 0.01f;
    constexpr float kAllyFovHalfAngle = kAllyPi * 100.0f / 180.0f;
    constexpr float SIGHT_CHECK_INTERVAL = 0.1f;

    // 逃走経路の危険性判定
    constexpr int ESCAPE_PATH_LOOK_AHEAD = 6;
    constexpr float DANGEROUS_DISTANCE_RATIO = 0.7f;

    // 鬼の移動予測に使用するフレーム数
    constexpr float DEFAULT_PREDICTION_FRAMES = 5.0f;
    constexpr float MIN_PREDICTION_FRAMES = 3.0f;
    constexpr float MAX_PREDICTION_FRAMES = 15.0f;
    constexpr float PREDICTION_TIME_RATIO = 0.25f;

    // 逃げ道を調べる方向と距離
    constexpr int DIRECTION_COUNT = 8;
    constexpr float DIAGONAL = 0.7071f;
    constexpr float CLEARANCE_CHECK_STEP = 0.5f;
    constexpr float CLEARANCE_CHECK_DISTANCE = 2.0f;
    constexpr float OPEN_DIRECTION_DISTANCE = 1.9f;
    constexpr float MIN_ESCAPE_GOAL_DISTANCE = 3.0f;

    constexpr float DIRECTIONS[DIRECTION_COUNT][2] =
    {
        { 1.0f, 0.0f },
        { -1.0f, 0.0f },
        { 0.0f, 1.0f },
        { 0.0f, -1.0f },
        { DIAGONAL, DIAGONAL },
        { -DIAGONAL, DIAGONAL },
        { DIAGONAL, -DIAGONAL },
        { -DIAGONAL, -DIAGONAL }
    };

    // 逃走先の評価に使用する重み
    constexpr float CLEARANCE_WEIGHT = 0.8f;
    constexpr float OPEN_DIRECTION_WEIGHT = 2.0f;
    constexpr int DEAD_END_DIRECTION_COUNT = 2;
    constexpr int NARROW_DIRECTION_COUNT = 3;
    constexpr float DEAD_END_PENALTY = 10.0f;
    constexpr float NARROW_SPACE_PENALTY = 4.0f;
    constexpr float ENEMY_DISTANCE_WEIGHT = 0.5f;
    constexpr float ALLY_DISTANCE_WEIGHT = 0.1f;
    constexpr float ESCAPE_DIRECTION_WEIGHT = 2.0f;

    // A*はスコア上位の候補だけに実行する
    constexpr std::size_t MAX_ESCAPE_PATH_SEARCH = 5;
    constexpr float FIRST_DIRECTION_WEIGHT = 10.0f;
    constexpr float MINIMUM_ENEMY_DISTANCE_WEIGHT = 2.0f;
    constexpr float ARRIVAL_ADVANTAGE_WEIGHT = 3.0f;
    constexpr float UNREACHABLE_ENEMY_ADVANTAGE = 10.0f;

    // 通常巡回・見渡しの設定
    constexpr int PATROL_DIRECTION_INTERVAL = 120;
    constexpr float LOOK_ANGLE_TOLERANCE = 0.05f;

    // XZ平面上の距離を取得する
    float DistanceXZ(float dx, float dz)
    {
        return std::sqrt(dx * dx + dz * dz);
    }

    // 角度差を -kAllyPi ～ kAllyPi に収める
    // Cpuの共通化まではAlly内で管理する
    float NormalizeLookAngle(float angle)
    {
        while (angle > kAllyPi)
        {
            angle -= 2.0f * kAllyPi;
        }
        while (angle < -kAllyPi)
        {
            angle += 2.0f * kAllyPi;
        }
        return angle;
    }
}

Ally::Ally(GameObject* parent)
    : Cpu(parent, "Ally")
{
}

void Ally::Initialize()
{
    hAlly_ = Model::Load("Player_2.fbx");
    transform_.position_ = { 4.0f, 1.0f, 2.0f };
    transform_.scale_ = { 1.0f, 1.0f, 1.0f };
    CreateBehaviorTree();
}

void Ally::CreateBehaviorTree()
{
    auto root = std::make_unique<SelectorNode>();

    // 鬼を発見したら巡回よりも逃走開始を優先する
    auto escapeStart = std::make_unique<SequenceNode>();
    escapeStart->AddChild(std::make_unique<ConditionNode>([this]()
    {
        return isEnemyDetected_ && !isEscaping_;
    }));
    escapeStart->AddChild(std::make_unique<ActionNode>([this]()
    {
        return StartEscape();
    }));
    root->AddChild(std::move(escapeStart));

    // 逃走状態が続いている間は通常巡回へ戻らない
    auto escape = std::make_unique<SequenceNode>();
    escape->AddChild(std::make_unique<ConditionNode>([this]()
    {
        return isEscaping_;
    }));
    escape->AddChild(std::make_unique<ActionNode>([this]()
    {
        return Escape();
    }));
    root->AddChild(std::move(escape));

    // 逃走する必要がない場合は巡回する
    root->AddChild(std::make_unique<ActionNode>([this]()
    {
        return Patrol();
    }));

    behaviorTree_ = std::make_unique<BehaviorTree>(std::move(root));
}

void Ally::Update()
{
    if (isOni_)
    {
        UpdateHunt();
        return;
    }

    // 床と壁が設定された後、静的な逃げ道の評価を一度だけ計算する
    BuildEscapeMap();

    // 経路が見つからなかった場合も、次の探索まで間隔を設ける
    if (escapeRecalcTimer_ > 0)
    {
        --escapeRecalcTimer_;
    }

    const bool wasEnemyDetected = isEnemyDetected_;
    isEnemyDetected_ = CanSeeEnemy();

    // 見失った鬼を再発見したら、次の探索可能時に経路を更新する
    if (isEscaping_ && isEnemyDetected_ && !wasEnemyDetected)
    {
        shouldRecalculateEscape_ = true;
    }

    // 元の実装と同様に、視界判定の後に移動情報を更新する
    UpdateEnemyMovement();

    if (behaviorTree_ != nullptr)
    {
        behaviorTree_->Update();
    }
}

void Ally::Draw()
{
    const int model = isOni_ && hHunter_ >= 0 ? hHunter_ : hAlly_;
    if (model < 0)
    {
        return;
    }
    Model::SetTransform(model, transform_);
    Model::Draw(model);
}

void Ally::Release()
{
}

NodeStatus Ally::StartEscape()
{
    if (pEnemy_ == nullptr)
    {
        return NodeStatus::Failure;
    }

    isEscaping_ = true;
    escapeRecalcTimer_ = 0;
    CalculateEscapeDirection();
    return NodeStatus::Success;
}

NodeStatus Ally::Escape()
{
    if (pEnemy_ == nullptr)
    {
        ResetEscape();
        return NodeStatus::Success;
    }

    const XMFLOAT3 allyPos = GetPosition();
    const XMFLOAT3 enemyPos = pEnemy_->GetPosition();
    const float distance = DistanceXZ(enemyPos.x - allyPos.x, enemyPos.z - allyPos.z);

    // 鬼を見失い、十分な距離が取れたら巡回へ戻る
    if (!isEnemyDetected_ && distance >= ESCAPE_END_DISTANCE)
    {
        ResetEscape();
        patrolTimer_ = 0;
        return NodeStatus::Success;
    }

    const bool dangerous = IsEscapePathDangerous(enemyPos, distance);
    const bool needsPath = escapePath_.empty() || dangerous || shouldRecalculateEscape_;

    // 危険な経路は再探索できるまで使用しない
    if (dangerous)
    {
        escapePath_.clear();
        escapePathIndex_ = 0;
    }

    // A*の呼び出しをここに集約し、毎フレームの再探索を防ぐ
    if (needsPath && escapeRecalcTimer_ <= 0)
    {
        // 失敗時にもタイマーを設定し、連続した探索を防止する
        escapeRecalcTimer_ = ESCAPE_RECALC_INTERVAL;
        shouldRecalculateEscape_ = false;
        SelectEscapeGoal();
    }

    if (!escapePath_.empty())
    {
        FollowEscapePath();
    }
    else
    {
        // 経路探索の待機中も立ち止まらず逃走を続ける
        MoveWithoutEscapePath();
    }

    return NodeStatus::Running;
}

void Ally::ResetEscape()
{
    isEscaping_ = false;
    escapePath_.clear();
    escapePathIndex_ = 0;
    escapeRecalcTimer_ = 0;
    shouldRecalculateEscape_ = false;
    isAvoiding_ = false;
}

bool Ally::IsEscapePathDangerous(const XMFLOAT3& enemyPos, float distance) const
{
    // 経路の直近のノードだけを調べ、鬼に近づく経路を避ける
    const int last = (std::min)(
        escapePathIndex_ + ESCAPE_PATH_LOOK_AHEAD,
        static_cast<int>(escapePath_.size()));

    for (int i = escapePathIndex_; i < last; ++i)
    {
        const float dx = static_cast<float>(escapePath_[i].x) - enemyPos.x;
        const float dz = static_cast<float>(escapePath_[i].z) - enemyPos.z;
        if (DistanceXZ(dx, dz) < distance * DANGEROUS_DISTANCE_RATIO)
        {
            return true;
        }
    }
    return false;
}

void Ally::MoveWithoutEscapePath()
{
    Rotate(escapeTargetAngle_);
    if (CheckMoveDistance(directionAngle_) >= MIN_MOVE_DISTANCE)
    {
        Move(directionAngle_);
    }
    else
    {
        AvoidObstacle();
        Rotate(avoidTargetAngle_);
        Move(directionAngle_);
    }
}

NodeStatus Ally::Patrol()
{
    if (isLookingAround_)
    {
        return LookAround();
    }

    // 一定時間ごとに左右を確認する
    if (patrolLookTimer_ <= 0)
    {
        isLookingAround_ = true;
        lookAroundPhase_ = LookAroundPhase::Right;
        lookAroundStartAngle_ = directionAngle_;
        lookAroundTargetAngle_ = lookAroundStartAngle_ + kAllyPi / 2.0f;
        return NodeStatus::Running;
    }
    --patrolLookTimer_;

    if (patrolTimer_ <= 0)
    {
        patrolTargetAngle_ = static_cast<float>(std::rand()) / RAND_MAX * (2.0f * kAllyPi);
        patrolTimer_ = PATROL_DIRECTION_INTERVAL + std::rand() % PATROL_DIRECTION_INTERVAL;
    }
    --patrolTimer_;

    Rotate(patrolTargetAngle_);
    if (CheckMoveDistance(directionAngle_) >= MIN_MOVE_DISTANCE)
    {
        Move(directionAngle_);
    }
    else
    {
        AvoidObstacle();
        patrolTargetAngle_ = avoidTargetAngle_;
    }
    return NodeStatus::Running;
}

NodeStatus Ally::LookAround()
{
    Rotate(lookAroundTargetAngle_);
    const float difference = NormalizeLookAngle(lookAroundTargetAngle_ - directionAngle_);

    if (std::fabs(difference) >= LOOK_ANGLE_TOLERANCE)
    {
        return NodeStatus::Running;
    }

    // 右、左、正面の順で視界を確認する
    switch (lookAroundPhase_)
    {
    case LookAroundPhase::Right:
        lookAroundPhase_ = LookAroundPhase::Left;
        lookAroundTargetAngle_ = lookAroundStartAngle_ - kAllyPi / 2.0f;
        break;
    case LookAroundPhase::Left:
        lookAroundPhase_ = LookAroundPhase::Front;
        lookAroundTargetAngle_ = lookAroundStartAngle_;
        break;
    case LookAroundPhase::Front:
        isLookingAround_ = false;
        patrolLookTimer_ = PATROL_LOOK_INTERVAL + std::rand() % PATROL_LOOK_INTERVAL;
        patrolTimer_ = 0;
        break;
    }
    return NodeStatus::Running;
}

bool Ally::CanSeeEnemy()
{
    const XMFLOAT3 pos = GetPosition();

    GameObject* bestEnemy = nullptr;
    float bestDistanceSq =
        (std::numeric_limits<float>::max)();

    for (GameObject* enemy : enemies_)
    {
        if (!CanSeeEnemyObject(enemy))
        {
            continue;
        }

        const XMFLOAT3 enemyPos = enemy->GetPosition();

        const float dx = enemyPos.x - pos.x;
        const float dz = enemyPos.z - pos.z;
        const float distanceSq = dx * dx + dz * dz;

        if (distanceSq < bestDistanceSq)
        {
            bestDistanceSq = distanceSq;
            bestEnemy = enemy;
        }
    }

    if (bestEnemy != nullptr && pEnemy_ != bestEnemy)
    {
        pEnemy_ = bestEnemy;
        isEnemyPositionInitialized_ = false;
        enemyVelocity_ = { 0.0f, 0.0f, 0.0f };
        shouldRecalculateEscape_ = true;
    }

    return bestEnemy != nullptr;
}

void Ally::UpdateEnemyMovement()
{
    if (pEnemy_ == nullptr)
    {
        return;
    }

    const XMFLOAT3 enemyPos = pEnemy_->GetPosition();
    if (isEnemyPositionInitialized_)
    {
        enemyVelocity_.x = enemyPos.x - previousEnemyPosition_.x;
        enemyVelocity_.y = enemyPos.y - previousEnemyPosition_.y;
        enemyVelocity_.z = enemyPos.z - previousEnemyPosition_.z;
    }
    else
    {
        isEnemyPositionInitialized_ = true;
    }
    previousEnemyPosition_ = enemyPos;
}

void Ally::CalculateEscapeDirection()
{
    if (pEnemy_ == nullptr)
    {
        return;
    }

    const XMFLOAT3 allyPos = GetPosition();
    const XMFLOAT3 enemyPos = pEnemy_->GetPosition();
    const float distance = DistanceXZ(enemyPos.x - allyPos.x, enemyPos.z - allyPos.z);
    const float speed = DistanceXZ(enemyVelocity_.x, enemyVelocity_.z);

    float predictionFrames = DEFAULT_PREDICTION_FRAMES;
    if (speed > DIRECTION_EPSILON)
    {
        predictionFrames = distance / speed * PREDICTION_TIME_RATIO;
        predictionFrames = (std::max)(MIN_PREDICTION_FRAMES,
            (std::min)(MAX_PREDICTION_FRAMES, predictionFrames));
    }

    // 鬼の予測位置から遠ざかる方向を逃走方向とする
    const XMFLOAT3 predictedEnemyPos = PredictEnemyPosition(predictionFrames);
    escapeTargetAngle_ = std::atan2(allyPos.x - predictedEnemyPos.x,
                                    allyPos.z - predictedEnemyPos.z);
}

XMFLOAT3 Ally::PredictEnemyPosition(float predictionFrames)
{
    if (pEnemy_ == nullptr)
    {
        return previousEnemyPosition_;
    }

    const XMFLOAT3 enemyPos = pEnemy_->GetPosition();
    return
    {
        enemyPos.x + enemyVelocity_.x * predictionFrames,
        enemyPos.y + enemyVelocity_.y * predictionFrames,
        enemyPos.z + enemyVelocity_.z * predictionFrames
    };
}

void Ally::BuildEscapeMap()
{
    // 同じ静的マップを使う間は計算済みの情報を再利用する
    if (cachedFloor_ == pFloor_ && cachedWall_ == pWall_)
    {
        return;
    }

    escapeMap_.clear();
    escapePath_.clear();
    escapePathIndex_ = 0;
    cachedFloor_ = nullptr;
    cachedWall_ = nullptr;

    if (pFloor_ == nullptr || pWall_ == nullptr)
    {
        return;
    }

    const int width = pFloor_->GetMapWidth();
    const int height = pFloor_->GetMapHeight();
    if (width <= 0 || height <= 0)
    {
        return;
    }

    // 床と壁が変化しない前提で、各マスの逃げ道の評価を保存する
    for (int z = 0; z < height; ++z)
    {
        for (int x = 0; x < width; ++x)
        {
            const float worldX = static_cast<float>(x);
            const float worldZ = static_cast<float>(z);
            if (!pFloor_->IsFloorAt(worldX, worldZ) || pWall_->IsWallAt(worldX, worldZ))
            {
                continue;
            }
            escapeMap_.push_back({ x, z, CalculateEscapeSpaceScore(x, z) });
        }
    }

    cachedFloor_ = pFloor_;
    cachedWall_ = pWall_;
}

float Ally::CalculateEscapeSpaceScore(int x, int z)
{
    int openDirectionCount = 0;
    float clearanceScore = 0.0f;

    // 8方向の通行可能距離から、逃げ道の多さと周囲の広さを評価する
    for (int i = 0; i < DIRECTION_COUNT; ++i)
    {
        float directionClearance = 0.0f;
        for (float dist = CLEARANCE_CHECK_STEP;
             dist <= CLEARANCE_CHECK_DISTANCE;
             dist += CLEARANCE_CHECK_STEP)
        {
            const float checkX = static_cast<float>(x) + DIRECTIONS[i][0] * dist;
            const float checkZ = static_cast<float>(z) + DIRECTIONS[i][1] * dist;
            if (!CanStandAt(checkX, checkZ, COLLISION_MARGIN))
            {
                break;
            }
            directionClearance = dist;
        }
        clearanceScore += directionClearance;
        if (directionClearance >= OPEN_DIRECTION_DISTANCE)
        {
            ++openDirectionCount;
        }
    }

    float score = clearanceScore * CLEARANCE_WEIGHT;
    score += openDirectionCount * OPEN_DIRECTION_WEIGHT;

    // 逃げ道の少ない場所は追い詰められる可能性が高いため減点する
    if (openDirectionCount <= DEAD_END_DIRECTION_COUNT)
    {
        score -= DEAD_END_PENALTY;
    }
    else if (openDirectionCount == NARROW_DIRECTION_COUNT)
    {
        score -= NARROW_SPACE_PENALTY;
    }
    return score;
}

std::vector<Ally::EscapeCandidate> Ally::GetEscapeCandidates(
    const XMFLOAT3& allyPos, const XMFLOAT3& enemyPos)
{
    std::vector<EscapeCandidate> candidates;
    candidates.reserve(escapeMap_.size());

    // 保存した地形の評価に、現在の位置と逃走方向による評価を加える
    for (const EscapeMapCell& cell : escapeMap_)
    {
        const float allyDx = static_cast<float>(cell.x) - allyPos.x;
        const float allyDz = static_cast<float>(cell.z) - allyPos.z;
        const float allyDistance = DistanceXZ(allyDx, allyDz);
        if (allyDistance < MIN_ESCAPE_GOAL_DISTANCE)
        {
            continue;
        }

        const float enemyDistance = DistanceXZ(static_cast<float>(cell.x) - enemyPos.x,
                                               static_cast<float>(cell.z) - enemyPos.z);
        const float goalAngle = std::atan2(allyDx, allyDz);
        const float directionScore = std::cos(goalAngle - escapeTargetAngle_);

        const float score = enemyDistance * ENEMY_DISTANCE_WEIGHT
            - allyDistance * ALLY_DISTANCE_WEIGHT
            + cell.spaceScore
            + directionScore * ESCAPE_DIRECTION_WEIGHT;

        candidates.push_back({ cell.x, cell.z, score });
    }
    return candidates;
}

float Ally::CalculateEscapePathScore(
    const EscapeCandidate& candidate,
    const std::vector<Node>& allyPath,
    const std::vector<Node>& enemyPath,
    const XMFLOAT3& allyPos,
    const XMFLOAT3& enemyPos)
{
    const float allyPathLength = astar_.GetPathLength(allyPath);
    float arrivalAdvantage = UNREACHABLE_ENEMY_ADVANTAGE;
    if (!enemyPath.empty())
    {
        // 同じ移動速度を想定し、鬼より短い経路で到達できる地点を優先する
        arrivalAdvantage = astar_.GetPathLength(enemyPath) - allyPathLength;
    }

    float firstDirectionScore = 0.0f;
    if (allyPath.size() >= 2)
    {
        const float dx = static_cast<float>(allyPath[1].x) - allyPos.x;
        const float dz = static_cast<float>(allyPath[1].z) - allyPos.z;
        firstDirectionScore = std::cos(std::atan2(dx, dz) - escapeTargetAngle_);
    }

    // 経路上で鬼に最も接近する地点の距離を評価する
    float minimumEnemyDistance = (std::numeric_limits<float>::max)();
    for (const Node& node : allyPath)
    {
        const float distance = DistanceXZ(static_cast<float>(node.x) - enemyPos.x,
                                          static_cast<float>(node.z) - enemyPos.z);
        minimumEnemyDistance = (std::min)(minimumEnemyDistance, distance);
    }

    return candidate.score
        + firstDirectionScore * FIRST_DIRECTION_WEIGHT
        + minimumEnemyDistance * MINIMUM_ENEMY_DISTANCE_WEIGHT
        + arrivalAdvantage * ARRIVAL_ADVANTAGE_WEIGHT;
}

bool Ally::SelectEscapeGoal()
{
    if (pFloor_ == nullptr || pWall_ == nullptr || pEnemy_ == nullptr)
    {
        return false;
    }

    CalculateEscapeDirection();
    const XMFLOAT3 allyPos = GetPosition();
    const XMFLOAT3 enemyPos = pEnemy_->GetPosition();
    const int currentX = static_cast<int>(std::round(allyPos.x));
    const int currentZ = static_cast<int>(std::round(allyPos.z));
    const int enemyX = static_cast<int>(std::round(enemyPos.x));
    const int enemyZ = static_cast<int>(std::round(enemyPos.z));

    std::vector<EscapeCandidate> candidates = GetEscapeCandidates(allyPos, enemyPos);
    if (candidates.empty())
    {
        return false;
    }

    // 全候補にA*を実行せず、地形と距離の評価が高い5候補に絞る
    const std::size_t n = (std::min)(MAX_ESCAPE_PATH_SEARCH, candidates.size());
    std::partial_sort(candidates.begin(), candidates.begin() + n, candidates.end(),
        [](const EscapeCandidate& a, const EscapeCandidate& b)
        {
            return a.score > b.score;
        });

    float bestPathScore = (std::numeric_limits<float>::lowest)();
    std::vector<Node> bestPath;
    for (std::size_t i = 0; i < n; ++i)
    {
        const EscapeCandidate& candidate = candidates[i];
        std::vector<Node> allyPath = astar_.FindPath(pFloor_, pWall_,
            currentX, currentZ, candidate.x, candidate.z);
        if (allyPath.empty())
        {
            continue;
        }

        // 同じ候補までの鬼の経路と比較し、安全な逃走先を選ぶ
        const std::vector<Node> enemyPath = astar_.FindPath(pFloor_, pWall_,
            enemyX, enemyZ, candidate.x, candidate.z);
        const float score = CalculateEscapePathScore(candidate, allyPath, enemyPath,
            allyPos, enemyPos);
        if (score > bestPathScore)
        {
            bestPathScore = score;
            bestPath = std::move(allyPath);
        }
    }

    if (bestPath.empty())
    {
        return false;
    }

    escapePath_ = std::move(bestPath);
    escapePathIndex_ = 0;
    return true;
}

void Ally::FollowEscapePath()
{
    const XMFLOAT3 allyPos = GetPosition();
    float dx = 0.0f;
    float dz = 0.0f;

    // 到着済みのノードを飛ばし、次の目的地へ向かう
    while (escapePathIndex_ < static_cast<int>(escapePath_.size()))
    {
        const Node& target = escapePath_[escapePathIndex_];
        dx = static_cast<float>(target.x) - allyPos.x;
        dz = static_cast<float>(target.z) - allyPos.z;
        if (DistanceXZ(dx, dz) >= PATH_ARRIVAL_DISTANCE)
        {
            break;
        }
        ++escapePathIndex_;
    }

    if (escapePathIndex_ >= static_cast<int>(escapePath_.size()))
    {
        // 再探索はEscapeに任せ、タイマーを無視したA*の実行を防ぐ
        escapePath_.clear();
        escapePathIndex_ = 0;
        return;
    }

    isAvoiding_ = false;
    Rotate(std::atan2(dx, dz));
    Move(directionAngle_);
}

void Ally::BecomeOni()
{
    if (isOni_)
    {
        return;
    }

    hHunter_ = Model::Load("Enemy.fbx");
    isOni_ = true;
    ResetEscape();
    pHuntTarget_ = nullptr;
    huntPath_.clear();
    huntPathIndex_ = 0;
    huntRecalcTimer_ = 0;
}

void Ally::UpdateHunt()
{
    if (pFloor_ == nullptr || pWall_ == nullptr)
    {
        return;
    }
    const XMFLOAT3 pos = GetPosition();
    GameObject* nearest = SelectHuntTarget();
    float bestDistance = (std::numeric_limits<float>::max)();

    if (nearest != pHuntTarget_)
    {
        pHuntTarget_ = nearest;
        huntPath_.clear();
        huntPathIndex_ = 0;
        huntRecalcTimer_ = 0;
    }
    if (pHuntTarget_ == nullptr)
    {
        // 追跡対象がいない間は鬼として巡回する
        Patrol();
        return;
    }

    const XMFLOAT3 targetPos = pHuntTarget_->GetPosition();
    if (std::round(pos.x) == std::round(targetPos.x) &&
        std::round(pos.z) == std::round(targetPos.z))
    {
        for (Ally* ally : huntAllies_)
        {
            if (ally != nullptr && static_cast<GameObject*>(ally) == pHuntTarget_)
            {
                ally->BecomeOni();
                pHuntTarget_ = nullptr;
                return;
            }
        }
        if (huntPlayer_ != nullptr &&
            static_cast<GameObject*>(huntPlayer_) == pHuntTarget_)
        {
            huntPlayer_->BecomeOni();
            pHuntTarget_ = nullptr;
            return;
        }
    }

    if (huntRecalcTimer_ > 0)
    {
        --huntRecalcTimer_;
    }
    if (huntRecalcTimer_ <= 0)
    {
        huntPath_ = astar_.FindPath(pFloor_, pWall_,
            static_cast<int>(std::round(pos.x)),
            static_cast<int>(std::round(pos.z)),
            static_cast<int>(std::round(targetPos.x)),
            static_cast<int>(std::round(targetPos.z)));
        huntPathIndex_ = 0;
        if (!huntPath_.empty() &&
            huntPath_[0].x == static_cast<int>(std::round(pos.x)) &&
            huntPath_[0].z == static_cast<int>(std::round(pos.z)))
        {
            huntPathIndex_ = 1;
        }
        huntRecalcTimer_ = 10;
    }

    float dx = targetPos.x - pos.x;
    float dz = targetPos.z - pos.z;
    while (huntPathIndex_ < huntPath_.size())
    {
        const Node& node = huntPath_[huntPathIndex_];
        dx = static_cast<float>(node.x) - pos.x;
        dz = static_cast<float>(node.z) - pos.z;
        if (DistanceXZ(dx, dz) >= 0.15f)
        {
            break;
        }
        ++huntPathIndex_;
    }
    if (huntPathIndex_ >= huntPath_.size())
    {
        dx = targetPos.x - pos.x;
        dz = targetPos.z - pos.z;
        // 経路がないときは壁を越えて移動しない
        const float angle = std::atan2(dx, dz);
        if (DistanceXZ(dx, dz) > CheckMoveDistance(angle))
        {
            AvoidObstacle();
            Rotate(avoidTargetAngle_);
            Move(directionAngle_);
            return;
        }
    }
    if (DistanceXZ(dx, dz) > DIRECTION_EPSILON)
    {
        Rotate(std::atan2(dx, dz));
        Move(directionAngle_);
    }
}

GameObject* Ally::SelectHuntTarget()
{
    std::vector<GameObject*> targets;
    std::size_t hunterIndex = 0;

    for (Ally* ally : huntAllies_)
    {
        if (ally == nullptr || !ally->IsEntered() || ally->IsDead())
        {
            continue;
        }

        if (ally == this)
        {
            continue;
        }

        if (ally->IsOni())
        {
            continue;
        }

        targets.push_back(ally);
    }

    for (Ally* ally : huntAllies_)
    {
        if (ally == this)
        {
            break;
        }

        if (ally != nullptr && ally->IsOni())
        {
            ++hunterIndex;
        }
    }

    if (huntPlayer_ != nullptr &&
        huntPlayer_->IsEntered() &&
        !huntPlayer_->IsDead() &&
        !huntPlayer_->IsOni())
    {
        targets.push_back(huntPlayer_);
    }

    if (targets.empty())
    {
        return nullptr;
    }

    return targets[hunterIndex % targets.size()];
}

bool Ally::CanSeeEnemyObject(GameObject* enemy) 
{
    if (enemy == nullptr || pWall_ == nullptr ||
        enemy == this || !enemy->IsEntered() || enemy->IsDead())
    {
        return false;
    }

    const XMFLOAT3 pos = GetPosition();
    const XMFLOAT3 enemyPos = enemy->GetPosition();

    const float dx = enemyPos.x - pos.x;
    const float dz = enemyPos.z - pos.z;
    const float distance = DistanceXZ(dx, dz);

    if (distance < DIRECTION_EPSILON)
    {
        return true;
    }

    const float dirX = dx / distance;
    const float dirZ = dz / distance;

    const float dot =
        std::sin(directionAngle_) * dirX +
        std::cos(directionAngle_) * dirZ;

    // 近距離なら視野角外でも検知する
    if (distance > NEAR_DETECT_DISTANCE &&
        dot < std::cos(kAllyFovHalfAngle))
    {
        return false;
    }

    // 壁による遮蔽を確認する
    for (float d = SIGHT_CHECK_INTERVAL;
        d < distance;
        d += SIGHT_CHECK_INTERVAL)
    {
        if (pWall_->IsWallAt(
            pos.x + dirX * d,
            pos.z + dirZ * d))
        {
            return false;
        }
    }

    return true;
}