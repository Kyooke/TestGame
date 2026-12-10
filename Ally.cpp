#include "Ally.h"
#include "Engine/Model.h"
#include "Enemy.h"
#include "Wall.h"
#include "Floor.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <utility>
#include <vector>
#include <Windows.h>

namespace
{
    constexpr float PI = 3.14f;

    // A*を実行する候補の最大数(スコア上位のみ)
    constexpr size_t ESCAPE_CANDIDATE_TOP_N = 10;

    struct EscapeCandidate
    {
        int x;
        int z;
        float score;
    };

    // 逃走経路を再計算する間隔(フレーム)
    constexpr int ESCAPE_RECALC_INTERVAL = 120;

    // 危険時や経路がない場合の再計算間隔
    constexpr int ESCAPE_DANGER_RECALC_COOLDOWN = 15;

    const float  SightAngle = 0.7071f;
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

    // ビヘイビアツリーを生成
    CreateBehaviorTree();
}

void Ally::CreateBehaviorTree()
{
    auto root = std::make_unique<SelectorNode>();

    //逃走開始
    auto escapeStart = std::make_unique<SequenceNode>();

    escapeStart->AddChild(
        std::make_unique<ConditionNode>([this]()
            {
                return isEnemyDetected_ && !isEscaping_;
            })
    );

    escapeStart->AddChild(
        std::make_unique<ActionNode>([this]()
            {
                isEscaping_ = true;
                escapeRecalcTimer_ = 0;
                CalculateEscapeDirection();

                return NodeStatus::Success;
            })
    );

    root->AddChild(std::move(escapeStart));

    //逃走継続
    auto escape = std::make_unique<SequenceNode>();

    escape->AddChild(
        std::make_unique<ConditionNode>([this]()
            {
                return isEscaping_;
            })
    );

    escape->AddChild(
        std::make_unique<ActionNode>([this]()
            {
                if (pEnemy_ == nullptr)
                {
                    isEscaping_ = false;
                    escapePath_.clear();
                    escapePathIndex_ = 0;
                    escapeRecalcTimer_ = ESCAPE_DANGER_RECALC_COOLDOWN;
                    isAvoiding_ = false;

                    return NodeStatus::Success;
                }

                XMFLOAT3 allyPos = GetPosition();
                XMFLOAT3 enemyPos = pEnemy_->GetPosition();

                float dx = enemyPos.x - allyPos.x;
                float dz = enemyPos.z - allyPos.z;
                float distance = sqrtf(dx * dx + dz * dz);

                if (!isEnemyDetected_ && distance >= ESCAPE_END_DISTANCE)
                {
                    isEscaping_ = false;
                    escapePath_.clear();
                    escapePathIndex_ = 0;
                    escapeRecalcTimer_ = ESCAPE_DANGER_RECALC_COOLDOWN;
                    isAvoiding_ = false;
                    patrolTimer_ = 0;

                    return NodeStatus::Success;
                }

                // 残りの経路の先頭が、今の自分より鬼にかなり近いなら危険
                bool dangerous = false;
                {
                    const int LOOK_AHEAD = 6;
                    int last = (std::min)(
                        escapePathIndex_ + LOOK_AHEAD,
                        static_cast<int>(escapePath_.size()));

                    for (int i = escapePathIndex_; i < last; i++)
                    {
                        float ex = static_cast<float>(escapePath_[i].x) - enemyPos.x;
                        float ez = static_cast<float>(escapePath_[i].z) - enemyPos.z;

                        if (sqrtf(ex * ex + ez * ez) < distance * 0.7f)
                        {
                            dangerous = true;
                            break;
                        }
                    }
                }

                escapeRecalcTimer_++;

                bool shouldRecalculate =
                    escapeRecalcTimer_ >= ESCAPE_RECALC_INTERVAL ||
                    ((escapePath_.empty() || dangerous) &&
                        escapeRecalcTimer_ >= ESCAPE_DANGER_RECALC_COOLDOWN);

                if (shouldRecalculate)
                {
                    escapeRecalcTimer_ = 0;

                    bool foundEscapePath = SelectEscapeGoal();

                    if (!foundEscapePath && dangerous)
                    {
                        // 安全な経路が見つからない場合は、古い経路を捨てる
                        escapePath_.clear();
                        escapePathIndex_ = 0;
                    }
                }

                if (!escapePath_.empty())
                {
                    FollowEscapePath();
                }
                else
                {
                    // 経路がない場合は逃走方向へ直進(壁があれば避ける)
                    Rotate(escapeTargetAngle_);

                    if (CheckMoveDistance(directionAngle_) >= 0.3f)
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

                return NodeStatus::Running;
            })
    );

    root->AddChild(std::move(escape));

    //通常巡回

    root->AddChild(
        std::make_unique<ActionNode>([this]()
            {
                // 周囲を見渡している場合
                if (isLookingAround_)
                {
                    Rotate(lookAroundTargetAngle_);

                    // 目標の方向を向いたか確認
                    float angleDiff = lookAroundTargetAngle_ - directionAngle_;

                    while (angleDiff > PI)
                        angleDiff -= 2.0f * PI;

                    while (angleDiff < -PI)
                        angleDiff += 2.0f * PI;

                    if (fabsf(angleDiff) < 0.05f)
                    {
                        lookAroundPhase_++;

                        if (lookAroundPhase_ == 1)
                        {
                            // 左を見る
                            lookAroundTargetAngle_ =
                                lookAroundStartAngle_ - PI / 2.0f;
                        }
                        else if (lookAroundPhase_ == 2)
                        {
                            // 正面に戻る
                            lookAroundTargetAngle_ = lookAroundStartAngle_;
                        }
                        else
                        {
                            // 見渡し終了
                            isLookingAround_ = false;
                            patrolLookTimer_ = 300 + rand() % 300;
                            patrolTimer_ = 0;
                        }
                    }

                    return NodeStatus::Running;
                }

                // 見渡すタイミング
                if (patrolLookTimer_ <= 0)
                {
                    isLookingAround_ = true;
                    lookAroundPhase_ = 0;

                    lookAroundStartAngle_ = directionAngle_;
                    lookAroundTargetAngle_ =
                        lookAroundStartAngle_ + PI / 2.0f;

                    return NodeStatus::Running;
                }

                patrolLookTimer_--;

                // 通常巡回
                if (patrolTimer_ <= 0)
                {
                    patrolTargetAngle_ =
                        static_cast<float>(rand()) / RAND_MAX
                        * (2.0f * PI);

                    patrolTimer_ = 120 + rand() % 120;
                }

                patrolTimer_--;

                Rotate(patrolTargetAngle_);

                if (CheckMoveDistance(directionAngle_) >= 0.3f)
                {
                    Move(directionAngle_);
                }
                else
                {
                    AvoidObstacle();
                    patrolTargetAngle_ = avoidTargetAngle_;
                }

                return NodeStatus::Running;
            })
    );


    behaviorTree_ = std::make_unique<BehaviorTree>(std::move(root));
}


void Ally::Update()
{
    // 鬼の視界判定
    isEnemyDetected_ = CanSeeEnemy();

#ifdef _DEBUG
    if (pEnemy_ != nullptr)
    {
        XMFLOAT3 aChack = GetPosition();
        XMFLOAT3 eChack = pEnemy_->GetPosition();
        float dTest = sqrtf((eChack.x - aChack.x) * (eChack.x - aChack.x) + (eChack.z - aChack.z) * (eChack.z - aChack.z));

        char buf[160];
        sprintf_s(buf, sizeof(buf),
            "dist=%.2f detected=%d escaping=%d pathSize=%d idx=%d\n",
            dTest, isEnemyDetected_ ? 1 : 0, isEscaping_ ? 1 : 0,
            static_cast<int>(escapePath_.size()), escapePathIndex_);
        OutputDebugStringA(buf);
    }
#endif

    // 鬼の移動速度を計算
    if (pEnemy_ != nullptr)
    {
        XMFLOAT3 enemyPos = pEnemy_->GetPosition();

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

    // ビヘイビアツリーを実行
    if (behaviorTree_ != nullptr)
    {
        behaviorTree_->Update();
    }
}

void Ally::Draw()
{
    Model::SetTransform(hAlly_, transform_);
    Model::Draw(hAlly_);
}

void Ally::Release()
{
}

bool Ally::CanSeeEnemy()
{
    if (pEnemy_ == nullptr)
    {
#ifdef _DEBUG
        OutputDebugStringA("Ally: Enemy pointer is null\n");
#endif
        return false;
    }

    if (pWall_ == nullptr)
    {
#ifdef _DEBUG
        OutputDebugStringA("Ally: Wall pointer is null\n");
#endif
        return false;
    }

    XMFLOAT3 allyPos = GetPosition();
    XMFLOAT3 enemyPos = pEnemy_->GetPosition();

    float dx = enemyPos.x - allyPos.x;
    float dz = enemyPos.z - allyPos.z;

    float distance = sqrtf(dx * dx + dz * dz);

    if (distance < 0.001f)
    {
        return true;
    }

    float forwardX = sinf(directionAngle_);
    float forwardZ = cosf(directionAngle_);

    float toEnemyX = dx / distance;
    float toEnemyZ = dz / distance;

    float dot = forwardX * toEnemyX + forwardZ * toEnemyZ;

#ifdef _DEBUG
    {
        char message[256];
        sprintf_s(
            message,
            sizeof(message),
            "Ally: Distance=%.2f Angle=%.2f Dot=%.3f\n",
            distance, directionAngle_, dot
        );
        OutputDebugStringA(message);
    }
#endif

    const float NEAR_DETECT_DISTANCE = 5.0f;   // 視野外でも気づく距離
    const float APPROACH_DETECT_DISTANCE = 8.0f;   // 近づく敵に気づく距離
    const float FOV_HALF_ANGLE = PI * 100.0f / 180.0f;

    bool isNear = (distance <= NEAR_DETECT_DISTANCE);

    // 自分に向かって近づいているか(速度を自分方向に射影)
    bool isApproaching = false;
    if (distance <= APPROACH_DETECT_DISTANCE)
    {
        float approachSpeed =
            -(enemyVelocity_.x * toEnemyX + enemyVelocity_.z * toEnemyZ);

        isApproaching = (approachSpeed > 0.01f);
    }

    if (!isNear && !isApproaching && dot < cosf(FOV_HALF_ANGLE))
    {
        return false;
    }

    const float checkInterval = 0.1f;

    for (float d = checkInterval; d < distance; d += checkInterval)
    {
        float checkX = allyPos.x + toEnemyX * d;
        float checkZ = allyPos.z + toEnemyZ * d;

        if (pWall_->IsWallAt(checkX, checkZ))
        {
#ifdef _DEBUG
            char wallMessage[128];
            sprintf_s(wallMessage, sizeof(wallMessage),
                "Wall blocked: X=%.2f Z=%.2f d=%.2f dist=%.2f\n",
                checkX, checkZ, d, distance);
            OutputDebugStringA(wallMessage);
#endif
            return false;
        }
    }

#ifdef _DEBUG
    OutputDebugStringA("Ally: Enemy detected\n");
#endif

    return true;
}

// 逃走方向を計算
void Ally::CalculateEscapeDirection()
{
    if (pEnemy_ == nullptr)
    {
        return;
    }

    XMFLOAT3 allyPos = GetPosition();
    XMFLOAT3 enemyPos = pEnemy_->GetPosition();

    float dx = enemyPos.x - allyPos.x;
    float dz = enemyPos.z - allyPos.z;
    float distance = sqrtf(dx * dx + dz * dz);

    // 鬼の移動速度
    float speed = sqrtf(
        enemyVelocity_.x * enemyVelocity_.x +
        enemyVelocity_.z * enemyVelocity_.z
    );

    // 距離に応じて予測フレーム数を変更
    float predictionFrames = 5.0f;

    if (speed > 0.001f)
    {
        predictionFrames = distance / speed * 0.25f;

        if (predictionFrames > 10.0f)
            predictionFrames = 10.0f;

        if (predictionFrames < 3.0f)
            predictionFrames = 3.0f;
    }

    // 鬼の予測位置
    XMFLOAT3 predictedEnemyPos =
        PredictEnemyPosition(predictionFrames);

    // 予測位置から遠ざかる方向
    float escapeX = allyPos.x - predictedEnemyPos.x;
    float escapeZ = allyPos.z - predictedEnemyPos.z;

    escapeTargetAngle_ = atan2f(escapeX, escapeZ);
}

// 逃走経路の目的地を選択
bool Ally::SelectEscapeGoal()
{
    if (pFloor_ == nullptr || pWall_ == nullptr || pEnemy_ == nullptr)
    {
        return false;
    }

    // 鬼の最新位置から逃走方向を更新
    CalculateEscapeDirection();

    XMFLOAT3 allyPos = GetPosition();
    XMFLOAT3 enemyPos = pEnemy_->GetPosition();

    int currentX = static_cast<int>(roundf(allyPos.x));
    int currentZ = static_cast<int>(roundf(allyPos.z));

    int width = pFloor_->GetMapWidth();
    int height = pFloor_->GetMapHeight();

    // 周囲8方向
    const float directions[8][2] =
    {
        { 1.0f,  0.0f },
        {-1.0f,  0.0f },
        { 0.0f,  1.0f },
        { 0.0f, -1.0f },
        { SightAngle,  SightAngle },
        {-SightAngle,  SightAngle },
        { SightAngle, -SightAngle },
        {-SightAngle, -SightAngle }
    };

    // 候補地点を作成
    std::vector<EscapeCandidate> candidates;
    candidates.reserve(static_cast<size_t>(width) * height);

    for (int z = 0; z < height; z++)
    {
        for (int x = 0; x < width; x++)
        {
            // 床がない場所は除外
            if (!pFloor_->IsFloorAt(
                static_cast<float>(x),
                static_cast<float>(z)))
            {
                continue;
            }

            // 壁がある場所は除外
            if (pWall_->IsWallAt(
                static_cast<float>(x),
                static_cast<float>(z)))
            {
                continue;
            }

            float allyDx = static_cast<float>(x) - allyPos.x;
            float allyDz = static_cast<float>(z) - allyPos.z;

            float allyDistance = sqrtf(
                allyDx * allyDx + allyDz * allyDz
            );

            // 近すぎる候補は除外
            if (allyDistance < 3.0f)
            {
                continue;
            }

            // Enemyとの距離
            float enemyDx = static_cast<float>(x) - enemyPos.x;
            float enemyDz = static_cast<float>(z) - enemyPos.z;

            float enemyDistance = sqrtf(
                enemyDx * enemyDx + enemyDz * enemyDz
            );

            // 周囲の逃げ道を調査
            int openDirectionCount = 0;
            float clearanceScore = 0.0f;

            for (int i = 0; i < 8; i++)
            {
                float directionClearance = 0.0f;

                for (float dist = 0.5f; dist <= 2.0f; dist += 0.5f)
                {
                    float checkX =
                        static_cast<float>(x) + directions[i][0] * dist;

                    float checkZ =
                        static_cast<float>(z) + directions[i][1] * dist;

                    if (!CanStandAt(checkX, checkZ, 0.02f))
                    {
                        break;
                    }

                    directionClearance = dist;
                }

                clearanceScore += directionClearance;

                if (directionClearance >= 1.9f)
                {
                    openDirectionCount++;
                }
            }

            // 目的地の方向と逃走方向の一致度
            float goalAngle = atan2f(allyDx, allyDz);
            float directionScore =
                cosf(goalAngle - escapeTargetAngle_);

            // 候補地点の評価
            float score =
                enemyDistance
                - allyDistance * 0.3f
                + clearanceScore * 0.5f
                + openDirectionCount * 0.5f
                + directionScore * 5.0f;

            candidates.push_back({ x, z, score });
        }
    }

    if (candidates.empty())
    {
        return false;
    }

    // A*の実行回数を最大5回に制限
    constexpr size_t MAX_ESCAPE_PATH_SEARCH = 5;

    size_t n = (std::min)(
        MAX_ESCAPE_PATH_SEARCH,
        candidates.size()
        );

    // スコア上位の候補を抽出
    std::partial_sort(
        candidates.begin(),
        candidates.begin() + n,
        candidates.end(),
        [](const EscapeCandidate& a, const EscapeCandidate& b)
        {
            return a.score > b.score;
        }
    );

    float bestPathScore = -1.0e9f;
    std::vector<Node> bestPath;

    // 上位候補の経路を実際に評価
    for (size_t i = 0; i < n; i++)
    {
        std::vector<Node> path = astar_.FindPath(
            pFloor_,
            pWall_,
            currentX,
            currentZ,
            candidates[i].x,
            candidates[i].z
        );

        if (path.empty())
        {
            continue;
        }

        // 経路の最初の移動方向
        float firstDx =
            static_cast<float>(path.front().x) - allyPos.x;

        float firstDz =
            static_cast<float>(path.front().z) - allyPos.z;

        float firstAngle = atan2f(firstDx, firstDz);

        float firstDirectionScore =
            cosf(firstAngle - escapeTargetAngle_);

        // 経路中でEnemyに最も近づく距離
        float minimumEnemyDistance = 1.0e9f;

        for (const Node& node : path)
        {
            float dx = static_cast<float>(node.x) - enemyPos.x;
            float dz = static_cast<float>(node.z) - enemyPos.z;

            float distance = sqrtf(dx * dx + dz * dz);

            minimumEnemyDistance =
                (std::min)(minimumEnemyDistance, distance);
        }

        // 経路全体の評価
        float pathScore =
            candidates[i].score
            + firstDirectionScore * 10.0f
            + minimumEnemyDistance * 2.0f;

        if (pathScore > bestPathScore)
        {
            bestPathScore = pathScore;
            bestPath = std::move(path);
        }
    }

    if (bestPath.empty())
    {
        return false;
    }

    // 最も評価の高い経路を採用
    escapePath_ = std::move(bestPath);
    escapePathIndex_ = 0;

    return true;
}



XMFLOAT3 Ally::PredictEnemyPosition(float predictionFrames)
{
    XMFLOAT3 predictedPosition;

    predictedPosition.x =
        pEnemy_->GetPosition().x + enemyVelocity_.x * predictionFrames;

    predictedPosition.y =
        pEnemy_->GetPosition().y + enemyVelocity_.y * predictionFrames;

    predictedPosition.z =
        pEnemy_->GetPosition().z + enemyVelocity_.z * predictionFrames;

    return predictedPosition;
}


void Ally::FollowEscapePath()
{
    // 経路が空、または使い切っていたら再計算
    if (escapePath_.empty() ||
        escapePathIndex_ >= static_cast<int>(escapePath_.size()))
    {
        escapePath_.clear();
        escapePathIndex_ = 0;

        if (!SelectEscapeGoal() || escapePath_.empty())
        {
            AvoidObstacle();
            Rotate(avoidTargetAngle_);
            Move(directionAngle_);
            return;
        }
    }

    // 到着済みのノードは読み飛ばす
    XMFLOAT3 allyPos = GetPosition();
    float dx = 0.0f;
    float dz = 0.0f;

    while (escapePathIndex_ < static_cast<int>(escapePath_.size()))
    {
        const Node& target = escapePath_[escapePathIndex_];

        dx = static_cast<float>(target.x) - allyPos.x;
        dz = static_cast<float>(target.z) - allyPos.z;

        if (sqrtf(dx * dx + dz * dz) >= 0.15f)
        {
            break;
        }

        escapePathIndex_++;
    }

    // 最後まで到着したら、次のフレームで再計算する
    if (escapePathIndex_ >= static_cast<int>(escapePath_.size()))
    {
        escapePath_.clear();
        escapePathIndex_ = 0;
        return;
    }

    // 目的地の方向へ旋回しながら移動する
    isAvoiding_ = false;

    Rotate(atan2f(dx, dz));
    Move(directionAngle_);
}