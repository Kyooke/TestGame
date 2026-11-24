#include "Ally.h"
#include "Engine/Model.h"
#include "Enemy.h"
#include "Wall.h"
#include "Floor.h"

#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <utility>
#include <Windows.h>

Ally::Ally(GameObject* parent)
    : Cpu(parent, "Ally")
{
}

void Ally::Initialize()
{
    hAlly_ = Model::Load("Player_2.fbx");
    transform_.position_ = { 4.0f, 1.0f, 2.0f };
    transform_.scale_ = { 1.0f, 1.0f, 1.0f };

    // テスト用：最初から鬼の方向を向く
    directionAngle_ = -3.14159265f / 2.0f;
}


void Ally::Update()
{
    isEnemyDetected_ = CanSeeEnemy();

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

    // 鬼を発見したら逃走状態にする
    if (isEnemyDetected_ && !isEscaping_)
    {
        isEscaping_ = true;
        escapeRecalcTimer_ = 0;
        CalculateEscapeDirection();
    }

    // 逃走中の処理
    if (isEscaping_)
    {
        if (pEnemy_ != nullptr)
        {
            XMFLOAT3 allyPos = GetPosition();
            XMFLOAT3 enemyPos = pEnemy_->GetPosition();

            float dx = enemyPos.x - allyPos.x;
            float dz = enemyPos.z - allyPos.z;
            float distance = sqrtf(dx * dx + dz * dz);

            // 鬼が十分遠くなったら逃走終了
            if (!isEnemyDetected_ && distance >= ESCAPE_END_DISTANCE)
            {
                isEscaping_ = false;
                escapePath_.clear();
                escapePathIndex_ = 0;
                escapeRecalcTimer_ = 0;
                isAvoiding_ = false;
                patrolTimer_ = 0;
            }
        }
        else
        {
            isEscaping_ = false;
            escapePath_.clear();
            escapePathIndex_ = 0;
            escapeRecalcTimer_ = 0;
            isAvoiding_ = false;
        }
    }

    // 逃走中なら逃走処理
    if (isEscaping_)
    {
        // 60フレームごとに逃走先を再計算
        escapeRecalcTimer_--;

        if (escapeRecalcTimer_ <= 0)
        {
            SelectEscapeGoal();

            escapeRecalcTimer_ = 60;
        }

        // A*で見つけた経路に沿って移動
        if (!escapePath_.empty())
        {
            FollowEscapePath();
        }
        else
        {
            // 経路が見つからない場合は従来の逃走処理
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
        }

        return;
    }

    // 通常の巡回処理

    if (patrolTimer_ <= 0)
    {
        patrolTargetAngle_ =
            static_cast<float>(rand()) / RAND_MAX
            * (2.0f * 3.14159265f);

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
        OutputDebugStringA("Ally: Enemy pointer is null\n");
        return false;
    }

    if (pWall_ == nullptr)
    {
        OutputDebugStringA("Ally: Wall pointer is null\n");
        return false;
    }

    XMFLOAT3 allyPos = GetPosition();
    XMFLOAT3 enemyPos = pEnemy_->GetPosition();

    float dx = enemyPos.x - allyPos.x;
    float dz = enemyPos.z - allyPos.z;

    float distance = sqrtf(dx * dx + dz * dz);

    char message[256];

    sprintf_s(
        message,
        sizeof(message),
        "Ally: Distance=%.2f dx=%.2f dz=%.2f Angle=%.2f\n",
        distance, dx, dz, directionAngle_
    );

    OutputDebugStringA(message);

    if (distance < 0.001f)
    {
        return true;
    }

    if (distance > 10.0f)
    {
        return false;
    }

    float forwardX = sinf(directionAngle_);
    float forwardZ = cosf(directionAngle_);

    float toEnemyX = dx / distance;
    float toEnemyZ = dz / distance;

    float dot = forwardX * toEnemyX + forwardZ * toEnemyZ;

    sprintf_s(
        message,
        sizeof(message),
        "Angle=%.2f Dot=%.3f Forward=(%.2f, %.2f) ToEnemy=(%.2f, %.2f)\n",
        directionAngle_,
        dot,
        forwardX,
        forwardZ,
        toEnemyX,
        toEnemyZ
    );

    OutputDebugStringA(message);

    const float NEAR_DETECT_DISTANCE = 3.0f;
    bool isNear = (distance <= NEAR_DETECT_DISTANCE);

    if (!isNear && dot < cosf(3.14159265f / 4.0f))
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
            char wallMessage[256];

            sprintf_s(
                wallMessage,
                sizeof(wallMessage),
                "Wall blocked: X=%.2f Z=%.2f CheckDistance=%.2f\n",
                checkX,
                checkZ,
                d
            );

            OutputDebugStringA(wallMessage);
            return false;
        }
    }

    OutputDebugStringA("Ally: Enemy detected\n");

    return true;
}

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

        if (predictionFrames > 15.0f)
            predictionFrames = 15.0f;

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


bool Ally::SelectEscapeGoal()
{
    if (pFloor_ == nullptr || pWall_ == nullptr || pEnemy_ == nullptr)
    {
        return false;
    }

    XMFLOAT3 allyPos = GetPosition();
    XMFLOAT3 enemyPos = pEnemy_->GetPosition();

    int currentX = static_cast<int>(roundf(allyPos.x));
    int currentZ = static_cast<int>(roundf(allyPos.z));

    int width = pFloor_->GetMapWidth();
    int height = pFloor_->GetMapHeight();

    float bestScore = -100000.0f;
    bool found = false;

    std::vector<Node> bestPath;

    // 周囲8方向を調べる
    const float directions[8][2] =
    {
        { 1.0f,  0.0f },
        {-1.0f,  0.0f },
        { 0.0f,  1.0f },
        { 0.0f, -1.0f },
        { 0.7071f,  0.7071f },
        {-0.7071f,  0.7071f },
        { 0.7071f, -0.7071f },
        {-0.7071f, -0.7071f }
    };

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

            // 現在位置に近すぎる場所は除外
            float allyDx = static_cast<float>(x) - allyPos.x;
            float allyDz = static_cast<float>(z) - allyPos.z;

            float allyDistance = sqrtf(
                allyDx * allyDx + allyDz * allyDz
            );

            if (allyDistance < 3.0f)
            {
                continue;
            }

            // 鬼との距離
            float enemyDx = static_cast<float>(x) - enemyPos.x;
            float enemyDz = static_cast<float>(z) - enemyPos.z;

            float enemyDistance = sqrtf(
                enemyDx * enemyDx + enemyDz * enemyDz
            );

            // A*で到達できるか確認
            std::vector<Node> newPath = astar_.FindPath(
                pFloor_,
                pWall_,
                currentX,
                currentZ,
                x,
                z
            );

            if (newPath.empty())
            {
                continue;
            }

            // 周囲の逃げ道を調べる
            int openDirectionCount = 0;
            float clearanceScore = 0.0f;

            for (int i = 0; i < 8; i++)
            {
                float directionClearance = 0.0f;

                // 2マス先まで0.5マス間隔で確認
                for (float distance = 0.5f;
                    distance <= 2.0f;
                    distance += 0.5f)
                {
                    float checkX = static_cast<float>(x)
                        + directions[i][0] * distance;

                    float checkZ = static_cast<float>(z)
                        + directions[i][1] * distance;

                    if (!CanStandAt(checkX, checkZ, 0.02f))
                    {
                        break;
                    }

                    directionClearance = distance;
                }

                clearanceScore += directionClearance;

                if (directionClearance >= 1.9f)
                {
                    openDirectionCount++;
                }
            }

            // 鬼から遠く、逃げ道が多い場所を優先
            // 移動距離が長すぎる候補は少し減点
            float score =
                enemyDistance
                - allyDistance * 0.3f
                + clearanceScore * 0.5f
                + openDirectionCount * 0.5f;

            if (score > bestScore)
            {
                bestScore = score;
                bestPath = std::move(newPath);
                found = true;
            }
        }
    }

    if (found)
    {
        escapePath_ = std::move(bestPath);
        escapePathIndex_ = 0;
    }

    return found;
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
    if (escapePath_.empty())
    {
        return;
    }

    // 経路の終端なら新しい経路を探す
    if (escapePathIndex_ >= static_cast<int>(escapePath_.size()))
    {
        escapePath_.clear();
        escapePathIndex_ = 0;

        if (!SelectEscapeGoal())
        {
            AvoidObstacle();
            Rotate(avoidTargetAngle_);
            Move(directionAngle_);
            return;
        }
    }

    XMFLOAT3 allyPos = GetPosition();
    Node& target = escapePath_[escapePathIndex_];

    float dx = static_cast<float>(target.x) - allyPos.x;
    float dz = static_cast<float>(target.z) - allyPos.z;
    float distance = sqrtf(dx * dx + dz * dz);

    // 現在の経路の目的地に到着した場合
    if (distance < 0.15f)
    {
        escapePathIndex_++;

        if (escapePathIndex_ >= static_cast<int>(escapePath_.size()))
        {
            escapePath_.clear();
            escapePathIndex_ = 0;

            if (!SelectEscapeGoal())
            {
                AvoidObstacle();
                Rotate(avoidTargetAngle_);
                Move(directionAngle_);
                return;
            }
        }

        // 次の目的地を取得
        Node& nextTarget = escapePath_[escapePathIndex_];

        dx = static_cast<float>(nextTarget.x) - allyPos.x;
        dz = static_cast<float>(nextTarget.z) - allyPos.z;
    }

    float targetAngle = atan2f(dx, dz);

    // 目的地へ進めない場合は経路を再探索
    if (CheckMoveDistance(targetAngle) < 0.3f)
    {
        if (!SelectEscapeGoal())
        {
            AvoidObstacle();
            Rotate(avoidTargetAngle_);
            Move(directionAngle_);
            return;
        }

        // 新しい経路の最初の目的地を取得
        XMFLOAT3 currentPos = GetPosition();
        Node& newTarget = escapePath_[escapePathIndex_];

        dx = static_cast<float>(newTarget.x) - currentPos.x;
        dz = static_cast<float>(newTarget.z) - currentPos.z;

        targetAngle = atan2f(dx, dz);
    }

    // 旋回しながら移動する
    isAvoiding_ = false;

    Rotate(targetAngle);
    Move(directionAngle_);
}
