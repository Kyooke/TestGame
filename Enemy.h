#pragma once

#include "Cpu.h"
#include "AStar.h"
#include "BehaviorTree.h"

#include <cstddef>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

class Enemy : public Cpu
{
public:
    Enemy(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    // 床情報の設定と巡回履歴の初期化
    void SetFloor(Floor* floor);

    // 追跡対象を登録する（所有権は持たない）
    void AddTarget(GameObject* target);

private:
    // ビヘイビアツリー
    void CreateBehaviorTree();
    bool ShouldChase();
    NodeStatus ChaseTarget();
    NodeStatus Patrol();

    std::unique_ptr<BehaviorTree> behaviorTree_;
    int hEnemy_ = -1;

    // 視界判定と追跡対象の選択
    bool CheckSight();
    bool IsInViewAngle(float dx, float dz) const;
    bool IsBlockedByWall(float dx, float dz, float distance) const;

    // 視認した位置と1フレーム当たりの移動量を記録する
    struct TargetInfo
    {
        XMFLOAT3 previousPosition = { 0.0f, 0.0f, 0.0f };
        XMFLOAT3 velocity = { 0.0f, 0.0f, 0.0f };
        int lastSeenFrame = -1;
    };

    void RecordTargetInfo(GameObject* target, const XMFLOAT3& position);
    XMFLOAT3 GetPredictedTargetPosition();

    std::vector<GameObject*> targets_;
    std::unordered_map<GameObject*, TargetInfo> targetInfos_;
    GameObject* pTarget_ = nullptr;

    XMFLOAT3 lastSeenTargetPosition_ = { 0.0f, 0.0f, 0.0f };
    bool isTargetVisible_ = false;
    bool wasChasing_ = false;
    int lostTimer_ = 0;

    // 追跡経路の管理
    void ResetChase();
    void UpdateChasePath(const XMFLOAT3& targetPos);
    void MoveAlongPath(const XMFLOAT3& targetPos);
    bool CanMoveStraight(float targetX, float targetZ);

    // 巡回先の選択と訪問履歴の管理
    void UpdatePatrolHistory();
    bool SelectPatrolGoal();
    void ResetPatrolPath();
    std::vector<std::pair<int, int>> GetPatrolCandidates(
        int currentX, int currentZ);

    std::vector<std::vector<int>> lastVisitedFrame_;
    int currentFrame_ = 0;

    // 候補を保持し、1回の更新で行う経路探索を制限する
    std::vector<std::pair<int, int>> patrolCandidates_;
    std::size_t patrolCandidateIndex_ = 0;
    int patrolRecalcTimer_ = 0;

    // 追跡と巡回で共通して使用する経路情報
    void ResetPath();
    void ResetPatrolCandidates();
    void AdvanceReachedNodes(float arrivalDistance);
    bool MoveToward(float targetX, float targetZ);

    AStar astar_;
    std::vector<Node> path_;
    std::size_t pathIndex_ = 0;

    int chaseRecalcTimer_ = 0;
    bool shouldSmoothPath_ = false;
};
