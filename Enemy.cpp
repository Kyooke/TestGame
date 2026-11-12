#include "Enemy.h"
#include "Player.h"
#include "Engine/Model.h"
#include "Engine/Input.h"
#include "Floor.h"
#include <ctime>
#include <cstdlib>
#include"Wall.h"

namespace
{
    const float MOVE_SPEED = 0.05f;
    const float CHASE_SPEED = 0.25f;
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
}

void Enemy::Update()
{
   
    XMFLOAT3 nextPosition = transform_.position_;
    Timer++;
    if (Timer == DIR_TIME)
    {
       dir = GetRandDir();
       Timer = 0;
    };

    switch (dir)
    {
        case Direction::RIGHT:
            nextPosition.x += MOVE_SPEED; // 右に移動
			break;
            case Direction::LEFT:
            nextPosition.x -= MOVE_SPEED; // 左に移動
            break;
            case Direction::UP:
            nextPosition.z += MOVE_SPEED; // 上に移動
            break;
            case Direction::DOWN:
            nextPosition.z-= MOVE_SPEED; // 下に移動
            break;
    }
	XMFLOAT3 pPos = { 0.0f,0.0f, 0.0f };

    if (pPlayer_ != nullptr)
    {
        pPos = pPlayer_->GetPosition();
    }
    if (dir==Direction::RIGHT)
    {
        if (pPos.x > transform_.position_.x)
        {
			nextPosition.x += MOVE_SPEED;

            if (pPos.z > transform_.position_.z)
            {
                nextPosition.z += MOVE_SPEED;
            }
            else
            {
                nextPosition.z -= MOVE_SPEED;
            }
        }
    }
    if (dir == Direction::LEFT)
    {
        if (pPos.x < transform_.position_.x)
        {
            nextPosition.x -= MOVE_SPEED;
            if (pPos.z > transform_.position_.z)
            {
                nextPosition.z += MOVE_SPEED;
            }
            else
            {
                nextPosition.z -= MOVE_SPEED;
            }
        }
    }
    if (dir == Direction::UP)
    {
        if (pPos.z > transform_.position_.z)
        {
            nextPosition.z += MOVE_SPEED;
            if (pPos.x > transform_.position_.x)
            {
                nextPosition.x += MOVE_SPEED;
            }
            else
            {
                nextPosition.x -= MOVE_SPEED;
            }
        }
    }
    if (dir == Direction::DOWN)
    {
        if (pPos.z < transform_.position_.z)
        {
            nextPosition.z -= MOVE_SPEED;
            if (pPos.x > transform_.position_.x)
            {
                nextPosition.x += MOVE_SPEED;
            }
            else
            {
                nextPosition.x -= MOVE_SPEED;
            }
        }
    }

    if (pFloor_ == nullptr || pWall_ == nullptr) return;
    // Enemyの半幅（元のモデル幅1 × スケール0.5 ÷ 2）
    const float halfSize = 0.125f;

    // Playerの四隅がすべて床の上にあるか確認
    bool isOnFloor =
        pFloor_->IsFloorAt(nextPosition.x - halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x + halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x - halfSize, nextPosition.z + halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x + halfSize, nextPosition.z + halfSize);

    // Playerの四隅が壁に重なっていないか確認
    bool isWall =
        pWall_->IsWallAt(nextPosition.x - halfSize, nextPosition.z - halfSize) ||
        pWall_->IsWallAt(nextPosition.x + halfSize, nextPosition.z - halfSize) ||
        pWall_->IsWallAt(nextPosition.x - halfSize, nextPosition.z + halfSize) ||
        pWall_->IsWallAt(nextPosition.x + halfSize, nextPosition.z + halfSize);

    if (isOnFloor && !isWall)
    {
        transform_.position_ = nextPosition;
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
