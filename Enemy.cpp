#include "Enemy.h"
#include "Player.h"
#include "Engine/Model.h"
#include "Engine/Input.h"
#include "Floor.h"
#include <ctime>
#include <cstdlib>


namespace
{
	const float MOVE_SPEED = 0.05f; // 移動速度
	const float Timer = 3.0f; // 移動方向を変えるまでの時間
	int  dire = 4;// 移動方向の数
}
Enemy::Enemy(GameObject* parent)
    : GameObject(parent, "Enemy"), pFloor_(nullptr)
{
}

void Enemy::Initialize()
{
    hEnemy_ = Model::Load("Enemy.fbx");

    transform_.position_.y = 1.0f;
    transform_.scale_ = { 0.5f,0.5f,0.5f };
}

void Enemy::Update()
{
    XMFLOAT3 nextPosition = transform_.position_;

    GetRandDir();


    switch (GetRandDir())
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
    XMFLOAT3 pPos;
    if (pPlayer_ != nullptr)
    {
        pPos = pPlayer_->GetPosition();
    }
    if (GetRandDir()==Direction::RIGHT)
    {
        if (pPos.x > position.x)
        {
			nextPosition.x += MOVE_SPEED;

            if (pPos.z > position.z)
            {
                nextPosition.z += MOVE_SPEED;
            }
            if (pPos.z < position.z)
            {
                nextPosition.z -= MOVE_SPEED;
            }
        }
    }
    if (GetRandDir() == Direction::LEFT)
    {
        if (pPos.x < position.x)
        {
            nextPosition.x -= MOVE_SPEED;
            if (pPos.z > position.z)
            {
                nextPosition.z += MOVE_SPEED;
            }
            if (pPos.z < position.z)
            {
                nextPosition.z -= MOVE_SPEED;
            }
        }
    }
    if (GetRandDir() == Direction::UP)
    {
        if (pPos.z > position.z)
        {
            nextPosition.z += MOVE_SPEED;
            if (pPos.x > position.x)
            {
                nextPosition.x += MOVE_SPEED;
            }
            if (pPos.x > position.x)
            {
                nextPosition.x -= MOVE_SPEED;
            }
        }
    }
    if (GetRandDir() == Direction::DOWN)
    {
        if (pPos.z < position.z)
        {
            nextPosition.z -= MOVE_SPEED;
            if (pPos.x > position.x)
            {
                nextPosition.x += MOVE_SPEED;
            }
            if (pPos.x < position.x)
            {
                nextPosition.x -= MOVE_SPEED;
            }
        }
    }


    // Enemyの半幅（元のモデル幅1 × スケール0.5 ÷ 2）
    const float halfSize = 0.125f;

    // Enemyの四隅がすべて床の上にあるか確認
    if (pFloor_->IsFloorAt(
        nextPosition.x - halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(
            nextPosition.x + halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(
            nextPosition.x - halfSize, nextPosition.z + halfSize) &&
        pFloor_->IsFloorAt(
            nextPosition.x + halfSize, nextPosition.z + halfSize))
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
    // 現在時刻を種として設定
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    // 0から9までのランダムな整数を表示
    int r = std::rand() % 4;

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
}
