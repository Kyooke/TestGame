#pragma once

#include "Cpu.h"
#include "AStar.h"
#include "BehaviorTree.h"

#include <memory>
#include <vector>

class Enemy;

class Ally : public Cpu
{
public:
    Ally(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    // 鬼の設定
    void SetEnemy(Enemy* enemy)
    {
        pEnemy_ = enemy;
    }

private:

    // ==============================
    // 基本情報
    // ==============================

    int hAlly_;
    Enemy* pEnemy_ = nullptr;
    void CreateBehaviorTree();
    std::unique_ptr<BehaviorTree> behaviorTree_;

    // ==============================
    // 鬼の発見・視界判定
    // ==============================

    bool CanSeeEnemy();
    bool isEnemyDetected_ = false;


    // ==============================
    // 逃走状態
    // ==============================

    bool isEscaping_ = false;

    float escapeTargetAngle_ = 0.0f;

    const float ESCAPE_END_DISTANCE = 8.0f;

    void CalculateEscapeDirection();


    // ==============================
    // 鬼の移動予測
    // ==============================

    XMFLOAT3 previousEnemyPosition_ = { 0.0f, 0.0f, 0.0f };
    XMFLOAT3 enemyVelocity_ = { 0.0f, 0.0f, 0.0f };

    bool isEnemyPositionInitialized_ = false;

    XMFLOAT3 PredictEnemyPosition(float predictionFrames);

    // 逃走経路の再計算間隔
    int escapeRecalcTimer_ = 0;

    // ==============================
    // A*逃走経路探索
    // ==============================

    AStar astar_;
    std::vector<Node> escapePath_;

    int escapePathIndex_ = 0;

    bool SelectEscapeGoal();
    void FollowEscapePath();


    // ==============================
    // 通常巡回
    // ==============================

    float patrolTargetAngle_ = 0.0f;
    int patrolTimer_ = 0;

    // 周囲を見渡す処理
    bool isLookingAround_ = false;
    int patrolLookTimer_ = 300;
    int lookAroundPhase_ = 0;

    float lookAroundStartAngle_ = 0.0f;
    float lookAroundTargetAngle_ = 0.0f;

};