#include "EscapePlayer.h"
#include "Enemy.h"
#include <cmath>

EscapePlayer::EscapePlayer(GameObject* parent)
    : Player(parent)
{
}

void EscapePlayer::Update()
{
    if (isOni_) return;

    Player::Update();

    Enemy* enemy = GetEnemy();
    if (enemy == nullptr) return;

    XMFLOAT3 enemyPos = enemy->GetPosition();

    if (SameSquare(transform_.position_.x, transform_.position_.z, enemyPos.x, enemyPos.z))
    {
        isOni_ = true;
    }
}

bool EscapePlayer::SameSquare(float x1, float z1, float x2, float z2) const
{
    return std::round(x1) == std::round(x2) &&
        std::round(z1) == std::round(z2);
}