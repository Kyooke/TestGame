#pragma once

#include "Cpu.h"
#include "AStar.h"
#include "BehaviorTree.h"

#include <memory>
#include <vector>

class Enemy;
class EscapePlayer;

class Ally : public Cpu
{
public:
    Ally(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    void BecomeOni();
    bool IsOni() const { return isOni_; }

    void SetHuntTargets(const std::vector<Ally*>& allies, EscapePlayer* player)
    {
        huntAllies_ = allies;
        huntPlayer_ = player;
    }

    // 鬼の設定
    void SetEnemy(GameObject* enemy)
    {
        if (pEnemy_ != enemy)
        {
            pEnemy_ = enemy;
            isEnemyPositionInitialized_ = false;
            enemyVelocity_ = { 0.0f, 0.0f, 0.0f };
            shouldRecalculateEscape_ = true;
        }
    }

    void SetEnemies(const std::vector<GameObject*>& enemies)
    {
        enemies_ = enemies;
    }

private:
    bool isOni_ = false;
    int hHunter_ = -1;
    std::vector<Ally*> huntAllies_;
    EscapePlayer* huntPlayer_ = nullptr;
    GameObject* pHuntTarget_ = nullptr;
    std::vector<Node> huntPath_;
    std::size_t huntPathIndex_ = 0;
    int huntRecalcTimer_ = 0;
    void UpdateHunt();

    // 基本情報
    int hAlly_ = -1;
    GameObject* pEnemy_ = nullptr;

    std::vector<GameObject*> enemies_;

    bool CanSeeEnemyObject(GameObject* enemy);

    // ビヘイビアツリーと行動処理
    std::unique_ptr<BehaviorTree> behaviorTree_;
    void CreateBehaviorTree();
    NodeStatus StartEscape();
    NodeStatus Escape();
    NodeStatus Patrol();
    NodeStatus LookAround();

    // 鬼の発見・視界判定
    bool CanSeeEnemy();
    bool isEnemyDetected_ = false;

    // 逃走状態
    static constexpr float ESCAPE_END_DISTANCE = 8.0f;
    static constexpr int ESCAPE_RECALC_INTERVAL = 20;
    bool isEscaping_ = false;
    float escapeTargetAngle_ = 0.0f;
    bool shouldRecalculateEscape_ = false;
    int escapeRecalcTimer_ = 0;

    void ResetEscape();
    bool IsEscapePathDangerous(const XMFLOAT3& enemyPos, float distance) const;
    void MoveWithoutEscapePath();
    void CalculateEscapeDirection();

    // 鬼の前フレームからの移動量を保持する
    XMFLOAT3 previousEnemyPosition_ = { 0.0f, 0.0f, 0.0f };
    XMFLOAT3 enemyVelocity_ = { 0.0f, 0.0f, 0.0f };
    bool isEnemyPositionInitialized_ = false;
    void UpdateEnemyMovement();
    XMFLOAT3 PredictEnemyPosition(float predictionFrames);

    // 静的なマップ情報から計算した逃げ道の評価
    struct EscapeMapCell
    {
        int x;
        int z;
        float spaceScore;
    };

    // 現在の鬼と逃走者の位置を加味した候補の評価
    struct EscapeCandidate
    {
        int x;
        int z;
        float score;
    };

    // マップが変更されない限り、逃げ道の評価を再利用する
    std::vector<EscapeMapCell> escapeMap_;
    Floor* cachedFloor_ = nullptr;
    Wall* cachedWall_ = nullptr;
    void BuildEscapeMap();
    float CalculateEscapeSpaceScore(int x, int z);
    std::vector<EscapeCandidate> GetEscapeCandidates(
        const XMFLOAT3& allyPos, const XMFLOAT3& enemyPos);
    float CalculateEscapePathScore(
        const EscapeCandidate& candidate,
        const std::vector<Node>& allyPath,
        const std::vector<Node>& enemyPath,
        const XMFLOAT3& allyPos,
        const XMFLOAT3& enemyPos);

    // A*による逃走経路
    AStar astar_;
    std::vector<Node> escapePath_;
    int escapePathIndex_ = 0;
    bool SelectEscapeGoal();
    void FollowEscapePath();

    // 通常巡回
    static constexpr int PATROL_LOOK_INTERVAL = 300;
    float patrolTargetAngle_ = 0.0f;
    int patrolTimer_ = 0;

    // 周囲を見渡す処理
    bool isLookingAround_ = false;
    int patrolLookTimer_ = PATROL_LOOK_INTERVAL;
    enum class LookAroundPhase
    {
        Right,
        Left,
        Front
    };
    LookAroundPhase lookAroundPhase_ = LookAroundPhase::Right;
    float lookAroundStartAngle_ = 0.0f;
    float lookAroundTargetAngle_ = 0.0f;

    GameObject* SelectHuntTarget();
};
